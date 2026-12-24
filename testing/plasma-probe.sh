#!/bin/sh
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/plasma-probe.sh — is the Plasma session on a booted KDOS whole?
#
#   testing/vnc-shot.py --root-script 'testing/plasma-probe.sh [OPTIONS]'
#
#     --user NAME        the session's account (kdos)
#     --desk NAME        the desk the panels must match: kdos, dock or tiling.
#                        Default: the account's ~/.config/kdosrc [Desk] Layout,
#                        or kdos when it has none
#     --no-desk          skip the panel check
#     --phosphor         Phosphor mode is on: kdos_crt must be a loaded effect.
#                        Without it the effect must NOT be loaded
#     --window ERE       a window line must match ERE (repeatable). A line is
#                        class<TAB>desktop-file<TAB>geometry<TAB>state<TAB>
#                        sandbox-engine<TAB>sandbox-app-id<TAB>pid<TAB>
#                        wayland|x11<TAB>caption
#     --box NAME         a window of the box NAME (its whole name, as
#                        `kdos-box ls` prints it: app.hugin for a store box,
#                        the pack's id for a pack box) is mapped, tagged as
#                        the box when it is a Wayland window, and the
#                        portal's accent colour inside the box is the
#                        session's
#     --self-test        check the --box rules (the window match, the
#                        process rule on a fixture /proc, the accent reading)
#                        and the KDOS desk's width rule on any machine, and
#                        exit
#
# RUNS IN THE GUEST, AS ROOT, on the serial console vnc-shot.py logs into, once
# its readiness gate has passed. Every check prints one line, `ok` or `FAIL`
# and what it looked at; the information a reader needs to act on a failure —
# every well-known name on the session bus, KWin's loaded effects, the
# renderer, logind's view of the session, the panels and the windows — is
# printed between them. The exit status is the number of failed checks, so 0
# is a whole session; vnc-shot.py fails the run on anything else.
#
# THE SESSION BUS IS ASKED AS THE USER. A session bus admits only the account
# that owns it — root's connection is dropped before Hello is answered — so
# every call on it runs under setpriv with the account's ids. setpriv opens no
# PAM session, so no check adds a login of its own to the session it looks at.
#
# WINDOWS COME FROM KWIN ITSELF. A KWin script lists workspace.windowList()
# and sends each window to a bus name nobody owns, io.kdos.RigProbe; the call
# fails, and dbus-daemon shows it to a monitor first, which is how the lines
# get out of the compositor without a service of the probe's own. The
# sandbox fields are the window properties KDOS's KWin patch adds, and read
# empty on a KWin without it. The pid is KWin's: a Wayland client's from its
# socket, an X11 client's from Xwayland's XRes answer, both in the host's
# numbering. The protocol is read from the class QJSEngine names the window
# object by, KWin::X11Window for every window Xwayland draws.
# ---------------------------------
set -u

user=kdos
desk=""
checkdesk=1
phosphor=0
box=""
windows=""
selftest=0
while [ $# -gt 0 ]; do
	case $1 in
	--user) user=$2; shift ;;
	--desk) desk=$2; shift ;;
	--no-desk) checkdesk=0 ;;
	--phosphor) phosphor=1 ;;
	--window) windows="$windows$2
"; shift ;;
	--box) box=$2; shift ;;
	--self-test) selftest=1 ;;
	-h | --help) sed -n '9,33p' "$0"; exit 0 ;;
	*) echo "plasma-probe: unknown option $1" >&2; exit 64 ;;
	esac
	shift
done

# Where every process is read; the self-test points it at a fixture.
proc=/proc

# The box process $1 runs in, by the rule `kdos hey` uses: the cgroup scope
# a pack box runs in, app-kdos-<box>-<n>.scope with each `-` of the name
# written `\x2d`; else KDOS_BOX=<box> in its environment, which kdos-appbox
# puts in every box's container, when its mount namespace is not PID 1's (a
# shell `kdos-box enter` left carries the variable on the host); else the
# variable on another process of its mount namespace, since Chromium and
# Electron write their process titles over their environment.
pid_box() {
	case $1 in '' | 0 | *[!0-9]*) return 1 ;; esac
	_b=$(sed -n 's|.*/app-kdos-\([^/]*\)-[0-9][0-9]*\.scope\(/.*\)*$|\1|p' \
		"$proc/$1/cgroup" 2>/dev/null | head -n 1 | sed 's/\\x2d/-/g')
	if [ -n "$_b" ]; then echo "$_b"; return 0; fi
	_m=$(readlink "$proc/$1/ns/mnt" 2>/dev/null) || return 1
	[ "$_m" != "$(readlink "$proc/1/ns/mnt" 2>/dev/null)" ] || return 1
	for _q in "$1" $(ls "$proc" 2>/dev/null); do
		case $_q in *[!0-9]*) continue ;; esac
		[ "$_q" = "$1" ] || [ "$(readlink "$proc/$_q/ns/mnt" 2>/dev/null)" = "$_m" ] || continue
		_b=$(tr '\0' '\n' < "$proc/$_q/environ" 2>/dev/null | sed -n 's/^KDOS_BOX=//p' | head -n 1)
		if [ -n "$_b" ]; then echo "$_b"; return 0; fi
	done
	return 1
}

