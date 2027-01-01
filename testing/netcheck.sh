#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/netcheck.sh — NetworkManager and its dnsmasq, run for real
# ---------------------------------
#
#   testing/netcheck.sh [--nm BINARY] [--dnsmasq BINARY] [carrier|portal|dns]...
#
# In the development image, on virtual links, with no hardware and no VM:
#
#   carrier  a wired card whose cable event is lost connects all the same
#            (networkmanager's carrier-resync.patch)
#   portal   the captive-portal check is off as shipped and on once
#            04_live-root.sh has run on a live root
#   dns      with the file kdos-settingsd writes, general names go to the
#            encrypted upstream, and a VPN's, the network's private and .local
#            names do not (dnsmasq-prefer-global.patch, dnsmasq's
#            server-reuse-socket.patch)
#
# The programs are the image's own, so the image has to hold the ports under
# test; --nm and --dnsmasq put a binary built elsewhere in their place, and
# are how each case is seen to fail on the unpatched ones. NetworkManager
# needs links and an address of its own to manage, so this is not part of
# `make check`.
# ---------------------------------
set -u
F=/kdos/testing/fixtures/netcheck

if [ "${1:-}" != --inner ]; then
    cd "$(dirname "$0")/.." || exit 1
    image=${KDOS_NETCHECK_IMAGE:-kdos-devdeps:latest}
    mounts=() cases=()
    while [ $# -gt 0 ]; do
        case $1 in
        --nm)      mounts+=(-v "$(realpath "$2"):/usr/sbin/NetworkManager:ro"); shift ;;
        --dnsmasq) mounts+=(-v "$(realpath "$2"):/usr/sbin/dnsmasq:ro"); shift ;;
        carrier|portal|dns) cases+=("$1") ;;
        *) echo "usage: testing/netcheck.sh [--nm BINARY] [--dnsmasq BINARY] [carrier|portal|dns]..." >&2; exit 2 ;;
        esac
        shift
    done
    [ ${#cases[@]} -gt 0 ] || cases=(carrier portal dns)
    rc=0
    # A container each: a NetworkManager leaves links, state files and a
    # dnsmasq behind that the next case would start from.
    for c in "${cases[@]}"; do
        echo "==> $c"
        docker run --rm --init --network none --cap-add NET_ADMIN --cap-add SYS_ADMIN \
            --security-opt apparmor=unconfined -v "$PWD:/kdos:ro" \
            ${mounts[@]+"${mounts[@]}"} "$image" \
            bash /kdos/testing/netcheck.sh --inner "$c" </dev/null || rc=1
    done
    exit $rc
fi

# ── inside the container ─────────────────────────────────────────────────
failed=0
is() {   # <what> <expected> <got>
    if [ "$2" = "$3" ]; then echo "  ok    $1"
    else echo "  FAIL  $1: expected '$2', got '$3'"; failed=1; fi
}
NMDIR=/etc/NetworkManager
mkdir -p /run/dbus /run/NetworkManager $NMDIR/conf.d $NMDIR/system-connections
rm -rf /etc/NetworkManager/dnsmasq.d
cp -r /kdos/fs/etc/NetworkManager/dnsmasq.d $NMDIR/dnsmasq.d
dbus-daemon --system --fork
printf '[main]\nplugins=keyfile\nrc-manager=unmanaged\nno-auto-default=*\n' > $NMDIR/NetworkManager.conf

profile() {  # <id> — the profile on standard input
    cat > "$NMDIR/system-connections/$1.nmconnection"
    chmod 600 "$NMDIR/system-connections/$1.nmconnection"
}
link() {     # eth1 with its cable in, the other end in a network of its own
    ip link set lo up
    ip netns add lan
    ip link add eth1 type veth peer name peer1 netns lan
    ip -n lan link set lo up
    ip -n lan addr add 10.9.0.1/24 dev peer1
    ip -n lan link set peer1 up
}
state() { nmcli -g GENERAL.STATE device show eth1 2>/dev/null; }
until_state() {  # <state> <seconds>
    local i
    for ((i = 0; i < $2 * 5; i++)); do
        [ "$(state)" = "$1" ] && return 0
        sleep 0.2
    done
    return 1
}
portal() {
    dbus-send --system --print-reply=literal --dest=org.freedesktop.NetworkManager \
        /org/freedesktop/NetworkManager org.freedesktop.DBus.Properties.Get \
        string:org.freedesktop.NetworkManager string:ConnectivityCheckEnabled 2>&1 |
        awk '{ print $NF }'
}
start() {
    NetworkManager --debug --log-level="${LEVEL:-INFO}" > /tmp/nm.log 2>&1 &
    NMPID=$!
    local i
    for ((i = 0; i < 150; i++)); do
        nmcli -g RUNNING general 2>/dev/null | grep -q running && return
        sleep 0.2
    done
    echo "  FAIL  NetworkManager did not start"
    tail -n 20 /tmp/nm.log
    exit 1
}

case $2 in
carrier)
    cc -shared -fPIC -o /tmp/lose.so $F/lose.c || exit 1
    link
    profile lan <<'P'
[connection]
id=lan
type=ethernet
interface-name=eth1
[ipv4]
method=manual
address1=10.9.0.2/24
[ipv6]
method=disabled
P
    export LOSE_MS=3000
    LD_PRELOAD=/tmp/lose.so start
    until_state "20 (unavailable)" 5
    is "with its cable event lost, the card starts out unavailable" "20 (unavailable)" "$(state)"
    is "while the kernel has the cable" 1 "$(cat /sys/class/net/eth1/carrier)"
    until_state "100 (connected)" 20
    is "it connects without the cable being touched" "100 (connected)" "$(state)"
    is "and the log says why it was late" 1 \
        "$(grep -c 'the kernel has a link that no event reported' /tmp/nm.log)"
    ;;
portal)
    ip link set lo up
    start
    is "the captive-portal check is off as shipped" false "$(portal)"
    kill "$NMPID"; wait "$NMPID" 2>/dev/null
    echo "kdos / overlay rw 0 0" > /tmp/mounts
    sed 's,/proc/mounts,/tmp/mounts,' /kdos/fs/etc/init.d/04_live-root.sh > /tmp/live-root
    bash /tmp/live-root start >/dev/null
    start
    is "and on once a live root has booted" true "$(portal)"
    ;;
