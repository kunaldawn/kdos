#!/bin/sh
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/flatpak-check.sh — Flatpak from Flathub to a file in the sandbox
#
#   testing/flatpak-check.sh [--app ID] [--user NAME] [--keep] \
#                            [-- vnc-shot args...]
#
# Boots build/iso-build/kdos.iso on the rig with the network and does, as the
# ordinary account, what a person does: adds Flathub with the command Flathub
# publishes, installs one small application, starts it, hands it a file
# through the document portal and removes everything again. Run on the host; it
# starts the rig container itself. Exit 0 when every line is ok.
#
# What is asserted, each line `flatpak-check: ok|FAIL <what>`:
#
#   - `kdos doctor` has nothing to warn of in its Flatpak section, before and
#     after an application is installed;
#   - the remote lands in the account's own installation with no --user, no
#     password and no /var/lib/flatpak;
#   - the application is in the account's menu directory, and its sandbox sees
#     its own runtime, not the host's /usr;
#   - PipeWire gives a client in the sandbox pipewire.access=flatpak;
#   - a file outside the sandbox's reach opens through the document portal and
#     not by its own name;
#   - after the removal no application, runtime or remote is left.
#
# The install needs the network and about 2 GB of room in the account's home,
# which on the live medium is memory: the host half gives the guest 12 GB.
# --keep leaves the application and the remote, for steps given after `--`.
#
# The guest half runs as root through vnc-shot.py's --root-script:
#   testing/flatpak-check.sh --guest [--app ID] [--user NAME] [--keep]
# ---------------------------------
set -u

app=org.mattdm.icebreaker
user=kdos
keep=
guest=
[ "${1:-}" = --guest ] && { guest=1; shift; }
while [ $# -gt 0 ]; do
	case $1 in
	--app) app=$2; shift ;;
	--user) user=$2; shift ;;
	--keep) keep=--keep ;;
	--) shift; break ;;
	*) echo "flatpak-check: unknown option $1" >&2; exit 64 ;;
	esac
	shift
done
case $app$user in
*[!A-Za-z0-9._-]*) echo "flatpak-check: not an id or an account: $app $user" >&2; exit 64 ;;
esac

if [ -z "$guest" ]; then
	cd "$(dirname "$0")/.." || exit 1
	[ -f build/iso-build/kdos.iso ] || {
		echo "flatpak-check: no build/iso-build/kdos.iso — run a full build once" >&2
		exit 1
	}
	ENGINE=${KDOS_ENGINE:-$(script/lib/engine.sh)} || exit 1
	dev=$(KDOS_ENGINE=$ENGINE script/lib/engine.sh kvm) || exit 1
	# shellcheck disable=SC2086
	exec "$ENGINE" run --rm --pull=never $dev -v "$PWD:/kdos" -w /kdos kdos-qemu-py:latest \
		python3 testing/vnc-shot.py --mem 12G --script-timeout 2400 \
		--root-script "testing/flatpak-check.sh --guest --app $app --user $user $keep" "$@"
fi

# ── in the guest ────────────────────────────────────────────────────────
uid=$(id -u "$user" 2>/dev/null) || { echo "flatpak-check: FAIL no account $user"; exit 1; }
home=$(getent passwd "$user" | cut -d: -f6)
bad=0
ok() { echo "flatpak-check: ok $*"; }
fail() { echo "flatpak-check: FAIL $*"; bad=1; }
# A login shell, which is what sets HOME, the session bus and XDG_DATA_DIRS.
as() { su - "$user" -c "$1" 2>&1; }
# want <what> <command as the account>: the command succeeds.
want() {
	if out=$(as "$2"); then ok "$1"
	else fail "$1"; printf '%s\n' "$out" | tail -n 8 | sed 's/^/    /'; return 1; fi
}
# No row at all is a doctor that did not run or has no such section, not a
# clean one.
doctor() {
	rows=$(as 'kdos doctor --json' | tr -d '\n' | sed 's/{"section"/\n&/g' |
		grep '"section": "Flatpak"')
	out=$(printf '%s\n' "$rows" | grep '"level": "warn"')
	if [ -z "$rows" ]; then fail "kdos doctor has no Flatpak section $1"
	elif [ -z "$out" ]; then ok "kdos doctor warns of nothing $1"
	else fail "kdos doctor warns $1"; printf '%s\n' "$out" | sed 's/^/    /'; fi
	printf '%s\n' "$rows" | grep '"level": "skip"' | sed 's/^/    not checked: /'
}

