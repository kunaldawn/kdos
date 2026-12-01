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

# kinstall is C with no library dependencies at all — not even ncurses — so it
# cross-compiles here in 10_bootstrap, against nothing but musl and the kernel
# headers, and exists on every tree from the first bootable image onward. The
# kdos-installer package 41_system builds from the same sources adopts the file
# this step installs, so this copy serves only the trees before that phase.
#
# libkbase, libktui and libkcolor are ours and link nothing either, so the
# terminal toolkit costs that property nothing: their sources simply join the
# same command line. Keep it that way. A library that needs a real -l moves
# this build to a package phase and takes the installer off every tree before it.
#
# libkcolor is on this line because libktui's ktui_theme.c includes kcolor.h —
# the palette numbers live there and nowhere else. Leaving it out builds fine
# on the host, where testing/selftest.sh passes it, and fails only here.

set -e
source script/phases/10_bootstrap/phase.env
source script/lib/port.sh

if [ -f "$MARK/kinstall" ] && [ "${KDOS_REPLAY:-0}" != "1" ]; then
    exit 0
fi

SRC=$WORKSPACE/src/system/kdos-installer
CORE=$SRC/kinstall-core
APPBOX=$SRC/appbox
LIBS=$WORKSPACE/src/libs
OUT=$BUILD_DIR/tmp/kinstall

# THE CATALOGUE READER IS COMPILED IN, not shelled out to. The installer runs
# before anything it would call exists, on the first bootable image, so it reads
# the catalogue itself; catalogue.c links against kb_* alone, so carrying it
# costs no library this program does not already have. It and its header are
# kdos-appbox's, reached through the links in $SRC/appbox, the only part of
# that program compiled in.
#
# EVERY .c IN $SRC AND $CORE IS COMPILED, by glob and never by name. $CORE
# and $APPBOX are links inside the port's own directory, so the port's recipe
# hash covers them. src/system/kdos-installer/build.sh builds this same program
# from these same directories as a port, archiving $CORE into
# libkinstall-core.a first, and the two must compile the same sources — only
# the flags and the archive step differ. A name list in either place omits the next file added on one side
# alone, and the 10_bootstrap kinstall and the packaged one stop being the same
# program, with only a link error or a silently absent page to say so.
$KDOS_TARGET-gcc \
    -O2 -pipe -std=gnu11 -D_GNU_SOURCE -Wall -Wextra \
    -fstack-protector-strong -fstack-clash-protection \
    -Wl,-O1,--as-needed,-z,now,-z,pack-relative-relocs -Wl,--build-id=sha1 \
    -I"$LIBS"/libkbase -I"$LIBS"/libktui -I"$LIBS"/libkcolor -I"$SRC" \
    -I"$CORE" -I"$APPBOX" \
    -o "$OUT" \
    "$SRC"/*.c "$CORE"/*.c \
    "$APPBOX"/catalogue.c \
    "$LIBS"/libkbase/*.c "$LIBS"/libktui/*.c "$LIBS"/libkcolor/*.c

install -Dm755 "$OUT" $SYSROOT/usr/bin/kinstall

touch "$MARK/kinstall"
