#!/bin/sh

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
# kdos-get-full.sh — download the full offline ISO of a KDOS release, check
# it and join it. `ports/publish --release --full-iso` publishes this file
# in the release, listed in its SHA256SUMS.
#
#   sh kdos-get-full.sh [-d DIR] [-k KEYID] [--remove-parts] TAG
#
# 1. SHA256SUMS, SHA256SUMS.sig and kdos-release.pub are downloaded afresh
#    and SHA256SUMS is checked as the download page checks it by hand: the
#    key's id must be KEYID (the first 16 hex digits of the SHA-256 of the
#    raw Ed25519 key), and `openssl pkeyutl -verify` must accept the
#    signature by that key. Nothing is downloaded past a list that fails.
# 2. Each part SHA256SUMS lists, kdos-full-TAG.iso.part01 onwards, is
#    downloaded from the GitHub release, and from the SourceForge mirror
#    when GitHub fails or sends other bytes. A part arrives as <part>.dl and
#    is renamed only once it hashes to its line, so a run that is stopped
#    leaves <part>.dl, which the next run resumes, and a part already there
#    is hashed again and fetched again when it does not match.
# 3. The parts are joined in order into kdos-full-TAG.iso.tmp, which is
#    renamed only once it hashes to the whole image's line.
# An image already in DIR that hashes to its line ends the run after step 1,
# so a rerun after --remove-parts downloads nothing again.
#
# -d DIR is where everything goes (the current directory by default);
# --remove-parts deletes the parts once the image is checked. The image and
# its parts each take the image's size on disk.
#
# It needs a POSIX shell, curl or wget, OpenSSL 3, xxd, and sha256sum,
# `shasum -a 256` or OpenSSL for the hashes.
#
# EXIT: 0 the image is joined and checked, 1 a check or a download failed
# (run it again to resume), 2 usage.
#
# KDOS_GET_GITHUB and KDOS_GET_SF replace the two download roots, each
# followed by /TAG/<file>, for running this against a local server.

KEYID=ccb53bac7fdba3cd
GITHUB=${KDOS_GET_GITHUB:-https://github.com/kunaldawn/kdos/releases/download}
SF=${KDOS_GET_SF:-https://downloads.sourceforge.net/project/kdos-linux}

usage() {
    echo "usage: sh kdos-get-full.sh [-d DIR] [-k KEYID] [--remove-parts] TAG" >&2
    exit 2
}
die() { echo "kdos-get-full: $*" >&2; exit 1; }
say() { echo "kdos-get-full: $*"; }

DIR=. TAG="" RMPARTS=0
while [ $# -gt 0 ]; do
    case $1 in
        -d) [ $# -ge 2 ] || usage; DIR=$2; shift ;;
        -k) [ $# -ge 2 ] || usage; KEYID=$2; shift ;;
        --remove-parts) RMPARTS=1 ;;
        -h|--help) usage ;;
        -*) usage ;;
        *) [ -z "$TAG" ] || usage; TAG=$1 ;;
    esac
    shift
done
[ -n "$TAG" ] || usage
# The alphabet a KDOS release name is spelled in; it goes into URLs and
# file names.
case $TAG in
    ''|.*|-*|*[!A-Za-z0-9._+~-]*) die "$TAG is not a KDOS release name" ;;
esac
case $KEYID in
    *[!0-9a-f]*) die "-k takes 16 hex digits, not $KEYID" ;;
esac
[ "${#KEYID}" = 16 ] || die "-k takes 16 hex digits, not $KEYID"

if command -v curl >/dev/null 2>&1; then
    DL=curl
elif command -v wget >/dev/null 2>&1; then
    DL=wget
else
    die "neither curl nor wget is installed"
fi
for t in openssl xxd; do
    command -v $t >/dev/null 2>&1 || die "$t is not installed; the signature check needs it"
done
if command -v sha256sum >/dev/null 2>&1; then
    sha() { sha256sum "$1" | cut -d' ' -f1; }
elif command -v shasum >/dev/null 2>&1; then
    sha() { shasum -a 256 "$1" | cut -d' ' -f1; }
else
    sha() { openssl dgst -sha256 -r "$1" | cut -d' ' -f1; }
fi

mkdir -p "$DIR" && cd "$DIR" || die "cannot use $DIR"
W=.kdos-get-full.$$
mkdir "$W" || die "cannot make $DIR/$W"
trap 'rm -rf "$W"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

# fetch <url> <file> — download <url> into <file>, continuing what <file>
# already holds. The downloader's status: 0 done, HTTP_ERR the server
# answered with an error (a missing file, or a range past the end of a file
# already whole), anything else a transfer that stopped.
# A terminal is shown a progress bar. BusyBox's wget exits 1 for an HTTP
# error and for a dropped connection alike, and only its message tells them
# apart: read as a stopped transfer, a 416 on a whole .dl of other bytes
# would be resumed, and refused, on every run.
if [ "$DL" = curl ]; then
    HTTP_ERR=22
    QUIET=-sS
    [ ! -t 2 ] || QUIET=-#
    fetch() { curl -fL --connect-timeout 20 --retry 2 $QUIET -C - -o "$2" "$1"; }
else
    HTTP_ERR=8
    fetch() {
        frc=0
        wget -q -c -T 20 -O "$2" "$1" 2> "$W/wget.err" || frc=$?
        if [ "$frc" = 1 ] && grep -q 'server returned error' "$W/wget.err"; then
            frc=$HTTP_ERR
        fi
        [ "$frc" = 0 ] || cat "$W/wget.err" >&2
        return "$frc"
    }
