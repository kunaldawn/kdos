#!/bin/bash
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   script/lib/sdk.sh — the pinned KDOS SDK image: read the pin, pull, load
# ---------------------------------
#
# ports/sdk.idx pins the one image `make build` and `make fetch` run in. Its
# first line that is neither blank nor a `#` comment is the pin:
#
#     <sha256> <size> <release> <asset> <ref>
#
# <asset> is a release asset of <release> on GitHub, <sha256> and <size> are
# that file's, and <ref> is the name it loads as, `localhost/kdos-sdk:<tag>`.
# The pin is the whole of the trust: the release key is not in git, so a clone
# has nothing else to check a download against, and a file that does not hash
# to the pin is deleted and never loaded.
#
#   sdk.sh ref           the pinned ref; nothing, and exit 0, with no pin
#   sdk.sh pin           the pin's five fields; nothing, and exit 0, with no pin
#   sdk.sh pull          download the pinned asset into build/sdk, check it, load it
#   sdk.sh ensure        make sure the engine holds the SDK: the pinned ref,
#                        pulled when missing, or KDOS_SDK, which must be loaded
#   sdk.sh builder       print the image make build runs in, after making sure
#                        the engine holds it: the SDK, or os-dev built from the
#                        Dockerfile under KDOS_BUILDER=alpine or with no pin
#   sdk.sh load <file>   load a local image archive (.tar or .tar.xz), unchecked
#
# KDOS_ENGINE names the engine (script/lib/engine.sh picks one when unset);
# KDOS_SDK names a loaded SDK in place of the pinned one, as make build's
# KDOS_SDK does; KDOS_SDK_BASE replaces the URL release names are joined to,
# so a mirror or a file:// directory holding <release>/<asset> serves the
# same pin.

set -euo pipefail
# A file named relative to the caller's directory, before this moves to the
# tree's root.
if [ "${1:-}" = load ] && [ -f "${2:-}" ]; then
    set -- load "$(realpath -- "$2")"
fi
cd "$(dirname "$0")/../.."
ENGINE=

IDX=ports/sdk.idx
KDOS_SDK_BASE="${KDOS_SDK_BASE:-https://github.com/${KDOS_SOURCES_REPO:-kunaldawn/kdos}/releases/download}"

die() { echo "sdk.sh: $*" >&2; exit 1; }

# A REF OUTSIDE localhost/ COULD BE PULLED FROM A PUBLIC REGISTRY by an engine
# asked to run it, so the pin may only name a local one, and every run of it
# passes --pull=never as well.
pin_read() {
    PIN_SHA='' PIN_SIZE='' PIN_REL='' PIN_ASSET='' PIN_REF=''
    [ -f "$IDX" ] || return 0
    local line extra
    line=$(awk 'NF && $1 !~ /^#/ { print; exit }' "$IDX")
    [ -n "$line" ] || return 0
    read -r PIN_SHA PIN_SIZE PIN_REL PIN_ASSET PIN_REF extra <<<"$line"
    [ -n "$PIN_REF" ] && [ -z "$extra" ] || die "$IDX: the pin is <sha256> <size> <release> <asset> <ref>, got: $line"
    [[ $PIN_SHA =~ ^[0-9a-f]{64}$ ]] || die "$IDX: '$PIN_SHA' is not a sha256"
    [[ $PIN_SIZE =~ ^[1-9][0-9]*$ ]] || die "$IDX: '$PIN_SIZE' is not a size in bytes"
    [[ $PIN_REL =~ ^[A-Za-z0-9._+~-]+$ && $PIN_ASSET =~ ^[A-Za-z0-9._+~-]+$ ]] ||
        die "$IDX: release and asset are letters, digits and . _ + ~ - only"
    [[ $PIN_REF =~ ^localhost/kdos-sdk:[A-Za-z0-9._+~-]+$ ]] ||
        die "$IDX: '$PIN_REF' is not localhost/kdos-sdk:<tag>"
}

engine() {
    if [ -z "${ENGINE:-}" ]; then
        ENGINE=$(bash script/lib/engine.sh) || exit 1
    fi
}

