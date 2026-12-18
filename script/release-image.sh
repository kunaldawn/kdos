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
#
# script/release-image.sh — a release's signed whole-slot image, and its
# deltas from the releases before it.
#
#   script/release-image.sh --root DIR [--upper DIR [--ports DIR]] --out DIR
#                           --key FILE [--version V]
#                           [--prev DIR [--prev-root DIR]]... [--level N]
#
#   --root       the root the ISO's squashfs is made from: what the image
#                holds is what a fresh install holds
#   --upper      the image stage's upper layer, build/image-upper: the root
#                is then that layer over --root (build/fs), mounted
#                read-only in this run's own mount namespace, which is the
#                tree a KDOS_IMAGE=base build squashed. Without it a base
#                build's image would carry every package build/fs holds
#   --ports      with --upper, the recipe tree 105_ports.sh staged,
#                build/image-ports by default: it goes over the stage as
#                the ISO appends it, so the image carries /ports and takes
#                its TREE's commit and time. Without it a slot would boot
#                with no recipes, and an image of a later release would
#                carry no time to be judged newer by
#   --out        where the assets go, every name flat: kdos-image.manifest,
#                its .sig, the full bundle's parts kdos-image-<V>.full.NNN,
#                one kdos-image-<V>.from-<P>.delta per --prev, and the
#                release index kdos-update.idx and its .sig, which name each
#                of them at image/<name> with its size and SHA-256 and are
#                what `kdos image unpack` and `kdos update` read first;
#                `ports/publish --release --image <dir>` publishes them as
#                the release image-<version>
#   --key        the release key (kdos-release.key); its .pub beside it is
#                what /etc/kdos/keys holds on every machine that takes it
#   --version    the release, by default the `version` line of
#                <root>/ports/TREE
#   --prev       an earlier release's image assets — the directory holding
#                its kdos-image.manifest — once for each release a machine
#                may still run; two covers the inactive slot's n-1 and n-2
#   --prev-root  that release's root, unpacked: with it the delta carries a
#                changed file as a zstd patch against the old one, without
#                it every changed file whole
#
# THE IMAGE IS THE ISO'S ROOT, LAYER FOR LAYER: a layer of this run's own
# goes on top, with /mnt and /media as 110_iso.sh adds them, an empty
# /boot/efi, the account files without KDOS 0.2's live account (below),
# and a whiteout over /kdos and /build, which it excludes. The
# image itself carries /boot/efi because the apply of a machine still
# running v0.2 makes no fstab mount points: it deletes every path the
# manifest does not name and creates every directory it does, so a slot
# written from an image without it boots with no ESP mounted and rolls
# back. The recipe tree is copied into that layer and owned by root, as the
# ISO's /ports is: build/image-ports belongs to the builder, and an image
# takes every owner it reads, so a slot written from it would hand / and
# /ports to the first account. `kdos image make` refuses a root whose /,
# top-level directories or anything under etc, usr, boot or ports is not
# root's.
#
# THE FORMAT CODE IS THIS CHECKOUT'S. kdos-tools is compiled here from
# src/system/kdos-tools, the code every machine runs to read the image, and
# never taken from the host or the root being imaged. The image is verified
# against the key's public half before the run ends.
#
# Run it as root: the root holds files only root can read, and an image of
# the readable part would be a root that boots without them.

set -euo pipefail

usage() {
    sed -n '16,50p' "$0" | sed 's/^# \{0,1\}//'
    exit 2
}

