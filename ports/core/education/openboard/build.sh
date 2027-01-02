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

for p in poppler-title-string ffmpeg-sample-formats wayland-app-id no-update-check; do
	patch -p1 -i "$PORT_SRC/$p.patch"
done

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_SYSCONFDIR=/etc \
	-D CMAKE_BUILD_TYPE=Release \
	-D CMAKE_CXX_STANDARD=23 \
	-D QT_VERSION=6 \
	-D CMAKE_REQUIRE_FIND_PACKAGE_QuaZip-Qt6=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
install -Dm644 -t "$PKG/usr/share/licenses/$name" resources/fonts/COPYRIGHT
