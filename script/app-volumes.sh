#!/bin/bash

# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   script/app-volumes.sh — a binhost as volumes a FAT stick can hold
# ---------------------------------
#
#   script/app-volumes.sh <binhost dir> <output dir> [<ports/core>]
#
# Writes every file of the binhost into plain tar archives,
#
#   kdos-apps-<version>-<NN>-of-<MM>.tar
#
# each at most KDOS_VOLUME_MAX bytes: 2,040 MiB unless set, under GitHub's
# 2 GiB for one release asset and FAT32's 4 GiB for one file, and 140 MiB over
# the largest package 70_image/010_binhost.sh accepts. A person copies them
# to a stick as they are, and `kdos update`, Discover and the installer read
# the packages out of them (src/system/kdos-tools/medium.c), with nothing
# joined, unpacked or mounted.
#
# EACH VOLUME STANDS ALONE. It opens with the build's own signed
# kdos-update.idx, which names every file of the binhost and its SHA-256, then
# PACKAGES, the catalogue, the licence notice and kdos-apps.list, which says
# which volume holds which file; whole packages follow, each beside its
# signature. One volume lost costs its own packages and no other's.
#
# THE GAMES COME LAST, IN VOLUMES OF THEIR OWN: a port on a shelf named
# games-* never shares a volume with any other, so a stick without games
# leaves the last volumes out. Within a class the largest package goes first,
# into the first volume with room.
#
# THE INDEX IS THE BUILD'S, NEVER THE PUBLISHED ONE, and every file is hashed
# against it before a volume is written (offline_binhost_check). The same
# binhost gives the same bytes: sorted names, one time, one owner. The output
# directory must hold no volume of the version: a set of another count beside
# this one would leave a person not knowing which to copy.

set -e
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck source=script/lib/offline.sh
. "$HERE/script/lib/offline.sh"

die() { echo "app-volumes: $*" >&2; exit 1; }
[ $# -ge 2 ] && [ $# -le 3 ] || { echo "usage: script/app-volumes.sh <binhost dir> <output dir> [<ports/core>]" >&2; exit 2; }
BH=$(cd "$1" && pwd) || exit 1
OUT=$2
CORE=${3:-$HERE/ports/core}
MAX=${KDOS_VOLUME_MAX:-2139095040}
case $MAX in ''|*[!0-9]*|0*) die "KDOS_VOLUME_MAX=$MAX is not a positive number of bytes" ;; esac
IDX=$BH/kdos-update.idx

echo "==> checking the files of $BH against its index"
offline_binhost_check "$BH" || die "$BH cannot go on a medium"
version=$(offline_version "$IDX")
[[ $version =~ ^[A-Za-z0-9_+~][A-Za-z0-9._+~-]{0,39}$ ]] || die "$IDX: '$version' cannot name a release"
[ -d "$CORE" ] || die "no recipe shelves at $CORE"
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
base=kdos-apps-$version
for f in "$OUT/$base"-[0-9][0-9]-of-[0-9][0-9].tar; do
    [ ! -e "$f" ] || die "$OUT already holds volumes of $version (${f##*/})"
done

T=$(mktemp -d "${TMPDIR:-/tmp}/app-volumes.XXXXXX")
trap 'rm -rf "${T:?}"' EXIT

# What every volume opens with.
offline_notice "$version" "$HERE/ports/noncommercial" > "$T/LICENCES.txt"
{
    printf 'kdos-update.idx\nkdos-update.idx.sig\n'
    awk 'NF == 5 && !/^#/ && $4 !~ /\.(tar\.xz|kdelta)(\.sig)?$/ { print $4 }' "$IDX"
} > "$T/common"

# The ports on a games shelf, and the port of each package file.
find "$CORE" -mindepth 3 -maxdepth 3 -name kpkgbuild -path '*/games-*/*' -printf '%h\n' |
    sed 's|.*/||' | LC_ALL=C sort > "$T/games"
awk '/^P:/ { p = substr($0, 3) } /^F:/ { print substr($0, 3), p }' "$BH/PACKAGES" > "$T/files"