# The first window of box $1 in the window list $2, as `tag<TAB>line` or
# `process<TAB>line`. A boxed Wayland window's desktop file and
# security-context app id are its launcher id, `<box>` or `<box>.<stem>`,
# with the box name whole; a match on a bare prefix would give app.hugin the
# window of app.huginx. An X11 window is drawn by Xwayland, one client to
# KWin, so it carries no tag (kwin.md, "Xwayland"); KWin asks Xwayland for
# the pid of the client behind it, and the window is the box's when that
# process is (pid_box).
box_window() {
	_l=$(awk -F'\t' -v b="$1" '$2 == b || index($2, b ".") == 1 || $6 == b || index($6, b ".") == 1 {
		print; exit }' "$2")
	if [ -n "$_l" ]; then printf 'tag\t%s\n' "$_l"; return 0; fi
	while IFS= read -r _l; do
		_p=$(printf '%s\n' "$_l" | awk -F'\t' '{ print $7 }')
		if [ "$(pid_box "$_p")" = "$1" ]; then printf 'process\t%s\n' "$_l"; return 0; fi
	done < "$2"
	return 1
}

# The three channels of an accent-color reply, to four places, from either
# client's text: dbus-send's `variant struct { double r double g double b }`
# or gdbus's `(<(r, g, b)>,)`. Nothing when the text holds neither. A reply
# from inside a box comes through podman exec's terminal with each line
# ended in \r\n; the \r goes with the \n, or it sticks to a channel.
rgb() {
	tr '\r\n' '  ' | awk '{
		if (match($0, /double[ \t]+[^ \t]+[ \t]+double[ \t]+[^ \t]+[ \t]+double[ \t]+[^ \t}]+/)) {
			t = substr($0, RSTART, RLENGTH); gsub(/double/, " ", t)
		} else if (match($0, /\(<\([^()]*\)>/)) {
			t = substr($0, RSTART + 3, RLENGTH - 5); gsub(/,/, " ", t)
		} else exit
		if (split(t, c, " ") != 3) exit
		for (i = 1; i <= 3; i++) if (c[i] !~ /^-?[0-9]*\.?[0-9]+([eE][-+]?[0-9]+)?$/) exit
		printf "%.4f %.4f %.4f\n", c[1], c[2], c[3]
	}'
}

# The portal's accent-color as box $1 reads it, the reply as its client
# printed it. The call is made the way appsweep.sh makes its portal calls:
# `kdos-box enter` with a command, which starts a stopped pack or store box,
# runs the command as the account and leaves no launch for the session to
# restore, on the keeper's filtered bus at dbus-proxy in the box's private
# runtime directory, which is the box's /run/user/<uid>. Its stdin is
# /dev/null: the probe's stdin is the serial console, and a terminal stdin
# gets the exec a --tty, which merges the command's stderr into its output and
# puts the console into raw mode. gdbus is in every store box's base;
# dbus-send is the fallback. The box name is an argument, never part of a
# script.
boxpath=/usr/local/bin:/usr/bin:/bin
# The widgets the KDOS desk's bottom panel must hold, by the screen's width
# in grid units when the desk was laid out: under 64 its layout.js leaves the
# pager out (plasma-shell.md, "How the KDOS desk fits a narrow screen"). An
# unread width asks for the whole desk.
kdos_desk_widgets() {
	if [ -n "$1" ] && [ "$1" -lt 64 ] 2>/dev/null; then
		echo "kickoff icontasks systemtray digitalclock"
	else
		echo "kickoff pager icontasks systemtray digitalclock"
	fi
}

