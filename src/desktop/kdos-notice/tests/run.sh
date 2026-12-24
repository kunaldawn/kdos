#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   run.sh DIR DECIDETEST — kdos-notice's decisions on fixture JSON, no bus
#
# The fixtures are shaped as `kdos restarts --json`, `kdos cve --json`,
# `kdos-bootctl status --json` and `kdos firmware sync --dry-run --json`
# print them. Each step is one look at the
# facts, and the state file carries what was posted from one step to the
# next, so "exactly one notification per change of state" is checked as a
# sequence: the same facts twice post once, changed facts replace, facts
# that end withdraw. Prints one `ok` line per group.
# ---------------------------------
set -u
D=$1 DT=$2
HERE=$(cd "$(dirname "$0")" && pwd)
F=$HERE/fixtures
rm -rf "$D"
mkdir -p "$D/state" "$D/data/applications"
export XDG_STATE_HOME=$D/state XDG_DATA_HOME=$D/data XDG_DATA_DIRS=$D/none
export KDOS_NOTICE_BOOT_ID=boot-1
# An installed system's mount table unless a step says otherwise: a test run
# in a container has an overlay root, which is the live medium's test.
printf '/dev/sda2 / ext4 rw,relatime 0 0\nproc /proc proc rw 0 0\n' > "$D/mounts-installed"
printf '/dev/loop0 /run/kdos/medium squashfs ro 0 0\noverlay / overlay rw,lowerdir=/run/kdos/medium,upperdir=/run/kdos/upper/upper,workdir=/run/kdos/upper/work 0 0\n' \
	> "$D/mounts-live"
export KDOS_MOUNTS=$D/mounts-installed
# An administrator's notices unless a step says otherwise: the account's own
# primary group stands for wheel, whatever groups the host gives it.
ADMIN=$(id -gn) NOADMIN=kdos-notice-nosuch-group
export KDOS_NOTICE_ADMIN_GROUP=$ADMIN

fail() { echo "  FAIL  $*"; sed 's/^/        /' "$D/out" | head -30; exit 1; }
ok() { echo "  ok    $*"; }
step() { "$DT" "$@" > "$D/out" 2>&1 || fail "decidetest $*"; }
has() { grep -qF -- "$1" "$D/out" || fail "$2: no '$1'"; }
hasnt() { ! grep -qF -- "$1" "$D/out" || fail "$2: '$1' should not be there"; }

printf '[Desktop Entry]\nType=Application\nName=Firefox ESR\nExec=firefox-esr %%u\n' \
	> "$D/data/applications/firefox-esr.desktop"
printf '[Desktop Entry]\nType=Application\nName=Konsole\nExec=konsole\n' \
	> "$D/data/applications/org.kde.konsole.desktop"
printf '[Desktop Entry]\nType=Application\nName=Hidden\nExec=mpd\nHidden=true\n' \
	> "$D/data/applications/mpd.desktop"

# ── restarts ───────────────────────────────────────────────────────────
step restarts "$F/restarts-apps.json"
has "proc 2841 firefox-esr name=Firefox ESR" "an application by its exe"
has "proc 3300 mpd name= desktop=0" "a hidden entry names nothing"
has "post restarts replaces=0 persistent=1" "the first look posts, persistently"
has "summary Firefox ESR and Konsole were updated" "two applications, each once"
has "Some background programs" "the background program is mentioned"
has "action details Show Programs" "Show Programs"
step restarts "$F/restarts-apps.json"
has "none restarts" "the same processes again post nothing"
step restarts "$F/restarts-desktop.json"
has "post restarts replaces=1" "a changed set replaces the notification"
has "summary The desktop was updated" "the session's own programs"
has "Log out and back in" "the desktop asks for a new login"
has "action logout Log Out" "Log Out"
has "Konsole was updated too." "the applications are still named"
KDOS_NOTICE_BOOT_ID=boot-2 step restarts "$F/restarts-desktop.json"
has "post restarts" "the same pids on another boot are news"
step restarts "$F/restarts-background.json"
has "summary Background programs were updated" "only background programs"
step restarts "$F/restarts-none.json"
has "close restarts" "nothing left running old code withdraws it"
step restarts "$F/restarts-none.json"
has "none restarts" "and withdraws it once"
step restarts "$F/restarts-removed.json"
has "none restarts" "programs that were removed, not replaced, post nothing"
hasnt "proc 4100" "a removed program is not a fact"
step restarts "$F/restarts-background.json"
has "post restarts" "a replaced program posts again"
step restarts "$F/restarts-mixed.json"
has "none restarts" "a removed program beside it changes nothing"
step restarts "$F/restarts-removed.json"
has "close restarts" "only removed programs left withdraws it"
step restarts "$D/missing.json"
has "none restarts" "a command that did not answer changes nothing"
ok "restarts: once per set, the desktop asks for a login, removed programs left out, withdrawn at the end"

