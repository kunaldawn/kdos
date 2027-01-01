# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   ports/releaselib.sh — the release index, written; the binhost, gated
# ---------------------------------
#
# Sourced by script/phases/70_image/010_binhost.sh, ports/publish,
# script/release-check.sh and testing/selftest.sh. Nothing here downloads,
# uploads or signs; it writes and splits the index `kdos update` reads
# (src/system/kdos-tools/relidx.c, which is the reader and documents the
# format), so the producers cannot disagree about it, and it holds the one
# test of whether a binhost is the release's (rel_binhost_gate).
#
#     # kdos-update-index 1
#     version <release>
#     releases <URL release names are joined to>      (published only)
#     <sha256> <size> <release> <asset> <path>
#
# <path> is what a client asks for: `binhost/<file>` for a binhost's files,
# `binhost/swcatalog/xml/kdos-binhost.xml` for its catalogue,
# `image/<file>` for a slot image's. <asset> is FLAT — the path below its
# lane with every `/` written `--` — because a GitHub release holds no
# directories. <release> is `-` for a file beside the index, which is how a
# producer's own directory is laid out, or the GitHub release holding it.
#
# A PUBLISHED BINHOST IS SHARDED. GitHub keeps at most 1,000 assets in one
# release ($SRC_RELEASE_CAP from ports/srclib.sh, or $KDOS_RELEASE_CAP, or
# 1000 here), and a binhost is a package and its sidecar for every port, so
# its files go, sorted by path, into `binhost-<version>-01`, `-02`, … of at
# most that many each. A slot image is a manifest, a few parts and a delta or
# two, and goes into `image-<version>` whole.

REL_INDEX_MARKER='# kdos-update-index 1'
REL_INDEX_FILE=kdos-update.idx
REL_CAP="${SRC_RELEASE_CAP:-${KDOS_RELEASE_CAP:-1000}}"

# rel_asset <path below the lane> — the flat asset name a producer writes
# the file under.
rel_asset() {
    local p=$1
    printf '%s\n' "${p//\//--}"
}

# rel_title <tag> <os-release> — the title of the tag's release: `KDOS <tag>`,
# then ` — <edition>` when the PRETTY_NAME of <os-release> (the tagged
# commit's fs/etc/os-release) names one after an em dash.
rel_title() {
    local tag=$1 pretty edition
    pretty=$(sed -n 's/^PRETTY_NAME="\(.*\)"$/\1/p' "$2")
    case $pretty in
        *" — "*) edition=${pretty#* — } ;;
        *) edition= ;;
    esac
    printf 'KDOS %s%s\n' "$tag" "${edition:+ — $edition}"
}

# rel_titled <name> <tag> — whether <name> titles the tag's own release, with
# or without its edition. A lane's release (`KDOS <tag>: …`) does not.
rel_titled() {
    [ "$1" = "KDOS $2" ] || [[ $1 == "KDOS $2 — "* ]]
}

