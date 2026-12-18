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
	-D CONFIG_QT6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6=ON \
	-D CONFIG_ALSA_MIDI=ON \
	-D CONFIG_SYSTEM_TRAY=ON \
	-D CONFIG_XUNIQUE=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