box_accent() {
	# shellcheck disable=SC2016 # expanded by the shell inside the box
	_in='if command -v gdbus >/dev/null 2>&1; then
		exec gdbus call --session --timeout 10 --dest org.freedesktop.portal.Desktop \
			--object-path /org/freedesktop/portal/desktop \
			--method org.freedesktop.portal.Settings.ReadOne \
			org.freedesktop.appearance accent-color
	fi
	exec dbus-send --session --print-reply=literal --reply-timeout=10000 \
		--dest=org.freedesktop.portal.Desktop /org/freedesktop/portal/desktop \
		org.freedesktop.portal.Settings.ReadOne \
		string:org.freedesktop.appearance string:accent-color'
	(cd "$home" && as_user env -i HOME="$home" USER="$user" LOGNAME="$user" \
		PATH="$boxpath" XDG_RUNTIME_DIR="$run" DBUS_SESSION_BUS_ADDRESS="$addr" \
		KDOS_BOX_NOTERM=1 timeout 180 kdos-box enter "$1" \
		env DBUS_SESSION_BUS_ADDRESS="unix:path=$run/dbus-proxy" sh -c "$_in" \
		< /dev/null)
}

if [ "$selftest" = 1 ]; then
	d=$(mktemp -d) || exit 1
	T=$(printf '\t')
	proc=$d/proc
	# fixture process: pid, cgroup line, environment, mount namespace
	fp() {
		mkdir -p "$proc/$1/ns"
		printf '%s\n' "$2" > "$proc/$1/cgroup"
		printf '%s' "$3" | tr '|' '\0' > "$proc/$1/environ"
		ln -s "mnt:[$4]" "$proc/$1/ns/mnt"
	}
	fp 1 '0::/init.scope' 'PATH=/bin' 1
	fp 210 '0::/c4/delegated/app-kdos-app.mesa\x2dutils-2.scope' 'HOME=/home/kdos' 2
	fp 220 '0::/c4/session' 'KDOS_BOX=app.vorta|HOME=/home/kdos' 3
	fp 221 '0::/c4/session' 'electron --type=renderer' 3
	fp 230 '0::/c4/session' 'KDOS_BOX=work|SHELL=/bin/bash' 1
	fp 240 '0::/c4/session' 'HOME=/home/kdos' 4
	fp 250 '0::/c4/delegated/app-kdos-kdos.packtest-1.scope/container' '' 5
	cat > "$d/windows" <<-EOF
	org.kde.konsole${T}org.kde.konsole${T}0,0 800x600${T}${T}${T}${T}1500${T}wayland${T}Konsole
	app.huginx${T}app.huginx${T}0,0 800x600${T}${T}io.kdos.appbox+private${T}app.huginx${T}1600${T}wayland${T}Huginx
	app.mesa-utils${T}app.mesa-utils${T}0,0 300x300${T}${T}io.kdos.appbox+private${T}app.mesa-utils${T}1700${T}wayland${T}es2gears
	app.hugin.hugin_stitch_project${T}app.hugin.hugin_stitch_project${T}0,0 800x600${T}${T}io.kdos.appbox+private${T}app.hugin.hugin_stitch_project${T}1800${T}wayland${T}Stitcher
	${T}${T}0,0 640x480${T}${T}io.kdos.appbox+tagged${T}work.firefox${T}1900${T}wayland${T}Firefox
	${T}${T}490,213 300x328${T}${T}${T}${T}210${T}x11${T}glxgears
	vorta${T}vorta${T}0,0 900x600${T}${T}${T}${T}221${T}wayland${T}Vorta
	xterm${T}xterm${T}0,0 640x480${T}${T}${T}${T}230${T}x11${T}work shell
	kdos.packtest${T}kdos.packtest${T}0,0 640x480${T}${T}io.kdos.appbox+private${T}kdos.packtest${T}250${T}wayland${T}Pack
	EOF
	n=0
	t() {
		if [ "$2" = "$3" ]; then echo "ok    $1: $3"
		else echo "FAIL  $1: $2, want $3"; n=$((n + 1)); fi
	}
	for want in 'app.mesa-utils tag es2gears' 'app.hugin tag Stitcher' 'work tag Firefox' \
		'app.vorta process Vorta' 'kdos.packtest tag Pack' 'mesa-utils - -' 'app.hug - -' \
		'app.mesa - -' 'app.element - -'; do
		set -- $want
		got=$(box_window "$1" "$d/windows" | awk -F'\t' '{ print $1, $10 }')
		[ -n "$got" ] || got='- -'
		t "--box $1" "$got" "$2 $3"
	done
	# Without its tagged window the glxgears window is the box's by its
	# process, an X11 one.
	grep -v es2gears "$d/windows" > "$d/x11"
	t "--box app.mesa-utils, X11 only" \
		"$(box_window app.mesa-utils "$d/x11" | awk -F'\t' '{ print $1, $9, $10 }')" \
		"process x11 glxgears"
	for want in '210 app.mesa-utils' '220 app.vorta' '221 app.vorta' '230 -' '240 -' \
		'250 kdos.packtest' '999 -' 'x -'; do
		set -- $want
		got=$(pid_box "$1") || got=-
		t "process $1's box" "$got" "$2"
	done
	t "dbus-send's accent" "$(printf '   variant       struct {\n         double 0.513726\n         double 0.34902\n         double 0\n      }\n' | rgb)" \
		"0.5137 0.3490 0.0000"
	t "gdbus's accent" "$(printf 'kdos-box: a note first\n(<(0.51372549019607838, 0.34901960784313724, 0.0)>,)\n' | rgb)" \
		"0.5137 0.3490 0.0000"
	t "no accent" "$(printf 'Error: org.freedesktop.DBus.Error.ServiceUnknown\n' | rgb)" ""
	# A reply read through podman exec's terminal ends each line in \r\n.
	t "dbus-send's accent through a terminal" "$(printf '   variant       struct {\r\n         double 0.513726\r\n         double 0.34902\r\n         double 0\r\n      }\r\n' | rgb)" \
		"0.5137 0.3490 0.0000"
	# The call into the box, with a kdos-box that checks how it was called
	# and a gdbus that answers as the portal does: `enter`, the whole box
	# name, no terminal, the box's own bus, the account's environment.
	mkdir -p "$d/bin"
	cat > "$d/bin/kdos-box" <<-'EOF'
	#!/bin/sh
	[ "$1 $2" = "enter app.mesa-utils" ] || { echo "kdos-box called as: $*" >&2; exit 2; }
	[ "$(readlink /proc/$$/fd/0)" = /dev/null ] || { echo "kdos-box: stdin is not /dev/null" >&2; exit 2; }
	[ "$KDOS_BOX_NOTERM" = 1 ] || { echo "kdos-box: KDOS_BOX_NOTERM unset" >&2; exit 2; }
	[ "$HOME" = "$PWD" ] && [ "$XDG_RUNTIME_DIR" = /run/user/1000 ] || {
		echo "kdos-box: HOME=$HOME XDG_RUNTIME_DIR=$XDG_RUNTIME_DIR" >&2; exit 2; }
	shift 2
	exec "$@"
	EOF
	cat > "$d/bin/gdbus" <<-'EOF'
	#!/bin/sh
	[ "$DBUS_SESSION_BUS_ADDRESS" = unix:path=/run/user/1000/dbus-proxy ] || {
		echo "gdbus: bus $DBUS_SESSION_BUS_ADDRESS" >&2; exit 1; }
	case " $* " in *" org.freedesktop.portal.Settings.ReadOne org.freedesktop.appearance accent-color "*) ;;
	*) echo "gdbus called as: $*" >&2; exit 1 ;; esac
	echo '(<(0.51372549019607838, 0.34901960784313724, 0.0)>,)'
	EOF
	chmod 0755 "$d/bin/kdos-box" "$d/bin/gdbus"
	as_user() { "$@"; }
	home=$d user=kdos run=/run/user/1000 addr=unix:path=/run/user/1000/bus
	boxpath=$d/bin:/usr/bin:/bin
	t "the accent read inside a box" \
		"$(box_accent app.mesa-utils 2> "$d/err" | rgb)$(cat "$d/err")" \
		"0.5137 0.3490 0.0000"
	# The KDOS desk's bottom panel by the screen's width in grid units.
	t "the KDOS desk at 106 grid units" "$(kdos_desk_widgets 106)" \
		"kickoff pager icontasks systemtray digitalclock"
	t "the KDOS desk at 64 grid units" "$(kdos_desk_widgets 64)" \
		"kickoff pager icontasks systemtray digitalclock"
	t "the KDOS desk at 56 grid units" "$(kdos_desk_widgets 56)" \
		"kickoff icontasks systemtray digitalclock"
	t "the KDOS desk at an unread width" "$(kdos_desk_widgets '')" \
		"kickoff pager icontasks systemtray digitalclock"
	rm -rf "$d"
	echo "plasma-probe: --box self-test, $n failed"
	exit "$n"
