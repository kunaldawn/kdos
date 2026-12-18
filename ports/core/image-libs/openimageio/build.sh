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

cmake -S "$SRC_ROOT/robin-map-$_robinmap" -B robin-map-build -DCMAKE_INSTALL_PREFIX="$PWD/robin-map-stage"
cmake --install robin-map-build

mkdir build && cd build
cmake .. -G Ninja -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX=/usr \
	-DCMAKE_INSTALL_LIBDIR=lib \
	-DCMAKE_SKIP_INSTALL_RPATH=ON \
	-DBUILD_SHARED_LIBS=ON \
	-DBUILD_TESTING=OFF \
	-DOIIO_BUILD_TESTS=OFF \
	-DOIIO_BUILD_TOOLS=ON \
	-DSTOP_ON_WARNING=OFF \
	-DUSE_CCACHE=OFF \
	-DINSTALL_FONTS=OFF \
	-DINSTALL_DOCS=ON \
	-DOpenImageIO_BUILD_MISSING_DEPS= \
	-DRobinmap_DIR="$PWD/../robin-map-stage/share/cmake/tsl-robin-map" \
	-DUSE_EXTERNAL_PUGIXML=ON \
	-DUSE_PYTHON=ON \
	-DOIIO_PYTHON_BINDINGS_BACKEND=pybind11 \
	-Dpybind11_DIR="$(python3 -m pybind11 --cmakedir)" \
	-DUSE_QT=OFF \
	-DUSE_FFMPEG=ON \
	-DUSE_FREETYPE=ON \
	-DUSE_GIF=ON \
	-DUSE_JXL=ON \
	-DUSE_LIBHEIF=ON \
	-DUSE_LIBRAW=ON \
	-DUSE_OPENCOLORIO=ON \
	-DUSE_OPENJPEG=ON \
	-DUSE_OPENVDB=ON \
	-DUSE_TBB=ON \
	-DUSE_WEBP=ON \
	-DCMAKE_REQUIRE_FIND_PACKAGE_WebP=ON \
	-DUSE_PTEX=OFF \
	-DUSE_OPENCV=OFF \
	-DUSE_DCMTK=OFF \
	-DUSE_LIBUHDR=OFF \
	-DUSE_OPENJPH=OFF \
	-DUSE_R3DSDK=OFF \
	-DUSE_NUKE=OFF
ninja
DESTDIR=$PKG ninja install