doctor "before an application is installed"

var_before=$(find /var/lib/flatpak 2>/dev/null | sort)
want "the published command adds Flathub" \
	'flatpak remote-add --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo </dev/null' ||
	exit 1
case $(as 'flatpak remotes --columns=name,options') in
*flathub*user*) ok "the remote is the account's own" ;;
*) fail "the remote is not the account's own" ;;
esac
want "$app installs" "flatpak install --noninteractive -y flathub $app" || exit 1
[ "$(find /var/lib/flatpak 2>/dev/null | sort)" = "$var_before" ] &&
	ok "/var/lib/flatpak is untouched" || fail "/var/lib/flatpak changed"
[ -e "$home/.local/share/flatpak/exports/share/applications/$app.desktop" ] &&
	ok "its menu entry is exported" || fail "no menu entry was exported"
doctor "after an application is installed"

run="flatpak run --command=sh $app -c"
case $(as "$run '. /run/host/os-release 2>/dev/null; echo \"host=\$ID\"; . /etc/os-release; echo \"own=\$ID\"'") in
*host=kdos*own=kdos*) fail "the sandbox runs on the host's /usr" ;;
*own=*) ok "the sandbox starts on its own runtime" ;;
*) fail "the sandbox did not start" ;;
esac

# The sandbox's own PulseAudio or PipeWire client, whichever its runtime has,
# kept connected while the host looks.
su - "$user" -c "$run 'pactl subscribe || pw-mon'" > /dev/null 2>&1 &
i=0
while :; do
	dump=$(as pw-dump)
	case $dump in *'"pipewire.access": "flatpak"'*) ok "PipeWire marks the sandbox's client"; break ;; esac
	i=$((i + 1))
	[ "$i" -lt 10 ] || { fail "PipeWire gave no client pipewire.access=flatpak"; break; }
	sleep 1
done
as "flatpak kill $app" > /dev/null

# A name no application has a grant for, in a directory none may read.
probe=$home/flatpak-check.$$
printf 'through the portal\n' > "$probe"
chown "$uid" "$probe"
doc=$(as "flatpak document-export --app=$app --allow-read $probe" | tail -n 1)
case $doc in
/run/user/*/doc/*)
	case $(as "$run 'cat \"\$1\"' sh $doc") in
	*"through the portal"*) ok "the file opens through the document portal" ;;
	*) fail "the file does not open through the document portal ($doc)" ;;
	esac ;;
*) fail "the document portal did not take the file: $doc" ;;
esac
case $(as "$run 'cat \"\$1\"' sh $probe") in
*"through the portal"*) fail "the sandbox reads the file by its own name" ;;
*) ok "the sandbox cannot read the file by its own name" ;;
esac
rm -f "$probe"

# What /etc/profile.d/flatpak.sh costs a login shell: the one process it runs.
ms=$(as 'a=$(date +%s%N); for i in 1 2 3 4 5 6 7 8 9 10; do flatpak --installations >/dev/null; done; b=$(date +%s%N); echo $(((b - a) / 10000000))' | tail -n 1)
echo "flatpak-check: a login shell spends ${ms} ms in flatpak --installations"

if [ -z "$keep" ]; then
	want "$app is removed" "flatpak uninstall --noninteractive -y $app"
	want "its runtimes are removed" "flatpak uninstall --noninteractive -y --unused"
	want "the remote is removed" "flatpak remote-delete --force flathub"
	left=$(as 'flatpak list --columns=ref; flatpak remotes --columns=name')
	[ -z "$left" ] && ok "nothing is left" || fail "left behind: $left"
fi
[ "$bad" = 0 ] && echo "flatpak-check: result=ok" || echo "flatpak-check: result=fail"
exit "$bad"
