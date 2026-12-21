#!/bin/bash
. /etc/init.d/service_helper

NAME="avahi-daemon"
DAEMON="/usr/sbin/avahi-daemon"

case "$1" in
    start)
        if [ ! -x "$DAEMON" ]; then
            echo "[SKIP] $NAME: $DAEMON not found"
            exit 0
        fi
        # After 40_dbus: avahi is a system-bus service and exits immediately
        # if it cannot claim org.freedesktop.Avahi.
        echo "[KDOS] Starting $NAME..."
        mkdir -p /run/avahi-daemon
        chown avahi:avahi /run/avahi-daemon 2>/dev/null
        # No flag: avahi-daemon stays in the foreground unless given -D, and
        # ksvc must watch the daemon itself. -f takes a configuration FILE,
        # so a bare -f is a usage error and a respawn loop.
        supervise "$NAME" "$DAEMON"
        ;;
    stop)
        stop_service "$NAME"
        # avahi-daemon leaves its pid file when it is stopped, and
        # openresolv's avahi hook signals whatever pid that file names:
        # NetworkManager, stopped after this script, then has every
        # resolvconf run fail on the dead pid and keeps its DNS uncommitted.
        rm -f /run/avahi-daemon/pid
        ;;
    status) check_status "$NAME" ;;
    *)      echo "Usage: $0 {start|stop|status}"; exit 1 ;;
esac
