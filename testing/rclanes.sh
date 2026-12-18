#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/rclanes.sh — a built tree's three update lanes, for an untagged
#   release candidate
#
#   testing/rclanes.sh [--no-image] [--ports DIR] [--binhost DIR] [--root DIR]
#                      [--upper DIR] [--key FILE] [--binhost-key FILE] OUT
#
#   OUT            the directory written, which must not exist or be empty:
#                  OUT/tree, OUT/binhost and OUT/image, the three places
#                  `tree =`, `binhost =` and `image =` in update.conf (or
#                  KDOS_UPDATE_TREE, _BINHOST and _IMAGE) name. It is
#                  testing/updatecompat.sh's candidate, and what a data disk
#                  carries to update an installed rig disk from it.
#   --ports        the recipe tree 105_ports.sh staged, build/image-ports
#   --binhost      the binhost 010_binhost.sh wrote, build/binhost
#   --root, --upper  what script/release-image.sh images, build/fs and
#                  build/image-upper
#   --key          the release key, build/keys/kdos-release.key; its .pub
#                  beside it checks every signature made with it
#   --binhost-key  the binhost's key, build/binhost-key/kdos-binhost.key,
#                  used only when the binhost's index is rewritten
#   --no-image     write tree/ and binhost/ alone
#
# THE CANDIDATE NAMES NO RELEASE. Its version is the first twelve characters
# of the commit the recipe tree's TREE names, the name an untagged build
# gives its binhost, and every lane carries it: the tree's TREE names the
# commit and its time and no `version`, so a v0.2 machine takes the binhost
# from `binhost =` rather than from a GitHub release of that name; the
# binhost's index says `version <short commit>`; the image is made with
# `--version <short commit>`.
#
#   tree/     kdos-ports.tar.xz, the staged /ports packed as
#             `ports/publish --release` packs a release's tree (sorted
#             names, the commit's time, uid 0, xz -9), signed with the
#             release key: a v0.2 machine takes a tree only by that key
#   binhost/  the binhost's files and its kdos-update.idx with `-` lines;
#             an index whose version is not the short commit is rewritten
#             with it and signed again with the binhost key. Every entry
#             must name a file of its size. Each package (*.tar.xz) is
#             hard-linked, or copied (17 GiB for v0.2's) where OUT is on
#             another filesystem: a build puts a package in place only by
#             a rename, so the lane's link keeps the bytes it was staged
#             with. Every other file is copied: PACKAGES, the signatures,
#             the release index and the catalogue are written again by the
#             next build, and a linked one would change under the lane and
#             stop matching the index that names it
#   image/    script/release-image.sh's output with --version <short
#             commit>, which must run as root; with --no-image there is none
#
# No key is printed, and nothing is uploaded.
# ---------------------------------

set -euo pipefail
HERE=$PWD
cd "$(dirname "$0")/.."

usage() {
    sed -n '12,29p' "$0" | sed 's/^# \{0,1\}//'
    exit 2
}

