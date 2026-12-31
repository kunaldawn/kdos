#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/volumetest.sh — application volumes, written and installed from
# ---------------------------------
#
#   testing/volumetest.sh <directory with kdos-tools and kdos-kpkg>
#
# Run by testing/selftest.sh over the binaries it built. A binhost of four
# packages, one of them on a games shelf, is written into volumes by
# script/app-volumes.sh, laid on a stick a fixture mount table names, and
# asked for through `kdos update`. The set must be complete, reproducible and
# under its limit, a machine must take packages out of it, and an altered
# volume must install nothing.
#
# The fetches need root, so they run in a user namespace; one with a network
# namespace of its own is the machine with no network. Where neither can be
# made those cases are named as skipped. Every install goes into the fixture's
# own root: run as real root, one without --root would write to this machine.

set -e
cd "$(dirname "$0")/.."
BIN=$(cd "${1:?usage: testing/volumetest.sh <directory with kdos-tools and kdos-kpkg>}" && pwd)
. ports/releaselib.sh
. script/lib/offline.sh

T=$(mktemp -d "${TMPDIR:-/tmp}/volumetest.XXXXXX")
trap 'rm -rf "${T:?}"' EXIT
fail() { echo "  $1"; [ -z "$2" ] || cat "$2"; exit 1; }

mkdir -p "$T/bin" "$T/bh" "$T/keys" "$T/work" "$T/ports"
ln -s "$BIN/kdos-tools" "$T/bin/kdos"
ln -s "$BIN/kdos-kpkg" "$T/bin/kpkg"
ln -s "$BIN/kdos-kpkg" "$T/bin/kpkgbuild"
export SOURCE_DATE_EPOCH=1735689600 KPKG_CONF=/nonexistent
kpkg() { PORT_REPO="$T/repo" PKGDB_DIR=/dev/null KPKG_KEYRING="$T/keys" "$T/bin/kpkg" "$@"; }

# Four ports: two of a size, one small, one on a games shelf. The payload is
# random so that no package compresses away.
mkdir -p "$T/repo" "$T/core/util" "$T/core/games-arcade"
for p in alpha:300:util beta:290:util delta:20:util game:200:games-arcade; do
    IFS=: read -r name kib shelf <<< "$p"
    mkdir -p "$T/repo/$name" "$T/core/$shelf/$name"
    head -c "${kib}K" /dev/urandom > "$T/$name.bin"
    printf 'name        = %s\nversion     = 1.0\nrelease     = 1\ndescription = a fixture\nhomepage    = https://example.invalid/\n' \
        "$name" > "$T/repo/$name/kpkgbuild"
    printf 'install -Dm644 "%s" "$PKG/usr/share/%s/data"\n' "$T/$name.bin" "$name" > "$T/repo/$name/build.sh"
    cp "$T/repo/$name/kpkgbuild" "$T/core/$shelf/$name/"
    ( cd "$T/repo/$name" && PORT_REPO="$T/repo" WORK_DIR="$T/work" PACKAGE_DIR="$T/bh" \
        PKGDB_DIR=/dev/null "$T/bin/kpkgbuild" ) > "$T/log" 2>&1 || fail "$name did not build:" "$T/log"
done
( cd "$T" && kpkg keygen builder && kpkg keygen stranger ) > /dev/null 2>&1
cp "$T/builder.pub" "$T/keys/"
kpkg index "$T/bh" --sign "$T/builder.key" > "$T/log" 2>&1 || fail "the fixture was not indexed:" "$T/log"
index() {  # <dir> <key> <version> [release of each entry]
    local f n
    for f in "$1"/*; do
        n=${f##*/}
        case $n in kdos-update.idx*) continue ;; esac
        rel_entry "$1" "$n" "binhost/$n"
    done | sed "s/^\([^ ]* [^ ]*\) -/\1 ${4:--}/" | rel_write "$1/kdos-update.idx" "$3"
    kpkg sign "$1/kdos-update.idx" "$2" > /dev/null 2>&1
}
index "$T/bh" "$T/builder.key" v9.9

# ── the writer ─────────────────────────────────────────────────────────────
vol() { KDOS_VOLUME_MAX=${MAX:-600000} script/app-volumes.sh "$1" "$2" "$T/core" > "$T/log" 2>&1; }
vol "$T/bh" "$T/set" || fail "the volumes were not written:" "$T/log"
[ "$(cd "$T/set" && echo *)" = "kdos-apps-v9.9-01-of-03.tar kdos-apps-v9.9-02-of-03.tar kdos-apps-v9.9-03-of-03.tar" ] ||
    fail "300, 290, 20 and 200 KiB under 600,000 bytes gave: $(ls "$T/set" | tr '\n' ' ')" "$T/log"
