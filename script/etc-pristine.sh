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
# script/etc-pristine.sh — the /etc files a published release shipped, by
# hash, from its git tag and its image
#
#   script/etc-pristine.sh <tag>      the list, to stdout
#   script/etc-pristine.sh --check    every list under
#                                     fs/usr/share/kdos/etc-pristine/
#                                     against what <tag> writes; exit 1 on a
#                                     difference
#   script/etc-pristine.sh --measure <tag> <root>
#                                     the measured part, to stdout, from the
#                                     root of that release's published image
#                                     (its system.sfs, unpacked: etc and
#                                     var/lib/kpkg/db are what is read)
#
# A list is fs/usr/share/kdos/etc-pristine/<tag>: one `<sha256>  etc/<path>`
# line for every regular file the release's image held under /etc that no
# package installed as it is, sorted, after `#` comment lines. `kdos image
# carry` reads every list of the running root and of the slot, and
# `kdos-bootctl settle` (the initramfs, on every disk boot) every list of the
# root it settles: a file whose bytes are a list's for its path is a
# release's default nobody edited, so the newer default replaces it. A list
# that names bytes no image shipped makes nothing match, so it only fails to
# settle; one that a release's own copy matches is the one that settles it.
#
# TWO PARTS, because a release's image holds two kinds of such file:
#   from the tag  every regular file under fs/etc, as git holds it at the
#                 tag, except where the image build changes it:
#                   os-release   70_image/045_identity.sh appends BUILD_ID
#                                (the tag's commit, 12 hex digits; a release
#                                is built clean, so never -dirty) and
#                                KDOS_BUILD_DATE (that commit's date), after
#                                dropping any earlier pair; that is done here
#                                the same way
#                   theme files  70_image/050_theme.sh runs `kdos theme`
#                                against /etc/skel, which rewrites every home
#                                file theme.c names with kdt_cfg_home() or
#                                kdt_data_home(); those are read out of the
#                                tag's theme.c and left to the measured part
#   measured      script/etc-measured/<tag>, committed: every regular file
#                 the published image held under /etc that the tag's part
#                 does not name and no package database line gives with
#                 those bytes, which is what the image build and the
#                 postinstalls generate (/etc/ssl/cert.pem, the signing keys,
#                 kpkg.conf, chroot.env, the accent and the theme files of
#                 /etc/skel). Their bytes come from no source in git, so
#                 --measure takes them from the image once, when the release
#                 is published; a list without the measured part keeps those
#                 files at the release's bytes on every machine it updates
# Left out of both: the account files and fstab, which `kdos image carry`
# merges and never replaces, and kdos-release, mtab, ld.so.cache and
# udev/hwdb.bin, which it never carries. testing/updatecompat.sh compares the
# v0.2 list with the published v0.2 ISO's /etc, so a line with bytes the
# image did not hold fails there.

set -euo pipefail
cd "$(dirname "$0")/.."

DIR=fs/usr/share/kdos/etc-pristine
MEASURED=script/etc-measured
USAGE="usage: script/etc-pristine.sh <tag> | --check | --measure <tag> <root>"

# The paths neither part lists: the account files and fstab, which the carry
# merges, and the files it never carries.
NEVER='^etc/(passwd|group|shadow|gshadow|subuid|subgid|fstab|kdos-release|mtab|ld[.]so[.]cache|udev/hwdb[.]bin)$'

theme_files() {   # <tag>: the /etc/skel files `kdos theme` rewrites, one per line
    git show "$1:src/system/kdos-tools/theme.c" 2>/dev/null |
        grep -o 'kdt_\(cfg\|data\)_home("[^"]*")' |
        sed -e 's|^kdt_cfg_home("\(.*\)")$|etc/skel/.config/\1|' \
            -e 's|^kdt_data_home("\(.*\)")$|etc/skel/.local/share/\1|'
}

commit_of() {   # <tag>
    git rev-parse -q --verify "refs/tags/$1^{commit}" || {
        echo "etc-pristine: this checkout has no tag $1 (git fetch --tags)" >&2
        return 2
    }
}

