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
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX=/usr \
	-DCMAKE_INSTALL_LIBDIR=lib \
	-DCMAKE_SKIP_INSTALL_RPATH=ON \
	-DBUILD_SHARED_LIBS=ON \
	-DBUILD_TESTING=OFF \
	-DF3D_LINUX_GENERATE_MAN=ON \
	-DF3D_USE_EXTERNAL_NLOHMANN_JSON=ON \
	-DF3D_MODULE_EXR=ON \
	-DF3D_MODULE_WEBP=ON \
	-DF3D_MODULE_FFMPEG=ON \
	-DF3D_MODULE_RAYTRACING=OFF \
	-DF3D_PLUGIN_BUILD_ALEMBIC=ON \
	-DF3D_PLUGIN_BUILD_ASSIMP=ON \
	-DF3D_PLUGIN_BUILD_DRACO=ON \
	-DF3D_PLUGIN_BUILD_HDF=ON \
	-DF3D_PLUGIN_BUILD_OCCT=ON \
	-DF3D_PLUGIN_BUILD_USD=OFF \
	-DF3D_PLUGIN_BUILD_VDB=OFF \
	-DF3D_PLUGIN_BUILD_PDAL=OFF \
	-DF3D_PLUGIN_BUILD_WEBIFC=OFF
cmake --build build
DESTDIR=$PKG cmake --install build
