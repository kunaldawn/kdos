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

export CXXFLAGS="${CXXFLAGS/-O2/-O3}"
export LDFLAGS="$LDFLAGS -Wl,-z,stack-size=8388608"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D BUILD_LIB_STATIC=OFF \
	-D ENABLE_DYNAMIC_LINKING=ON \
	-D CUSTOM_CFLAGS=ON \
	-D ENABLE_GRAPHICSMAGICK=OFF \
	-D ENABLE_FFMPEG=OFF \
	-D ENABLE_OPENCV=OFF \
	-D CMAKE_REQUIRE_FIND_PACKAGE_X11=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Fftw=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_OpenMP=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_PNG=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_JPEG=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_TIFF=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_OpenEXR=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
install -Dm644 -t "$PKG/usr/share/gmic" resources/gmic_*.gmz
