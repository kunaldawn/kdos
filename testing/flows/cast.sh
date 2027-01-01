#!/bin/sh
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/flows/cast.sh — one screen-capture assertion on a booted KDOS
#
#   testing/vnc-shot.py --root-script 'testing/flows/cast.sh [OPTIONS] CHECK [ARG]'
#
#     --user NAME      the session's account (kdos)
#     --timeout SECS   how long a check waits for its state (120)
#
#   CHECK
#     client PATH      write the ScreenCast portal client to PATH, for a --cmd
#                      step to run in the session: `python3 PATH OUT.webm`
#                      asks the portal for a monitor or a window and records
#                      what it is given with GStreamer until OUT.webm.stop
#                      exists
#     linked NAME      a KWin screencast node has an active PipeWire link into
#                      the node NAME, the program that records
#     recorded GLOB    a file matching GLOB (quoted, in the account's home) is
#                      complete, and its frames hold a picture that moves
#     no-context       a GL call on a thread that never had a context returns.
#                      Firefox makes one when a share ends, and the call takes
#                      the browser down where libglvnd has no table for it
#     frames           the frame test alone, on 320x180 8-bit grey frames from
#                      standard input; runs anywhere, and is what
#                      testing/selftest.sh feeds
#
# RUNS IN THE GUEST, AS ROOT, like probe.sh beside it: one line per
# assertion, `ok` or `FAIL`, and the exit status is the number that failed.
#
# A FILE IS NOT A RECORDING. An encoder writes a valid, playable file of black
# frames from a stream that never delivered one, so `recorded` decodes the
# file and looks: a frame whose greys all lie within 64 levels is blank, and a
# file whose frames never differ by 24 levels anywhere is one frame repeated.
# The flow keeps a terminal printing so that the picture has to move.
#
# `target not found` IN THE LOG IS NOT A FAILURE and no check reads it.
# WirePlumber sends it to a consumer whose stream KWin has closed, and the
# portal's chooser closes and reopens the monitor's preview as it opens.
# ---------------------------------
# linked and newest are called only by name, through until_true.
# shellcheck disable=SC2329
set -u

user=kdos
limit=120
while [ $# -gt 0 ]; do
	case $1 in
	--user) user=$2; shift ;;
	--timeout) limit=$2; shift ;;
	-h | --help) sed -n '9,44p' "$0"; exit 0 ;;
	-*) echo "flow-cast: unknown option $1" >&2; exit 64 ;;
	*) break ;;
	esac
	shift
done
[ $# -ge 1 ] || { echo "flow-cast: no check named" >&2; exit 64; }
check=$1
arg=${2:-}

fails=0
ok() { echo "ok    $*"; }
bad() { fails=$((fails + 1)); echo "FAIL  $*"; }

frames() {
	python3 -I -c '
import sys
SIZE, FLAT, STEP = 320 * 180, 64, 24
n = blank = moved = 0
prev = None
while True:
    f = sys.stdin.buffer.read(SIZE)
    if len(f) < SIZE:
        break
    n += 1
    if max(f) - min(f) < FLAT:
        blank += 1
    if prev is not None and any(abs(a - b) >= STEP for a, b in zip(f, prev)):
        moved += 1
    prev = f
print("%d frames, %d blank, %d that differ from the one before" % (n, blank, moved))
# The first frame may be sent before KWin has painted into the buffer.
sys.exit(0 if n >= 10 and blank <= 1 and moved >= 5 else 1)
'
}

if [ "$check" = frames ]; then
	if said=$(frames); then ok "$said"; else bad "$said"; fi
	exit "$fails"
fi

uid=$(id -u "$user" 2>/dev/null) || { echo "FAIL  no account $user"; exit 1; }
gid=$(id -g "$user")
home=$(awk -F: -v u="$user" '$1 == u { print $6 }' /etc/passwd)
as_user() {
	setpriv --reuid="$uid" --regid="$gid" --init-groups \
		env HOME="$home" XDG_RUNTIME_DIR="/run/user/$uid" "$@"
}
now() { read -r _t _ < /proc/uptime; echo "${_t%.*}"; }
until_true() {
	_end=$(($(now) + limit))
	while :; do
		"$@" && return 0
		[ "$(now)" -ge "$_end" ] && return 1
		sleep 1
	done
}

linked() {
	as_user pw-dump 2>/dev/null | python3 -I -c '
import json, sys
want = sys.argv[1]
nodes, links = {}, []
for o in json.load(sys.stdin):
    info = o.get("info") or {}
    props = info.get("props") or {}
    kind = o["type"].rsplit(":", 1)[-1]
    if kind == "Node":
        nodes[o["id"]] = (props.get("node.name"), props.get("media.class"))
    elif kind == "Link" and info.get("state") == "active":
        links.append((info["output-node-id"], info["input-node-id"]))
sys.exit(not any(nodes.get(a) == ("kwin_wayland", "Stream/Output/Video")
                 and nodes.get(b, ("",))[0] == want for a, b in links))
' "$1" 2>/dev/null
}

# The newest match of the glob, once its size has stopped changing: an encoder
# writes the file as it goes and its index last.
newest() {
	# shellcheck disable=SC2086,SC2012 # the argument is a glob, relative to the home
	file=$(cd "$home" && ls -t -- $arg 2>/dev/null | head -n 1)
	[ -n "$file" ] || return 1
	file=$home/$file
	size=$(stat -c %s "$file")
	sleep 3
	[ "$size" -gt 0 ] && [ "$(stat -c %s "$file")" = "$size" ]
}

case $check in
no-context)
	# libglvnd leaves its single-threaded fast path when a second thread
	# calls EGL, so two threads do before the third makes the GL call.
	if python3 -I - <<'PY'; then
