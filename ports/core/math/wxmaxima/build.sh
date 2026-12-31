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

patch -p1 -i "$PORT_SRC/app-id.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D CMAKE_DISABLE_FIND_PACKAGE_Doxygen=ON \
	-D PANDOC=PANDOC-NOTFOUND \
	-D WXM_DISABLE_WEBVIEW=OFF \
	-D WXM_DISABLE_QA=OFF \
	-D WXM_ENABLE_PRECOMPILED_HEADERS=OFF \
	-D WXM_INTERPROCEDURAL_OPTIMIZATION=OFF \
	-D WXM_UNIT_TESTS=OFF \
	-D WXM_USE_AI_TOOLS=OFF \
	-D WXM_USE_FRIBIDI=ON \
	-D WXM_EMBED_TRANSLATIONS=OFF \
	-D WXM_EMBED_HELP=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