fi

# small <name> — a small file of the release, whole and fresh: GitHub's,
# else SourceForge's.
small() {
    for root in "$GITHUB" "$SF"; do
        rm -f "$W/$1"
        if fetch "$root/$TAG/$1" "$W/$1" && [ -s "$W/$1" ]; then
            mv -f "$W/$1" "$1" && return 0
        fi
    done
    return 1
}

for f in SHA256SUMS SHA256SUMS.sig kdos-release.pub; do
    small "$f" || die "cannot download $f of $TAG from GitHub or SourceForge"
done

# 1. The list, against the release key.
read -r pkind phex _ < kdos-release.pub || :
[ "$pkind" = kdos-pubkey-1 ] && [ "${#phex}" = 64 ] && case $phex in *[!0-9a-f]*) false ;; esac ||
    die "kdos-release.pub is not a KDOS public key"
printf %s "$phex" | xxd -r -p > "$W/key.raw"
got=$(sha "$W/key.raw" | cut -c1-16)
[ "$got" = "$KEYID" ] ||
    die "kdos-release.pub is key $got, not the release key $KEYID"
{ printf 302a300506032b6570032100; printf %s "$phex"; } | xxd -r -p > "$W/key.der"
awk -v k="$KEYID" '$2 == k { print $3; exit }' SHA256SUMS.sig | xxd -r -p > "$W/sig.bin"
[ -s "$W/sig.bin" ] || die "SHA256SUMS.sig carries no signature by key $KEYID"
openssl pkeyutl -verify -pubin -keyform DER -inkey "$W/key.der" -rawin \
        -in SHA256SUMS -sigfile "$W/sig.bin" >/dev/null 2>&1 ||
    die "SHA256SUMS does not verify against key $KEYID: it is not the release's list"
say "SHA256SUMS is signed by the release key $KEYID"

# 2. The parts, in order, as SHA256SUMS names them.
FULL=kdos-full-$TAG.iso
awk -v f="$FULL" '
    $1 ~ /^[0-9a-f]+$/ && length($1) == 64 {
        if ($2 == f) print "image", $1, $2
        else if (index($2, f ".part") == 1 && substr($2, length(f) + 6) ~ /^[0-9][0-9]$/)
            print "part", $1, $2
    }' SHA256SUMS | sort -k3 > "$W/list"
FULLHASH=$(awk '$1 == "image" { print $2; exit }' "$W/list")
[ -n "$FULLHASH" ] || die "SHA256SUMS of $TAG names no $FULL: this release has no full offline ISO"
grep -q '^part ' "$W/list" || die "SHA256SUMS of $TAG names no part of $FULL"
n=$(grep -c '^part ' "$W/list")
done_ok() {
    if [ "$RMPARTS" = 1 ]; then
        grep '^part ' "$W/list" | while read -r _ _ p; do rm -f "$p" "$p.dl"; done
    fi
    echo "$FULL: OK"
    exit 0
}
if [ -f "$FULL" ] && [ "$(sha "$FULL")" = "$FULLHASH" ]; then
    say "$FULL is already joined and checked"
    done_ok
fi
i=0
grep '^part ' "$W/list" | while read -r _ h p; do
    i=$((i + 1))
    if [ -f "$p" ]; then
        if [ "$(sha "$p")" = "$h" ]; then
            say "$p ($i of $n) is here and checked"
            continue
        fi
        say "$p does not match SHA256SUMS; downloading it again"
        rm -f "$p"
    fi
    ok=0
    for root in "$GITHUB" "$SF"; do
        case $root in "$GITHUB") from=GitHub ;; *) from=SourceForge ;; esac
        [ -s "$p.dl" ] && say "$p ($i of $n): resuming from $from" ||
            say "$p ($i of $n): downloading from $from"
        rc=0; fetch "$root/$TAG/$p" "$p.dl" || rc=$?
        # A part whose transfer ended in an error may still be whole: a
        # resume past its end is answered with an error.
        if [ "$rc" != 0 ] && [ -s "$p.dl" ] && [ "$(sha "$p.dl")" = "$h" ]; then
            rc=0
        elif [ "$rc" = "$HTTP_ERR" ] && [ -s "$p.dl" ]; then
            rm -f "$p.dl"
            rc=0; fetch "$root/$TAG/$p" "$p.dl" || rc=$?
        fi
        [ "$rc" = 0 ] || continue
        if [ "$(sha "$p.dl")" = "$h" ]; then
            mv -f "$p.dl" "$p" || exit 1
            ok=1
            break
        fi
        say "$p from $from does not match SHA256SUMS; discarded"
        rm -f "$p.dl"
    done
    [ "$ok" = 1 ] || die "cannot download $p whole; run again to resume"
    say "$p ($i of $n) checked"
done || exit 1

# 3. The image.
rm -f "$FULL" "$FULL.tmp"
say "joining $n parts into $FULL"
grep '^part ' "$W/list" | while read -r _ _ p; do cat "$p" || exit 1; done > "$FULL.tmp" ||
    die "joining the parts failed"
[ "$(sha "$FULL.tmp")" = "$FULLHASH" ] || {
    rm -f "$FULL.tmp"
    die "the joined parts do not match the image's line in SHA256SUMS"
}
mv -f "$FULL.tmp" "$FULL" || exit 1
done_ok
