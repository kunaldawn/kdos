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
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_BUILD_TYPE=Release \
	-D CMAKE_REQUIRE_FIND_PACKAGE_DBus1=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_Git=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
mkdir -p "$PKG/usr/share/man/man1"
mv "$PKG/usr/share/man/vym.1.gz" "$PKG/usr/share/man/man1/vym.1.gz"
install -Dm644 "$PORT_SRC/vym.conf" "$PKG/etc/xdg/InSilmaril/vym.conf"
