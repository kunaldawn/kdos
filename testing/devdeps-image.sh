#!/usr/bin/env bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/devdeps-image.sh — build kdos-devdeps:latest, then run a suite in it
#
#   testing/devdeps-image.sh                     testing/selftest.sh
#   testing/devdeps-image.sh plasmatest [...]    testing/plasmatest.sh [...]
#   testing/devdeps-image.sh -- <command...>     anything else
#
# With no argument it builds the image and runs testing/selftest.sh inside it,
# which is the run where nothing is skipped. `plasmatest` runs the Qt suite,
# which runs nowhere else, and hands it the rest of the line. Anything after
# -- is run as it is. The checkout is mounted at /kdos.
#
# THE IMAGE IS THE KDOS SDK WITH THIS TREE'S PACKAGES OVER IT. The SDK is
# $KDOS_SDK, or the image ports/sdk.idx pins (script/lib/sdk.sh ensure pulls
# it when the engine lacks it). The packages are testing/devdeps's closure
# (script/lib/imageset.py --seeds testing/devdeps --closure), each the file
# whose stanza in a binhost's PACKAGES carries this tree's recipe hash as its
# E:, so Qt, KDE Frameworks, Plasma, discover and plasma-welcome are the
# releases and the patches the tree ships, and kdos-discover, whose plugin
# IID names discover's exact release, configures against them.
#
# THE BINHOSTS ARE $KDOS_DEVDEPS_BINHOST, directories separated by spaces,
# searched in order (default build/binhost, which make build writes with
# KDOS_MAKE_BINHOST=1). A port with no stanza of its recipe's hash in any of
# them stops the run, naming every such port: a package of another recipe
# would put a release the tree does not ship into the image, and a port left
# out fails the suite that needs it with an error about something else. Each
# file is checked against its stanza's C: before it is used; the directory
# is trusted as a build of this machine's, and its PACKAGES.sig is not read.
#
# The files, the closure's recipes (kpkgadd reads `replaces =` from them) and
# the install order are staged in build/devdeps, hard links where the
# filesystem allows, and testing/Dockerfile.devdeps installs them from the
# build context `devdeps` with kpkgadd.
#
# The image is tagged $KDOS_DEVDEPS_IMAGE, kdos-devdeps:latest by default; a
# second checkout building at the same time names its own, or the two take
# the tag from each other between the build and the run.
set -euo pipefail
cd "$(dirname "$0")/.."

die() { echo "devdeps-image: $*" >&2; exit 1; }

ENGINE=${KDOS_ENGINE:-$(script/lib/engine.sh)}
export KDOS_ENGINE=$ENGINE

sdk=${KDOS_SDK:-$(bash script/lib/sdk.sh ref)}
[ -n "$sdk" ] || die "no SDK image: ports/sdk.idx pins none and KDOS_SDK names none (make sdk-load SDK_FILE=<archive>, then KDOS_SDK=<its ref>)"
KDOS_SDK=$sdk bash script/lib/sdk.sh ensure >&2

read -r -a binhosts <<<"${KDOS_DEVDEPS_BINHOST:-build/binhost}"
[ "${#binhosts[@]}" -gt 0 ] || die "KDOS_DEVDEPS_BINHOST names no directory"
for b in "${binhosts[@]}"; do
    [ -f "$b/PACKAGES" ] || die "$b has no PACKAGES: make build with KDOS_MAKE_BINHOST=1 writes build/binhost, or name a binhost of this tree in KDOS_DEVDEPS_BINHOST"
done

image=${KDOS_DEVDEPS_IMAGE:-kdos-devdeps:latest}
ctx=build/devdeps
rm -rf "$ctx"
mkdir -p "$ctx/pkgs" "$ctx/ports"

python3 script/lib/imageset.py --seeds testing/devdeps --closure > "$ctx/closure"

# shellcheck source=ports/srclib.sh
. ports/srclib.sh
# shellcheck source=ports/releaselib.sh
. ports/releaselib.sh
src_kpkg_ensure
rel_tree_hashes . "$KPKG" "$ctx/hashes" || die "could not hash the tree's recipes"

# "<port> <file> <sha256> <binhost>" for each port of the closure, in the
# closure's order, from the first binhost holding a current stanza (no O:)
# of the recipe's hash; "- <port>" for a port none holds.
for b in "${binhosts[@]}"; do
    awk -v RS= -F'\n' -v dir="$b" '{
        p = f = c = e = ""; d = 0
        for (i = 1; i <= NF; i++) {
            k = substr($i, 1, 2); x = substr($i, 3)
            if (k == "P:") p = x; else if (k == "F:") f = x
            else if (k == "C:") c = x; else if (k == "E:") e = x
            else if (k == "O:") d = 1
        }
        if (p != "" && f != "" && c != "" && e != "" && !d) print e, p, f, c, dir
    }' "$b/PACKAGES"
done > "$ctx/stanzas"
awk 'FILENAME == ARGV[1] { h[$2] = $1; next }
     FILENAME == ARGV[2] { k = $1 " " $2; if (!(k in s)) s[k] = $3 " " $4 " " $5; next }
     { k = h[$1] " " $1; if ($1 in h && k in s) print $1, s[k]; else print "-", $1 }' \
    "$ctx/hashes" "$ctx/stanzas" "$ctx/closure" > "$ctx/plan"

missing=$(awk '$1 == "-" { print $2 }' "$ctx/plan")
if [ -n "$missing" ]; then
    echo "devdeps-image: no binhost of ${binhosts[*]} holds this tree's recipe of:" >&2
    printf '    %s\n' $missing >&2
    die "build them (make build BUILD_ARGS=\"--phases <phase> --rebuild <port>\" KDOS_MAKE_BINHOST=1), or add a binhost that holds them to KDOS_DEVDEPS_BINHOST"
fi

: > "$ctx/order"
while read -r port file sha dir; do
    ln -f "$dir/$file" "$ctx/pkgs/$file" 2>/dev/null || cp -f "$dir/$file" "$ctx/pkgs/$file"
    printf '%s  %s\n' "$sha" "pkgs/$file" >> "$ctx/sums"
    printf '%s %s %s\n' "$port" "$file" "$sha" >> "$ctx/order"
    recipe=$(find ports/core src -mindepth 2 -maxdepth 3 -path "*/$port/kpkgbuild" | head -1)
    install -Dm644 "$recipe" "$ctx/ports/$port/kpkgbuild"
done < "$ctx/plan"
(cd "$ctx" && sha256sum -c --quiet sums) || die "a package in $ctx/pkgs is not the file its PACKAGES stanza names"
echo "==> $(wc -l < "$ctx/order") packages of this tree over $sdk"

"$ENGINE" build --build-arg "SDK=$sdk" --build-context "devdeps=$ctx" \
    -f testing/Dockerfile.devdeps -t "$image" testing/

case "${1:-}" in
    "")         set -- bash testing/selftest.sh ;;
    plasmatest) shift; set -- bash testing/plasmatest.sh "$@" ;;
    --)         shift ;;
esac
exec "$ENGINE" run --rm --pull=never -v "$PWD":/kdos -w /kdos "$image" "$@"
