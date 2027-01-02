#!/bin/bash
. /etc/init.d/service_helper

NAME="tlp-pd"
DAEMON="/usr/sbin/tlp-pd"

case "$1" in
    start)
        if [ ! -x "$DAEMON" ]; then
            echo "[SKIP] $NAME: $DAEMON not found"
            exit 0
        fi
        echo "[KDOS] Starting $NAME..."
        # Power profiles for PowerDevil and the battery applet, served as
        # org.freedesktop.UPower.PowerProfiles and net.hadess.PowerProfiles:
        # each switch runs `tlp power-saver|balanced|performance`, so TLP's
        # own settings stay the tuning under every profile. Numbered after
        # 55_tlp.sh, which applies the boot profile tlp-pd reads back: a
        # shared 55_ prefix would leave the order to the locale's collation,
        # which sorts 55_tlppd.sh first under any UTF-8 one.
        #
        # SUPERVISED, NEVER ACTIVATED. TLP's D-Bus service files name only a
        # systemd unit and Exec=/bin/false, so the port installs none, and a
        # caller that comes before the name is owned is refused rather than
        # handed a copy nobody supervises. rcS waits for the name before it
        # ends, so the session's PowerDevil finds it the first time it looks;
        # not here, because nothing in the boot asks for it and this daemon is
        # a Python program, slower to start than any other.
        #
        # --restart-with dbus: tlp-pd's connection, and the process with it,
        # ends with the bus, and its supervisor starts it again five seconds
        # later like any other exit. The option holds that start while the
        # bus's daemon is between two runs, so tlp-pd is not started against
        # a bus that is not there and left to exit again.
        #
        # --foreground: outside systemd tlp-pd forks into the background
        # and its first process exits 0. The supervisor would take that for
        # the daemon's end, start a second copy every five seconds, which
        # finds the name owned and exits, and leave the real daemon running
        # unsupervised.
        supervise --restart-with dbus "$NAME" "$DAEMON" --foreground
        [ -S /run/dbus/system_bus_socket ] && \
            wait_bus_name_later org.freedesktop.UPower.PowerProfiles
        exit 0
        ;;
    stop)
        stop_service "$NAME"
        ;;
    status)
        check_status "$NAME"
        ;;
    *)
        echo "Usage: $0 {start|stop|status}"
        exit 1
        ;;
esac
