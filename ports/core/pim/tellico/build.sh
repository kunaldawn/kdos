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

patch -p1 -i "$PORT_SRC/no-startup-favicons.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D BUILD_TESTING=OFF \
	-D KF_SKIP_PO_PROCESSING=ON \
	-D ENABLE_CDTEXT=ON \
	-D ENABLE_BTPARSE=ON \
	-D ENABLE_WEBCAM=OFF \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Charts=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6FileMetaData=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6NewStuff=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KSaneWidgets6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KCddb6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Taglib=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Poppler=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Exempi=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_CDIO=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_Yaz=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_Btparse=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_Csv=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
