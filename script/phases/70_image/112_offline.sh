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

# The offline media: every prebuilt package of the release for a machine with
# no network. Two forms, both made from what earlier steps finished, the live
# ISO and build/binhost:
#
#   build/iso-build/kdos-full.iso   the live ISO with the binhost in it
#   build/iso-build/volumes/        the binhost as volumes for a FAT stick,
#                                   beside the live ISO (script/app-volumes.sh)
#
# KDOS_ISO_OFFLINE selects them: 1 for both, `iso`, `volumes`, 0 (the default)
# for none. Neither carries sources; LICENCES.txt on each says where they are.
#
# THE ISO IS DERIVED FROM kdos.iso, NOT BUILT AGAIN. An image squashed twice
# would be two different systems under one release name. Its system.sfs, and
# so its medium id and boot entries, are the live ISO's byte for byte.
#
# IT RUNS ON ITS OWN over an image already built,
#
#   make build KDOS_ISO_OFFLINE=1 KDOS_MAKE_BINHOST=1 \
#       BUILD_ARGS="--phases 70_image --steps 70_image:112_offline.sh"
#
# so nothing here trusts that the two belong together: the binhost must be
# whole and signed, must hold every package the live ISO was installed from,
# byte for byte, and must name the release the live ISO's own /ports names.
# `kdos update` passes over a medium that names another, and a machine started
# from it could install nothing. 010_binhost.sh has compared the binhost with
# the whole tree; this step runs in the trimmed image root and cannot.

set -e
source script/phases/70_image/phase.env
source script/lib/offline.sh

case "${KDOS_ISO_OFFLINE:-0}" in
    0) echo "[offline] off: make build KDOS_ISO_OFFLINE=1 writes the offline media"; exit 0 ;;
    1) want="iso volumes" ;;
    iso|volumes) want=$KDOS_ISO_OFFLINE ;;
    *) echo "FATAL: KDOS_ISO_OFFLINE=$KDOS_ISO_OFFLINE is not 0, 1, iso or volumes" >&2; exit 1 ;;
esac

BH=/kdos/build/binhost
ISO_BUILD=/kdos/build/iso-build
LIVE=$ISO_BUILD/kdos.iso
FULL=$ISO_BUILD/kdos-full.iso

if [ ! -f "$LIVE" ]; then
    echo "FATAL: no live ISO at $LIVE; 110_iso.sh writes it" >&2
    exit 1
fi
offline_binhost_check "$BH" ||
    { echo "FATAL: $BH cannot go on a medium; build it with KDOS_MAKE_BINHOST=1" >&2; exit 1; }
KPKG_KEYRING=/kdos/build/binhost-key kpkg verify-pkg "$BH/kdos-update.idx" ||
    { echo "FATAL: $BH/kdos-update.idx is not signed by this build's key" >&2; exit 1; }
iso_packages_check "$LIVE" "$BH/kdos-update.idx" /kdos/build/offline-pkgsha ||
    { echo "FATAL: $BH and $LIVE are not one build" >&2; exit 1; }
rm -f /kdos/build/offline-pkgsha
version=$(offline_version "$BH/kdos-update.idx")
tree=$(iso_tree_version "$LIVE")
if [ -z "$tree" ] && [ -z "${KDOS_GIT_RELEASE:-}" ]; then
    echo "[offline] $LIVE names no release: a system started from it uses this binhost only when told to"
elif [ "$tree" != "$version" ]; then
    echo "FATAL: $LIVE is release ${tree:-(none)} and $BH is $version" >&2
    exit 1
fi

for form in $want; do
    case $form in
        iso)
            echo "Writing the offline ISO..."
            texts=$(mktemp -d /kdos/build/offline.XXXXXX)
            offline_notice "$version" /ports/noncommercial > "$texts/LICENCES.txt"
            chmod 755 "$texts"; chmod 644 "$texts/LICENCES.txt"
            offline_iso "$LIVE" "$BH" "$texts" "$FULL"
            rm -rf "${texts:?}"
            id=$(dd if="$LIVE" bs=1 skip=$((0x8000 + 190)) count=16 2>/dev/null)
            iso_boot_check "$FULL" "$id" || exit 1
            offline_iso_check "$FULL" "$LIVE" "$BH" || exit 1
            echo "Offline ISO: $FULL, $(stat -c %s "$FULL") bytes, version $version"
            ;;
        volumes)
            echo "Writing the application volumes..."
            rm -rf /kdos/build/iso-build/volumes
            bash /kdos/script/app-volumes.sh "$BH" "$ISO_BUILD/volumes" /ports/core
            ;;
    esac
done
