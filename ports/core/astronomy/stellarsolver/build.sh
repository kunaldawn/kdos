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

patch -p1 -i "$PORT_SRC/musl-qsort-r.patch"
patch -p1 -i "$PORT_SRC/cygwin-path.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D USE_QT5=OFF \
	-D BUILD_TESTER=OFF \
	-D BUILD_BATCH_SOLVER=OFF \
	-D BUILD_DEMOS=OFF \
	-D BUILD_TESTS=OFF \
	-D BUILD_CLI=OFF \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