dns)
    link
    ip netns exec lan python3 -I $F/dns.py serve 10.9.0.1 53 192.0.2.1 &
    python3 -I $F/dns.py serve 127.0.0.54 53 192.0.2.54 &
    python3 -I $F/dns.py serve 127.0.0.1 5380 192.0.2.80 &
    # The network claims com and evil.org as its own domains, as a hostile
    # DHCP server can.
    profile lan <<'P'
[connection]
id=lan
type=ethernet
interface-name=eth1
[ipv4]
method=manual
address1=10.9.0.2/24,10.9.0.1
dns=10.9.0.1;
dns-search=lan;com;evil.org;COM.;
[ipv6]
method=disabled
P
    vpn() {  # <allowed-ips> <search>
        profile wg <<P
[connection]
id=wg
type=wireguard
interface-name=wg0
autoconnect=false
[wireguard]
private-key=$(head -c 32 /dev/urandom | base64)
[wireguard-peer.$(head -c 32 /dev/urandom | base64)]
endpoint=10.9.0.1:51820
allowed-ips=$1
[ipv4]
method=manual
address1=10.7.0.2/24
dns=10.8.0.1;
dns-search=$2
[ipv6]
method=disabled
P
        nmcli connection reload
        : > /tmp/nm.log
        nmcli connection up wg >/dev/null || failed=1
        sleep 1
    }
    # What NetworkManager last gave dnsmasq: every server, or one domain's.
    given() { grep -a -o "adding nameserver.*" /tmp/nm.log | sort -u; }
    asked() {
        case $(python3 -I $F/dns.py ask "$1") in
        192.0.2.1) echo network ;;
        192.0.2.54) echo encrypted ;;
        192.0.2.80) echo mdns ;;
        *) echo nobody ;;
        esac
    }
    # The daemon's own file, not a copy of it.
    cc -D_GNU_SOURCE -I/kdos/src/libs/libkbase -I/kdos/src/daemons/kdos-settingsd -o /tmp/dnsconf \
        -x c - -x none /kdos/src/daemons/kdos-settingsd/dnsconf.c \
        /kdos/src/daemons/kdos-settingsd/store.c /kdos/src/libs/libkbase/*.c <<'C' || exit 1
#include "settingsd.h"
int main(int argc, char **argv)
{
	(void)argv;
	return argc > 1 ? ks_dns_remove_nm() : ks_dns_write_nm();
}
C
    LEVEL=DEBUG start
    until_state "100 (connected)" 20
    sleep 1
    is "off, a name is answered by the network" network "$(asked a.example.com)"
    /tmp/dnsconf && nmcli general reload conf
    sleep 1
    is "on, a name is answered by the encrypted upstream" encrypted "$(asked b.example.com)"
    is "even under a public suffix the network claims" encrypted "$(asked www.evil.org)"
    is "the network's private domain stays with it" network "$(asked nas.lan)"
    is "and so do the reverse names of its addresses" network "$(asked 9.0.9.10.in-addr.arpa)"
    is ".local stays with kdos-mdnsd" mdns "$(asked box.local)"
    vpn "10.7.0.0/24;10.8.0.0/24;" "corp.example.com;"
    is "a VPN's own domain goes to the VPN" 1 \
        "$(given | grep -c "10.8.0.1@wg0' for domain \"corp.example.com\"")"
    is "and the rest stays encrypted" "adding nameserver '127.0.0.54'" \
        "$(given | grep -v "for domain")"
    nmcli connection down wg >/dev/null
    vpn "0.0.0.0/0;" ""
    is "a VPN that takes every name answers them all" "adding nameserver '10.8.0.1@wg0'" \
        "$(given | grep -v "for domain")"
    nmcli connection down wg >/dev/null
    sleep 1
    is "and gives them back when it goes" encrypted "$(asked c.example.com)"
    /tmp/dnsconf remove && nmcli general reload conf
    sleep 1
    is "off again, a name is answered by the network" network "$(asked d.example.com)"
    ;;
esac
[ "$failed" = 0 ] || { echo "  NetworkManager's last lines:"; tail -n 5 /tmp/nm.log | cut -c1-200; }
exit "$failed"
