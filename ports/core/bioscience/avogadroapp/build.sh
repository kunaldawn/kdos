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

mkdir -p "$SRC_ROOT/avogadro-i18n/avogadroapp" "$SRC_ROOT/avogadro-i18n/avogadrolibs"
cmake -S . -B build -G Ninja \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX=/usr \
	-DCMAKE_INSTALL_LIBDIR=lib \
	-DCMAKE_SKIP_INSTALL_RPATH=ON \
	-DENABLE_RPATH=OFF \
	-DENABLE_TESTING=OFF \
	-DBUILD_DOCUMENTATION=OFF \
	-DBUILD_SHARED_LIBS=ON \
	-DQT_VERSION=6 \
	-DAVOGADRO_RELEASE_BUILD=ON \
	-DUSE_PLOTTER=OFF \
	-DAvogadro_ENABLE_RPC=ON \
	-DOpenGL_GL_PREFERENCE=GLVND
cmake --build build
DESTDIR=$PKG cmake --install build
