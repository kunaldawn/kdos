#!/bin/bash
. /etc/init.d/service_helper

# The VirtualBox Guest Additions' system half, in a VirtualBox guest only.
# VBoxService keeps the guest's clock with the host's, reports the guest's
# name, addresses, OS and logged-in users to the host, answers the host's
# guest control, and mounts the shared folders marked for automount at
# /media/sf_<name>, for root and the group vboxsf. VBoxDRMClient tells the
# host the guest can follow its window, which turns on Auto-resize Guest
# Display, and hands each size the host asks for to the vmwgfx driver, which
# KWin then follows; it is started only on the VMSVGA adapter, the one vmwgfx
# drives, and would exit at once on another. The session half, VBoxClient's
# shared clipboard, is started at login by /etc/xdg/autostart.
#
# Every machine that is not VirtualBox is skipped: on another hypervisor, or
# on hardware, there is no host to talk to. `kdos in-vm --name` prints
# `virtualbox` there. The kernel's vboxguest driver binds to the guest
# device at boot; a guest where it did not has no /dev/vboxguest, and both
# daemons would exit at once and be restarted every five seconds.
#
# VBoxService stays in the foreground with -f, and VBoxDRMClient always
# does, so ksvc owns both as they are.

NAME="VBoxService"
DAEMON="/usr/sbin/VBoxService"
DRMNAME="VBoxDRMClient"
DRMDAEMON="/usr/bin/VBoxDRMClient"

# A DRM card whose driver is vmwgfx: VirtualBox's VMSVGA adapter.
on_vmsvga() {
    local _d _t
    for _d in /sys/class/drm/card[0-9]*/device/driver; do
        _t=$(readlink "$_d" 2>/dev/null) || continue
        [ "${_t##*/}" = vmwgfx ] && return 0
    done
    return 1
}

case "$1" in
    start)
        [ ! -x "$DAEMON" ] && { echo "[SKIP] $NAME: $DAEMON not found"; exit 0; }
        if [ "$(/usr/local/bin/kdos in-vm --name 2>/dev/null)" != virtualbox ]; then
            echo "[SKIP] $NAME: not a VirtualBox guest"
            exit 0
        fi
        if [ ! -c /dev/vboxguest ]; then
            echo "[SKIP] $NAME: no /dev/vboxguest (the vboxguest driver is not bound)"
            exit 0
        fi
        modprobe -q vboxsf 2>/dev/null
        echo "[KDOS] Starting $NAME..."
        supervise "$NAME" "$DAEMON" -f
        _rc=$?
        if on_vmsvga; then
            supervise "$DRMNAME" "$DRMDAEMON"
        else
            echo "[SKIP] $DRMNAME: the graphics controller is not VMSVGA"
        fi
        exit "$_rc"
        ;;
    stop)
        on_vmsvga && stop_service "$DRMNAME"
        stop_service "$NAME"
        ;;
    status)
        check_status "$NAME"
        ;;
    *)      echo "Usage: $0 {start|stop|status}"; exit 1 ;;
esac
