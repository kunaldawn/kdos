#!/bin/bash

# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   KD's Homebrew Linux Distro
# ---------------------------------

set -e
source script/phases/70_image/phase.env

echo "Building KDOS ISO..."

ISO_ROOT=/kdos/build/iso_root
rm -rf $ISO_ROOT
mkdir -p $ISO_ROOT

# 1. Copy Kernel and Initramfs
#
# THEY SIT ON THE MEDIUM, NOT IN THE EFI SYSTEM PARTITION, because Limine
# reads ISO9660 and a UEFI firmware never has to. That is what keeps the ESP
# down to the two megabytes Limine's own El Torito image is: a bootloader that
# could only read FAT would need the kernel and the initramfs copied into the
# ESP as well as onto the medium, and the image would carry both twice.
mkdir -p $ISO_ROOT/boot $ISO_ROOT/EFI/BOOT

if [ -f /boot/vmlinuz-kdos ]; then
    cp /boot/vmlinuz-kdos $ISO_ROOT/boot/vmlinuz
else
    echo "Error: /boot/vmlinuz-kdos not found!"
    exit 1
fi

# THE MEDIUM'S INITRAMFS IS boot/initrd.img, A NAME VENTOY KNOWS. Ventoy
# boots an ISO without parsing limine.conf and adds its hook, which maps the
# ISO file on its exFAT partition to /dev/mapper/ventoy, only to an initrd at a
# path it recognises; /boot/initrd.img is one. Under any other name the kernel
# starts from a Ventoy stick with no device holding the medium and the scan
# ends at the rescue shell. The copy in the root's /boot keeps the name
# initramfs.cpio.gz, which kinstall and kdos-bootctl read, and goes into
# system.sfs so an installed system carries it.
if [ -f /kdos/build/initramfs.cpio.gz ]; then
    cp /kdos/build/initramfs.cpio.gz $ISO_ROOT/boot/initrd.img
    cp /kdos/build/initramfs.cpio.gz /boot/initramfs.cpio.gz
    # The image's initramfs is the one for the image's kernel. One a `linux`
    # postinstall built in this tree for an earlier kernel would be preferred
    # over it by kinstall and `kdos-bootctl deploy`, and boot a stale base.
    rm -f /boot/initramfs-kdos.cpio.gz
else
    echo "Error: /kdos/build/initramfs.cpio.gz not found!"
    exit 1
fi

# 1a. The image record: on a release build, the signed manifest of the
# release's slot image as the root's /var/lib/kdos/image/MANIFEST, which a
# machine installed from this ISO takes the next release's delta by.
# script/lib/imagerecord.sh says what it checks and why a first release
# build has none yet; the manifest itself never lists the record, since
# every image leaves var/lib/kdos/image out.
bash /kdos/script/lib/imagerecord.sh --root / --release "${KDOS_GIT_RELEASE:-}" \
    --image "/kdos/build/release/${KDOS_GIT_RELEASE:-none}/image" \
    --tree "$(awk '$1 == "commit" { print $2; exit }' /kdos/build/image-ports/ports/TREE 2>/dev/null)"

# 2. Create System SquashFS
#
# zstd AT LEVEL 19 BY DEFAULT: the smallest image whose reads stay cheap,
# because the medium is read far more often than it is written. Measured on
# the base, 9.5 GB of package files in 1 MiB blocks: zstd:19 is 5% smaller than
# zstd:15 and decompresses at 1.1 GB/s on one core against zstd:15's 1.3;
# zstd:22 is the same size, since a 1 MiB block caps zstd's window. xz is 4%
# smaller than zstd:19 and xz-bcj (xz with the x86 branch filter, tried on
# every block) 6%, but both decompress at about 160 MB/s, seven times slower,
# on every boot and every first launch. KDOS_ISO_COMP=zstd:3 is a developer
# image, larger and quicker to write, for the rig, and never a release. ANY
# OTHER VALUE IS FATAL, so a typo cannot quietly ship a medium in a codec
# nobody chose.
ISO_COMP="${KDOS_ISO_COMP:-zstd:19}"
case "$ISO_COMP" in
    xz) SFS_COMP=(-comp xz) ;;
    xz-bcj) SFS_COMP=(-comp xz -Xbcj x86) ;;
    zstd:[1-9]|zstd:1[0-9]|zstd:2[0-2])
        SFS_COMP=(-comp zstd -Xcompression-level "${ISO_COMP#zstd:}") ;;
    *) echo "FATAL: KDOS_ISO_COMP=$ISO_COMP is not xz, xz-bcj or zstd:<1-22>" >&2; exit 1 ;;