# ── CVE ────────────────────────────────────────────────────────────────
step cve "$F/cve-3.json"
has "cves 3 in 2" "three ids in two packages"
has "summary 3 known vulnerabilities in installed packages" "the count"
has "body In curl and expat. An update fixes every one of them." "the packages"
has "persistent=1" "a CVE notice waits for a person"
step cve "$F/cve-3.json"
has "none cve" "the same findings at the next login"
step cve "$F/cve-2.json"
has "summary 2 known vulnerabilities" "fewer findings replace it"
step cve "$D/missing.json"
has "none cve" "a missing secdb withdraws nothing"
step cve "$F/cve-none.json"
has "close cve" "no findings withdraw it"
step cve "$F/cve-long.json"
has "cves 112 in 2" "every id of a finding longer than its stored copy"
has "summary 112 known vulnerabilities" "the count of a long finding"
step cve "$F/cve-long-more.json"
has "post cve replaces=1" "an id added past the first 511 bytes of a finding's list"
has "summary 113 known vulnerabilities" "the count with the added id"
ok "cve: once per set of findings, replaced, withdrawn, every id counted and compared"
KDOS_MOUNTS=$D/mounts-live step cve "$F/cve-3.json"
has "close cve" "the live medium withdraws a CVE notice already posted"
KDOS_MOUNTS=$D/mounts-live step cve "$F/cve-3.json"
has "none cve" "the live medium posts no CVE notice"
hasnt "cves 3" "the live medium reads no findings"
step cve "$F/cve-3.json"
has "post cve" "an installed root posts the same findings"
KDOS_MOUNTS=$D/missing-mounts step cve "$F/cve-2.json"
has "post cve replaces=" "an unreadable mount table is an installed system's"
ok "cve: none on the live medium, whatever the findings; an installed root still posts them"

# ── the trial and the rollback ─────────────────────────────────────────
step boot "$F/boot-trial.json"
has "boot ok=1 running=b active=a trying=b failed= a=0.2.13 b=0.2.14" "the status parsed"
has "none rollback" "a trial is not a rollback"
has "summary Running KDOS 0.2.14 on trial" "the trial"
has "goes back to KDOS 0.2.13" "where it goes back to"
has "persistent=0 urgency=0" "a trial notice is calm and expires"
step boot "$F/boot-trial.json"
has "none trial" "once per boot"
KDOS_NOTICE_BOOT_ID=boot-2 step boot "$F/boot-trial.json"
has "post trial" "a second trial boot says it again"
KDOS_NOTICE_BOOT_ID=boot-2 step boot "$F/boot-kept.json"
has "close trial" "the kept trial withdraws its notice"
KDOS_NOTICE_BOOT_ID=boot-3 step boot "$F/boot-kept.json"
has "none trial" "a kept slot says nothing"
step boot "$F/boot-rolledback.json"
has "summary Your last update didn't start" "the rollback"
has "body KDOS 0.2.14 did not start properly, so the computer went back to KDOS 0.2.13." "versions named"
KDOS_NOTICE_BOOT_ID=boot-4 step boot "$F/boot-rolledback.json"
has "none rollback" "a rollback is said once, not every boot"
step boot "$F/boot-unconfigured.json"
has "boot ok=0" "one root, no slots"
has "none trial" "nothing about slots on a machine without them"
ok "trial once per boot and withdrawn when kept; rollback once per failed slot"

# ── memory kills ───────────────────────────────────────────────────────
step oom "ok trigger 'some 150000 1000000', kills 3, last: firefox-esr (appbox www) (pid 9, 812 MB)" 2
has "kills=3" "the count parsed"
has "summary firefox-esr in the box www was closed to free memory" "the box named"
has "using 812 MB" "its size"
step oom "ok trigger 'x', kills 3, last: firefox-esr (pid 9, 812 MB)" 3
has "none oom" "the same count is no kill"
step oom "ok trigger 'x', kills 5, last: gimp (pid 12, 2048 MB)" 3
has "summary 2 programs were closed to free memory" "two kills between looks"
has "The last was gimp." "the last named"
step oom "err not permitted" 0
has "none oom" "a refused socket says nothing"
ok "oom: per kill, the box named, a refusal is silence"

