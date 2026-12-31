# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   script/lib/offline.sh — what the media a release installs from share
# ---------------------------------
#
# Sourced by 70_image/110_iso.sh, 70_image/112_offline.sh,
# script/app-volumes.sh, ports/publish and testing/selftest.sh.

# offline_index_check <index> — every reason a kdos-update.idx cannot be a
# medium's, one line each; 1 when there is any. A medium carries the index
# the build wrote, every file beside it. The published index names GitHub
# releases under a `releases` line, so a copy of it on a stick would send the
# machine to the network for each package the stick holds.
offline_index_check() {
    awk '
        NR == 1 && $0 != "# kdos-update-index 1" { print "it is not a release index"; bad = 1; exit }
        /^#/ || NF == 0 { next }
        $1 == "version" && NF == 2 { version = $2; next }
        $1 == "releases" { print "it is a published index: it has a `releases` line"; bad = 1; next }
        NF != 5 { print "line " NR " is no entry"; bad = 1; next }
        $3 != "-" { if (!far++) print $5 " is in the release " $3 ", not beside the index"; bad = 1 }
        { n++ }
        END {
            if (!bad && version == "") { print "it names no version"; bad = 1 }
            if (!bad && !n) { print "it names no file"; bad = 1 }
            exit bad
        }' "$1"
}

# offline_binhost_check <dir> — every reason the binhost in <dir> cannot go on
# a medium, one line each on stderr; 1 when there is any. The index is signed
# and a medium's, every file it names has the SHA-256 it gives, and no file
# lies there that it does not name: the medium would carry that one with
# nothing saying what it is. The public keys the build leaves there are not
# in the index and are allowed.
offline_binhost_check() {
    local dir=$1 idx=$1/kdos-update.idx bad=0 why f
    if [ ! -f "$idx" ] || [ ! -f "$idx.sig" ]; then
        echo "$dir has no signed kdos-update.idx" >&2
        return 1
    fi
    if ! why=$(offline_index_check "$idx"); then
        printf '%s\n' "$why" | sed "s|^|$idx cannot be a medium's: |" >&2
        return 1
    fi
    awk 'NF == 5 && !/^#/ { print $1 "  " $4 }' "$idx" |
        ( cd "$dir" && sha256sum -c --quiet --strict - ) >&2 ||
        { echo "$dir does not hold the files its index names" >&2; bad=1; }
    while IFS= read -r f; do
        echo "$dir/$f is not in its index" >&2
        bad=1
    done < <(
        { awk 'NF == 5 && !/^#/ { print $4 }' "$idx"; echo kdos-update.idx; echo kdos-update.idx.sig; } |
            LC_ALL=C sort |
            LC_ALL=C comm -13 - <(cd "$dir" && find . -type f ! -name '*.pub' -printf '%P\n' | LC_ALL=C sort)
    )
    return "$bad"
}

# offline_version <index> — the version it names.
offline_version() { awk '$1 == "version" { print $2; exit }' "$1"; }

# offline_notice <version> <ports/noncommercial> — the text a medium carries
# about the sources of what it holds and about what may not be sold.
offline_notice() {
    cat <<NOTICE
KDOS $1: the licences of the packages on this medium
====================================================

Each package is under its own licence. An installed package has its licence
text in /usr/share/licenses/<package> when its source ships one.

THE SOURCES

This medium holds built packages and no source code. The complete source of
every package is public, at no charge, in the same place the packages are
published:

    https://github.com/kunaldawn/kdos/releases

- The releases named sources-N hold every upstream source file.
- The file sources.sha256 in the KDOS release lists each source file by
  package, with its SHA-256.
- The file /ports/sources.idx, on every KDOS system and live medium, names the
  release and the file for each SHA-256.
- The recipes and patches each package is built from are under /ports on every
  KDOS system, and in kdos-ports.tar.xz in the KDOS release.

IF YOU PASS THIS MEDIUM ON

Many of these packages are under the GNU General Public License. Whoever
hands out copies has duties of their own under it: version 2, section 3, and
version 3, section 6, say how source has to be offered with a copy. For a
download, offering the source at the same place is one of the ways; for a disc
or a stick you hand over, read those sections and give the source, or a valid
offer of it, yourself. Do not count on the address above for that.

WHAT MAY NOT BE SOLD

The terms of these packages forbid selling them or charging for them. Leave
them out of any copy that is sold:

$(awk '/^[^#]/ { p = $1; $1 = ""; printf "- %s:%s.\n", p, $0 }' "$2")

This is a summary for people who copy KDOS, not legal advice. The licence
texts decide.
NOTICE
}

# offline_iso <live iso> <binhost dir> <texts dir> <output iso> — the live
# image with the binhost added as /sources/binhost and each file of the texts
# directory at the top. Every file the live image holds keeps its bytes, so
# system.sfs, the medium id made from it and the live entries' command lines
# are the live image's own. The packages are read where they lie: nothing is
# copied aside first.
#
# THE BOOT RECORDS ARE STATED, NOT REPLAYED. `limine bios-install` has turned
# the live image's GPT into an MBR, which xorriso can read and cannot write
# again: `-boot_image any replay` reports a SORRY for it and exits 32. These
# are 110_iso.sh's own flags in xorriso's native spelling, and the system
# area starts empty so the boot code limine writes is this image's.
offline_iso() {
    rm -f "$4"
    xorriso -indev "$1" -outdev "$4" \
        -boot_image any system_area=/dev/zero \
        -boot_image any cat_path=/boot.catalog \
        -boot_image any bin_path=/boot/limine/limine-bios-cd.bin \
        -boot_image any platform_id=0x00 \
        -boot_image any emul_type=no_emulation \
        -boot_image any load_size=2048 \
        -boot_image any boot_info_table=on \
        -boot_image any next \
        -boot_image any efi_path=/boot/limine/limine-uefi-cd.bin \
        -boot_image any platform_id=0xef \
        -boot_image any emul_type=no_emulation \
        -boot_image any efi_boot_part=--efi-boot-image \
        -boot_image any partition_table=on \
        -map "$2" /sources/binhost \
        -map "$3" / \
        -commit && limine bios-install "$4"
}