fi

checks=0
fails=0
ok() { checks=$((checks + 1)); echo "ok    $*"; }
bad() { checks=$((checks + 1)); fails=$((fails + 1)); echo "FAIL  $*"; }
info() { echo "      $*"; }
section() { echo; echo "== $*"; }

uid=$(id -u "$user" 2>/dev/null) || { echo "FAIL  no account $user"; exit 1; }
gid=$(id -g "$user")
as_user() { setpriv --reuid="$uid" --regid="$gid" --init-groups "$@"; }
home=$(awk -F: -v u="$user" '$1 == u { print $6 }' /etc/passwd)
run=/run/user/$uid
addr=unix:path=$run/bus
work=/run/kdos-rig/probe.$$
mkdir -p "$work"
chmod 0755 /run/kdos-rig "$work"
trap 'rm -rf "$work"' EXIT

# One call on the session bus; literal output, nothing on failure.
sbus() {
	_dest=$1 _path=$2 _method=$3
	shift 3
	as_user dbus-send --bus="$addr" --print-reply=literal --reply-timeout=10000 \
		--dest="$_dest" "$_path" "$_method" "$@" 2>/dev/null
}
ybus() {
	_dest=$1 _path=$2 _method=$3
	shift 3
	dbus-send --system --print-reply=literal --reply-timeout=10000 \
		--dest="$_dest" "$_path" "$_method" "$@" 2>/dev/null
}
# The names on a bus, one per line, from ListNames' literal array.
names() {
	tr -s ' \t' '\n' | sed -n '/^[A-Za-z_][A-Za-z0-9_.-]*\.[A-Za-z0-9_.-]*$/p' | sort -u
}