for v in "$T/set"/*.tar; do
    [ "$(stat -c %s "$v")" -le 600000 ] || fail "${v##*/} is over the limit"
    tar -tf "$v" > "$T/members"
    [ "$(head -2 "$T/members" | tr '\n' ' ')" = "kdos-update.idx kdos-update.idx.sig " ] ||
        fail "${v##*/} does not open with the signed index:" "$T/members"
    for f in PACKAGES PACKAGES.sig LICENCES.txt kdos-apps.list; do
        grep -qxF "$f" "$T/members" || fail "${v##*/} has no $f:" "$T/members"
    done
    tar -xOf "$v" kdos-update.idx | cmp -s - "$T/bh/kdos-update.idx" ||
        fail "${v##*/} carries another index than the build's"
    grep '\.tar\.xz$' "$T/members" > "$T/pk" || :
    while read -r f; do
        grep -qxF "$f.sig" "$T/members" || fail "$f is in ${v##*/} without its signature"
    done < "$T/pk"
done
[ "$(tar -tf "$T/set/kdos-apps-v9.9-03-of-03.tar" | grep '\.tar\.xz$')" = game-1.0-1.tar.xz ] ||
    fail "the last volume is not the game's alone"
[ "$(for v in "$T/set"/*.tar; do tar -tf "$v"; done | grep -c '\.tar\.xz$')" = 4 ] ||
    fail "the set does not hold each package once"
tar -xOf "$T/set/kdos-apps-v9.9-01-of-03.tar" LICENCES.txt > "$T/lic"
while read -r p _; do
    case $p in ''|'#'*) continue ;; esac
    grep -q "^- $p: ." "$T/lic" || fail "the licence notice does not name $p:" "$T/lic"
done < ports/noncommercial
vol "$T/bh" "$T/set2" && diff -r "$T/set" "$T/set2" > /dev/null || fail "the same binhost gave other bytes"
rc=0; vol "$T/bh" "$T/set2" || rc=$?
[ "$rc" = 1 ] && grep -q 'already holds volumes of v9.9' "$T/log" || fail "a second set was written beside the first ($rc)" "$T/log"
rc=0; MAX=250000 vol "$T/bh" "$T/small" || rc=$?
[ "$rc" = 1 ] && grep -q 'does not fit in one volume' "$T/log" || fail "a package over the limit was accepted ($rc)" "$T/log"
cp -r "$T/bh" "$T/bad"
printf x >> "$T/bad/beta-1.0-1.tar.xz"
rc=0; vol "$T/bad" "$T/badset" || rc=$?
[ "$rc" = 1 ] && grep -q 'does not hold the files its index names' "$T/log" || fail "a changed package was packed ($rc)" "$T/log"
rm -rf "$T/bad"; cp -r "$T/bh" "$T/bad"
index "$T/bad" "$T/builder.key" v9.9 binhost-v9.9-01
rc=0; vol "$T/bad" "$T/badset" || rc=$?
[ "$rc" = 1 ] && grep -q 'is in the release binhost-v9.9-01, not beside the index' "$T/log" ||
    fail "a published index was packed ($rc)" "$T/log"
echo "  the writer: whole packages with their signatures, the game apart, the same bytes twice, every bad binhost refused"

# What ports/publish --volumes accepts for a release: its own checks, with the
# recipe shelves of the fixture for the commit's.
awk '/^human\(\) \{/,/^\}/ { print } /^medium_index_check\(\) \{/,/^\}/ { print }
     /^volumes_check\(\) \{/,/^\}/ { print }' ports/publish > "$T/pub.sh"
relcheck() {  # <dir> <tag>: publish's failures in $T/out, and its answer
    (
        . "$T/pub.sh"
        RC=0 TMP=$T/pub LANES=(binhost) bhdir=$T/bh REL_INDEX_FILE=kdos-update.idx
        REPO_ROOT=$T ISO_ASSET_MAX=600001
        fail() { echo "$*"; RC=1; }
        git() { printf 'ports/core/games-arcade/game/kpkgbuild\nports/core/util/beta/kpkgbuild\n'; }
        mkdir -p "$TMP"
        volumes_check "$1" "$2" HEAD
        echo "games:$vols_games volumes:${#VOLS[@]}"
        exit "$RC"
    ) > "$T/out" 2>&1
}
refused() {  # <reason>: the set in $T/rel is not one to publish
    if relcheck "$T/rel" v9.9; then fail "publish took a set although: $1"; fi
    grep -q "$1" "$T/out" || fail "publish refused, but not for '$1':" "$T/out"
    rm -rf "${T:?}/rel"; cp -r "$T/set" "$T/rel"
}
relcheck "$T/set" v9.9 && grep -qxF 'games:kdos-apps-v9.9-03-of-03.tar volumes:3' "$T/out" ||
    fail "publish refused the set, or misplaced its games:" "$T/out"