from_tag() {   # <tag>: the part from the tag, unsorted
    local tag=$1 commit day skip mode type blob path rel sum
    commit=$(commit_of "$tag") || return 2
    day=$(git log -1 --format=%cs "$commit")
    skip=$(theme_files "$tag")
    while IFS=$'\t' read -r -d '' meta path; do
        read -r mode type blob <<< "$meta"
        [ "$type" = blob ] || continue
        case $mode in 100644|100755) ;; *) continue ;; esac
        rel=${path#fs/}
        [[ $rel =~ $NEVER ]] && continue
        grep -qxF -- "$rel" <<< "$skip" && continue
        if [ "$rel" = etc/os-release ]; then
            sum=$( { git cat-file blob "$blob" | grep -v -e '^BUILD_ID=' -e '^KDOS_BUILD_DATE=' || true
                     echo "BUILD_ID=\"${commit:0:12}\""
                     echo "KDOS_BUILD_DATE=\"$day\""; } | sha256sum | cut -d' ' -f1)
        else
            sum=$(git cat-file blob "$blob" | sha256sum | cut -d' ' -f1)
        fi
        printf '%s  %s\n' "$sum" "$rel"
    done < <(git ls-tree -r -z "$commit" -- fs/etc)
}

list() {   # <tag>
    local tag=$1 part
    part=$(from_tag "$tag") || return 2
    echo "# The /etc files KDOS $tag shipped in its image, by SHA-256; written"
    echo "# by script/etc-pristine.sh $tag from that tag and $MEASURED/$tag."
    echo "# Read by kdos image carry and kdos-bootctl settle."
    { [ -z "$part" ] || printf '%s\n' "$part"
      [ ! -f "$MEASURED/$tag" ] || grep -v '^#' "$MEASURED/$tag" || true
    } | LC_ALL=C sort -k2
}

measure() {   # <tag> <root>
    local tag=$1 root=$2 part
    [ -d "$root/etc" ] && [ -d "$root/var/lib/kpkg/db/.files" ] || {
        echo "etc-pristine: $root has no etc and var/lib/kpkg/db/.files" >&2
        return 2
    }
    part=$(from_tag "$tag") || return 2
    echo "# The /etc files of KDOS $tag's published image that the tag's fs/etc"
    echo "# does not give and no package installed with these bytes, by SHA-256;"
    echo "# written by script/etc-pristine.sh --measure $tag <its root>."
    # A line of the package database is `<sha256> <mode> ./<path>`; a file
    # that holds the bytes its package installed is v0.2's carry's own to
    # settle, and one the tag's part names is that part's.
    (cd "$root" && find etc -type f ! -name '*.kdos-new' -print0 | LC_ALL=C sort -z |
        xargs -0 -r sha256sum) |
        awk -v never="$NEVER" '
            FNR == NR { if ($0 !~ /^#/) named[$2] = 1; next }
            FILENAME ~ /\.files\// { if (substr($3, 1, 6) == "./etc/") owned[$1 "  " substr($3, 3)] = 1; next }
            { p = substr($0, 67)
              if (p ~ never || (p in named) || ($0 in owned)) next
              print }' <(printf '%s\n' "$part") "$root"/var/lib/kpkg/db/.files/* /dev/stdin
}

case ${1:-} in
--check)
    [ $# = 1 ] || { echo "$USAGE" >&2; exit 2; }
    rc=0 n=0
    tmp=$(mktemp)
    trap 'rm -f "$tmp"' EXIT
    for f in "$DIR"/*; do
        [ -f "$f" ] || continue
        n=$((n + 1))
        if ! list "${f##*/}" > "$tmp"; then
            rc=1
        elif ! cmp -s "$tmp" "$f"; then
            echo "etc-pristine: $f is not what script/etc-pristine.sh ${f##*/} writes:" >&2
            diff "$f" "$tmp" | head -n 20 >&2 || true
            rc=1
        fi
    done
    for f in "$MEASURED"/*; do
        [ -f "$f" ] || continue
        [ -f "$DIR/${f##*/}" ] || {
            echo "etc-pristine: $f has no list $DIR/${f##*/} to be part of" >&2
            rc=1
        }
    done
    [ "$rc" = 0 ] && echo "etc-pristine: $n list(s), each what its tag and its image shipped"
    exit $rc
    ;;
--measure)
    [ $# = 3 ] && [ -n "$2" ] && [ "${2#-}" = "$2" ] || { echo "$USAGE" >&2; exit 2; }
    measure "$2" "$3"
    ;;
*)
    [ $# = 1 ] && [ -n "$1" ] && [ "${1#-}" = "$1" ] || { echo "$USAGE" >&2; exit 2; }
    list "$1"
    ;;
esac
