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
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D BUILD_TESTING=OFF \
	-D KF_SKIP_PO_PROCESSING=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Holidays=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6CalendarCore=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Wallet=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6DBus=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_SharedMimeInfo=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_X11=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KGantt6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KChart6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Qca-qt6=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_PlasmaActivities=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_Java=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build

rm -r "$PKG/usr/share/calligraplan/java"
rm "$PKG/usr/lib/qt6/plugins/calligraplan/formatfilters/planmpxjimport.so"
rm "$PKG/usr/share/mime/packages/plan_mpxj_mimetype.xml"
