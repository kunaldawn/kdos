#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   script/lib/imagerecord.sh — the release's signed slot image manifest as
#   the image root's own image record
# ---------------------------------
#
#   imagerecord.sh --root DIR --release TAG --image DIR [--tree COMMIT]
#                  [--keys DIR] [--kdos PROGRAM]
#
# A ROOT WRITTEN FROM AN IMAGE RECORDS WHICH ONE, in
# /var/lib/kdos/image/MANIFEST and its .sig, and `kdos update` takes the
# delta of the next release's image from that version and nothing else. A
# root copied from the ISO by the installer records the ISO's, so it is
# written here, into the root 110_iso.sh squashes: the manifest
# `make release-image TAG=` signed for the same stage, byte for byte. Without
# it every machine installed from the ISO downloads the next release's full
# image.
#
#   --root     the root the record goes into; 110_iso.sh passes /, the stage
#   --release  the release tag (KDOS_GIT_RELEASE); empty is a build that is
#              no release, which ships no record
#   --image    the slot image of that release, build/release/<tag>/image
#   --tree     the commit the stage's /ports/TREE names; the manifest must
#              name the same, or it is another build's image
#   --keys     the keyring the manifest is verified against, /etc/kdos/keys
#              by default: the ring the root itself trusts
#   --kdos     the kdos program that verifies it, `kdos` on PATH by default
#
# Every run first removes the record the root holds, so no record of another
# release survives into this one. A release build with no image yet ships
# none and says so: `make release-image` runs after a first image build, and
# 110_iso.sh is run again after it; `make release-check` refuses an ISO whose
# record is not the image's manifest. An image that does not verify, or
# names another version or tree, stops the run.
#
# EXIT: 0 the record is written, or none is due; 1 the image is refused;
# 2 the call was wrong.

set -euo pipefail

ROOT="" RELEASE="" IMAGE="" TREE="" KEYS=/etc/kdos/keys KDOS=kdos
while [ $# -gt 0 ]; do
    case $1 in
        --root)    ROOT=${2:?}; shift 2 ;;
        --release) RELEASE=${2-}; shift 2 ;;
        --image)   IMAGE=${2:?}; shift 2 ;;
        --tree)    TREE=${2-}; shift 2 ;;
        --keys)    KEYS=${2:?}; shift 2 ;;
        --kdos)    KDOS=${2:?}; shift 2 ;;
        *)         echo "usage: imagerecord.sh --root DIR --release TAG --image DIR [--tree COMMIT] [--keys DIR] [--kdos PROGRAM]" >&2; exit 2 ;;
    esac
done
[ -n "$ROOT" ] && [ -n "$IMAGE" ] && [ -d "$ROOT" ] ||
    { echo "usage: imagerecord.sh --root DIR --release TAG --image DIR [--tree COMMIT] [--keys DIR] [--kdos PROGRAM]" >&2; exit 2; }

REC=$ROOT/var/lib/kdos/image
rm -f "$REC/MANIFEST" "$REC/MANIFEST.sig"
if [ -z "$RELEASE" ]; then
    echo "  no image record: this build is no release"
    exit 0
fi
MAN=$IMAGE/kdos-image.manifest
if [ ! -f "$MAN" ] || [ ! -f "$MAN.sig" ]; then
    echo "  no image record: $IMAGE holds no signed slot image of $RELEASE yet (make release-image TAG=$RELEASE, then this step again)"
    exit 0
fi
if ! KPKG_KEYRING=$KEYS "$KDOS" image verify "$IMAGE" >/dev/null; then
    echo "FATAL: the slot image in $IMAGE does not verify against $KEYS" >&2
    exit 1
fi
field() { awk -v k="$1" '$1 == k { print $2; exit } $0 == "" { exit }' "$MAN"; }
ver=$(field version)
if [ "$ver" != "$RELEASE" ]; then
    echo "FATAL: the slot image in $IMAGE is version ${ver:-none}, not $RELEASE" >&2
    exit 1
fi
tree=$(field tree)
if [ -n "$TREE" ] && [ "$tree" != "$TREE" ]; then
    echo "FATAL: the slot image in $IMAGE is of tree ${tree:-none}, and this stage is tree $TREE" >&2
    exit 1
fi
install -d -m 0755 "$REC"
install -m 0644 "$MAN" "$REC/MANIFEST"
install -m 0644 "$MAN.sig" "$REC/MANIFEST.sig"
echo "  image record: the signed manifest of slot image $RELEASE (tree ${tree:0:12})"
