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

patch -p1 -i "$PORT_SRC/omp-include.patch"

cmake -S . -B build -G Ninja \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX=/usr \
	-DCMAKE_INSTALL_LIBDIR=lib \
	-DBUILD_HSI=ON \
	-DBUILD_WITH_EPOXY=ON \
	-DBUILD_WITH_EGL=ON \
	-DENABLE_LAPACK=ON \
	-DUSE_GDKBACKEND_X11=OFF \
	-DDISABLE_DPKG=ON \
	-DCMAKE_REQUIRE_FIND_PACKAGE_FFTW=ON \
	-DCMAKE_REQUIRE_FIND_PACKAGE_LAPACK=ON \
	-DCMAKE_REQUIRE_FIND_PACKAGE_OpenMP=ON \
	-DCMAKE_REQUIRE_FIND_PACKAGE_X11=ON \
	-DCMAKE_DISABLE_FIND_PACKAGE_FLANN=ON \
	-DGZIP:STRING='gzip;-n'
ninja -C build
DESTDIR=$PKG ninja -C build install
