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
	-D CMAKE_BUILD_TYPE=Release \
	-D BUILD_TESTING=OFF \
	-D BUILD_WITH_QT6=ON \
	-D WITH_APPS="KDE;CLI" \
	-D WITH_LIBDIR=lib/kid3 \
	-D WITH_TAGLIB=ON \
	-D WITH_FLAC=ON \
	-D WITH_VORBIS=ON \
	-D WITH_MP4V2=OFF \
	-D WITH_CHROMAPRINT=ON \
	-D WITH_FFMPEG=ON \
	-D WITH_READLINE=ON \
	-D WITH_DBUS=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
