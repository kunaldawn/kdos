#!/bin/bash
. /etc/init.d/service_helper

# open-vm-tools' service, in a VMware guest only. It keeps the guest's clock
# with the host's, reports the guest's name, addresses and OS to the host,
# answers the host's shutdown and restart buttons, and through its
# resolutionKMS plugin sets the display layout the VMware window asks for on
# the vmwgfx driver, which KWin then follows. Every machine that is not
# VMware is skipped: on another hypervisor, or on hardware, the service has
# no host to talk to. `kdos in-vm --name` prints `vmware` there.
#
# vmtoolsd stays in the foreground unless asked to background itself, so ksvc
# owns it as it is.

NAME="vmtoolsd"
DAEMON="/usr/bin/vmtoolsd"

case "$1" in
    start)
        [ ! -x "$DAEMON" ] && { echo "[SKIP] $NAME: $DAEMON not found"; exit 0; }
        if [ "$(/usr/local/bin/kdos in-vm --name 2>/dev/null)" != vmware ]; then
            echo "[SKIP] $NAME: not a VMware guest"
            exit 0
        fi
        echo "[KDOS] Starting $NAME..."
        supervise "$NAME" "$DAEMON"
        ;;
    stop)   stop_service "$NAME" ;;
    status) check_status "$NAME" ;;
    *)      echo "Usage: $0 {start|stop|status}"; exit 1 ;;
esac