import ctypes
import threading

gl = ctypes.CDLL("libGL.so.1")
egl = ctypes.CDLL("libEGL.so.1")


def on_a_thread(fn, *args):
    t = threading.Thread(target=fn, args=args)
    t.start()
    t.join()


egl.eglGetError()
on_a_thread(egl.eglGetError)
on_a_thread(gl.glDeleteFramebuffers, 1, ctypes.byref(ctypes.c_uint(0)))
PY
		ok "a GL call on a thread with no context returns"
	else
		bad "a GL call on a thread with no context kills the program"
	fi
	;;
client)
	[ -n "$arg" ] || { echo "flow-cast: client needs a path" >&2; exit 64; }
	# GStreamer scans its plugins on an account's first use, which on a loaded
	# machine outlasts a recording.
	as_user gst-inspect-1.0 pipewiresrc >/dev/null 2>&1 ||
		bad "GStreamer has no pipewiresrc"
	cat > "$arg" <<'PY'
"""OUT.webm: record what the ScreenCast portal grants until OUT.webm.stop."""
import os
import signal
import subprocess
import sys
import time

from gi.repository import Gio, GLib

DEST = "org.freedesktop.portal.Desktop"
PATH = "/org/freedesktop/portal/desktop"
CAST = "org.freedesktop.portal.ScreenCast"
out = sys.argv[1]
bus = Gio.bus_get_sync(Gio.BusType.SESSION)
loop = GLib.MainLoop()
me = bus.get_unique_name()[1:].replace(".", "_")
status = 1


def ask(method, signature, args, options, then):
    # The reply path is known before the call, so it cannot arrive unheard.
    token = "kdos_" + method.lower()
    options["handle_token"] = GLib.Variant("s", token)

    def reply(_bus, _sender, _path, _iface, _signal, params):
        code, results = params.unpack()
        print(method, "answered", code, flush=True)
        if code:
            loop.quit()
        else:
            then(results)

    bus.signal_subscribe(DEST, "org.freedesktop.portal.Request", "Response",
                         "%s/request/%s/%s" % (PATH, me, token), None, 0, reply)
    bus.call_sync(DEST, PATH, CAST, method,
                  GLib.Variant(signature, (*args, options)), None, 0, -1, None)


def created(results):
    session = results["session_handle"]
    ask("SelectSources", "(oa{sv})", (session,),
        {"types": GLib.Variant("u", 3), "cursor_mode": GLib.Variant("u", 2)},
        lambda _: ask("Start", "(osa{sv})", (session, ""), {},
                      lambda r: started(session, r)))


def started(session, results):
    global status
    node = results["streams"][0][0]
    ret, fds = bus.call_with_unix_fd_list_sync(
        DEST, PATH, CAST, "OpenPipeWireRemote",
        GLib.Variant("(oa{sv})", (session, {})), None, 0, -1, None, None)
    fd = fds.get(ret.unpack()[0])
    print("granted node", node, flush=True)
    gst = subprocess.Popen(
        ["gst-launch-1.0", "-e", "pipewiresrc", "fd=%d" % fd, "path=%d" % node,
         "do-timestamp=true", "!", "videoconvert", "!", "vp8enc", "deadline=1",
         "cpu-used=8", "!", "webmmux", "!", "filesink", "location=" + out],
        pass_fds=[fd])
    while gst.poll() is None and not os.path.exists(out + ".stop"):
        time.sleep(0.5)
    # With -e an interrupt ends the stream, so the muxer finishes the file.
    if gst.poll() is None:
        gst.send_signal(signal.SIGINT)
    status = gst.wait(60)
    loop.quit()


ask("CreateSession", "(a{sv})", (),
    {"session_handle_token": GLib.Variant("s", "kdos_flow")}, created)
GLib.timeout_add_seconds(150, loop.quit)
loop.run()
sys.exit(status)
PY
	chmod 0644 "$arg"
	ok "the portal client is at $arg"
	;;
linked)
	[ -n "$arg" ] || { echo "flow-cast: linked needs a node name" >&2; exit 64; }
	if until_true linked "$arg"; then
		ok "KWin's screencast stream has an active link into $arg"
	else
		bad "no active link from a KWin screencast stream into $arg within ${limit}s"
		as_user wpctl status | sed -n '/^Video/,/^Settings/p' | sed 's/^/      /'
	fi
	;;
recorded)
	[ -n "$arg" ] || { echo "flow-cast: recorded needs a file" >&2; exit 64; }
	if ! until_true newest; then
		bad "no complete file at $home/$arg within ${limit}s"
	elif said=$(ffmpeg -nostdin -v error -i "$file" -fps_mode passthrough \
			-vf scale=320:180 -pix_fmt gray -f rawvideo - 2>/dev/null | frames); then
		ok "$file ($size bytes): $said"
	else
		bad "$file ($size bytes): $said"
	fi
	;;
*)
	echo "flow-cast: unknown check $check" >&2
	exit 64
	;;
esac
exit "$fails"
