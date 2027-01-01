#!/bin/bash
# What a live boot sets for itself, under /run, so an installed system never
# has it: kinstall leaves /run out of its copy, and an installed root is never
# an overlay, so there this step does nothing.
#
# THE LIVE ROOT IS NOT A DEVICE, so it is kept out of the desktop's Places.
#
# On the live medium / is the overlay the initramfs built over the squashfs
# and a RAM or persistence upper. Solid lists an overlay mounted on / as a
# storage device, and Dolphin, every file dialog and the Device Notifier then
# show a nameless entry with a capacity bar. Solid hides any mount whose
# options carry x-gvfs-hide, and it reads the options through libmount, which
# adds the userspace options recorded in /run/mount/utab to the kernel's.
# This step records x-gvfs-hide for / there.
#
# utab, not /etc/fstab: kinstall copies the live /etc/fstab and the live root
# into the installed system, and the entry must last one boot only.
#
# THE CAPTIVE-PORTAL CHECK IS ON. A live session is where a machine meets a
# hotel or campus network for the first time, with nobody yet to choose, and
# without the check a network that wants a sign-in looks connected and loads
# nothing. The networkmanager port ships the check off; NetworkManager reads
# /run/NetworkManager/conf.d after /usr/lib's, so this file turns it on, and
# the Welcome tour's switch, kept in NetworkManager's own state, still
# overrides it. Written before 42_networkmanager.sh starts the daemon.

NAME="live-root"
UTAB=/run/mount/utab
PORTAL=/run/NetworkManager/conf.d/30-kdos-live.conf
ENTRY="SRC=overlay TARGET=/ ROOT=/ OPTS=x-gvfs-hide"

live() {
    while read -r _dev _mnt _type _rest; do
        if [ "$_mnt" = / ] && [ "$_type" = overlay ]; then
            return 0
        fi
    done < /proc/mounts
    return 1
}

case "$1" in
    start)
        live || exit 0
        mkdir -p "${UTAB%/*}"
        if ! grep -qxF "$ENTRY" "$UTAB" 2>/dev/null; then
            echo "$ENTRY" >> "$UTAB"
        fi
        mkdir -p "${PORTAL%/*}"
        printf '[connectivity]\nenabled=true\n' > "$PORTAL"
        echo "[KDOS] $NAME: hidden from Places, captive-portal check on"
        ;;
    stop|status)
        ;;
    *)
        echo "Usage: $0 {start|stop|status}"
        exit 1
        ;;
esac
