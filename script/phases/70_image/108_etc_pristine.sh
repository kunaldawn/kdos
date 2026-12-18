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
# Write /usr/share/kdos/etc-pristine/image: every regular file this image
# holds under /etc, by SHA-256, as `<sha256>  etc/<path>` lines in path
# order: the image's own release list, beside fs/'s lists of earlier releases
# whose images had none. `kdos image carry` reads the lists of the running
# root and of the slot, and `kdos-bootctl settle` those of the root it
# settles: a file still holding these bytes is this image's default, which
# nobody edited, so the next release's default replaces it.
#
# RUNS AFTER EVERY STEP THAT WRITES /etc and before 110_iso.sh squashes the
# root: 045_identity.sh stamps os-release, 050_theme.sh seeds /etc/skel and
# writes /etc/kdos/accent, 105_ports.sh puts the signing keys in
# /etc/kdos/keys. A file changed after this step would be listed with bytes
# no machine holds, and would never take the next release's default.
#
# Left out: the account files and fstab, which the carry merges and never
# replaces, and the files it never carries (/etc/kdos-release, mtab,
# ld.so.cache, udev's hwdb.bin).

set -e
source script/phases/70_image/phase.env

DIR=/usr/share/kdos/etc-pristine
install -d -m 0755 "$DIR"
{
    echo '# The /etc files this image holds, by SHA-256; written by'
    echo '# 70_image/108_etc_pristine.sh. Read by kdos image carry and'
    echo '# kdos-bootctl settle.'
    (cd / && find etc -type f ! -name '*.kdos-new' -print0 | LC_ALL=C sort -z |
        xargs -0 -r sha256sum) |
        grep -v -E '  etc/(passwd|group|shadow|gshadow|subuid|subgid|fstab|kdos-release|mtab|ld\.so\.cache|udev/hwdb\.bin)$'
} > "$DIR/image.new"
mv "$DIR/image.new" "$DIR/image"
chmod 0644 "$DIR/image"
echo "Listed $(grep -vc '^#' "$DIR/image") /etc files in $DIR/image"
