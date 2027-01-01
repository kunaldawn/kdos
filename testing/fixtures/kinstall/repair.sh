#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   what a repair decides from what it finds, over directories
#
#   repair.sh <harness> <empty directory>
#
# Two slots' trees and an EFI system partition's are directories here. Every
# case is one thing lost or wrong on a disk that does not start: which slot is
# put right, whether the boot state and the menu are believed or rebuilt,
# which partition the loader goes back to, and what the answers are refused
# for. Prints nothing when all hold; the first that does not ends it.

K=$1
T=$2

tree() {	# <dir> <name> <host> <accounts...>
	mkdir -p "$1/etc/kdos" "$1/var/lib/kdos"
	printf 'NAME=KDOS\nID=kdos\nPRETTY_NAME="%s"\n' "$2" > "$1/etc/os-release"
	echo "$3" > "$1/etc/hostname"
	echo de-latin1 > "$1/etc/keymap"
	echo amber > "$1/etc/kdos/accent"
	printf '# <device> <dir>\nUUID=root / ext4 defaults 0 1\nUUID=ABCD-1234 /boot/efi vfat umask=0077 0 2\n' \
		> "$1/etc/fstab"
	{
		echo 'root:x:0:0:root:/root:/bin/bash'
		echo 'sddm:x:990:990::/var/lib/sddm:/usr/sbin/nologin'
		echo 'nobody:x:65534:65534::/:/usr/sbin/nologin'
		echo 'build:x:1009:1009::/x:/bin/false'
		for u in "${@:4}"; do
			echo "$u:x:1000:1000:$u,,,:/home/$u:/bin/bash"
		done
	} > "$1/etc/passwd"
}

say() {
	echo "  repair: $1"
	echo "    expected: $2"
	echo "    printed:  $3"
	exit 1
}
is() {		# <what> <expected line> <a> <b>
	local got
	got=$("$K" repair "$3" "$4" "$T/esp" "$T/ans" 2>/dev/null) || say "$1" "exit 0" "$got"
	grep -qxF -- "$2" <<< "$got" || say "$1" "$2" "$got"
}
esp() {		# <what> <expected> <repairesp arguments...>
	local got
	got=$("$K" repairesp "${@:3}" 2>/dev/null)
	[ "$got" = "$2" ] || say "$1" "$2" "$got"
}
state() { mkdir -p "$T/esp/EFI/kdos"; printf '%s\n' "$@" > "$T/esp/EFI/kdos/bootstate"; }

rm -rf "$T" && mkdir -p "$T/esp" || exit 1
tree "$T/a" "KDOS 0.4" desk ann bob
tree "$T/b" "KDOS 0.5" bench carol
printf 'plan = repair\nrepair = boot\n' > "$T/ans"
one="host=desk keymap=de-latin1 accent=amber esp=ABCD-1234 users=ann,bob"
two="host=bench keymap=de-latin1 accent=amber esp=ABCD-1234 users=carol"

# What is there. An install's slot B is a volume with no system in it yet.
is "one slot" "ready=10 slot=a $one" "$T/a" -
mkdir -p "$T/empty"
is "slot B still empty" "ready=10 slot=a $one" "$T/a" "$T/empty"
is "slot A lost" "ready=01 slot=b $two" "$T/empty" "$T/b"
is "two, neither confirmed" "ready=11 slot=a $one" "$T/a" "$T/b"
touch -d '2026-01-01' "$T/a/var/lib/kdos/loaders-searched"
touch -d '2026-02-01' "$T/b/var/lib/kdos/loaders-searched"
is "slot B confirmed last" "ready=11 slot=b $two" "$T/a" "$T/b"
touch -d '2026-03-01' "$T/a/var/lib/kdos/loaders-searched"
is "slot A confirmed last" "ready=11 slot=a $one" "$T/a" "$T/b"
tree "$T/other" Debian x y
sed -i 's/^ID=.*/ID=debian/' "$T/other/etc/os-release"
is "another distribution's root" "no KDOS system was found on this machine's disks" "$T/other" -

