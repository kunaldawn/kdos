#!/bin/bash
. /etc/init.d/service_helper

# dnscrypt-proxy on 127.0.0.54, the encrypted upstream of NetworkManager's
# dnsmasq. kdos-settingsd writes its configuration when an administrator turns
# encrypted DNS on and removes it when it is turned off, so with no
# configuration there is nothing to start.
#
# BEFORE NetworkManager (42): with encrypted DNS on, the first lookup after a
# link comes up already goes to the proxy.
#
# It binds port 53 as root and then runs as `nobody` (user_name in the
# configuration).

NAME="encrypted-dns"
DAEMON="/usr/bin/dnscrypt-proxy"
CONF="/etc/kdos/encrypted-dns.toml"

case "$1" in
    start)
        if [ ! -x "$DAEMON" ]; then
            echo "[SKIP] $NAME: $DAEMON not found"
            exit 0
        fi
        if [ ! -e "$CONF" ]; then
            echo "[SKIP] $NAME: off"
            exit 0
        fi
        # A configuration it refuses is refused every five seconds for ever
        # under the supervisor, and kdos-settingsd would take the start for a
        # success and point the machine's lookups at it.
        if ! why=$("$DAEMON" -config "$CONF" -check 2>&1); then
            echo "[FAIL] $NAME: $CONF is not a configuration it takes"
            echo "$why"
            exit 1
        fi
        echo "[KDOS] Starting $NAME..."
        supervise "$NAME" "$DAEMON" -config "$CONF"
        ;;
    stop)   stop_service "$NAME" ;;
    status) check_status "$NAME" ;;
    *)      echo "Usage: $0 {start|stop|status}"; exit 1 ;;
esac