# A process of the account by name. A name past fifteen characters is past
# what the kernel keeps as the command name, so it is matched on the program
# path that starts the command line and then confirmed by the executable the
# process runs: a shell whose arguments mention the name is never taken for it.
running() {
	if [ ${#1} -le 15 ]; then
		pgrep -u "$uid" -x "$1" >/dev/null 2>&1
		return
	fi
	for _p in $(pgrep -u "$uid" -f "^[^ ]*/$1( |\$)" 2>/dev/null); do
		# Without CAP_SYS_PTRACE (a container, not the guest) the link is
		# unreadable, and the anchored command line is the evidence left.
		_e=$(readlink "/proc/$_p/exe" 2>/dev/null) || return 0
		case ${_e##*/} in
		"$1" | "$1 (deleted)") return 0 ;;
		esac
	done
	return 1
}

# ── processes ───────────────────────────────────────────────────────────
section "processes of $user ($uid)"
for p in kwin_wayland plasmashell ksmserver kded6 xdg-desktop-portal-kde \
	polkit-kde-authentication-agent-1; do
	if running "$p"; then ok "$p runs"; else bad "$p is not running"; fi
done

# ── session bus ─────────────────────────────────────────────────────────
section "session bus $run/bus"
if [ ! -S "$run/bus" ]; then
	bad "no session bus socket at $run/bus"
else
	owned=$(sbus org.freedesktop.DBus /org/freedesktop/DBus \
		org.freedesktop.DBus.ListNames | names)
	info "well-known names:"
	echo "$owned" | sed 's/^/        /'
	# A name answers when Peer.Ping comes back. An activatable name that is
	# not running yet is started by the ping, as by any client's first call,
	# and the line says so.
	for n in org.kde.KWin org.kde.plasmashell org.freedesktop.Notifications \
		org.kde.StatusNotifierWatcher org.freedesktop.portal.Desktop; do
		was=no
		echo "$owned" | grep -qx "$n" && was=yes
		if sbus "$n" / org.freedesktop.DBus.Peer.Ping >/dev/null; then
			if [ "$was" = yes ]; then ok "$n answers"
			else ok "$n answers (started by this probe's call)"; fi
		else
			bad "$n does not answer"
		fi
	done
	kd=$(echo "$owned" | grep -E '^(io|org)\.kdos\.' || true)
	if [ -n "$kd" ]; then
		for n in $kd; do
			if sbus "$n" / org.freedesktop.DBus.Peer.Ping >/dev/null; then
				ok "$n answers"
			else
				bad "$n is owned and does not answer"
			fi
		done
	else
		info "no io.kdos.* or org.kdos.* name on the session bus"
	fi
fi

# ── system bus ──────────────────────────────────────────────────────────
section "system bus"
if ybus org.freedesktop.login1 / org.freedesktop.DBus.Peer.Ping >/dev/null; then
	ok "org.freedesktop.login1 answers"
else
	bad "org.freedesktop.login1 does not answer"
fi
sysowned=$(ybus org.freedesktop.DBus /org/freedesktop/DBus \
	org.freedesktop.DBus.ListNames | names)
for n in $(echo "$sysowned" | grep -E '^(io|org)\.kdos\.' || true); do
	if ybus "$n" / org.freedesktop.DBus.Peer.Ping >/dev/null; then
		ok "$n answers"
	else
		bad "$n is owned and does not answer"
	fi
done
for n in org.freedesktop.hostname1 org.freedesktop.timedate1 \
	org.freedesktop.locale1 org.freedesktop.sysupdate1; do
	if echo "$sysowned" | grep -qx "$n"; then info "$n owned"; fi
done

# ── logind's session ────────────────────────────────────────────────────
# The session KWin runs in is logind's, through elogind: Active, a Wayland
# type and seat0 are what lets KWin take the DRM device and the inputs, and
# a KWin that could not take control says so in the session log.
section "loginctl"
sid=""
ppid_=$(pgrep -u "$uid" -x plasmashell 2>/dev/null | head -n 1)
[ -n "$ppid_" ] || ppid_=$(pgrep -u "$uid" -x kwin_wayland 2>/dev/null | head -n 1)
if [ -n "$ppid_" ] && [ -r "/proc/$ppid_/environ" ]; then
	sid=$({ tr '\0' '\n' < "/proc/$ppid_/environ"; } 2>/dev/null |
		sed -n 's/^XDG_SESSION_ID=//p' | head -n 1)
fi
if ! command -v loginctl >/dev/null 2>&1; then
	bad "no loginctl"
else
	if [ -z "$sid" ]; then
		sid=$(loginctl list-sessions --no-legend 2>/dev/null |
			awk -v u="$user" '$3 == u && $4 == "seat0" { print $1; exit }')
	fi
	if [ -z "$sid" ]; then
		bad "no logind session of $user on seat0"
		loginctl list-sessions --no-legend 2>/dev/null | sed 's/^/        /'
	else
		st=$(loginctl show-session "$sid" -p Active -p Type -p Seat -p Class -p VTNr -p State 2>/dev/null)
		echo "$st" | sed 's/^/      /'
		for want in Active=yes Type=wayland Seat=seat0; do
			if echo "$st" | grep -qx "$want"; then ok "session $sid $want"
			else bad "session $sid is not $want"; fi
		done
	fi
fi
slog="$home/.local/share/sddm/wayland-session.log"
if [ -r "$slog" ]; then
	if grep -q 'Failed to take control of' "$slog"; then
		bad "KWin could not take control of the session ($slog)"
		grep 'Failed to take control of' "$slog" | tail -n 3 | sed 's/^/        /'
	else
		ok "KWin took control of the session (no 'Failed to take control of' in $slog)"
	fi
else
	bad "no session log at $slog"
fi

# ── KWin ────────────────────────────────────────────────────────────────
section "kwin"
sbus org.kde.KWin /KWin org.kde.KWin.supportInformation | sed '1s/^   //' > "$work/support"
if [ ! -s "$work/support" ]; then
	bad "KWin answered no supportInformation"
else
	if grep -qx 'Compositing is active' "$work/support"; then
		ok "compositing is active"
	else
		bad "compositing is not active"
		sed -n '/^Compositing$/,/^$/p' "$work/support" | sed 's/^/        /'
	fi
	sed -n 's/^OpenGL renderer string: /renderer: /p' "$work/support" | sed 's/^/      /'
	awk '/^Loaded Effects:/ { on = 1; getline; next } on && /^$/ { exit } on { print }' \
		"$work/support" > "$work/effects"
	info "loaded effects: $(tr '\n' ' ' < "$work/effects")"
	if grep -qx kdos_crt "$work/effects"; then
		if [ "$phosphor" = 1 ]; then ok "kdos_crt is loaded (Phosphor mode)"
		else bad "kdos_crt is loaded with Phosphor mode off"; fi
	else
		if [ "$phosphor" = 1 ]; then bad "kdos_crt is not loaded (Phosphor mode is on)"
		else ok "kdos_crt is not loaded (Phosphor mode off)"; fi
	fi
fi

# ── the desk ────────────────────────────────────────────────────────────
# The panels the shell has, read from the shell itself with the same
# scripting API the desk's layout.js used to make them: each panel's edge and
# its widgets in order. A desk is matched by the widgets it must hold on the
# edge it puts them, not by the whole list, so a widget the user added does
# not fail it.
if [ "$checkdesk" = 1 ]; then
	if [ -z "$desk" ]; then
		desk=$(awk -F= '/^\[/ { g = $0 } g == "[Desk]" && $1 == "Layout" { print $2 }' \
			"$home/.config/kdosrc" 2>/dev/null | tail -n 1)
		[ -n "$desk" ] || desk=kdos
	fi
	section "desk ($desk)"
	js='var r = []; panels().forEach(function (p) { r.push(p.location + "|" + p.widgets().map(function (w) { return w.type; }).join(",")); }); r.push("width|" + Math.floor(screenGeometry(0).width / gridUnit)); print(r.join("\n"));'
	sbus org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript \
		"string:$js" | sed '1s/^   //' | grep '|' > "$work/panels"
	sed 's/^/      /' "$work/panels"
	# has EDGE WIDGET... : some panel on EDGE holds every WIDGET.
	has() {
		_edge=$1
		shift
		while IFS='|' read -r _loc _w; do
			[ "$_loc" = "$_edge" ] || continue
			_all=1
			for _x in "$@"; do
				case ",$_w," in *",org.kde.plasma.$_x,"*) ;; *) _all=0 ;; esac
			done
			[ "$_all" = 1 ] && return 0
		done < "$work/panels"
		return 1
	}
	edge() { grep -q "^$1|" "$work/panels"; }
	case $desk in
	kdos)
		# The width the desk is checked at is the screen's now; a desk laid
		# out at another width is `kdos desk kdos` away from this one.
		_width=$(sed -n 's/^width|//p' "$work/panels")
		# shellcheck disable=SC2046 # one widget name per word
		if has bottom $(kdos_desk_widgets "$_width"); then
			ok "a bottom panel with the KDOS desk's widgets at ${_width:-?} grid units: $(kdos_desk_widgets "$_width")"
		else bad "no bottom panel with the KDOS desk's widgets at ${_width:-?} grid units"; fi
		if edge top; then bad "a top panel on the KDOS desk"; else ok "no top panel"; fi
		;;
	dock)
		if has top kickoff appmenu systemtray digitalclock; then
			ok "a top bar with Kickoff, the global menu, the tray and the clock"
		else bad "no top bar with the Dock desk's widgets"; fi
		if has bottom icontasks; then ok "a bottom dock with the task manager"
		else bad "no bottom dock with the task manager"; fi
		;;
	tiling)
		if has top kickoff pager windowlist systemtray digitalclock; then
			ok "a top bar with Kickoff, the pager, the window list, the tray and the clock"
		else bad "no top bar with the Tiling desk's widgets"; fi
		if edge bottom; then bad "a bottom panel on the Tiling desk"; else ok "no bottom panel"; fi
		;;
	*) bad "no desk called $desk (kdos, dock, tiling)" ;;
	esac