cp -r "$T/set" "$T/rel"
rm "$T/rel/kdos-apps-v9.9-02-of-03.tar"; refused 'holds 2 volumes of v9.9'
rm "$T/rel"/*; refused 'no kdos-apps-v9.9-NN-of-MM.tar'
cp "$T/rel/kdos-apps-v9.9-01-of-03.tar" "$T/rel/kdos-apps-v9.9-02-of-03.tar"; refused 'do not hold each package their index names once'
printf x | dd of="$T/rel/kdos-apps-v9.9-03-of-03.tar" bs=1 seek=100000 conv=notrunc 2> /dev/null; refused 'do not hold each package their index names once'
head -c 1024 /dev/zero >> "$T/rel/kdos-apps-v9.9-01-of-03.tar"
truncate -s 600002 "$T/rel/kdos-apps-v9.9-01-of-03.tar"; refused 'one release asset holds less than'
mv "$T/bh/kdos-update.idx" "$T/idx.own"; sed 's/^version .*/version v9.8/' "$T/idx.own" > "$T/bh/kdos-update.idx"
refused 'the binhost this release publishes'
mv "$T/idx.own" "$T/bh/kdos-update.idx"
rm -rf "${T:?}/rel"
echo "  publish takes the whole set of the tag's own binhost and refuses one missing, repeated, altered, too large or another build's"

