#!/bin/sh
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/install-fail.sh — make the next install on the live medium fail
#
#   testing/vnc-shot.py --root-script 'testing/install-fail.sh arm [PROGRAM]'
#   testing/vnc-shot.py --root-script 'testing/install-fail.sh disarm'
#   sh testing/install-fail.sh --self-test
#
#     arm [PROGRAM]   bind a stand-in over PROGRAM (mkfs.vfat when none is
#                     named) that prints five lines, two of them on stderr,
#                     and exits 1. The install that runs it fails at the step
#                     that runs it, with those lines last in its console
#     disarm          take every stand-in away again
#     --self-test     check the live-medium rule on fixture mount tables and
#                     the stand-in's output and status, on any machine
#
# RUNS IN THE GUEST, AS ROOT, ON THE LIVE MEDIUM AND NOWHERE ELSE: it refuses
# a root that is not the overlay the initramfs builds (the rule
# 63_live-installer.sh uses), so no installed system's programs are ever
# replaced. The stand-in is a bind mount in the live root's mount table and
# writes nothing to any disk; it ends with `disarm` or the boot.
#
# A REAL INSTALL, NOT A DRY RUN. A dry run executes no command at all, so a
# program it would have run cannot fail it; the forced failure needs the
# rig's scratch disk. The program is found the way kinstall finds it, on
# pkexec's PATH, and the bind is made over the file the name resolves to, so
# kinstall, started by the window through pkexec or from a root shell, runs
# the stand-in whichever path it takes. mkfs.vfat fails the Format step on a
# UEFI install, after the partitions and the root filesystem are made and
# before the Copy step; a program of a later step is armed by name. Disarm
# before a retry, so the retried step runs the real program.
# ---------------------------------
set -u

dir=/run/kdos-rig/install-fail
armed=$dir/armed
lookup=/usr/sbin:/usr/bin:/sbin:/bin

# Whether the root in mount table $1 is the live medium's overlay.
live() {
	while read -r _dev _mnt _type _rest; do
		if [ "$_mnt" = / ] && [ "$_type" = overlay ]; then
			return 0
		fi
	done < "$1"
	return 1
}

# The stand-in, written to $1.
standin() {
	cat > "$1" <<-'EOF'
	#!/bin/sh
	echo "install-fail: $0 $*"
	echo "install-fail: a failure testing/install-fail.sh armed"
	echo "install-fail: the install stops at the step that ran this program"
	echo "install-fail: stderr, the line before the last" >&2
	echo "install-fail: stderr, the last line" >&2
	exit 1
	EOF
	chmod 0755 "$1"
}

if [ "${1:-}" = --self-test ]; then
	d=$(mktemp -d) || exit 1
	n=0
	t() {
		if [ "$2" = "$3" ]; then echo "ok    $1: $3"
		else echo "FAIL  $1: $2, want $3"; n=$((n + 1)); fi
	}
	printf 'none / overlay rw 0 0\n/dev/sr0 /mnt/iso iso9660 ro 0 0\n' > "$d/live"
	printf '/dev/mapper/kdos-root_a / ext4 rw 0 0\noverlay /var/lib/x overlay rw 0 0\n' > "$d/installed"
	live "$d/live" && got=live || got=refused
	t "an overlay root" "$got" live
	live "$d/installed" && got=live || got=refused
	t "an ext4 root with an overlay elsewhere" "$got" refused
	standin "$d/mkfs.vfat"
	"$d/mkfs.vfat" -F 32 /dev/vda1 > "$d/out" 2> "$d/err"
	t "the stand-in's status" "$?" 1
	t "the stand-in's stdout" "$(wc -l < "$d/out" | tr -d ' ')" 3
	t "the stand-in's last line" "$(tail -n 1 "$d/err")" "install-fail: stderr, the last line"
	t "the stand-in names its call" "$(head -n 1 "$d/out")" "install-fail: $d/mkfs.vfat -F 32 /dev/vda1"
	rm -rf "$d"
	echo "install-fail: self-test, $n failed"
	exit "$n"
fi

case ${1:-} in
arm | disarm) ;;
*) sed -n '9,21p' "$0"; exit 64 ;;
esac
[ "$(id -u)" = 0 ] || { echo "install-fail: run as root" >&2; exit 1; }
live /proc/mounts || { echo "install-fail: / is not the live medium's overlay; refused" >&2; exit 1; }

case ${1:-} in
arm)
	prog=${2:-mkfs.vfat}
	case $prog in
	*/*) path=$prog ;;
	*) path=$(PATH=$lookup command -v "$prog") || path="" ;;
	esac
	[ -n "$path" ] && path=$(readlink -f "$path")
	[ -n "$path" ] && [ -f "$path" ] || {
		echo "install-fail: no program $prog on $lookup" >&2
		exit 1
	}
	mkdir -p "$dir"
	if grep -qxF "$path" "$armed" 2>/dev/null; then
		echo "install-fail: $path is already armed"
		exit 0
	fi
	s=$dir/$(basename "$path")
	standin "$s"
	mount --bind "$s" "$path" || exit 1
	echo "$path" >> "$armed"
	# The armed path runs the stand-in, which is what the install will run.
	out=$("$path" 2>&1)
	case $out in
	*"install-fail: a failure"*) echo "install-fail: armed $path" ;;
	*)
		umount "$path"
		echo "install-fail: $path did not run the stand-in after the bind; disarmed" >&2
		exit 1
		;;
	esac
	;;
disarm)
	[ -s "$armed" ] || { echo "install-fail: nothing armed"; exit 0; }
	rc=0
	while IFS= read -r path; do
		if umount "$path"; then echo "install-fail: disarmed $path"
		else rc=1; fi
	done < "$armed"
	[ "$rc" = 0 ] && rm -f "$armed"
	exit "$rc"
	;;
esac