# ── the installer's pending selections ────────────────────────────────
printf '# chosen at install\ngroup office\napp.gimp\napp.kcalc\n' > "$D/pending"
step pending "$D/pending"
has "pending 2" "two ids; a line with a space and a comment are not counted"
has "post pending replaces=0 persistent=1" "the first look posts, persistently"
has "summary Software chosen during install is not installed yet" "the summary"
has "body 2 selections are waiting: Discover lists them under Selected during install, and installs them from there." "the count, plural"
has "action details Open Discover" "Open Discover"
step pending "$D/pending"
has "none pending" "the same file at the next look"
printf 'app.kcalc\n' > "$D/pending"
step pending "$D/pending"
has "post pending" "one left posts again"
has "summary Software chosen during install is not installed yet" "the same summary for one"
has "body 1 selection is waiting: Discover lists it under Selected during install, and installs it from there." "a singular body for one"
: > "$D/pending"
step pending "$D/pending"
has "close pending" "an empty file withdraws it"
step pending "$D/missing"
has "none pending" "and withdraws it once"
step action pending details
[ "$(tr '\n' ' ' < "$D/out")" = "[plasma-discover] [--category] [Selected during install] " ] \
	|| fail "pending details"
ok "pending: said once per selection, withdrawn when Discover has installed it"

