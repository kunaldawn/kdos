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

patch -p1 -i "$PORT_SRC/kchart6.patch"
patch -p1 -i "$PORT_SRC/kconfiggroup-names.patch"
patch -p1 -i "$PORT_SRC/cstdint.patch"
patch -p1 -i "$PORT_SRC/unwind-probes.patch"
patch -p1 -i "$PORT_SRC/unwind-header.patch"
patch -p1 -i "$PORT_SRC/app-id.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D CMAKE_POLICY_VERSION_MINIMUM=3.5 \
	-D BUILD_TESTING=OFF \
	-D HEAPTRACK_USE_QT6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KChart6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_ZSTD=ON \
	-D KF_SKIP_PO_PROCESSING=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
