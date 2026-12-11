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
# script/release-check.sh — whether this checkout and its build are a
# release <tag> that `make release` may upload. `make release-check TAG=`
# runs it; it uploads nothing, uses no network, and writes only scratch:
# the recipe reader ports/srclib.sh compiles, and testing/updatecompat.sh's
# work directory.
#
#   script/release-check.sh <tag>
#
# Every item is checked, and each that fails is printed as FAILED with its
# name and what to do, so one run lists all of them:
#
#   tag         <tag> is a release tag (v<digit>…) on HEAD, and the tree has
#               no change git would report: the release is built from and
#               names that commit
#   os-release  fs/etc/os-release, and build/fs's copy, say
#               VERSION_ID=<tag without its v>
#   RELEASE     ports/RELEASE is there and at most 16 KiB, all that
#               `kdos update notes` reads
#   etc         every earlier release tag (v<digit>…, an ancestor of HEAD)
#               whose tree has the slot carry (src/system/kdos-tools/image.c;
#               an earlier release installs nowhere and updates nothing) but
#               whose image carries no /etc list of its own (no
#               script/phases/70_image/108_etc_pristine.sh) has its list
#               fs/usr/share/kdos/etc-pristine/<tag> and the measured part
#               script/etc-measured/<tag>, and script/etc-pristine.sh --check
#               passes: an update armed by such a release keeps its /etc
#               defaults wherever this image has no list of them. A release
#               whose image has its own list needs none here, since its
#               carry reads that list on the running root
#   binhost     build/binhost has its kdos-update.idx, and
#               ports/releaselib.sh's rel_binhost_gate passes over it with
#               HEAD's recipe hashes and build/fs's package database, the
#               test `ports/publish --release` makes
#   image       build/release/<tag>/image holds the slot image of version
#               <tag> (`make release-image TAG=<tag>` writes it)
#   keys        build/keys/kdos-release.key and build/binhost-key/kdos-binhost.key
#               exist with their .pub halves; nothing of them is printed
#   secdb       src/system/kdos-tools/secdb/secdb.txt was generated less
#               than 120 days ago, so `kdos cve` on the release knows this
#               season's advisories
#   ISO         build/iso-build/kdos.iso is at most KDOS_ISO_MAX bytes, the
#               size one release asset holds
#   record      the image stage's /var/lib/kdos/image/MANIFEST and .sig are
#               build/release/<tag>/image's manifest and signature, byte
#               for byte, and the ISO was written after them: the record a
#               machine installed from the ISO takes the next release's
#               delta by (script/lib/imagerecord.sh, run by 110_iso.sh)
#   update      testing/updatecompat.sh, the v0.2 client, takes the
#               candidate's three lanes (tree/, binhost/ and image/ under
#               build/rc, which testing/rclanes.sh writes). A candidate
#               directory that is absent fails here: updatecompat.sh passes
#               with nothing to read, and that pass proves nothing
#
# KDOS_BUILD_DIR names a build directory other than build/,
# KDOS_RELEASE_CANDIDATE a candidate other than <build>/rc; KDOS_ISO_MAX
# defaults to the Makefile's.
#
# EXIT: 0 every item passed, 1 any failed, 2 the call was wrong.

set -u

