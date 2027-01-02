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
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX=/usr \
	-DCMAKE_REQUIRE_FIND_PACKAGE_ZLIB=ON \
	-DCMAKE_REQUIRE_FIND_PACKAGE_TIFF=ON \
	-DCMAKE_REQUIRE_FIND_PACKAGE_JPEG=ON \
	-DCMAKE_REQUIRE_FIND_PACKAGE_PNG=ON \
	-DCMAKE_REQUIRE_FIND_PACKAGE_FFTW3=ON \
	-DCMAKE_REQUIRE_FIND_PACKAGE_FFTW3F=ON \
	-DWITH_OPENEXR=ON \
	-DWITH_HDF5=OFF \
	-DWITH_LEMON=OFF \
	-DWITH_BOOST_GRAPH=OFF \
	-DWITH_BOOST_THREAD=OFF \
	-DWITH_VIGRANUMPY=OFF \
	-DBUILD_TESTS=OFF \
	-DBUILD_DOCS=ON \
	-DCMAKE_DISABLE_FIND_PACKAGE_Doxygen=ON \
	-DDOCINSTALL=share/doc/vigra
ninja -C build
DESTDIR=$PKG ninja -C build install

rm -rf "$PKG/usr/share/doc"