PORTS=build/image-ports BINHOST=build/binhost ROOT=build/fs UPPER=build/image-upper
KEY=build/keys/kdos-release.key BKEY=build/binhost-key/kdos-binhost.key
IMAGE=1 OUT=""
# A path named on the command line is the caller's, taken from the directory
# the script was started in; the defaults are the checkout's.
caller() { case $1 in /*) printf '%s\n' "$1" ;; *) printf '%s/%s\n' "$HERE" "$1" ;; esac; }
while [ $# -gt 0 ]; do
    case $1 in
        --ports|--binhost|--root|--upper|--key|--binhost-key)
                       [ $# -ge 2 ] && [ -n "$2" ] || usage ;;&
        --no-image)    IMAGE=0; shift ;;
        --ports)       PORTS=$(caller "$2"); shift 2 ;;
        --binhost)     BINHOST=$(caller "$2"); shift 2 ;;
        --root)        ROOT=$(caller "$2"); shift 2 ;;
        --upper)       UPPER=$(caller "$2"); shift 2 ;;
        --key)         KEY=$(caller "$2"); shift 2 ;;
        --binhost-key) BKEY=$(caller "$2"); shift 2 ;;
        -h|--help)     usage ;;
        -*)            usage ;;
        *)             [ -z "$OUT" ] || usage; OUT=$(caller "$1"); shift ;;
    esac
done
[ -n "$OUT" ] || usage

die() { echo "rclanes: $*" >&2; exit 1; }

[ -f "$PORTS/ports/TREE" ] && [ -f "$PORTS/ports/sources.idx" ] ||
    die "$PORTS holds no recipe tree; 70_image's 105_ports.sh makes it"
[ -f "$BINHOST/PACKAGES" ] && [ -f "$BINHOST/kdos-update.idx" ] ||
    die "$BINHOST holds no binhost with its index; build with KDOS_MAKE_BINHOST=1"
[ -f "$KEY" ] && [ -f "${KEY%.key}.pub" ] || die "$KEY and ${KEY%.key}.pub are both needed"
if [ "$IMAGE" = 1 ] && [ "$(id -u)" != 0 ]; then
    die "the image lane runs script/release-image.sh, which needs root; run as root, or pass --no-image"
fi
if [ -e "$OUT" ]; then
    [ -d "$OUT" ] && [ -z "$(ls -A "$OUT")" ] || die "$OUT exists and is not empty"
fi

commit=$(awk '$1 == "commit" { print $2; exit }' "$PORTS/ports/TREE")
time=$(awk '$1 == "time" { print $2; exit }' "$PORTS/ports/TREE")
[[ $commit =~ ^[0-9a-f]{7,40}$ ]] && [[ $time =~ ^[0-9]+$ ]] ||
    die "$PORTS/ports/TREE names no commit and time"
version=${commit:0:12}

source ports/releaselib.sh
source ports/srclib.sh
src_kpkg_ensure || die "cannot build kpkg"

mkdir -p "$OUT/tree" "$OUT/binhost"
OUT=$(cd "$OUT" && pwd)
TMP=$(mktemp -d "$OUT/.work.XXXXXX")
trap 'rm -rf "$TMP"' EXIT
mkdir "$TMP/ring"
cp "${KEY%.key}.pub" "$TMP/ring/"
[ ! -f "${BKEY%.key}.pub" ] || cp "${BKEY%.key}.pub" "$TMP/ring/"

echo "==> tree: $PORTS/ports at $commit, version none"
cp -a "$PORTS/ports" "$TMP/ports"
printf 'kdos-tree 1\ncommit %s\ntime %s\n' "$commit" "$time" > "$TMP/ports/TREE"
tar --sort=name --mtime="@$time" --owner=0 --group=0 --numeric-owner \
    --format=gnu -C "$TMP/ports" -cf - . | xz -9 -T1 > "$OUT/tree/kdos-ports.tar.xz"
"$KPKG" sign "$OUT/tree/kdos-ports.tar.xz" "$KEY" >/dev/null 2>&1 || die "signing the tree failed"
KPKG_KEYRING="$TMP/ring" "$KPKG" verify-pkg "$OUT/tree/kdos-ports.tar.xz" >/dev/null 2>&1 ||
    die "kdos-ports.tar.xz.sig does not verify against ${KEY%.key}.pub"

# lane_binhost <binhost> <lane dir>: the packages linked where the two share
# a filesystem, every other file copied (the header says why).
lane_binhost() {
    local f
    for f in "$1"/*; do
        [ -f "$f" ] || continue
        case $f in
            *.tar.xz) ln "$f" "$2/" 2>/dev/null || cp -p "$f" "$2/" ;;
            *)        cp -p "$f" "$2/" ;;
        esac
    done
}

echo "==> binhost: $BINHOST, version $version"
lane_binhost "$BINHOST" "$OUT/binhost"
idx=$OUT/binhost/$REL_INDEX_FILE
[ "$(head -n1 "$idx")" = "$REL_INDEX_MARKER" ] || die "$BINHOST/$REL_INDEX_FILE is not a release index"
rel_entries "$idx" | while read -r _ size rel asset path; do
    [ "$rel" = - ] || { echo "rclanes: $path is not beside the index" >&2; exit 1; }
    [ -f "$OUT/binhost/$asset" ] && [ "$(stat -c %s "$OUT/binhost/$asset")" = "$size" ] ||
        { echo "rclanes: $BINHOST/$asset is not the file its index names" >&2; exit 1; }
done || die "$BINHOST does not match its index; run 70_image again"
if [ "$(awk '/^version / { print $2; exit }' "$idx")" != "$version" ]; then
    [ -f "$BKEY" ] || die "$BKEY is needed to sign the binhost's index again"
    rm -f "$idx" "$idx.sig"
    awk -v v="$version" '/^version / { $0 = "version " v } { print }' \
        "$BINHOST/$REL_INDEX_FILE" > "$idx"
    "$KPKG" sign "$idx" "$BKEY" >/dev/null 2>&1 || die "signing the binhost's index failed"
fi
KPKG_KEYRING="$TMP/ring" "$KPKG" verify-pkg "$idx" >/dev/null 2>&1 ||
    die "the binhost's index does not verify against the release or binhost key"

if [ "$IMAGE" = 1 ]; then
    echo "==> image: $UPPER over $ROOT, version $version"
    script/release-image.sh --root "$ROOT" --upper "$UPPER" --ports "$PORTS" \
        --out "$OUT/image" --key "$KEY" --version "$version" || die "script/release-image.sh failed"
else
    echo "==> image: none (--no-image)"
fi
echo "rclanes: $OUT holds the lanes of $version"
