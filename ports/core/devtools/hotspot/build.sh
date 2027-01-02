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

patch -p1 -i "$PORT_SRC/pid-t.patch"

export LDFLAGS="$LDFLAGS -Wl,-z,stack-size=8388608"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D QT6_BUILD=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Zstd=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Archive=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6SyntaxHighlighting=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KGraphViewerPart=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_QCustomPlot=ON \
	-Wno-dev
cmake --build build --target hotspot hotspot-perfparser
DESTDIR=$PKG cmake --install build
install -Dm644 3rdparty/perfparser/LICENSE.GPLv3 "$PKG/usr/share/licenses/$name/LICENSE.GPLv3"