# "<class> <bytes in the archive> <package file>" for each package with its
# signature, class 1 for a game: a member is a header and its bytes, both in
# whole 512-byte blocks.
awk -v games="$T/games" -v files="$T/files" '
    BEGIN {
        while ((getline g < games) > 0) isgame[g] = 1
        while ((getline l < files) > 0) { split(l, w, " "); port[w[1]] = w[2] }
    }
    /^#/ || NF != 5 || $4 !~ /\.(tar\.xz|kdelta)(\.sig)?$/ { next }
    { u = $4; sub(/\.sig$/, "", u); size[u] += 512 + int(($2 + 511) / 512) * 512
      if (u == $4) own[u] = 1 }
    END { for (u in size) {
        if (!own[u]) { print "app-volumes: " u ".sig has no package" > "/dev/stderr"; exit 1 }
        printf "%d %d %s\n", (port[u] in isgame), size[u], u } }' "$IDX" > "$T/raw" || exit 1
LC_ALL=C sort -k1,1n -k2,2nr -k3,3 "$T/raw" > "$T/units"
[ -s "$T/units" ] || die "$IDX names no package"

# The room of what every volume opens with, the list at its full length and
# the archive's own end.
blocks() { echo $(( 512 + ($1 + 511) / 512 * 512 )); }
common=10240
while IFS= read -r f; do
    common=$(( common + $(blocks "$(stat -c %s "$BH/$f")") ))
done < "$T/common"
common=$(( common + $(blocks "$(stat -c %s "$T/LICENCES.txt")") ))
common=$(( common + $(blocks "$(awk '{ n += length($3) * 2 + 12 } END { print n }' "$T/units")") ))

# "<volume> <class> <package file>", first fit within a class.
awk -v max="$MAX" -v common="$common" '
    NR == 1 || $1 != class { first = n + 1; class = $1 }
    { for (v = first; v <= n && used[v] + $2 > max; v++) ;
      if (v > n) { n = v; used[v] = common }
      if (used[v] + $2 > max) { print "app-volumes: " $3 " does not fit in one volume of " max " bytes" > "/dev/stderr"; exit 1 }
      used[v] += $2; printf "%02d %s %s\n", v, $1, $3 }
    END { if (n > 99) { print "app-volumes: " n " volumes; a set has at most 99" > "/dev/stderr"; exit 1 } }
' "$T/units" > "$T/plan" || exit 1
n=$(awk '$1 + 0 > n { n = $1 + 0 } END { print n }' "$T/plan")
awk -v plan="$T/plan" '
    BEGIN { while ((getline l < plan) > 0) { split(l, w, " "); vol[w[3]] = w[1] } }
    /^#/ || NF != 5 { next }
    { u = $4; sub(/\.sig$/, "", u); if (u in vol) print vol[u], $4 }' "$IDX" |
    LC_ALL=C sort > "$T/kdos-apps.list"

for i in $(seq 1 "$n"); do
    nn=$(printf '%02d' "$i")
    vol=$(printf '%s-%02d-of-%02d.tar' "$base" "$i" "$n")
    awk -v v="$nn" '$1 == v { print $2 }' "$T/kdos-apps.list" > "$T/members"
    tar --format=ustar --owner=0 --group=0 --numeric-owner --mode=0644 --mtime=@0 \
        --no-recursion -cf "$OUT/$vol.part" \
        -C "$BH" -T "$T/common" -C "$T" LICENCES.txt kdos-apps.list -C "$BH" -T "$T/members" ||
        die "cannot write $OUT/$vol"
    size=$(stat -c %s "$OUT/$vol.part")
    [ "$size" -le "$MAX" ] || die "$vol came to $size bytes, over $MAX"
    mv "$OUT/$vol.part" "$OUT/$vol"
    printf '  volume   %s  %s bytes, %s\n' "$vol" "$size" \
        "$(awk -v v="$nn" '$1 == v { n++; g = $2 } END { print n " packages" (g ? ", games" : "") }' "$T/plan")"
done
echo "==> $n volumes in $OUT, version $version"
