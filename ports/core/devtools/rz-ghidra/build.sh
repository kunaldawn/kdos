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

cmake -S . -B build -G Ninja \
	-D CMAKE_POLICY_VERSION_MINIMUM=3.5 \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D BUILD_CUTTER_PLUGIN=ON \
	-D CUTTER_INSTALL_PLUGDIR=/usr/lib/cutter/plugins/native \
	-D BUILD_SLASPECS=ON \
	-D BUILD_SLEIGH_PLUGIN=ON \
	-D USE_SYSTEM_PUGIXML=ON \
	-D USE_SYSTEM_ZLIB=ON
cmake --build build
DESTDIR=$PKG cmake --install build
rm "$PKG/usr/lib/pkgconfig/rz_ghidra.pc"
rmdir "$PKG/usr/lib/pkgconfig"