# ── the reader ─────────────────────────────────────────────────────────────
mkdir -p "$T/sys/etc/kdos" "$T/sys/var/lib/kdos" "$T/sys/proc" "$T/sys/run/media/kdos/MY STICK/kdos-apps"
printf 'VERSION="v9.9"\n' > "$T/sys/etc/kdos-release"
STICK="$T/sys/run/media/kdos/MY STICK/kdos-apps"
printf '/dev/sda2 / ext4 rw 0 0\n/dev/sdb1 /run/media/kdos/MY\\040STICK vfat rw 0 0\n' > "$T/sys/proc/mounts"
cp "$T/set"/*.tar "$STICK/"

# What the machine chooses. find.c is km_find() alone, with the route given.
${CC:-cc} -std=gnu11 -D_GNU_SOURCE -Isrc/libs/libkbase -Isrc/system/kdos-tools -o "$T/find" \
    testing/fixtures/medium/find.c src/system/kdos-tools/medium.c src/libs/libkbase/*.c
finds() {  # <version> <online> <answer> <what>
    [ "$("$T/find" "$T/sys" "$1" "$2")" = "$3" ] || fail "$4: $("$T/find" "$T/sys" "$1" "$2")"
}
finds v9.9 1 "stick $STICK/kdos-apps-v9.9" "a whole set was not found on a machine with a network"
finds v9.8 0 "none " "volumes of another release were taken"
rm "$STICK/kdos-apps-v9.9-03-of-03.tar"
finds v9.9 0 "stick $STICK/kdos-apps-v9.9" "a set without its games was not taken with no network"
finds v9.9 1 "none " "a set without its games was taken where the network has every package"
mv "$T/sys/proc/mounts" "$T/mounts"
printf 'srv:/x /run/media/kdos/MY\\040STICK nfs4 rw 0 0\n' > "$T/sys/proc/mounts"
finds v9.9 0 "none " "a network mount was read"
sed 's|/run/media|/home|' "$T/mounts" > "$T/sys/proc/mounts"
finds v9.9 0 "none " "a mount outside the stick directories was read"
mv "$T/mounts" "$T/sys/proc/mounts"
mkdir -p "$T/sys/mnt/iso/sources" && cp -r "$T/bh" "$T/sys/mnt/iso/sources/binhost"
finds v9.9 1 "boot $T/sys/mnt/iso/sources/binhost" "the boot medium does not come before a stick"
rm -rf "${T:?}/sys/mnt"
mkdir -p "$T/sys/media/iso/sources" && cp -r "$T/bh" "$T/sys/media/iso/sources/binhost"
printf '/dev/loop7 /media/iso iso9660 ro 0 0\n' > "$T/sys/proc/mounts"
finds v9.9 1 "stick $T/sys/media/iso/sources/binhost" "an offline ISO mounted on an installed machine was not found"
rm -rf "${T:?}/sys/media"
printf '/dev/sdb1 /run/media/kdos/MY\\040STICK vfat rw 0 0\n' > "$T/sys/proc/mounts"
echo "  the boot medium first, then a mounted disk; a set without its games only with no network"

if grep -qs '^binhost' /etc/kdos/update.conf; then
    echo "  (this host's update.conf names a binhost: the reader is not exercised)"
    exit 0
fi
noroute() { ! awk 'NR > 1 && $2 == "00000000" && $1 != "lo" { r = 1 } END { exit !r }' /proc/net/route; }
if [ "$(id -u)" = 0 ] && noroute; then NONET="env"
elif unshare -rn true 2>/dev/null; then NONET="unshare -rn env"
else
    echo "  (neither root with no network nor user namespaces here: the reader is not exercised)"
    exit 0
fi
printf 'kdos-tree 1\ncommit 29d742c14cc8aef873af7f1f28e267d6318facc2\ntime 1761600000\nversion v9.9\n' > "$T/TREE"
mkdir -p "$T/repo.d" && mv "$T/repo" "$T/repo.d/core" && ln -s repo.d/core "$T/repo" && mv "$T/TREE" "$T/repo.d/TREE"
# kdos update as root on a machine with no network.
off() {
    local v=$1
    shift
    [ "$v" != install ] || set -- --root "$T/sys" "$@"
    $NONET PORT_REPO="$T/repo.d/core" KPKG_KEYRING="$T/keys" \
        KDOS_UPDATE_STATE="$T/state" KDOS_UPDATE_CACHE="$T/cache" KDOS_UPDATE_SYSROOT="$T/sys" \
        KDOS_UPDATE_TREE="$T/nowhere" "$T/bin/kdos" update "$v" "$@" > "$T/out" 2>&1
}
fresh() {
    rm -rf "${T:?}/cache" "$T/state" "$T/sys/usr" "$T/sys/var/lib/kpkg"
    mkdir -p "$T/cache" "$T/sys/var/lib/kpkg/db"
}
nothing() { [ -z "$(find "$T/cache" -name '*.tar.xz' 2>/dev/null)" ] && [ ! -e "$T/sys/usr/share" ]; }
installed() { cmp -s "$T/$1.bin" "$T/sys/usr/share/$1/data"; }

fresh
cp "$T/set"/*.tar "$STICK/"
rc=0; off fetch --binhost-only || rc=$?
[ "$rc" = 0 ] && grep -qxF "file://$STICK/kdos-apps-v9.9" "$T/cache/ORIGIN" && cmp -s "$T/bh/PACKAGES" "$T/cache/PACKAGES" ||
    fail "the index was not taken from the volumes on the stick (exit $rc):" "$T/out"
rc=0; off install --dry-run game || rc=$?
[ "$rc" = 0 ] && grep -qE '^game prebuilt game-1\.0-1\.tar\.xz ' "$T/out" ||
    fail "a game in the last volume was not planned (exit $rc):" "$T/out"
echo "  a stick with volumes in kdos-apps/ is the release's binhost, its name holding a space"

# Volumes left out: their packages are refused by the volume to bring, the
# others install.
rm "$STICK/kdos-apps-v9.9-03-of-03.tar"
fresh; off fetch --binhost-only || fail "an incomplete set gave no index:" "$T/out"
rc=0; off install --prebuilt game || rc=$?
[ "$rc" != 0 ] && nothing && grep -q 'is in kdos-apps-v9.9-03-of-03.tar, which is not beside the other volumes' "$T/out" ||
    fail "a package of a volume left out did not name it (exit $rc):" "$T/out"
rc=0; off install --prebuilt delta || rc=$?
[ "$rc" = 0 ] && installed delta || fail "delta was not installed from its volume (exit $rc):" "$T/out"
echo "  a missing volume is named; the packages of the others install"

# NOTHING IS TRUSTED BEFORE THE SIGNATURE. Each altered set installs nothing.
tamper() {  # <what> <the reason to be given>: runs against $STICK as it is now
    rc=0; fresh; off fetch --binhost-only && off install --prebuilt beta || rc=$?
    [ "$rc" != 0 ] && nothing || fail "$1 was taken (exit $rc):" "$T/out"
    grep -q "$2" "$T/out" || fail "$1 was refused, but not for that:" "$T/out"
    rm -f "$STICK"/*; cp "$T/set"/*.tar "$STICK/"
}
rm -f "$STICK"/*; cp "$T/set"/*.tar "$STICK/"
# One byte in the middle of beta's own package.
python3 -I - "$STICK" <<'PYEOF'
import glob, sys, tarfile
for v in sorted(glob.glob(sys.argv[1] + '/*.tar')):
    with tarfile.open(v) as t:
        m = [x for x in t.getmembers() if x.name == 'beta-1.0-1.tar.xz']
    if m:
        with open(v, 'r+b') as f:
            f.seek(m[0].offset_data + m[0].size // 2)
            b = f.read(1)
            f.seek(-1, 1)
            f.write(bytes([b[0] ^ 1]))
PYEOF
tamper "a volume with one byte of a package changed" "beta-1.0-1.tar.xz does not match the signed release index"
cp -r "$T/bh" "$T/forged"
cp "$T/forged/alpha-1.0-1.tar.xz" "$T/forged/beta-1.0-1.tar.xz"
index "$T/forged" "$T/stranger.key" v9.9
rm -f "$STICK"/*; vol "$T/forged" "$STICK"
tamper "a set whose index a stranger signed" "signature does not verify"
index "$T/forged" "$T/builder.key" v9.9
sed -i 's/ alpha-1/ beta-1/' "$T/forged/kdos-update.idx"
mkdir "$T/fx"
for v in "$STICK"/*.tar; do
    rm -rf "${T:?}/fx"; mkdir "$T/fx"; tar -xf "$v" -C "$T/fx"
    cp "$T/forged/kdos-update.idx" "$T/fx/"
    tar --format=ustar -cf "$v" -C "$T/fx" kdos-update.idx kdos-update.idx.sig PACKAGES PACKAGES.sig $(cd "$T/fx" && ls | grep '^[a-z].*xz')
done
tamper "a set whose index was edited under its signature" "signature does not verify"
for v in "$STICK"/*.tar; do truncate -s 300000 "$v"; done
tamper "a set cut short" "is not whole in the volumes .*copy them again"
for v in "$STICK"/*.tar; do rm -f "$v"; ln -s "$T/set/${v##*/}" "$v"; done
tamper "a set of links" "no binhost is published at"
rc=0; fresh; off fetch --binhost-only && off install --prebuilt beta || rc=$?
[ "$rc" = 0 ] && installed beta || fail "the good set gives no beta, so the refusals above prove nothing:" "$T/out"
echo "  a changed package, a strange key, an edited index, a cut volume and a link each install nothing"