# load <file> — an xz archive is decompressed here rather than by the engine:
# docker load hands xz to the host's own xz binary, podman load to its own
# codec, and one stream through this xz behaves the same under both.
load() {
    local f=$1
    engine
    echo "==> loading $f into $ENGINE"
    case $f in
        *.xz) xz -dc -- "$f" | "$ENGINE" load ;;
        *) "$ENGINE" load -i "$f" ;;
    esac
}

pull() {
    pin_read
    [ -n "$PIN_REF" ] || die "$IDX pins no SDK image; build with KDOS_BUILDER=alpine"
    engine
    local dir=build/sdk file got
    file=$dir/$PIN_ASSET
    mkdir -p "$dir"
    if [ -f "$file" ] && [ "$(stat -c %s "$file")" = "$PIN_SIZE" ] &&
        [ "$(sha256sum "$file" | cut -d' ' -f1)" = "$PIN_SHA" ]; then
        echo "==> $file is already the pinned image"
    else
        # A partial download is resumed only while it is shorter than the
        # pin: one already as long has nothing left to fetch, and asking for
        # the rest of it fails every run, so it goes straight to the check,
        # which keeps it or deletes it.
        got=$(stat -c %s "$file.part" 2>/dev/null) || got=0
        if [ "$got" -lt "$PIN_SIZE" ]; then
            echo "==> downloading $PIN_ASSET ($PIN_SIZE bytes) from $PIN_REL"
            curl -fL --retry 3 -C - -o "$file.part" "$KDOS_SDK_BASE/$PIN_REL/$PIN_ASSET" ||
                die "download of $KDOS_SDK_BASE/$PIN_REL/$PIN_ASSET failed; run make sdk-pull again to resume it"
        fi
        got=$(stat -c %s "$file.part")
        if [ "$got" != "$PIN_SIZE" ] ||
            [ "$(sha256sum "$file.part" | cut -d' ' -f1)" != "$PIN_SHA" ]; then
            rm -f "$file.part"
            die "$PIN_ASSET does not match $IDX ($got bytes, sha256 not $PIN_SHA); deleted"
        fi
        mv -f "$file.part" "$file"
    fi
    load "$file"
    "$ENGINE" image inspect "$PIN_REF" >/dev/null 2>&1 ||
        die "$file loaded, but $ENGINE holds no $PIN_REF: the archive names another image"
    echo "==> $PIN_REF is loaded"
}

ensure() {
    local want
    pin_read
    want=${KDOS_SDK:-$PIN_REF}
    [ -n "$want" ] || die "$IDX pins no SDK image; build with KDOS_BUILDER=alpine"
    engine
    "$ENGINE" image inspect "$want" >/dev/null 2>&1 && return 0
    [ "$want" = "$PIN_REF" ] || die "$ENGINE holds no $want: load it first (make sdk-load SDK_FILE=...)"
    pull
}

case ${1:-} in
    ref) pin_read; [ -z "$PIN_REF" ] || printf '%s\n' "$PIN_REF" ;;
    pin) pin_read; [ -z "$PIN_REF" ] || printf '%s %s %s %s %s\n' "$PIN_SHA" "$PIN_SIZE" "$PIN_REL" "$PIN_ASSET" "$PIN_REF" ;;
    pull) pull ;;
    ensure) ensure ;;
    builder)
        case ${KDOS_BUILDER:-kdos} in
            kdos) pin_read ;;
            alpine) PIN_REF= ;;
            *) die "KDOS_BUILDER must be kdos or alpine, got '$KDOS_BUILDER'" ;;
        esac
        engine
        if [ "${KDOS_BUILDER:-kdos}" = kdos ] && [ -n "${KDOS_SDK:-}$PIN_REF" ]; then
            ensure >&2
            printf '%s\n' "${KDOS_SDK:-$PIN_REF}"
        else
            "$ENGINE" image inspect os-dev >/dev/null 2>&1 || "$ENGINE" build -t os-dev . >&2
            echo os-dev
        fi ;;
    load)
        [ -n "${2:-}" ] && [ -f "$2" ] || die "load needs an image archive, e.g. build/sdk/kdos-sdk-v0.3.tar.xz"
        load "$2" ;;
    *) echo "usage: sdk.sh ref | pin | pull | ensure | builder | load <file>" >&2; exit 2 ;;
esac
