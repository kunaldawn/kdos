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

patch -p1 -i "$PORT_SRC/mpvqt-command-strings.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D CHECK_FOR_UPDATES=OFF \
	-D USE_STATIC_MPVQT=OFF \
	-D ENABLE_SDL2=ON \
	-D ENABLE_CEC=ON \
	-D ENABLE_LIRC=ON \
	-D MINIZIP_LIBRARY=OFF \
	-D CMAKE_SKIP_INSTALL_RPATH=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_SDL2=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_CEC=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_X11=ON \
	-Wno-dev
cmake --build build --target JellyfinDesktop
DESTDIR=$PKG cmake --install build
