#!/bin/bash
. /etc/init.d/service_helper

# The SPICE guest agent's system half, in a QEMU guest whose machine has a
# SPICE agent channel (`-device virtserialport,name=com.redhat.spice.0`, which
# virt-manager adds to every SPICE display). It talks to the viewer through
# that port and hands the clipboard and the window size to the session half,
# spice-vdagent, which /etc/xdg/autostart starts at login and which exits at
# once where the port does not exist.
#
# A QEMU guest without the channel, and every machine that is not QEMU, is
# skipped here: the daemon would exit at once on a missing port and the
# supervisor would restart it every five seconds for as long as the machine
# is up. `kdos in-vm --name` prints `qemu` for QEMU and KVM guests.
#
# The viewer's pointer reaches the guest through a uinput device, so the
# module is loaded first. -x keeps the daemon in the foreground, where ksvc
# owns it; /run/spice-vdagentd holds its socket and pid file.

NAME="spice-vdagentd"
DAEMON="/usr/sbin/spice-vdagentd"
PORT="/dev/virtio-ports/com.redhat.spice.0"

case "$1" in
    start)
        [ ! -x "$DAEMON" ] && { echo "[SKIP] $NAME: $DAEMON not found"; exit 0; }
        if [ "$(/usr/local/bin/kdos in-vm --name 2>/dev/null)" != qemu ]; then
            echo "[SKIP] $NAME: not a QEMU guest"
            exit 0
        fi
        if [ ! -e "$PORT" ]; then
            echo "[SKIP] $NAME: no SPICE agent channel ($PORT)"
            exit 0
        fi
        modprobe -q uinput 2>/dev/null
        mkdir -p /run/spice-vdagentd
        echo "[KDOS] Starting $NAME..."
        supervise "$NAME" "$DAEMON" -x
        ;;
    stop)   stop_service "$NAME" ;;
    status) check_status "$NAME" ;;
    *)      echo "Usage: $0 {start|stop|status}"; exit 1 ;;
esac
