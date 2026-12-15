#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/netnames.sh — the names udev gives network interfaces
#
#   testing/netnames.sh [ROOT]
#
#   ROOT  a built tree, build/fs by default ($KDOS_NETNAMES_ROOT): its
#         udevadm and the udev rules its packages install in /usr/lib/udev.
#   KDOS_NETNAMES_EUDEV=DIR  an install image of the eudev port (its $PKG,
#         or its package unpacked): DIR/sbin/udevadm and DIR/lib/udev/rules.d
#         stand in for ROOT's, which checks a change to the port before a
#         build installs it.
#
# A NETWORK INTERFACE KEEPS ITS NAME FROM ONE RELEASE TO THE NEXT. A
# NetworkManager profile bound to an interface (connection.interface-name)
# connects to no interface of another name, so a NIC renamed by an update
# loses every profile bound to it. The names are the ones eudev's own naming
# scheme gives: the eudev port builds udev with that scheme as its default
# and installs 79-kdos-net-name.rules, which leaves an interface with no
# onboard, slot or path name the kernel's (see "Network interface names" in
# docs/kdos/02-user-guide/administration.md):
#
#   a virtio NIC behind PCI 0000:00:03.0, in slot 3   eth0, the kernel's
#   an e1000 at 0000:00:04.0, in slot 4               ens4
#   an e1000 at 0000:00:05.0, in no slot              enp0s5
#   the e1000 in slot 4 under net.ifnames=0           eth1, the kernel's
#
# Each case is ROOT's `udevadm test --action=add` against a fake sysfs, with
# this checkout's fs/etc/udev in place of ROOT's /etc/udev, so KDOS's own
# rules are the ones the next build ships. udevadm takes a device only under
# /sys and only from a sysfs unless UDEV_DEVICE_VERIFY_SYSFS=0, so the fake
# tree is mounted at /sys of a chroot into ROOT, which needs a container:
# ROOT is mounted read-only and every mount lands on a path ROOT already
# has, so the run writes nothing in it. The container is the builder image
# (script/lib/sdk.sh builder).
#
# Exit 0 when every case holds, or, saying so, when there is no ROOT or no
# container engine; 1 with a FAIL line naming the case otherwise.

set -u
cd "$(dirname "$0")/.." || exit 1

ROOT=${1:-${KDOS_NETNAMES_ROOT:-build/fs}}
if [ ! -x "$ROOT/usr/sbin/udevadm" ]; then
    echo "netnames: no built tree at $ROOT (no usr/sbin/udevadm); nothing checked"
    exit 0
fi
ROOT=$(cd "$ROOT" && pwd)
for d in sys run tmp etc/udev usr/lib/udev/rules.d; do
    [ -d "$ROOT/$d" ] || { echo "netnames: $ROOT has no /$d to mount over" >&2; exit 1; }
done
EUDEV_MOUNTS=()
if [ -n "${KDOS_NETNAMES_EUDEV:-}" ]; then
    E=$(cd "$KDOS_NETNAMES_EUDEV" 2>/dev/null && pwd) ||
        { echo "netnames: no directory $KDOS_NETNAMES_EUDEV" >&2; exit 1; }
    [ -x "$E/sbin/udevadm" ] && [ -d "$E/lib/udev/rules.d" ] ||
        { echo "netnames: $E has no sbin/udevadm and lib/udev/rules.d" >&2; exit 1; }
    EUDEV_MOUNTS=(-v "$E/sbin/udevadm:/r/usr/sbin/udevadm:ro"
        -v "$E/lib/udev/rules.d:/r/usr/lib/udev/rules.d:ro")
    echo "netnames: udevadm and rules from $E"
fi
ENGINE=${KDOS_ENGINE:-$(script/lib/engine.sh 2>/dev/null)}
if [ -z "$ENGINE" ]; then
    echo "netnames: no container engine; nothing checked"
    exit 0
fi
BUILDER=$(KDOS_ENGINE=$ENGINE script/lib/sdk.sh builder) || exit 1

W=$(mktemp -d "${TMPDIR:-/tmp}/netnames.XXXXXX")
trap 'rm -rf "$W"' EXIT
S=$W/sys
mkdir -p "$S/class/net" "$S/bus/pci/devices" "$S/bus/virtio/devices" \
    "$S/devices/pci0000:00" "$S/bus/pci/slots/3" "$S/bus/pci/slots/4"
echo 0000:00:03 > "$S/bus/pci/slots/3/address"
echo 0000:00:04 > "$S/bus/pci/slots/4/address"
: > "$S/devices/pci0000:00/uevent"