# rel_gh_name <asset> — the name GitHub will store it as: every character
# outside [A-Za-z0-9._-] becomes `.` and a run of dots becomes one
# (`libsigc++2` is stored as `libsigc.2`). ports/publish records the name
# GitHub returned and only predicts with this; a release it resumes is
# matched by the prediction, so a wrong one counts that release's own
# assets as foreign and stops the run.
rel_gh_name() {
    local a=${1//[!A-Za-z0-9._-]/.}
    while [[ $a == *..* ]]; do a=${a//../.}; done
    printf '%s\n' "$a"
}

# rel_entry <dir> <asset> <path> — one index line for <dir>/<asset> beside
# the index: "<sha256> <size> - <asset> <path>".
rel_entry() {
    local f="$1/$2" sha size
    [ -f "$f" ] || { echo "releaselib: no file $f" >&2; return 1; }
    sha=$(sha256sum "$f" | cut -d' ' -f1) || return 1
    size=$(stat -c %s "$f") || return 1
    printf '%s %s - %s %s\n' "$sha" "$size" "$2" "$3"
}

# rel_write <out> <version> [<releases URL>] — the index from entry lines on
# stdin, sorted by path in C order (the reader refuses any other order) and
# written whole: to <out>.tmp, then renamed.
rel_write() {
    local out=$1 version=$2 releases=${3:-}
    {
        echo "$REL_INDEX_MARKER"
        echo "version $version"
        [ -z "$releases" ] || echo "releases $releases"
        LC_ALL=C sort -k5,5 -u
    } > "$out.tmp" || return 1
    mv -f "$out.tmp" "$out"
}

# rel_entries <index> — its entry lines, header and comments dropped.
rel_entries() {
    awk 'NR == 1 || /^#/ || /^version / || /^releases / || NF == 0 { next } { print }' "$1"
}

# rel_shard <prefix> [<cap>] — entry lines on stdin, sorted by path, each
# given the release it goes to: the <k>th line (from 0) to
# <prefix>-<k / cap + 1>, two digits. Lines whose release is not `-` are
# passed through unchanged.
rel_shard() {
    local prefix=$1 cap=${2:-$REL_CAP}
    [[ $cap =~ ^[1-9][0-9]*$ ]] || { echo "releaselib: shard size '$cap' is not a positive number" >&2; return 1; }
    LC_ALL=C sort -k5,5 | awk -v p="$prefix" -v cap="$cap" '
        $3 != "-" { print; next }
        { $3 = sprintf("%s-%02d", p, int(k / cap) + 1); k++; print }'
}

# rel_release_counts — "<release> <assets>" for entry lines on stdin.
rel_release_counts() {
    awk '{ n[$3]++ } END { for (r in n) print r, n[r] }' | LC_ALL=C sort
}

# rel_binhost_gate <binhost dir> <package db> <hashes> — every reason the
# binhost is not one a release of this tree may publish, one line each on
# stdout, sorted by port; 1 when there is any. <hashes> holds "<recipe hash>
# <port>" for each port the release must carry prebuilt: `kpkg recipe-hash`
# over the release's own tree, without the ports/unbuilt names. Two rules:
#
#   STALE: a package installed in the build tree (<package db>, the build's
#   /var/lib/kpkg/db) whose version and release the binhost holds as other
#   bytes than its .pkgsha/<name> records. The image carries the installed
#   package, so a machine taking the binhost's file runs a binary the release
#   never booted.
#   INCOMPLETE: a port of <hashes> with no package stanza (a delta's, with
#   O:, does not count) whose E: is that hash; or an installed package the
#   binhost has no file of. `kdos update` takes a prebuilt package only by
#   that equality, so a missing stanza is a port every machine holding it
#   builds from source, and an image-lane update that needs it refuses.
rel_binhost_gate() {
    local bh=$1 db=$2 hashes=$3
    [ -f "$bh/PACKAGES" ] || { echo "$bh has no PACKAGES"; return 1; }
    [ -d "$db" ] || { echo "no package database at $db"; return 1; }
    [ -f "$hashes" ] || { echo "no recipe hashes at $hashes"; return 1; }
    {
        awk -v RS= -F'\n' '{
            p = v = r = c = e = ""; d = 0
            for (i = 1; i <= NF; i++) {
                k = substr($i, 1, 2); x = substr($i, 3)
                if (k == "P:") p = x; else if (k == "V:") v = x
                else if (k == "R:") r = x; else if (k == "C:") c = x
                else if (k == "E:") e = x; else if (k == "O:") d = 1
            }
            if (p != "" && !d) print "K", p, v, r, (c == "" ? "-" : c), (e == "" ? "-" : e)
        }' "$bh/PACKAGES"
        find "$db" -maxdepth 1 -type f ! -name '.*' -exec \
            awk 'FNR == 1 { n = FILENAME; sub(/.*\//, "", n); print "I", n, $1, $2; nextfile }' {} +
        if [ -d "$db/.pkgsha" ]; then
            find "$db/.pkgsha" -maxdepth 1 -type f ! -name '.*' -exec \
                awk 'FNR == 1 { n = FILENAME; sub(/.*\//, "", n); print "S", n, $1; nextfile }' {} +
        fi
        awk 'NF >= 2 { print "H", $2, $1 }' "$hashes"
    } | awk '
        $1 == "K" { c[$2 " " $3 " " $4] = $5; if ($6 != "-") e[$2 " " $6] = 1; has[$2] = $3 "-" $4; next }
        $1 == "I" { iv[$2] = $3; ir[$2] = $4; inst[++ni] = $2; next }
        $1 == "S" { sha[$2] = $3; next }
        $1 == "H" { want[++nh] = $2; wh[nh] = $3; next }
        END {
            for (i = 1; i <= ni; i++) {
                n = inst[i]; k = n " " iv[n] " " ir[n]
                if (!(k in c))
                    printf "incomplete %s %s-%s: installed in the build tree; the binhost has no file of it\n", n, iv[n], ir[n]
                else if (!(n in sha))
                    printf "stale      %s %s-%s: the build tree recorded no hash of the package it installed\n", n, iv[n], ir[n]
                else if (c[k] != sha[n])
                    printf "stale      %s %s-%s: the binhost file is %.12s, the build installed %.12s\n", n, iv[n], ir[n], c[k], sha[n]
            }
            for (i = 1; i <= nh; i++) {
                n = want[i]
                if ((n " " wh[i]) in e) continue
                if (n in has)
                    printf "incomplete %s: no package of its recipe at this tree (E:%.12s); the binhost has %s of another\n", n, wh[i], has[n]
                else
                    printf "incomplete %s: not in the binhost\n", n
            }
        }' | LC_ALL=C sort -k2,2 -u | awk '{ print } END { exit NR > 0 }'
}

# rel_tree_hashes <tree> <kpkg> <out> — "<recipe hash> <port>" into <out> for
# every port of <tree> (a checkout's layout: ports/core/<shelf>/<name> and
# src/{system,art,desktop,daemons}/<name>) that ports/unbuilt does not name,
# hashed by <kpkg> recipe-hash. Each directory is given by path, so the hash
# is of exactly the tree named, whatever PORT_REPO holds; a source-less port
# hashes ../../libs, which is src/libs in that layout.
rel_tree_hashes() {
    local tree=$1 kpkg=$2 out=$3 skip=() dirs=() d n
    if [ -f "$tree/ports/unbuilt" ]; then
        mapfile -t skip < <(awk '!/^[[:space:]]*(#|$)/ { print $1 }' "$tree/ports/unbuilt")
    fi
    for d in "$tree"/ports/core/*/*/kpkgbuild "$tree"/src/{system,art,desktop,daemons}/*/kpkgbuild; do
        [ -f "$d" ] || continue
        d=${d%/kpkgbuild}
        n=${d##*/}
        [[ " ${skip[*]} " == *" $n "* ]] && continue
        dirs+=("$d")
    done
    [ "${#dirs[@]}" -gt 0 ] || { echo "releaselib: $tree holds no port" >&2; return 1; }
    "$kpkg" recipe-hash "${dirs[@]}" | awk '{ n = $2; sub(/.*\//, "", n); print $1, n }' > "$out" &&
        [ "$(wc -l < "$out")" = "${#dirs[@]}" ]
}

# rel_commit_hashes <git root> <commit> <kpkg> <out> — rel_tree_hashes over
# <commit> as git records it, never a checkout, which may hold edits the
# commit does not: a `git archive` of its ports/core, ports/unbuilt and src,
# with every tree a port hashes through a link: docs and script/book
# (kdos-doc, kdos-kfs) and fs (kdos-base-files), unpacked under $TMPDIR and
# removed. A linked tree left out is hashed as absent, and the binhost gate
# then refuses that port's own package.
rel_commit_hashes() {
    local root=$1 c=$2 kpkg=$3 out=$4 d p rc=0
    local -a paths=()
    for p in ports/core ports/unbuilt src docs script/book fs; do
        git -C "$root" cat-file -e "$c:$p" 2>/dev/null && paths+=("$p")
    done
    d=$(mktemp -d "${TMPDIR:-/tmp}/kdos-relhash.XXXXXX") || return 1
    git -C "$root" archive --format=tar "$c" "${paths[@]}" | tar -x -C "$d" &&
        rel_tree_hashes "$d" "$kpkg" "$out" || rc=1
    rm -rf "$d"
    return "$rc"
}