[ $# = 1 ] && [ -n "$1" ] || { echo "usage: script/release-check.sh <tag>" >&2; exit 2; }
TAG=$1
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BUILD=${KDOS_BUILD_DIR:-$ROOT/build}
CAND=${KDOS_RELEASE_CANDIDATE:-$BUILD/rc}
ISO_MAX=${KDOS_ISO_MAX:-2139095040}
SECDB_DAYS=120
cd "$ROOT" || exit 2
# shellcheck source=ports/srclib.sh
. ports/srclib.sh
# shellcheck source=ports/releaselib.sh
. ports/releaselib.sh

NFAIL=0
ok()   { printf '  ok       %-11s %s\n' "$1" "$2"; }
bad()  { printf '  FAILED   %-11s %s\n' "$1" "$2"; NFAIL=$((NFAIL + 1)); }

echo "==> release-check $TAG"

# tag
if ! [[ $TAG =~ ^v[0-9][A-Za-z0-9._+~-]{0,38}$ ]]; then
    bad tag "$TAG is not a release tag: v<digit>…, letters, digits and . _ + ~ - only"
elif ! git tag --points-at HEAD --list 'v[0-9]*' | grep -qxF -- "$TAG"; then
    bad tag "$TAG is not on HEAD ($(git rev-parse --short=12 HEAD)); tag the release commit, or check it out"
elif [ -n "$(git status --porcelain 2>/dev/null)" ]; then
    bad tag "the tree has changes git reports; an image built from it names $TAG's commit and carries other files"
else
    ok tag "$TAG is HEAD, $(git rev-parse --short=12 HEAD), and the tree is clean"
fi

# os-release
vid=$(sed -n 's/^VERSION_ID="\{0,1\}\([^"]*\)"\{0,1\}$/\1/p' fs/etc/os-release 2>/dev/null)
bvid=""
[ ! -f "$BUILD/fs/etc/os-release" ] ||
    bvid=$(sed -n 's/^VERSION_ID="\{0,1\}\([^"]*\)"\{0,1\}$/\1/p' "$BUILD/fs/etc/os-release")
if [ "$vid" != "${TAG#v}" ]; then
    bad os-release "fs/etc/os-release says VERSION_ID=${vid:-(none)}, not ${TAG#v}"
elif [ ! -f "$BUILD/fs/etc/os-release" ]; then
    bad os-release "no $BUILD/fs/etc/os-release: nothing is built"
elif [ "$bvid" != "${TAG#v}" ]; then
    bad os-release "the built tree says VERSION_ID=${bvid:-(none)}; run 10_bootstrap:000_file_system.sh again"
else
    ok os-release "VERSION_ID=$vid, in the tree and the build"
fi

# RELEASE
if [ ! -f ports/RELEASE ]; then
    bad RELEASE "no ports/RELEASE: the release would carry no notes"
elif [ "$(stat -c %s ports/RELEASE)" -gt 16384 ]; then
    bad RELEASE "ports/RELEASE is $(stat -c %s ports/RELEASE) bytes; \`kdos update notes\` reads 16384"
else
    ok RELEASE "$(stat -c %s ports/RELEASE) bytes"
fi

# etc
miss=""
for t in $(git tag --merged HEAD --list 'v[0-9]*'); do
    [ "$t" != "$TAG" ] || continue
    git cat-file -e "$t:src/system/kdos-tools/image.c" 2>/dev/null || continue
    ! git cat-file -e "$t:script/phases/70_image/108_etc_pristine.sh" 2>/dev/null || continue
    [ -f "fs/usr/share/kdos/etc-pristine/$t" ] && [ -f "script/etc-measured/$t" ] ||
        miss="$miss $t"
done
if [ -n "$miss" ]; then
    bad etc "no /etc list for$miss: script/etc-pristine.sh --measure <tag> <its image's root> > script/etc-measured/<tag>, then script/etc-pristine.sh <tag> > fs/usr/share/kdos/etc-pristine/<tag>"
elif ! out=$(script/etc-pristine.sh --check 2>&1); then
    bad etc "$(head -n1 <<< "$out")"
else
    ok etc "$out"
fi

# binhost
BH=$BUILD/binhost DB=$BUILD/fs/var/lib/kpkg/db
if [ ! -f "$BH/$REL_INDEX_FILE" ]; then
    bad binhost "no $BH/$REL_INDEX_FILE: build with KDOS_MAKE_BINHOST=1"
elif ! src_kpkg_ensure; then
    bad binhost "cannot build kpkg to hash the recipes"
else
    H=$(mktemp "${TMPDIR:-/tmp}/kdos-relcheck.XXXXXX") || exit 2
    if ! rel_commit_hashes "$ROOT" HEAD "$KPKG" "$H"; then
        bad binhost "cannot hash every recipe at HEAD"
    elif out=$(rel_binhost_gate "$BH" "$DB" "$H"); then
        ok binhost "every one of the $(wc -l < "$H") ports, as build/fs installed it"
    else
        bad binhost "$(grep -c . <<< "$out") problems; the first:"
        head -n 20 <<< "$out" | sed 's/^/                       /'
    fi
    rm -f "$H"
fi

# image
IM=$BUILD/release/$TAG/image
iv=""
[ ! -f "$IM/$REL_INDEX_FILE" ] || iv=$(awk '/^version / { print $2; exit }' "$IM/$REL_INDEX_FILE")
if [ ! -f "$IM/$REL_INDEX_FILE" ]; then
    bad image "no $IM/$REL_INDEX_FILE: make release-image TAG=$TAG"
elif [ "$iv" != "$TAG" ]; then
    bad image "the slot image in $IM is version ${iv:-(none)}, not $TAG"
elif ! rel_entries "$IM/$REL_INDEX_FILE" | awk '$5 ~ /^image\// { n++ } END { exit !n }'; then
    bad image "$IM/$REL_INDEX_FILE names no image/ file"
else
    ok image "version $TAG, $(rel_entries "$IM/$REL_INDEX_FILE" | wc -l) files"
fi

# keys
missing=""
for k in keys/kdos-release.key keys/kdos-release.pub binhost-key/kdos-binhost.key binhost-key/kdos-binhost.pub; do
    [ -s "$BUILD/$k" ] || missing="$missing build/$k"
done
if [ -n "$missing" ]; then
    bad keys "missing:$missing"
else
    ok keys "the release and binhost key pairs are there"
fi

# secdb
gen=$(sed -n 's/^# generated \([0-9-]\{10\}\) .*/\1/p;3q' src/system/kdos-tools/secdb/secdb.txt 2>/dev/null)
if [ -z "$gen" ] || ! gs=$(date -u -d "$gen" +%s 2>/dev/null); then
    bad secdb "src/system/kdos-tools/secdb/secdb.txt names no generation date"
else
    age=$(( ($(date -u +%s) - gs) / 86400 ))
    if [ "$age" -ge "$SECDB_DAYS" ]; then
        bad secdb "generated $gen, $age days ago; run secdb/vendor.py and commit it (limit $SECDB_DAYS)"
    else
        ok secdb "generated $gen, $age days ago"
    fi
fi

# ISO
ISO=$BUILD/iso-build/kdos.iso
if [ ! -f "$ISO" ]; then
    bad ISO "no $ISO"
elif [ "$(stat -L -c %s "$ISO")" -gt "$ISO_MAX" ]; then
    bad ISO "$(stat -L -c %s "$ISO") bytes, over KDOS_ISO_MAX ($ISO_MAX)"
else
    ok ISO "$(stat -L -c %s "$ISO") bytes, within $ISO_MAX"
fi

# record
REC=$BUILD/image-upper/var/lib/kdos/image/MANIFEST
IMG=$BUILD/release/$TAG/image/kdos-image.manifest
if [ ! -f "$IMG" ]; then
    bad record "no $IMG: make release-image TAG=$TAG, then 70_image's 110_iso.sh again"
elif ! cmp -s "$IMG" "$REC" || ! cmp -s "$IMG.sig" "$REC.sig"; then
    bad record "the ISO's /var/lib/kdos/image/MANIFEST is not the manifest of $IMG: run 70_image's 110_iso.sh again"
elif [ -f "$ISO" ] && [ "$REC" -nt "$ISO" ]; then
    bad record "$ISO is older than its image record: run 70_image's 110_iso.sh again"
else
    ok record "the ISO records slot image $TAG's signed manifest"
fi

# update
lanes_missing=""
for l in tree binhost image; do
    [ -d "$CAND/$l" ] || lanes_missing="$lanes_missing $l/"
done
if [ ! -f testing/updatecompat.sh ]; then
    bad update "testing/updatecompat.sh is not in the tree: the v0.2 client has not been run against this candidate"
elif [ -n "$lanes_missing" ]; then
    bad update "$CAND lacks$lanes_missing: testing/rclanes.sh $CAND writes the candidate the v0.2 client is run against"
elif ! bash testing/updatecompat.sh "$CAND" > "${TMPDIR:-/tmp}/kdos-relcheck-update.$$" 2>&1; then
    bad update "testing/updatecompat.sh $CAND failed:"
    tail -n 20 "${TMPDIR:-/tmp}/kdos-relcheck-update.$$" | sed 's/^/                       /'
else
    ok update "testing/updatecompat.sh takes $CAND"
fi
rm -f "${TMPDIR:-/tmp}/kdos-relcheck-update.$$"

if [ "$NFAIL" -gt 0 ]; then
    echo "==> $NFAIL items failed; $TAG is not ready to release"
    exit 1
fi
echo "==> $TAG is ready: make release TAG=$TAG"