# The boot state, believed only when it names the filesystems that are there
# and an active slot that holds a system.
is "no boot state" "state=0 active=- menu=0" "$T/a" "$T/b"
state "slot_a = uuid-a" "slot_b = uuid-b" "active = b"
is "a good boot state" "state=1 active=b menu=0" "$T/a" "$T/b"
is "active is an empty slot" "state=0 active=- menu=0" "$T/a" "$T/empty"
state "slot_a = uuid-a" "slot_b = uuid-gone" "active = a"
is "the other slot was made again" "state=0 active=- menu=0" "$T/a" "$T/b"
is "the other slot's volume is empty" "state=1 active=a menu=0" "$T/a" "$T/empty"
state "slot_a = uuid-gone" "slot_b = uuid-b" "active = a"
is "the active slot was made again" "state=0 active=- menu=0" "$T/a" "$T/b"
state "active = c" "slot_a"
is "a torn boot state" "state=0 active=- menu=0" "$T/a" "$T/b"
state "slot_a = uuid-a" "slot_b = uuid-b" "active = a"

# The menu, believed only when a KDOS entry starts a root that is there.
printf 'timeout: 5\n/Windows\n    protocol: efi_chainload\n' > "$T/esp/limine.conf"
is "a menu with no KDOS" "state=1 active=a menu=0" "$T/a" "$T/b"
printf '/KDOS\n    cmdline: root=UUID=uuid-gone rw\n' > "$T/esp/limine.conf"
is "a menu of a lost root" "state=1 active=a menu=0" "$T/a" "$T/b"
printf '/Other\n    cmdline: root=UUID=uuid-a rw\n' > "$T/esp/limine.conf"
is "another system's entry" "state=1 active=a menu=0" "$T/a" "$T/b"
printf 'timeout: 5\n/KDOS 0.4\n    protocol: linux\n    cmdline: root=UUID=uuid-a rw quiet\n' > "$T/esp/limine.conf"
is "a good menu" "state=1 active=a menu=1" "$T/a" "$T/b"

# The answers.
is "the loader alone" "ok" "$T/a" -
printf 'plan = repair\n' > "$T/ans"
is "nothing chosen" "nothing was chosen to repair" "$T/a" -
printf 'plan = repair\nrepair = boot\nroot = /dev/sdz9\n' > "$T/ans"
is "a root that is no KDOS" "/dev/sdz9 holds no KDOS system" "$T/a" -
printf 'plan = repair\nrepair = password\nusername = eve\npassword = new pass 1\n' > "$T/ans"
is "an account that is not there" "KDOS 0.4 has no account 'eve'" "$T/a" -
printf 'plan = repair\nrepair = password\nusername = ann\n' > "$T/ans"
is "no new password" "set a new password for ann" "$T/a" -
printf 'plan = repair\nrepair = password check\nusername = ann\npassword = new pass 1\n' > "$T/ans"
is "a new password" "ok" "$T/a" -

# The partition the loader goes back to: the one /etc/fstab mounts, wherever
# it is; else the disk's only ESP, made again only when it holds nothing.
esp "fstab's own of two" "esp=/dev/x5 format=0" abcd-1234 \
	E/dev/x1:vfat:1111-2222 D/dev/x3:ntfs:77 E/dev/x5:vfat:ABCD-1234
esp "the only one, made again since" "esp=/dev/x1 format=0" abcd-1234 E/dev/x1:vfat:1111-2222 D/dev/x3:ext4:7
esp "the only one, its filesystem gone" "esp=/dev/x1 format=1" abcd-1234 E/dev/x1:-:- D/dev/x3:ext4:7
esp "two and neither is ours" \
	"/dev/fixture1 has 2 EFI system partitions and none of them is this system's" \
	abcd-1234 E/dev/x1:vfat:1111-2222 E/dev/x5:-:-