fi

# ── windows, from a KWin script ─────────────────────────────────────────
section "windows"
token="probe$$"
script=$work/windows.js
cat > "$script" <<EOF
var ws = workspace.windowList();
for (var i = 0; i < ws.length; i++) {
    var w = ws[i];
    if (!w.normalWindow && !w.dialog)
        continue;
    var g = w.frameGeometry;
    var state = [w.minimized ? "minimized" : "", w.fullScreen ? "fullscreen" : "",
                 w.keepAbove ? "above" : ""].filter(function (s) { return s; }).join(",");
    var line = [w.resourceClass, w.desktopFileName,
                Math.round(g.x) + "," + Math.round(g.y) + " " + Math.round(g.width) + "x" + Math.round(g.height),
                state,
                w.sandboxEngine === undefined ? "" : w.sandboxEngine,
                w.sandboxAppId === undefined ? "" : w.sandboxAppId,
                w.pid, String(w).indexOf("X11Window") >= 0 ? "x11" : "wayland",
                w.caption.replace(/[\t\n"]/g, " ")].join("\t");
    callDBus("io.kdos.RigProbe", "/", "io.kdos.RigProbe", "Window", "$token", line);
}
callDBus("io.kdos.RigProbe", "/", "io.kdos.RigProbe", "Done", "$token");
EOF
chmod 0644 "$script"
setpriv --reuid="$uid" --regid="$gid" --init-groups dbus-monitor --address "$addr" "type='method_call',interface='io.kdos.RigProbe'" \
	> "$work/monitor" 2>&1 &
mon=$!
sleep 0.5
plugin="kdos-plasma-probe-$$"
sid_=$(sbus org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript \
	"string:$script" "string:$plugin" | awk '{ print $NF }')
case $sid_ in
'' | -* | *[!0-9]*)
	bad "KWin did not load the probe's script (loadScript answered '${sid_}')"
	;;
*)
	sbus org.kde.KWin "/Scripting/Script$sid_" org.kde.kwin.Script.run >/dev/null
	n=0
	while [ "$n" -lt 40 ] && ! grep -q 'member=Done' "$work/monitor"; do
		sleep 0.25
		n=$((n + 1))
	done
	sbus org.kde.KWin /Scripting org.kde.kwin.Scripting.unloadScript "string:$plugin" >/dev/null
	if grep -q 'member=Done' "$work/monitor"; then
		ok "KWin listed its windows"
	else
		bad "KWin's script never reported back"
	fi
	;;
esac
kill "$mon" 2>/dev/null
# The second string of each Window call is the line.
awk -v t="$token" '
	/member=Window/ { want = 2; next }
	want && /^ *string "/ {
		s = $0; sub(/^ *string "/, "", s); sub(/"$/, "", s)
		if (want == 2) { if (s != t) want = 0; else want = 1; next }
		print s; want = 0
	}' "$work/monitor" > "$work/windows"