# The stick pulled out after the fetch, then put back.
fresh; off fetch --binhost-only
mkdir "$T/pocket"; mv "$STICK"/*.tar "$T/pocket/"
rc=0; off install --prebuilt beta || rc=$?
[ "$rc" != 0 ] && nothing || fail "beta installed with no stick (exit $rc)" "$T/out"
grep -q 'put the stick back' "$T/out" || fail "a stick that is gone is not said:" "$T/out"
mv "$T/pocket"/*.tar "$STICK/"
off install --prebuilt beta && installed beta || fail "beta did not come once the stick was back:" "$T/out"
# An index from a server, no network now, and the stick in: the stick's.
fresh; off fetch --binhost-only; echo "https://example.invalid/v9.9" > "$T/cache/ORIGIN"
off install --prebuilt beta && installed beta && grep -qxF "file://$STICK/kdos-apps-v9.9" "$T/cache/ORIGIN" ||
    fail "a machine with a server's index and no network did not turn to the stick:" "$T/out"
echo "  a stick that is gone is said to be, and one put in later is used without a fetch"

# The installer's order: the index fetched in the live session, the packages
# installed into another root, which holds neither the stick nor its mount.
fresh; rm -rf "${T:?}/target"; mkdir -p "$T/target/var/lib/kpkg/db"
off fetch --binhost-only
rc=0; $NONET PORT_REPO="$T/repo.d/core" KPKG_KEYRING="$T/keys" KDOS_UPDATE_STATE="$T/state" \
    KDOS_UPDATE_CACHE="$T/cache" KDOS_UPDATE_SYSROOT="$T/sys" KDOS_UPDATE_TREE="$T/nowhere" \
    "$T/bin/kdos" update install --prebuilt --root "$T/target" game > "$T/out" 2>&1 || rc=$?
[ "$rc" = 0 ] && cmp -s "$T/game.bin" "$T/target/usr/share/game/data" && [ ! -e "$T/sys/usr/share/game" ] ||
    fail "the stick's packages did not install into another root (exit $rc):" "$T/out"
echo "  what the live session fetched from the stick installs into another root"
