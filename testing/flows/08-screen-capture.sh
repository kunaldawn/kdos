#!/bin/sh
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/flows/08-screen-capture.sh — a recording and a share hold a picture
#
# Boots the ISO into its autologin session with a terminal printing, so that
# the screen moves. Spectacle records the screen until a second start of it
# stops the recording, and a ScreenCast portal client, the road a browser or a
# video call takes, records what the portal's chooser grants. Both files are
# decoded in the guest: a blank or a frozen one fails (testing/flows/cast.sh).
# The last check makes the GL call Firefox ends a share with.
#
#   KDOS_FLOW_GL=1  run it on virgl instead of llvmpipe. KDOS_FLOW_DEV hands
#                   the container the GPU: `--device /dev/dri`, or
#                   `--gpus all --device /dev/dri` for NVIDIA's own EGL
#
# Spectacle and the chooser each wait for a click and say nothing on any bus
# when they are ready for it, so each is clicked at until the last click is
# sure to have found it. A click too early or too late lands on the desktop or
# the terminal and does nothing. 1500,850 is bare desktop, which picks that
# screen; 960,371 is the chooser's card for the monitor.
# ---------------------------------
# shellcheck source=testing/flows/lib.sh
. "$(dirname "$0")/lib.sh"

CAST=testing/flows/cast.sh

# clicks X,Y — the click, eight times over forty seconds.
clicks() {
	for _ in 1 2 3 4 5 6 7 8; do printf -- '--sleep 5 --click %s ' "$1"; done
}

flow_init 08-screen-capture
FLOW_LIT="01-recording.ppm 02-shared.ppm"
# shellcheck disable=SC2046 # clicks prints a list of arguments
flow_run ${KDOS_FLOW_GL:+--gl} --dismiss-picker \
	--root-script "$CAST client /tmp/kdos-cast.py" \
	--cmd 'konsole -e sh -c "while :; do date +%N; sleep 0.1; done"' \
	--sleep 5 \
	--cmd 'spectacle -R s' $(clicks 1500,850) \
	--root-script "$CAST linked spectacle" \
	--shot "$SHOT/01-recording.ppm" \
	--sleep 5 --cmd 'spectacle' \
	--root-script "$CAST recorded Videos/Screencasts/*.webm" \
	--cmd 'python3 /tmp/kdos-cast.py ~/kdos-cast.webm' $(clicks 960,371) \
	--shot "$SHOT/02-shared.ppm" \
	--root-script "$CAST linked gst-launch-1.0" \
	--sleep 5 --cmd 'touch ~/kdos-cast.webm.stop' \
	--root-script "$CAST recorded kdos-cast.webm" \
	--root-script "$CAST no-context"
