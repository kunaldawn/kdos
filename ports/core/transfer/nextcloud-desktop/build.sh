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

export CXXFLAGS="$CXXFLAGS -D_LARGEFILE64_SOURCE"

patch -p1 -i "$PORT_SRC/qt612-qfileinfo-include.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D BUILD_TESTING=OFF \
	-D BUILD_UPDATER=OFF \
	-D BUILD_SHELL_INTEGRATION=ON \
	-D BUILD_SHELL_INTEGRATION_DOLPHIN=ON \
	-D BUILD_SHELL_INTEGRATION_NAUTILUS=OFF \
	-D CMAKE_DISABLE_FIND_PACKAGE_OpenVFS=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
