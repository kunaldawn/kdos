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
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D BUILD_SHARED_LIBS=ON \
	-D LEVELDB_BUILD_TESTS=OFF \
	-D LEVELDB_BUILD_BENCHMARKS=OFF \
	-D LEVELDB_INSTALL=ON \
	-D HAVE_SNAPPY=ON \
	-D HAVE_CRC32C=OFF \
	-D HAVE_TCMALLOC=OFF \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
readelf -d "$PKG/usr/lib/libleveldb.so" | grep -q 'NEEDED.*\[libsnappy' ||
	{ echo "leveldb: libleveldb.so does not link snappy" >&2; exit 1; }
