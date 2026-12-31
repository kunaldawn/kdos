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

export LDFLAGS="$LDFLAGS -Wl,-z,stack-size=2097152"

cmake -S . -B build -G Ninja \
	-D CMAKE_POLICY_VERSION_MINIMUM=3.5 \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D ENABLE_CPPTRACE=OFF \
	-D ENABLE_AUDIO=ON \
	-D ENABLE_QPDF=ON \
	-D ENABLE_PLUGINS=ON \
	-D ENABLE_GTK_SOURCEVIEW=ON \
	-D ENABLE_GTEST=OFF \
	-D CMAKE_DISABLE_FIND_PACKAGE_X11=ON \
	-D MAN_COMPRESS=OFF \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