# A session saved by hibernation has the filesystems a repair writes to still
# mounted: its note goes, and the boot state beside it stays.
echo "slot = a" > "$T/esp/EFI/kdos/hibernate"
got=$("$K" repairunsave "$T/esp")
[ "$got" = 1 ] && [ ! -e "$T/esp/EFI/kdos/hibernate" ] && [ -s "$T/esp/EFI/kdos/bootstate" ] \
	|| say "a hibernated system" "1, the note gone and the boot state kept" "$got"
got=$("$K" repairunsave "$T/esp"); [ "$got" = 0 ] || say "no saved session" 0 "$got"
mkdir -p "$T/esp/EFI/kdos/hibernate"
got=$("$K" repairunsave "$T/esp"); [ "$got" = -1 ] || say "a note that cannot be deleted" -1 "$got"
rmdir "$T/esp/EFI/kdos/hibernate"
esp "a copy of the disk beside it" "esp=/dev/y1 format=0" abcd-1234 O/dev/x1:vfat:ABCD-1234 E/dev/y1:vfat:ABCD-1234
esp "fstab's own on another disk" "esp=/dev/x1 format=0" abcd-1234 O/dev/x1:vfat:ABCD-1234 E/dev/y1:vfat:1111-2222
esp "none" "/dev/fixture1 has no EFI system partition" abcd-1234 D/dev/x1:vfat:1111-2222 D/dev/x3:ext4:7

# An ESP with no filesystem is formatted only when it is empty: one whose boot
# sector alone is damaged still holds another system's loader.
one() {		# <what> <expected> <harness arguments...>
	local got
	got=$("$K" "${@:3}" 2>/dev/null)
	[ "$got" = "$2" ] || say "$1" "$2" "$got"
}
truncate -s 4M "$T/zero" "$T/torn"
printf x | dd of="$T/torn" bs=1 seek=40000 conv=notrunc status=none
truncate -s 1000 "$T/short"
one "an empty partition" 1 repairblank "$T/zero"
one "a FAT without its boot sector" 0 repairblank "$T/torn"
one "a partition shorter than a MiB" 0 repairblank "$T/short"
one "no such partition" 0 repairblank "$T/nothing"

# A system added beside another keeps that system's boot code.
is "a system with a disk of its own" "beside=0" "$T/a" -
touch "$T/a/var/lib/kdos/partition-table-before.sfdisk"
is "a system added beside another" "beside=1" "$T/a" -

# The two files of an installed system a repair rewrites: one line changed,
# every other as it was, the mode kept, and nothing written for an account
# that is not there.
printf 'root:!:1::::::\nann:$6$old:19000:1:90:7:3:20000:\nannie:$6$x:19000:0:99999:7:::\n' > "$T/a/etc/shadow"
chmod 640 "$T/a/etc/shadow"
cp -p "$T/a/etc/shadow" "$T/before"
one "an account of the other slot alone" 0 repairshadow "$T/a" an '$6$new'
cmp -s "$T/before" "$T/a/etc/shadow" || say "an account that is not there" "nothing written" "$(cat "$T/a/etc/shadow")"
one "a new password" 1 repairshadow "$T/a" ann '$6$new'
[ "$(sed -E 's/^(ann:[^:]*:)[0-9]+:/\1D:/' "$T/a/etc/shadow")" = \
	"$(sed 's/^ann:$6$old:19000:/ann:$6$new:D:/' "$T/before")" ] \
	|| say "a new password" "ann's line alone changed" "$(cat "$T/a/etc/shadow")"
[ "$(stat -c %a "$T/a/etc/shadow")" = 640 ] || say "shadow's mode" 640 "$(stat -c %a "$T/a/etc/shadow")"
one "a root with no shadow" -1 repairshadow "$T/b" ann '$6$new'
one "the ESP made again" 1 repairfstab "$T/a" 9999-0000
[ "$(cat "$T/a/etc/fstab")" = "$(sed 's/ABCD-1234/9999-0000/' "$T/b/etc/fstab")" ] \
	|| say "fstab" "the /boot/efi line alone changed" "$(cat "$T/a/etc/fstab")"
[ -z "$(find "$T" -name '*.kinstall')" ] || say "the temporary files" none "$(find "$T" -name '*.kinstall')"
exit 0