# iso_sfs <iso> — "<byte offset> <bytes>" of its /system.sfs, which is read in
# place: the image is never copied out. Empty when it has none.
iso_sfs() {
    xorriso -indev "$1" -find /system.sfs -exec report_lba -- 2>/dev/null |
        awk -F' *, *' '/^File data lba:/ { print $2 * 2048, $4; exit }'
}

# iso_tree_version <iso> — the release its /ports/TREE names.
iso_tree_version() {
    local off _
    read -r off _ < <(iso_sfs "$1") || return 0
    { unsquashfs -o "$off" -cat "$1" ports/TREE 2>/dev/null || :; } |
        awk '$1 == "version" { print $2; exit }'
}

# iso_packages_check <iso> <index> <scratch file> — 0 when every package the image was
# installed from is in the index, by the SHA-256 the image's own package
# database keeps of each. A binhost of another build of the same release would
# replace the system's libraries by others under the programs using them.
iso_packages_check() {
    local off _ n gone
    read -r off _ < <(iso_sfs "$1") || { echo "$1 has no /system.sfs" >&2; return 1; }
    n=$(unsquashfs -o "$off" -cat "$1" 'var/lib/kpkg/db/.pkgsha/*' 2>/dev/null | LC_ALL=C sort -u | tee "$3" | wc -l)
    [ "$n" -gt 0 ] || { echo "$1 records no package it was installed from" >&2; return 1; }
    gone=$(awk 'NF == 5 && !/^#/ { print $1 }' "$2" | LC_ALL=C sort -u | LC_ALL=C comm -23 "$3" - | wc -l)
    [ "$gone" = 0 ] && { echo "all $n packages of $1 are in the binhost"; return 0; }
    echo "$gone of the $n packages $1 was installed from are not in the binhost: it is another build's" >&2
    return 1
}

# offline_iso_check <offline iso> <live iso> <binhost dir> — every reason the
# offline ISO does not hold the live system and the binhost, one line each on
# stderr; 1 when there is any.
offline_iso_check() {
    local bad=0 a b size size2
    read -r a size < <(iso_sfs "$1") || :
    read -r b size2 < <(iso_sfs "$2") || :
    if [ -z "$size" ] || [ "$size" != "$size2" ] ||
       ! cmp -s -n "$size" -i "$a:$b" "$1" "$2"; then
        echo "$1 does not carry the system.sfs of $2" >&2
        bad=1
    fi
    if ! xorriso -indev "$1" -find /sources/binhost -type f -exec lsdl -- 2>/dev/null |
         awk '{ n = $NF; gsub(/^\047|\047$/, "", n); sub(/.*\//, "", n); print $5, n }' |
         LC_ALL=C sort | cmp -s - <(cd "$3" && find . -type f -printf '%s %P\n' | LC_ALL=C sort); then
        echo "$1 does not hold every file of $3 at its size" >&2
        bad=1
    fi
    return "$bad"
}

# iso_boot_check <iso> <medium id> — every reason <iso> would not boot, or
# would not be known for KDOS's own medium, one line each on stderr; 1 when
# there is any.
#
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
iso_boot_check() {
    local iso=$1 id=$2 bad=0
    if ! fdisk -l "$iso" 2>/dev/null \
         | grep -Eq "EFI System|EFI \(FAT"; then
        echo "FATAL: no EFI System partition — UEFI would not boot from a stick" >&2
        bad=1
    fi
    if [ "$(dd if="$iso" bs=1 skip=510 count=2 2>/dev/null | od -An -tx1 | tr -d ' \n')" != "55aa" ]; then
        echo "FATAL: no MBR boot signature — BIOS would not boot from a stick" >&2
        bad=1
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
    if [ -z "$(dd if="$iso" bs=440 count=1 2>/dev/null \
               | od -An -tx1 -v | tr -d ' \n0')" ]; then
        echo "FATAL: the MBR boot code area is empty — limine bios-install did" >&2
        echo "       not run, so BIOS would not boot from a stick" >&2
        bad=1
    fi
    # And the installer's copies of the medium id: the Volume Set and Publisher
    # Identifiers, without which every copy of this medium is offered as an
    # erase target.
    if [ "$(dd if="$iso" bs=1 skip=$((0x8000 + 190)) count=16 2>/dev/null)" != "$id" ]; then
        echo "FATAL: the image's Volume Set Identifier is not the medium id $id" >&2
        bad=1
    fi
    if [ "$(dd if="$iso" bs=1 skip=$((0x8000 + 318)) count=16 2>/dev/null)" != "${id^^}" ]; then
        echo "FATAL: the image's Publisher Identifier is not the medium id $id" >&2
        bad=1
    fi
    return "$bad"
}
