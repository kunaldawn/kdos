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

cd source
make CXXFLAGS="$CXXFLAGS -fPIC -Wall -ffast-math -funroll-loops" LDFLAGS="$LDFLAGS"

install -Dm644 zita-convolver.h "$PKG/usr/include/zita-convolver.h"
install -Dm755 libzita-convolver.so.$version "$PKG/usr/lib/libzita-convolver.so.$version"
ln -s libzita-convolver.so.$version "$PKG/usr/lib/libzita-convolver.so.${version%%.*}"
ln -s libzita-convolver.so.$version "$PKG/usr/lib/libzita-convolver.so"
