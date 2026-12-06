#!/bin/bash
# THE SCREEN READER FROM THE FIRST WORD, ON THE LIVE MEDIUM'S OWN ENTRY.
#
# The medium's boot menu has a "KDOS Live (screen reader)" entry, which adds
# `kdos.screenreader` to the kernel command line. On the live medium (the
# root is the overlay the initramfs built) with that word, this step turns
# Orca on for the live account before its session starts: `[ScreenReader]
# Enabled=true` in ~kdos/.config/kaccessrc, the key Meta+Alt+S and the
# Accessibility pages write, and the one Plasma's screen reader module reads
# at login to start Orca. The live session logs in by itself, so Orca speaks
# from the desktop's first appearance with nothing pressed.
#
# The key is the account's setting from then on: on a medium with a
# persistence store it is kept, and Meta+Alt+S turns it off as anywhere. The
# entry never turns Orca off, and the other entries leave the key alone. An
# installed system never matches: its root is no overlay, and its boot
# entries are written by kinstall and kdos-bootctl, which never pass the word.
#
# BEFORE SDDM, so the autologin session reads the key at its start.
# kwriteconfig6 edits the file in place, keeping any other group in it, and
# runs as root, so the file and the directory it may create are handed to the
# account afterwards.

NAME="live-screenreader"
LIVE_USER=kdos

live() {
    while read -r _dev _mnt _type _rest; do
        if [ "$_mnt" = / ] && [ "$_type" = overlay ]; then
            return 0
        fi
    done < /proc/mounts
    return 1
}

asked() {
    local _w _words=()
    { read -r -a _words < /proc/cmdline; } 2>/dev/null
    for _w in "${_words[@]}"; do
        [ "$_w" = kdos.screenreader ] && return 0
    done
    return 1
}

case "$1" in
    start)
        live && asked || exit 0
        _pw=$(grep "^$LIVE_USER:" /etc/passwd)
        [ -n "$_pw" ] || exit 0
        IFS=: read -r _n _x _uid _gid _gecos _home _shell <<< "$_pw"
        [ -d "$_home" ] || exit 0
        # A persistence store keeps the account's own files, and root
        # writing through a link it left would write wherever the link
        # points: a link at either path is left alone.
        if [ -L "$_home/.config" ] || [ -L "$_home/.config/kaccessrc" ]; then
            echo "[SKIP] $NAME: $_home/.config/kaccessrc is a link"
            exit 0
        fi
        install -d -m 0755 -o "$_uid" -g "$_gid" "$_home/.config"
        if kwriteconfig6 --file "$_home/.config/kaccessrc" --group ScreenReader --key Enabled true; then
            chown -h "$_uid:$_gid" "$_home/.config/kaccessrc"
            echo "[KDOS] $NAME: Orca starts with the live session"
        else
            echo "[FAIL] $NAME: could not write $_home/.config/kaccessrc"
        fi
        ;;
    stop)
        # One-shot — nothing to stop
        ;;
    status)
        if live && asked; then
            echo "[ OK ] $NAME: asked for on this boot"
        else
            echo "[ OK ] $NAME: not asked for"
        fi
        ;;
    *)
        echo "Usage: $0 {start|stop|status}"
        exit 1
        ;;
esac
