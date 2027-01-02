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
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D BUILD_TESTING=OFF \
	-D KF_SKIP_PO_PROCESSING=ON \
	-D BUILD_WITH_QT6=ON \
	-D BUILD_WITH_WEBENGINE=ON \
	-D BUILD_APPLETS=OFF \
	-D BUILD_TOOLS=OFF \
	-D ENABLE_FINANCEQUOTE=OFF \
	-D CMAKE_DISABLE_FIND_PACKAGE_MPIR=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_Doxygen=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_Git=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