if [ -s "$work/windows" ]; then
	sed 's/^/      /' "$work/windows"
else
	info "no normal windows"
fi
if [ -n "$windows" ]; then
	echo "$windows" | while IFS= read -r re; do
		[ -n "$re" ] || continue
		if grep -Eq -- "$re" "$work/windows"; then echo "ok    a window matches /$re/"
		else echo "FAIL  no window matches /$re/"; fi
	done > "$work/wanted"
	cat "$work/wanted"
	checks=$((checks + $(grep -c . "$work/wanted")))
	fails=$((fails + $(grep -c '^FAIL' "$work/wanted")))
fi

# ── a box ───────────────────────────────────────────────────────────────
# The box's window is found by box_window: by the launcher id a Wayland
# window carries, else by the process behind it, which is how an X11 window
# drawn through Xwayland is found. A Wayland window of the box must carry the
# tag, and KDOS's KWin gives it the engine that confined it. The portal's
# accent is read inside the box over the box's filtered bus and must be the
# one the session's portal answers outside it.
if [ -n "$box" ]; then
	section "box $box"
	found=$(box_window "$box" "$work/windows")
	how=$(printf '%s\n' "$found" | awk -F'\t' '{ print $1 }')
	kind=$(printf '%s\n' "$found" | awk -F'\t' '{ print $9 }')
	engine=$(printf '%s\n' "$found" | awk -F'\t' '{ print $6 }')
	case $how in
	tag)
		ok "a window of box $box is mapped, tagged as the box"
		case $engine in
		'') info "this KWin reports no sandbox engine" ;;
		io.kdos.appbox*) ok "the window is confined by $engine" ;;
		*) bad "the window's sandbox engine is '$engine', not KDOS's" ;;
		esac
		;;
	process)
		if [ "$kind" = x11 ]; then
			ok "an X11 window of box $box is mapped (its process is the box's; Xwayland carries no tag)"
		else
			bad "a Wayland window of box $box is mapped without the box's tag (desktop file or app id $box or $box.<stem>)"
		fi
		;;
	*)
		bad "no window of box $box (desktop file or app id $box or $box.<stem>, or a process of the box)"
		;;
	esac
	outside=$(sbus org.freedesktop.portal.Desktop /org/freedesktop/portal/desktop \
		org.freedesktop.portal.Settings.ReadOne string:org.freedesktop.appearance \
		string:accent-color | rgb)
	raw=$(box_accent "$box" 2> "$work/box.err")
	inside=$(printf '%s\n' "$raw" | rgb)
	info "accent outside: ${outside:-(none)}"
	info "accent inside:  ${inside:-(none)}"
	if [ -z "$outside" ]; then
		bad "the session's portal answered no accent"
	elif [ -z "$inside" ]; then
		bad "the box could not read the portal's accent"
		{ printf '%s\n' "$raw"; cat "$work/box.err"; } | grep . | tail -n 5 | sed 's/^/        /'
	elif [ "$inside" = "$outside" ]; then
		ok "the box reads the session's accent"
	else
		bad "the box reads a different accent"
	fi
fi

echo
echo "plasma-probe: $checks checks, $fails failed"
[ "$fails" -le 125 ] || fails=125
exit "$fails"
