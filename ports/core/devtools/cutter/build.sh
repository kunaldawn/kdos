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

patch -p1 -i "$PORT_SRC/python-plugin-type.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D CUTTER_QT=6 \
	-D CUTTER_USE_BUNDLED_RIZIN=OFF \
	-D CUTTER_USE_ADDITIONAL_RIZIN_PATHS=OFF \
	-D CUTTER_ENABLE_PYTHON=ON \
	-D CUTTER_ENABLE_PYTHON_BINDINGS=ON \
	-D CUTTER_ENABLE_KSYNTAXHIGHLIGHTING=ON \
	-D CUTTER_ENABLE_GRAPHVIZ=ON \
	-D CUTTER_ENABLE_DEPENDENCY_DOWNLOADS=OFF \
	-D CUTTER_ENABLE_PACKAGING=OFF \
	-D CUTTER_INCLUDE_GIT_HASH=OFF \
	-D CUTTER_EXTRA_PLUGIN_DIRS=/usr/lib/cutter/plugins
cmake --build build
DESTDIR=$PKG cmake --install build