# ── groups and boxed apps together, with the tree's own titles ─────────
# The popup shows eight lines of 38 characters before it scrolls: each body
# is wrapped there at word breaks, a character counted as one, and must fit
# whole, the command on a line of its own and the boxed-app line last.
fits() {
	local body line w col n lines=0 cmd=0 last=
	body=$(sed -n '/^  body /,/^  icon /p' "$D/out" | sed '1s/^  body //;$d')
	while IFS= read -r line; do
		lines=$((lines + 1)) col=0
		[ "$line" = "${CMD:-sudo kdos update install --pending}" ] && cmd=1
		set -f
		for w in $line; do
			n=${#w}
			if [ "$col" -gt 0 ] && [ $((col + 1 + n)) -gt 38 ]; then
				lines=$((lines + 1)) col=$n
			else
				col=$((col + (col > 0) + n))
			fi
		done
		set +f
		last=$line
	done <<< "$body"
	[ "$lines" -le 8 ] || fail "$2: $lines popup lines"
	[ "$cmd" = 1 ] || fail "$2: no command on a line of its own"
	[ "$last" = "$1" ] || fail "$2: the last line is '$last'"
	hasnt "more selection" "$2"
}
TREE=$HERE/../../../../ports/groups
[ -f "$TREE" ] || fail "no ports/groups at $TREE"
pend() { printf '%s\n' $1 > "$D/apps"; printf '%s\n' $2 > "$D/groups"
	rm -rf "$D/state"; mkdir -p "$D/state"
	step pending "$D/apps" "$D/groups" "$TREE"; }
export LC_ALL=C.UTF-8
pend org.kde.kate "kde-games nosuch-group kde-artwork"
fits "1 boxed app also waits in Discover." "two groups, a program, and an app"
has "body 3 application groups and programs:" "a one-line header"
pend essential "kde-games kde-system kde-artwork"
fits "1 boxed app also waits in Discover." "a long title among three, and an app"
pend "org.kde.kate app.kcalc" "kde-system kde-network"
fits "2 boxed apps also wait in Discover." "two long titles and two apps"
pend essential kde-artwork
fits "1 boxed app also waits in Discover." "one group and an app"
pend org.kde.kate "kde-system kde-network kde-pim kde-multimedia kde-utilities kde-devtools"
fits "1 boxed app also waits in Discover." "six groups and an app"
grep -qE '^and [0-9]+ more$' "$D/out" || fail "six groups: no 'and N more' line"
pend "" "kde-system kde-network kde-pim kde-multimedia kde-utilities kde-devtools kde-games"
has "body 7 KDOS application groups wait." "seven groups alone: the header"
for t in "KDE disk usage, search, logs, wallets, characters and handbooks" \
	"KDE torrents, remote desktop, file sharing and online accounts" \
	"KDE mail, calendar and contacts" "KDE audio and video" "KDE utilities" \
	"KDE development tools" "KDE games"; do
	grep -qxF "$t" "$D/out" || fail "seven groups alone: '$t' not listed"
done
! grep -qE '^and [0-9]+ more$' "$D/out" || fail "seven groups alone: a title held back"
grep -qx "sudo kdos update install --pending" "$D/out" \
	|| fail "seven groups alone: no command line"
KDOS_NOTICE_ADMIN_GROUP=$NOADMIN
CMD="su -c 'kdos update install --pending'"
pend org.kde.kate "kde-system kde-network kde-pim kde-multimedia kde-utilities kde-devtools"
fits "1 boxed app also waits in Discover." "outside wheel: six groups and an app"
hasnt "sudo" "outside wheel: six groups and an app"
pend "" "kde-system kde-network"
grep -qx "$CMD" "$D/out" || fail "outside wheel: groups alone: no su -c line"
hasnt "sudo" "outside wheel: groups alone"
KDOS_NOTICE_ADMIN_GROUP=$ADMIN
unset CMD
unset LC_ALL
ok "pending: groups and boxed apps fit the popup, command and boxed line above the scroll"

# ── firmware the hardware asks for ────────────────────────────────────
step firmware "$F/firmware-nvidia.json"
has "firmware ok=1 ports=1" "one port parsed"
has "post firmware replaces=0 persistent=1" "the first look posts, persistently"
has "summary This computer's hardware needs firmware-nvidia" "the port named"
has "(module nouveau, pci 0000:01:00.0)" "the reason is in the body"
has "sudo kdos firmware sync" "the command to run"
has "action details Install" "Install"
step firmware "$F/firmware-nvidia.json"
has "none firmware" "the same port at the next look"
step firmware "$F/firmware-two.json"
has "post firmware replaces=" "a second port posts again"
hasnt "post firmware replaces=0" "a second port replaces the first notification"
has "summary This computer's hardware needs firmware-nvidia and firmware-qualcomm" "both named"
step firmware "$D/missing"
has "none firmware" "a command that did not answer changes nothing"
step firmware "$F/firmware-none.json"
has "close firmware" "nothing missing withdraws it"
step firmware "$F/firmware-none.json"
has "none firmware" "and withdraws it once"
step action firmware details
[ "$(tr '\n' ' ' < "$D/out")" = "[konsole] [--hold] [-e] [sudo] [kdos] [firmware] [sync] " ] \
	|| fail "firmware details"
ok "firmware: said once per set of ports, withdrawn when they are installed"

# ── the holiday look, past its season ─────────────────────────────────
step season "$F/season-on.json" 2026-12-24
has "none season" "December says nothing"
step season "$F/season-on.json" 2027-01-06
has "none season" "nor does Twelfth Night"
step season "$F/season-on.json" 2027-01-07
has "post season replaces=0 persistent=1" "the day after posts, persistently"
has "summary Put the holiday look away?" "the question"
has "click none" "a click on the question offers no default"
step season "$F/season-on.json" 2027-03-01
has "none season" "once a year"
step action season details
[ "$(tr '\n' ' ' < "$D/out")" = "[kdos] [season] [off] " ] || fail "season details"
step action season default
has "no action" "a default that reaches the question runs nothing"
step season "$F/season-off.json" 2027-03-02
has "close season" "the look put away withdraws it"
step season "$F/season-off.json" 2027-03-03
has "none season" "and withdraws it once"
step season "$D/missing" 2027-03-04
has "none season" "a command that did not answer changes nothing"
step season "$F/season-on.json" 2028-01-07
has "post season" "the next year's look outlasting its season asks again"
ok "season: asked once a year after Twelfth Night, Put Away alone runs kdos season off"

# ── an account outside wheel, which sudo refuses ──────────────────────
export KDOS_NOTICE_ADMIN_GROUP=$NOADMIN
step firmware "$F/firmware-nvidia.json"
has "post firmware" "outside wheel: the port posts"
has "Install it with: su -c 'kdos firmware sync' (root's password)" "outside wheel: su -c named"
hasnt "sudo" "outside wheel: the firmware body"
step action firmware details
[ "$(tr '\n' ' ' < "$D/out")" = "[konsole] [--hold] [-e] [su] [-c] [kdos firmware sync] " ] \
	|| fail "outside wheel: firmware details"
step firmware "$F/firmware-none.json"
has "close firmware" "outside wheel: withdrawn"
export KDOS_NOTICE_ADMIN_GROUP=$ADMIN
ok "outside wheel: the notices and Install name su -c and root's password, never sudo"

# ── actions ────────────────────────────────────────────────────────────
step action cve details
[ "$(tr '\n' ' ' < "$D/out")" = "[konsole] [--hold] [-e] [kdos] [cve] " ] || fail "cve details"
step action trial default
has "[kcm_kdos_system]" "a click on the trial notice"
step action cve '; rm -rf ~'
has "no action" "an action id that is not offered"
ok "actions: fixed vectors, nothing taken from the server"

# ── hostile documents ──────────────────────────────────────────────────
printf '{"processes": [%s' "$(head -c 20000 /dev/zero | tr '\0' '[')" > "$D/deep.json"
step restarts "$D/deep.json"; has "none restarts" "deep nesting"
printf '{"configured": true, "running": "../../x", "trying": "../../x", "slots": "a"}' > "$D/bad.json"
step boot "$D/bad.json"; has "running= " "a slot that is not a or b"; has "none trial" "no trial from a bad slot"
printf '{"findings": [{"port": "x", "cves": "%s"}]}' "$(head -c 5000 /dev/zero | tr '\0' ',')" > "$D/commas.json"
step cve "$D/commas.json"; has "cves 1 in 1" "an empty id list counts the finding once"
ok "nested, malformed and oversized documents"
