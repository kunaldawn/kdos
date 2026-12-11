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

tar -xf "$PORT_SRC/$name-$version.tar.zst" --strip-components=1
tar xf $PORT_SRC/${name}-vendor-${version}.tar.xz
export CARGO_HOME="$SRC_ROOT/.cargo"
export RUSTFLAGS="-C target-feature=-crt-static"
export CARGO_NET_OFFLINE=true
export CARGO_PROFILE_RELEASE_DEBUG=false
export LIBSQLITE3_SYS_USE_PKG_CONFIG=1

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D BUILD_SHARED_LIBS=ON \
	-D BUILD_TESTING=OFF \
	-D BUILD_DATA=ON \
	-D BUILD_DOC=ON \
	-D BUILD_INFO=OFF \
	-D COMPRESS_MANS=OFF \
	-D WITH_SQLITE3=ON \
	-D USE_SYSTEM_CHEWING_CLI=OFF \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Corrosion=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
readelf -d "$PKG/usr/lib/libchewing.so" | grep -q 'NEEDED.*\[libsqlite3' ||
	{ echo "libchewing: libchewing.so does not link the sqlite port" >&2; exit 1; }
