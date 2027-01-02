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

patch -p1 -i "$PORT_SRC/no-execinfo.patch"
cmake -S . -B build -G Ninja \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX=/usr \
	-DCMAKE_INSTALL_LIBDIR=lib \
	-DUSE_QT6_BY_DEFAULT=ON \
	-DWITH_UINPUT=ON \
	-DWITH_X11=OFF \
	-DWITH_XTEST=OFF \
	-DINSTALL_UINPUT_UDEV_RULES=OFF \
	-DCHECK_FOR_UPDATES=OFF \
	-DWITH_TESTS=OFF \
	-DBUILD_DOCS=OFF
cmake --build build
DESTDIR=$PKG cmake --install build
