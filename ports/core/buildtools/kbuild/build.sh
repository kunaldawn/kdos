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

patch -p1 -i "$PORT_SRC/musl.patch"
patch -p1 -i "$PORT_SRC/c23.patch"

printf 'KBUILD_SVN_REV := %s\n' "$_svnrev" > SvnInfo.kmk

unset GNUMAKEFLAGS
export KASH_USE_PREGENERATED_CODE=1
touch src/kmk/config/texinfo.tex
(cd src/kmk && autoreconf -fiv)
kBuild/env.sh --full make -f bootstrap.gmk AUTORECONF=true
kBuild/env.sh kmk NIX_INSTALL_DIR=/usr PATH_INS="$PKG" install

rm "$PKG/usr/bin/bld_signames"
strip --strip-debug "$PKG"/usr/bin/*