esac
# The block size, KDOS_ISO_BLOCK, 1M unless set: see the squash below. The
# same rule as the codec, a value squashfs does not take is fatal.
ISO_BLOCK="${KDOS_ISO_BLOCK:-1M}"
case "$ISO_BLOCK" in
    4K|8K|16K|32K|64K|128K|256K|512K|1M) ;;
    *) echo "FATAL: KDOS_ISO_BLOCK=$ISO_BLOCK is not a power of two from 4K to 1M" >&2; exit 1 ;;
esac
echo "Squashing Root Filesystem ($ISO_COMP, $ISO_BLOCK blocks)..."
# The pseudo filesystems, build artifacts and caches are excluded, and the
# mountpoints they need are recreated as empty directories — an excluded /proc
# is a root that cannot mount one. /var/cache and /var/log come back holding
# only the directories installed packages claim under them, empty, with the
# tree's mode and owner: a daemon creates its own directory there with a single
# mkdir(2), which fails with no parent, and some (smbd's log and cache
# directories, libvirt's) are never created by the daemon at all. A claimed
# directory left out is also `missing` to `kpkg check --all`, which fails a
# pristine image. The installed system is copied from this root. A package
# FILE under either is not carried: the build's logs and caches are what the
# exclusion is for.
#
# `-e` CONSUMES THE REST OF THE COMMAND LINE: every argument after it is an
# exclude pattern, so it goes LAST and every option goes ahead of it. An option
# placed after `-e` is not an error — it is silently taken as a filename to
# exclude, which leaves the compressor at the gzip default, drops every
# pseudo-directory, and appends to an existing system.sfs instead of replacing
# it.
#
# 1 MiB BLOCKS BY DEFAULT, the largest squashfs has. A block is the unit
# compressed and the unit read: the base is 7% smaller than at 128 KiB,
# and a cold random read of a small file pulls up to a whole MiB off the medium
# and decompresses it, which a USB stick serves more slowly.
#
# /ports is the repository's bind mount and is excluded here; the recipe tree
# 105_ports.sh staged is appended below in its place. var/tmp/kdos-home is the
# build's HOME (script/chroot/exec.sh), recreated by every chroot entry after
# 020_cleanup.sh emptied var/tmp.
#
# A pseudo-directory whose parent is neither in the image nor defined first is
# fatal to mksquashfs, so every claimed directory brings its parents, and the
# sorted list puts each parent ahead of its children.
VAR_PSEUDO=/kdos/build/sfs-var.pseudo
{
    echo 'var/cache d 755 0 0'
    echo 'var/log d 755 0 0'
    grep -h -e '^\./var/cache/..*/$' -e '^\./var/log/..*/$' /var/lib/kpkg/db/* |
        while IFS= read -r d; do
            d=${d#./}
            d=${d%/}
            while [ "$d" != var/cache ] && [ "$d" != var/log ]; do
                printf '%s\n' "$d"
                d=${d%/*}
            done
        done |
        LC_ALL=C sort -u |
        while IFS= read -r d; do
            m=$(stat -c '%a %u %g' "/$d" 2>/dev/null) || m="755 0 0"
            printf '"%s" d %s\n' "$d" "$m"
        done
} > $VAR_PSEUDO
mksquashfs / $ISO_ROOT/system.sfs \
    -noappend "${SFS_COMP[@]}" -b "$ISO_BLOCK" \
    -p "proc d 555 0 0" \
    -p "sys d 555 0 0" \
    -p "dev d 755 0 0" \
    -p "tmp d 1777 0 0" \
    -p "run d 755 0 0" \
    -p "mnt d 755 0 0" \
    -p "media d 755 0 0" \
    -pf $VAR_PSEUDO \
    -e proc sys dev tmp run mnt media var/cache var/log var/tmp/kdos-home build kdos ports

# 2a. The recipe tree, appended as /ports.
#
# An append adds the staged directory's entries to the root of the image and
# takes the codec and block size the image already has. A name the first pass
# did not exclude would be appended beside it as `ports_1`, so the result is
# checked by path.
PORTS_STAGE=/kdos/build/image-ports
if [ ! -f $PORTS_STAGE/ports/sources.idx ]; then
    echo "FATAL: $PORTS_STAGE holds no recipe tree; 105_ports.sh did not run" >&2
    exit 1
fi
echo "Appending the recipe tree as /ports..."
mksquashfs $PORTS_STAGE $ISO_ROOT/system.sfs -no-progress -quiet
if ! unsquashfs -l $ISO_ROOT/system.sfs ports/sources.idx | grep -qx 'squashfs-root/ports/sources.idx'; then
    echo "FATAL: system.sfs has no /ports/sources.idx after the append" >&2
    exit 1
fi

# 2b. The KDOS base pack, when KDOS_PACK_KDOS built one.
#
# It goes on ISO9660 rather than into /var/lib/kdos/packs for the reason
# 100_packs.sh records: that directory is inside the rootfs, and squashing a
# compressed image of the rootfs into system.sfs makes the medium carry the
# tree twice. kdos-packd scans the medium for *.kpack and needs no index, so
# `kdos-box create ports base=pack:kdos` finds it with nothing installed.
#
# IT IS THE ONLY PACK A MEDIUM CARRIES. Applications are built by podman on the
# machine that asks for one, or imported from an exported set; nothing is baked.
# GATED ON THE FLAG, NOT ON THE FILE. `build/` is not cleaned between runs, so
# testing whether the artefact EXISTS would carry a 9.1 GB pack from an
# earlier opt-in build onto every ISO after it, including builds that never
# set KDOS_PACK_KDOS. The flag is what the user asked for; the file is just
# what is lying around.
if [ "${KDOS_PACK_KDOS:-0}" = "1" ] && [ -f /kdos/build/kdos-base/kdos.kpack ]; then
    mkdir -p $ISO_ROOT/packs
    cp -a /kdos/build/kdos-base/kdos.kpack $ISO_ROOT/packs/
    echo "KDOS base pack: $(du -h $ISO_ROOT/packs/kdos.kpack | cut -f1) on the medium"
fi

# 2c. The sources, when asked for.
#
# A booted stick that can rebuild its own ISO. The tree goes on the ISO9660
# filesystem BESIDE system.sfs rather than inside it, so it costs the installed
# system nothing and is readable from /mnt/iso the moment the live image is up.
#
# Every image carries the recipes at /ports (2a); this adds the fetched
# sources, script/ and fs/. Opt-in because of its size: ports/ is tens of
# gigabytes of upstream tarballs that are already compressed, and squashing them again
# buys nothing.
# `make build KDOS_ISO_SOURCES=1` is a developer stick and, built from a
# release tag, the full offline ISO a release publishes in parts beside the
# live one. It is written as kdos-full.iso, never over kdos.iso, so the live
# ISO of the same tree survives the second build of the image.
#
# The copy reads the tree where the chroot mounts it: ports/ at /ports, and
# src/, script/, fs/, the Makefile and the Dockerfile bound back over /kdos,
# whose own bind of the build container's /workspace is non-recursive and
# shows each of them as an empty mount point. CLAUDE.md is not mounted into
# the container, and each top-level file is copied only when present. Of
# ports/ everything but its
# dot-directories travels, every fetched source beside its recipe: those are
# the fetch cache, whose bytes each port directory already holds by hard link,
# and compiled host helpers. A binhost in build/binhost goes beside the tree as
# sources/binhost only when KDOS_MAKE_BINHOST is set for this run, for the
# reason 2b gates on its flag: build/binhost survives between runs, and a test
# on its index file alone would put an earlier opt-in build's binhost on every
# sources medium after it.
if [ "${KDOS_ISO_SOURCES:-0}" = "1" ]; then
    echo "Copying the sources onto the ISO (this is the big one)..."
    mkdir -p $ISO_ROOT/sources/ports
    for d in src script fs; do
        cp -a /kdos/$d $ISO_ROOT/sources/
    done
    for f in /ports/*; do
        cp -a "$f" $ISO_ROOT/sources/ports/
    done
    for f in Makefile Dockerfile CLAUDE.md; do
        [ -f /kdos/$f ] && cp -a /kdos/$f $ISO_ROOT/sources/
    done
    if [ "${KDOS_MAKE_BINHOST:-0}" = "1" ] && [ -f /kdos/build/binhost/PACKAGES ]; then
        cp -a /kdos/build/binhost $ISO_ROOT/sources/binhost
    fi
    # A stamp, so `kdos rebuild` can say what it is about to rebuild FROM.
    cat > $ISO_ROOT/sources/SOURCES <<EOS
# The KDOS tree that built this image.
ports    $(find $ISO_ROOT/sources/ports/core -mindepth 2 -maxdepth 3 -name kpkgbuild | wc -l) ports
size     $(du -sh $ISO_ROOT/sources 2>/dev/null | cut -f1)
built    $(date -u +%Y-%m-%dT%H:%M:%SZ)
EOS
    echo "Sources: $(du -sh $ISO_ROOT/sources | cut -f1)"
fi

# 3. The boot menu
#
# ONE BOOTLOADER FOR BOTH FIRMWARES. Limine boots from BIOS and from UEFI out
# of one tree and one configuration file, so what a machine shows at power-on
# does not depend on how it started. A second bootloader for the other firmware
# would mean two menus to keep in step, and the one that is wrong is the one
# nobody is booting today.
echo "Configuring the boot menu..."
LIMINE_DIR=/usr/share/limine
if [ ! -d "$LIMINE_DIR" ]; then
    echo "Error: limine is not installed at $LIMINE_DIR" >&2
    exit 1
fi

mkdir -p $ISO_ROOT/boot/limine
cp $LIMINE_DIR/limine-bios.sys    $ISO_ROOT/boot/limine/
cp $LIMINE_DIR/limine-bios-cd.bin $ISO_ROOT/boot/limine/
cp $LIMINE_DIR/limine-uefi-cd.bin $ISO_ROOT/boot/limine/
cp $LIMINE_DIR/BOOTX64.EFI        $ISO_ROOT/EFI/BOOT/BOOTX64.EFI
# AND THE 32-BIT FIRMWARE'S FIRST STAGE BESIDE IT. A UEFI machine loads
# `EFI/BOOT/BOOT<arch>.EFI` off removable media and reads only the one its own
# firmware can execute, so the two sit together and never compete: a 64-bit
# firmware takes BOOTX64 and an early Atom tablet, whose CPU is 64 bit and whose
# firmware is not, takes BOOTIA32 and boots the same kernel. Both are built by
# the limine port.
cp $LIMINE_DIR/BOOTIA32.EFI       $ISO_ROOT/EFI/BOOT/BOOTIA32.EFI

# THE MENU IS DRAWN IN THE CONSOLE'S OWN FACE, so the first screen of KDOS is
# the same character grid in the same palette as every screen after it.
#
# `ter-i16n` AND NOT THE CONSOLE'S OWN `ter-kdos32n`, for two reasons that both
# fail silently. Limine indexes glyphs by CP437 and only Terminus's `-i` faces
# are encoded that way — the console's leaves 46 slots blank, every double-line
# box glyph among them. And Limine reads 8-dot-wide fonts ONLY: `term_font_size`
# refuses any other width and falls back to the built-in font, which draws a
# perfectly good menu in the wrong typeface. psf2limine.py refuses both
# mistakes rather than converting them.
BOOTFONT=/usr/share/consolefonts/ter-i16n.psf.gz
if [ -f "$BOOTFONT" ]; then
    zcat "$BOOTFONT" > /tmp/kdos-bootfont.psf
    FONT_SIZE=$(python3 /kdos/script/phases/70_image/psf2limine.py \
                /tmp/kdos-bootfont.psf $ISO_ROOT/boot/limine/font.bin)
    rm -f /tmp/kdos-bootfont.psf
    FONT_LINES="term_font: boot():/boot/limine/font.bin
term_font_size: $FONT_SIZE"
else
    echo "Warning: $BOOTFONT not found — the menu keeps Limine's own font"
    FONT_LINES=""
fi

# THE ARTWORK GOES BEHIND EVERYTHING AND THE MENU SITS OPAQUE ON TOP OF IT.
# `centered` draws a wallpaper at its own size in the middle of the screen,
# which is exactly where Limine draws the menu, and `term_background`'s leading
# transparency byte defaults to `80` whenever a wallpaper is set. Either one
# alone prints the artwork THROUGH the entry text. Neither is a taste: they are
# the difference between a menu somebody can read and one they cannot.
#
# The file here is PRE-DIMMED, because Limine has no wallpaper opacity. The
# backdrop generator writes it; how dark it is belongs there and not here.
#
# Only the PATH is set below. `wallpaper_style`, every colour and the font
# scale come out of `kdos-bootctl theme --print`, so the medium, the installer
# and a later `kdos theme` cannot disagree about how the menu looks.
BACKDROP_ART=/usr/share/kdos/boot/kdos-backdrop.png
if [ ! -f "$BACKDROP_ART" ]; then
    BACKDROP_ART=/usr/share/kdos/boot/kdos-banner.png
fi
if [ -f "$BACKDROP_ART" ]; then
    cp "$BACKDROP_ART" $ISO_ROOT/boot/limine/wallpaper.png
    WALLPAPER="wallpaper: boot():/boot/limine/wallpaper.png"
else
    echo "Warning: no KDOS boot artwork — the menu is a plain backdrop"
    WALLPAPER=""
fi

# THE COLOURS COME OUT OF libkcolor AND ARE NEVER WRITTEN HERE. `kdos-bootctl
# theme --print` expands the scheme's own nine numbers into Limine's keys, and
# the installer writes the same block through the same function — so the menu,
# the splash, the console and the desktop are one palette, and a stick and the
# machine installed from it cannot show different colours. A literal picked to
# look right here would drift the moment the scheme is retuned.
#
# TEN SECONDS IS A COUNTDOWN SOMEBODY CAN ACT ON. Every second of it is boot
# time spent before the kernel exists, with nothing else running, so it is
# bought rather than free — but the menu is the only way to reach the screen
# reader, the verbose entry, the clean session and memtest86+, and a person
# who cannot see the screen or a machine that will not boot needs one of
# those. A countdown short enough to miss makes them unreachable
# on exactly the machine that needs them, which costs far more than the wait.
# Up or Down stops it and leaves the menu up indefinitely; Enter, Space and
# Right boot the highlighted entry at once, as Limine reads them as "boot" even
# while it counts down.
#
# `timeout: 0` is NOT an immediate boot with a menu; it boots the default entry
# without drawing one at all, and those entries become unreachable.
#
# THE VERBOSE ENTRY PUTS THE BOOT ON THE SCREEN. /dev/console is the LAST
# console=, so the quiet entries name ttyS0 last and the screen stays the
# splash's; the verbose entry names tty0 last, so the initramfs's and rcS's
# output reach the screen as well as the kernel's. It leaves out `quiet`, and
# kdos-splash draws nothing on a command line without it — a splash there
# would cover the text this entry exists to show. `loglevel=7` holds for the
# whole boot: 20_dmesg.sh leaves a level the command line set alone.
#
# Every entry names the serial console's speed: a bare `console=ttyS0` runs it
# at 9600 baud, and the kernel writes each message to the UART at that rate,
# which holds the verbose boot's screen black for half a minute.
BOOT_THEME=$(kdos-bootctl theme --print "$KDOS_ACCENT")

# The first entry names the release, read from the root's os-release, so the
# menu says which KDOS the medium starts. A root without VERSION_ID is fatal:
# an image that cannot say its version is not one to ship.
LIVE_VERSION=$(. /etc/os-release && printf '%s' "$VERSION_ID")
if [ -z "$LIVE_VERSION" ]; then
    echo "FATAL: /etc/os-release has no VERSION_ID" >&2
    exit 1
fi

# EVERY LIVE ENTRY NAMES ITS MEDIUM. The initramfs scans every block device for
# an ISO 9660 filesystem holding system.sfs, and a machine with two KDOS media
# attached answers on both; without a name it takes the first to respond, which
# pairs this kernel and its modules with another release's system.sfs and
# makes the installer mark the wrong device as the boot medium. The id is the
# first 16 hex digits of system.sfs's sha256, written beside it as
# kdos-medium.id and passed as kdos.medium=; the scan takes only the medium
# whose file matches. A Ventoy stick in normal mode and a `kdos clone` copy
# carry the same file and this same limine.conf, so they match themselves.
# The id is also the image's Volume Set Identifier (-volset, at 32 KiB + 190
# in the primary volume descriptor), where the installer reads it off every
# whole disk: two copies of one build answer to one id, the scan mounts the
# first, and nothing tells which the firmware started, so the installer
# refuses every disk that carries it. And it is the Publisher Identifier
# (-publisher, at 32 KiB + 318, upper-cased by xorriso as ISO 9660 asks),
# which udev's blkid exports as ID_FS_PUBLISHER_ID where it exports no volume
# set: the graphical installer's probes run as a user who cannot open a disk,
# and read it there.
# Computed after the last write to system.sfs: the /ports append changes it.
MEDIUM_ID=$(sha256sum $ISO_ROOT/system.sfs | cut -c1-16)
case "$MEDIUM_ID" in
    [0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]) ;;
    *) echo "FATAL: cannot hash $ISO_ROOT/system.sfs for the medium id" >&2
       exit 1 ;;
esac
printf '%s\n' "$MEDIUM_ID" > $ISO_ROOT/kdos-medium.id
echo "Medium id: $MEDIUM_ID"

# THE SCREEN-READER ENTRY IS SECOND, so the way to it is one key that needs no
# sight of the menu: Down, then Enter, within the countdown. It is the first
# entry plus `kdos.screenreader`, which 64_live-screenreader.sh reads to turn
# Orca on for the live account before the session starts. The word is this
# medium's own: no installed system's entry carries it, and an installed
# system's init ignores it.
cat > $ISO_ROOT/boot/limine/limine.conf <<EOF
timeout: 10
default_entry: 1

$BOOT_THEME
$WALLPAPER
$FONT_LINES

/KDOS Live
    comment: Start KDOS $LIVE_VERSION from this medium
    protocol: linux
    path: boot():/boot/vmlinuz
    module_path: boot():/boot/initrd.img
    cmdline: root=/dev/ram0 rw console=tty0 console=ttyS0,115200n8 quiet loglevel=3 kdos.medium=$MEDIUM_ID

/KDOS Live (screen reader)
    comment: Start KDOS with the Orca screen reader speaking
    protocol: linux
    path: boot():/boot/vmlinuz
    module_path: boot():/boot/initrd.img
    cmdline: root=/dev/ram0 rw console=tty0 console=ttyS0,115200n8 quiet loglevel=3 kdos.screenreader kdos.medium=$MEDIUM_ID

/KDOS Live (clean session)
    comment: Ignore the persistence store and start fresh
    protocol: linux
    path: boot():/boot/vmlinuz
    module_path: boot():/boot/initrd.img
    cmdline: root=/dev/ram0 rw console=tty0 console=ttyS0,115200n8 quiet loglevel=3 nopersist kdos.medium=$MEDIUM_ID

/KDOS Live (verbose)
    comment: Every kernel and boot message on the screen, no splash
    protocol: linux
    path: boot():/boot/vmlinuz
    module_path: boot():/boot/initrd.img
    cmdline: root=/dev/ram0 rw console=ttyS0,115200n8 console=tty0 loglevel=7 kdos.medium=$MEDIUM_ID
EOF

# 3b. memtest86+, and it is a MENU ENTRY rather than a program because bad RAM
# is the one fault no tool running under an OS can honestly diagnose — the OS
# is itself in the memory being tested. It boots INSTEAD of the kernel, owns
# the machine, and tests everything.
#
# The port installs the payload to /usr/share/kdos/memtest86plus/; a missing
# one is a warning and not a failure, so an ISO still rolls on a tree where
# that port has not been built.
#
# THE PAYLOAD IS AN EFI BINARY, so the entry is chainloaded and `if_fw_type`
# hides it on a BIOS boot. Offered there it would be an entry that cannot
# start, on the one screen a machine with bad memory is able to reach.
MEMTEST=/usr/share/kdos/memtest86plus/memtest.efi
if [ -f "$MEMTEST" ]; then
    echo "Adding memtest86+..."
    cp "$MEMTEST" $ISO_ROOT/boot/memtest.efi
    cat >> $ISO_ROOT/boot/limine/limine.conf <<EOF

/Memory Test (memtest86+)
    comment: Test this machine's RAM (UEFI only)
    protocol: efi
    if_fw_type: UEFI
    path: boot():/boot/memtest.efi
EOF
else
    echo "memtest86+: no payload at $MEMTEST — skipping the menu entry"
fi

# 4. Generate the ISO
#
# THE IMAGE BOOTS FOUR WAYS AND EACH ONE IS A SEPARATE FLAG. Optical BIOS and
# optical UEFI are the two El Torito records; USB BIOS and USB UEFI are the
# partition table, because `dd` copies bytes and a firmware reading a stick
# never looks in a boot catalogue.
#
#   -b boot/limine/limine-bios-cd.bin   the BIOS El Torito record
#   --efi-boot boot/limine/limine-uefi-cd.bin   the UEFI one
#   -efi-boot-part --efi-boot-image     makes THAT image an EFI System
#                                       Partition in the table, so a written
#                                       stick has one to find
#   --protective-msdos-label            an MBR for the firmware that wants one
#   limine bios-install                 the BIOS boot code in that MBR
#
# THE VOLUME ID NAMES THE RELEASE, KDOS_0_3 for 0.3, so a file manager,
# blkid and a stick tool say which KDOS a medium holds. ISO 9660 allows only
# A-Z, 0-9 and `_` there, at most 32 of them, so the release is upper-cased,
# every other character becomes `_` and the id is cut at 32. Nothing finds
# the medium by it: the initramfs scans for system.sfs, the udev rule that
# hides the medium matches its mount, and the installer prints it.
#
# THE ESP IS THE EL TORITO IMAGE ITSELF, not a partition appended after the
# ISO. Nothing is added past the ISO9660 volume, so the volume descriptor still
# describes the whole file and `kdos clone` copies a complete medium from it.
#
# ISO9660 STILL STARTS AT SECTOR 0 and must keep doing so: the initramfs finds
# the medium by mounting each whole-disk node `-t iso9660`, which on a written
# stick is /dev/sda itself. A partition offset for the ISO would move the
# filesystem off sector 0 and that scan would find nothing.
LIVE_VOLID="KDOS_${LIVE_VERSION^^}"
LIVE_VOLID="${LIVE_VOLID//[^A-Z0-9_]/_}"
LIVE_VOLID="${LIVE_VOLID:0:32}"

echo "Generating ISO..."
ISO_BUILD=/kdos/build/iso-build
ISO_NAME=kdos.iso
[ "${KDOS_ISO_SOURCES:-0}" != "1" ] || ISO_NAME=kdos-full.iso
ISO_OUT=$ISO_BUILD/$ISO_NAME
mkdir -p $ISO_BUILD
rm -f $ISO_BUILD/efiboot.img

xorriso -as mkisofs \
    -iso-level 3 \
    -full-iso9660-filenames \
    -volid "$LIVE_VOLID" \
    -volset "$MEDIUM_ID" \
    -publisher "$MEDIUM_ID" \
    -b boot/limine/limine-bios-cd.bin \
    -no-emul-boot -boot-load-size 4 -boot-info-table \
    --efi-boot boot/limine/limine-uefi-cd.bin \
    -efi-boot-part --efi-boot-image \
    --protective-msdos-label \
    -o $ISO_OUT \
    $ISO_ROOT

# THE BIOS BOOT CODE GOES IN AFTERWARDS, because it is written into the MBR of
# a finished image: xorriso lays out the volume, then this patches the first
# sector to chain into limine-bios.sys. Without it the UEFI paths still work
# and a BIOS machine reads a disk with no boot code and moves on to the next
# device, which looks exactly like a machine that was never offered the stick.
limine bios-install $ISO_OUT

# EVERY BOOT PATH IS VERIFIED, NOT ASSUMED, because all four fail silently.
# xorriso accepts a boot flag it has nothing to act on without a word, and the
# image it then writes can have a first 512 bytes of zero, which nothing shows
# until somebody writes it to a stick. A build that
# cannot boot has to fail here rather than on somebody's machine.
# THE TYPE HAS TWO NAMES AND THE IMAGE ENDS UP WITH THE SECOND ONE.
# `limine bios-install` converts the GPT xorriso wrote into an MBR — it says so
# — because more firmware boots that. fdisk then calls the partition
# `EFI (FAT-12/16/32)` and not `EFI System`, which is the GPT spelling. Matching
# only the GPT name fails a perfectly bootable image, and matching only the MBR
# one would fail if that conversion ever stopped happening.
iso_fail=0
if ! fdisk -l $ISO_OUT 2>/dev/null \
     | grep -Eq "EFI System|EFI \(FAT"; then
    echo "FATAL: no EFI System partition — UEFI would not boot from a stick" >&2
    iso_fail=1
fi
if [ "$(dd if=$ISO_OUT bs=1 skip=510 count=2 2>/dev/null | od -An -tx1 | tr -d ' \n')" != "55aa" ]; then
    echo "FATAL: no MBR boot signature — BIOS would not boot from a stick" >&2
    iso_fail=1
fi
# The MBR's first 440 bytes are the boot code area. xorriso leaves them ZERO —
# a protective label is a partition table and nothing else — and
# `limine bios-install` is what fills them. All-zero here is a BIOS machine
# reading the stick, finding no code, and moving on to the next boot device,
# which on most firmware is indistinguishable from the stick not being plugged
# in. The 55aa signature above is written by xorriso either way and so cannot
# answer this.
# `od -v` IS LOAD-BEARING: without it od collapses runs of identical lines to a
# single `*`, so the dump of an empty boot area is not all zeros but zeros and
# an asterisk — and every test for "all zero" answers no. That reads as boot
# code being present on an image that has none.
if [ -z "$(dd if=$ISO_OUT bs=440 count=1 2>/dev/null \
           | od -An -tx1 -v | tr -d ' \n0')" ]; then
    echo "FATAL: the MBR boot code area is empty — limine bios-install did" >&2
    echo "       not run, so BIOS would not boot from a stick" >&2
    iso_fail=1
fi
# And the medium id reaches every live entry: an entry without it, or with
# another build's, boots a kernel that refuses this medium's system.sfs.
if [ "$(grep -c "^    cmdline: root=/dev/ram0 rw .* kdos.medium=$(cat $ISO_ROOT/kdos-medium.id)\$" \
          $ISO_ROOT/boot/limine/limine.conf)" != 4 ]; then
    echo "FATAL: the four live entries do not all name kdos.medium=$(cat $ISO_ROOT/kdos-medium.id)" >&2
    iso_fail=1
fi
# And the installer's copies of it: the Volume Set and Publisher Identifiers,
# without which every copy of this medium is offered as an erase target.
if [ "$(dd if=$ISO_OUT bs=1 skip=$((0x8000 + 190)) count=16 2>/dev/null)" != "$MEDIUM_ID" ]; then
    echo "FATAL: the image's Volume Set Identifier is not the medium id $MEDIUM_ID" >&2
    iso_fail=1
fi
if [ "$(dd if=$ISO_OUT bs=1 skip=$((0x8000 + 318)) count=16 2>/dev/null)" != "${MEDIUM_ID^^}" ]; then
    echo "FATAL: the image's Publisher Identifier is not the medium id $MEDIUM_ID" >&2
    iso_fail=1
fi
[ "$iso_fail" = 0 ] || exit 1

# 5. The release size gate
#
# A RELEASE ISO IS ONE RELEASE ASSET, and GitHub refuses an asset of 2 GiB or
# more; ports/publish uploads one under that whole, so nobody downloading a
# release joins parts. A base image (KDOS_IMAGE=base) larger than
# KDOS_ISO_MAX bytes fails here, and the failure prints the image ledger's
# top twenty (088_ledger.sh), so the build that stops names what the image
# spends its bytes on. The default, 2,040 MiB, is 8 MiB under GitHub's
# limit, so an image that passes goes up as one asset. KDOS_ISO_GATE=0 is a developer image
# and passes; a KDOS_IMAGE=full image carries every package and is never a
# release, so KDOS_ISO_MAX never stops it. A KDOS_ISO_SOURCES=1 image is
# published in parts, so KDOS_ISO_MAX means nothing to it:
# KDOS_ISO_SOURCES_MAX is its limit, for a base and a full image alike, and
# 0 sets none. The ISO stays on disk either way, for the rig.
ISO_GATE="${KDOS_ISO_GATE:-1}"
case "$ISO_GATE" in
    0|1) ;;
    *) echo "FATAL: KDOS_ISO_GATE=$ISO_GATE is not 0 or 1" >&2; exit 1 ;;
esac
if [ "${KDOS_ISO_SOURCES:-0}" = "1" ]; then
    ISO_MAX="${KDOS_ISO_SOURCES_MAX:-0}"
    ISO_MAX_NAME=KDOS_ISO_SOURCES_MAX
    case "$ISO_MAX" in
        0) ;;
        ''|*[!0-9]*|0*) echo "FATAL: KDOS_ISO_SOURCES_MAX=$ISO_MAX is not 0 or a positive number of bytes" >&2; exit 1 ;;
    esac
    [ "$ISO_MAX" != 0 ] || ISO_GATE=0
else
    ISO_MAX="${KDOS_ISO_MAX:-2139095040}"
    ISO_MAX_NAME=KDOS_ISO_MAX
    case "$ISO_MAX" in
        ''|*[!0-9]*|0*) echo "FATAL: KDOS_ISO_MAX=$ISO_MAX is not a positive number of bytes" >&2; exit 1 ;;
    esac
    [ "${KDOS_IMAGE:-base}" = base ] || ISO_GATE=0
fi
iso_size=$(stat -c %s $ISO_OUT)
if [ "$ISO_MAX" = 0 ]; then
    echo "ISO size: $iso_size bytes ($((iso_size / 1048576)) MiB); no limit ($ISO_MAX_NAME=0)"
else
    echo "ISO size: $iso_size bytes ($((iso_size / 1048576)) MiB); limit $ISO_MAX bytes ($((ISO_MAX / 1048576)) MiB)"
fi
if [ "$ISO_GATE" = 1 ] && [ "$iso_size" -gt "$ISO_MAX" ]; then
    echo "FATAL: $ISO_OUT is $iso_size bytes, over the limit of $ISO_MAX" >&2
    echo "       ($ISO_MAX_NAME); KDOS_ISO_GATE=0 builds it as a developer image" >&2
    LEDGER=/kdos/build/image-ledger
    if [ -f $LEDGER ]; then
        echo "The twenty largest packages on the image ($LEDGER):" >&2
        head -n 21 $LEDGER >&2
        tail -n 1 $LEDGER >&2
    else
        echo "No ledger at $LEDGER: 088_ledger.sh did not run" >&2
    fi
    exit 1
fi

echo "ISO Construction Complete: $ISO_OUT"
