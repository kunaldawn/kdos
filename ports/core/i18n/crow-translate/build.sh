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

patch -p1 -i "$PORT_SRC/local-engine-default.patch"
patch -p1 -i "$PORT_SRC/qt-speech-default.patch"
patch -p1 -i "$PORT_SRC/espeak-ng-flags.patch"
patch -p1 -i "$PORT_SRC/sysv-shared-memory.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D CMAKE_SKIP_RPATH=ON \
	-D QT_BIN_DIR=/usr/lib/qt6/bin \
	-D WITH_PORTABLE_MODE=OFF \
	-D WITH_KWAYLAND=ON \
	-D WITH_KICONTHEMES=ON \
	-D WITH_TTS=ON \
	-D WITH_PIPER_TTS=ON \
	-D ESPEAKNG_USE_SYSTEM=OFF \
	-D BUILD_TESTING=OFF \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
