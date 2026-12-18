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

printf 'find_package(spdlog REQUIRED CONFIG)\n' > "$SRC_ROOT/rime-spdlog.cmake"
cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D BUILD_TEST=OFF \
	-D BUILD_DATA=OFF \
	-D BUILD_SAMPLE=OFF \
	-D BUILD_MERGED_PLUGINS=OFF \
	-D ENABLE_EXTERNAL_PLUGINS=OFF \
	-D ENABLE_LOGGING=ON \
	-D CMAKE_PROJECT_rime_INCLUDE="$SRC_ROOT/rime-spdlog.cmake" \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
readelf -d "$PKG/usr/lib/librime.so" | grep -q 'NEEDED.*\[libspdlog' ||
	{ echo "librime: librime.so does not link the spdlog port" >&2; exit 1; }