# pcidev <bdf> <vendor> <device> — a network controller on the root bus
pcidev() {
    local d=$S/devices/pci0000:00/$1
    mkdir -p "$d"
    ln -s ../../../bus/pci "$d/subsystem"
    printf 'PCI_CLASS=20000\nPCI_ID=%s:%s\nPCI_SLOT_NAME=%s\n' "${2#0x}" "${3#0x}" "$1" > "$d/uevent"
    echo "$2" > "$d/vendor"
    echo "$3" > "$d/device"
    echo 0x020000 > "$d/class"
    ln -s "../../../devices/pci0000:00/$1" "$S/bus/pci/devices/$1"
}

# netdev <parent> <name> <ifindex> <mac> <up> — an Ethernet interface the
# kernel named (name_assign_type 1) with a permanent address; <up> is the
# relative path from its directory back to the top of the fake sysfs
netdev() {
    local n=$1/net/$2
    mkdir -p "$n"
    ln -s "$5/class/net" "$n/subsystem"
    printf 'INTERFACE=%s\nIFINDEX=%s\n' "$2" "$3" > "$n/uevent"
    echo "$3" > "$n/ifindex"
    echo "$3" > "$n/iflink"
    echo 1 > "$n/type"
    echo 0 > "$n/addr_assign_type"
    echo 1 > "$n/name_assign_type"
    echo "$4" > "$n/address"
    echo 0 > "$n/dev_port"
    echo 0x0 > "$n/dev_id"
    ln -s "../../${n#"$S"/}" "$S/class/net/$2"
}

pcidev 0000:00:03.0 0x1af4 0x1000
V=$S/devices/pci0000:00/0000:00:03.0/virtio0
mkdir -p "$V"
ln -s ../../../../bus/virtio "$V/subsystem"
printf 'DRIVER=virtio_net\nMODALIAS=virtio:d00000001v00001AF4\n' > "$V/uevent"
ln -s ../../../devices/pci0000:00/0000:00:03.0/virtio0 "$S/bus/virtio/devices/virtio0"
netdev "$V" eth0 2 52:54:00:12:34:56 ../../../../../..
pcidev 0000:00:04.0 0x8086 0x100e
netdev "$S/devices/pci0000:00/0000:00:04.0" eth1 3 52:54:00:12:34:57 ../../../../..
pcidev 0000:00:05.0 0x8086 0x100e
netdev "$S/devices/pci0000:00/0000:00:05.0" eth2 4 52:54:00:12:34:58 ../../../../..

# Each case prints `<interface> <cmdline> <name>`, the name being the last
# one a rule set, or the kernel's when none did. --network none keeps the
# container's own interfaces out of net_id's driver lookup.
# shellcheck disable=SC2016 # the script is the container's, expanded there
"$ENGINE" run --rm --pull=never --network none \
    -v "$ROOT:/r:ro" -v "$S:/r/sys:ro" -v "$PWD/fs/etc/udev:/r/etc/udev:ro" "${EUDEV_MOUNTS[@]}" \
    --tmpfs /r/run --tmpfs /r/tmp "$BUILDER" sh -c '
	for c in "eth0|" "eth1|" "eth2|" "eth1|net.ifnames=0"; do
		i=${c%%|*} cl=${c#*|}
		out=$(UDEV_DEVICE_VERIFY_SYSFS=0 UDEV_PROC_CMDLINE="$cl" \
			chroot /r /usr/sbin/udevadm test --action=add /sys/class/net/$i 2>&1)
		n=$(printf "%s\n" "$out" | sed -n "s/.*Set network interface name: //p" | tail -n 1)
		printf "%s %s %s\n" "$i" "${cl:--}" "${n:-$i}"
		printf "%s\n" "$out" | grep -q "^Using .*naming scheme" ||
			printf "%s %s ?no-scheme-line\n" "$i" "${cl:--}"
	done' > "$W/names" 2> "$W/err"
rc=$?
if [ $rc -ne 0 ]; then
    echo "netnames: the container failed (exit $rc):" >&2
    cat "$W/err" >&2
    exit 1
fi

fail=0
expect() {
    local got
    got=$(awk -v i="$1" -v c="$2" '$1 == i && $2 == c { print $3; exit }' "$W/names")
    if [ "$got" = "$3" ]; then
        echo "  ok    $4: $3"
    else
        echo "FAIL    $4: ${got:-no answer} where $3 keeps its NetworkManager profiles"
        fail=1
    fi
}
expect eth0 - eth0 "virtio NIC behind PCI slot 3"
expect eth1 - ens4 "e1000 in PCI slot 4"
expect eth2 - enp0s5 "e1000 at 0000:00:05.0, in no slot"
expect eth1 net.ifnames=0 eth1 "e1000 in slot 4 under net.ifnames=0"
if grep -q '?no-scheme-line' "$W/names"; then
    echo "FAIL    udevadm test printed no naming scheme line; its output has changed shape"
    fail=1
fi
exit $fail