ORIG=("$@")
ROOT="" UPPER="" PORTS="" OUT="" KEY="" VERSION="" LEVEL=12
PREV=() PREVROOT=()
while [ $# -gt 0 ]; do
    case $1 in
        --root)      ROOT=${2:?}; shift 2 ;;
        --upper)     UPPER=${2:?}; shift 2 ;;
        --ports)     PORTS=${2:?}; shift 2 ;;
        --out)       OUT=${2:?}; shift 2 ;;
        --key)       KEY=${2:?}; shift 2 ;;
        --version)   VERSION=${2:?}; shift 2 ;;
        --level)     LEVEL=${2:?}; shift 2 ;;
        --prev)      PREV+=("${2:?}"); PREVROOT+=(""); shift 2 ;;
        --prev-root) [ ${#PREV[@]} -gt 0 ] || usage
                     PREVROOT[${#PREV[@]}-1]=${2:?}; shift 2 ;;
        *)           usage ;;
    esac
done
[ -n "$ROOT" ] && [ -n "$OUT" ] && [ -n "$KEY" ] || usage
[ -d "$ROOT" ] || { echo "release-image: $ROOT is not a directory" >&2; exit 2; }
[ -z "$UPPER" ] || [ -d "$UPPER" ] ||
    { echo "release-image: $UPPER is not a directory" >&2; exit 2; }
if [ -n "$UPPER" ]; then
    PORTS=${PORTS:-$(cd "$(dirname "$0")/.." && pwd)/build/image-ports}
    [ -f "$PORTS/ports/sources.idx" ] ||
        { echo "release-image: $PORTS holds no recipe tree; 70_image's 105_ports.sh makes it" >&2; exit 2; }
elif [ -n "$PORTS" ]; then
    usage
fi

# THE STAGE IS MOUNTED IN A NAMESPACE OF THIS RUN'S OWN, as script/chroot/exec.sh
# mounts it for each 70_image step: nothing outside sees it, and it goes with
# the run. KDOS_RELIMG_NS marks the re-executed copy.
if [ -z "${KDOS_RELIMG_NS:-}" ]; then
    KDOS_RELIMG_NS=1 exec unshare --mount --propagation private -- bash "$0" "${ORIG[@]}"
fi
[ -f "$KEY" ] && [ -f "${KEY%.key}.pub" ] ||
    { echo "release-image: $KEY and ${KEY%.key}.pub are both needed" >&2; exit 2; }

HERE=$(cd "$(dirname "$0")/.." && pwd)
# The scratch directory is a tmpfs of this namespace's own: the layer's
# whiteouts are 0/0 character devices, which overlayfs refuses to create,
# and a container's /tmp is overlayfs, so made there the first mknod fails.
TOOLS=$(mktemp -d "${TMPDIR:-/tmp}/kdos-release-image.XXXXXX")
trap 'umount "$TOOLS/stage" 2>/dev/null; umount "$TOOLS" 2>/dev/null; rm -rf "$TOOLS"' EXIT
mount -t tmpfs -o mode=0700 kdos-release-image "$TOOLS"
LAYER=$TOOLS/layer
mkdir -m 0755 "$LAYER" "$TOOLS/stage"
install -d -m 0755 -o 0 -g 0 "$LAYER/mnt" "$LAYER/media" "$LAYER/boot" "$LAYER/boot/efi"
mknod "$LAYER/kdos" c 0 0
mknod "$LAYER/build" c 0 0
lower=$(readlink -f "$ROOT")
if [ -n "$UPPER" ]; then
    cp -a "$PORTS/ports" "$LAYER/ports"
    chown -R 0:0 "$LAYER/ports"
    lower=$(readlink -f "$UPPER"):$lower
fi
chown 0:0 "$LAYER"
mount -t overlay overlay -o "ro,lowerdir=$LAYER:$lower" "$TOOLS/stage"

# THE IMAGE'S ACCOUNT FILES HOLD NO PERSON'S ACCOUNT KDOS 0.2'S IMAGE HELD.
# 0.2's carry merges the machine's passwd, group, shadow, gshadow, subuid and
# subgid into the slot by name and adds every entry only the slot has, so on
# a machine whose installer renamed or dropped the live account `kdos` it
# would come back, a second account at the owner's uid 1000 with the public
# live password. The layer takes the stage's files less every account of
# 0.2's list (usr/share/kdos/accounts-pristine/v0.2, from fs/) numbered in
# login.defs' range for a person, `kdos` and its group, with their modes
# and owners. The system accounts stay: both update clients install
# packages into the slot before the carry, and a postinstall.sh reads the
# slot's own files, so dbus's would find no messagebus to give its launch
# helper to and prosody's would make its account at another's number. The
# ISO keeps its own files, so a fresh install and the live system keep the
# live account.
python3 "$HERE/script/lib/accounts.py" slot --root "$TOOLS/stage" \
    --list "$TOOLS/stage/usr/share/kdos/accounts-pristine/v0.2" --out "$TOOLS/accounts"
umount "$TOOLS/stage"
cp -a "$TOOLS/accounts/etc" "$LAYER/etc"
mount -t overlay overlay -o "ro,lowerdir=$LAYER:$lower" "$TOOLS/stage"
ROOT=$TOOLS/stage

L="$HERE/src/libs"
${CC:-cc} -O2 -std=gnu11 -D_GNU_SOURCE -Wall -Wextra \
    -I"$L/libkbase" -I"$L/libkcolor" -I"$L/libkpkg" -I"$L/libkxdg" \
    -I"$L/libkproc" -I"$L/libksig" -I"$L/libkpack" -I"$L/libkbuild" \
    -I"$HERE/src/system/kdos-tools" -o "$TOOLS/kdos-tools" \
    "$HERE"/src/system/kdos-tools/*.c "$L"/libkbase/*.c "$L"/libkcolor/*.c \
    "$L"/libkpkg/*.c "$L"/libkxdg/*.c "$L"/libkproc/*.c "$L"/libksig/*.c \
    "$L"/libksig/monocypher/*.c "$L"/libkpack/*.c "$L"/libkbuild/kb_json.c -ldl
ln -s kdos-tools "$TOOLS/kdos"

args=(--key "$KEY" --level "$LEVEL")
[ -n "$VERSION" ] && args+=(--version "$VERSION")
for i in "${!PREV[@]}"; do
    args+=(--prev "${PREV[$i]}")
    [ -n "${PREVROOT[$i]}" ] && args+=(--prev-root "${PREVROOT[$i]}")
done
mkdir -p "$OUT"
"$TOOLS/kdos" image make "$ROOT" "$OUT" "${args[@]}"

mkdir "$TOOLS/keys"
cp "${KEY%.key}.pub" "$TOOLS/keys/"
KPKG_KEYRING="$TOOLS/keys" "$TOOLS/kdos" image verify "$OUT"
