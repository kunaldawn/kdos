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
	-D BUILD_WITH_QT6=ON \
	-D CCACHE_PROGRAM= \
	-D ENABLE_WOOB=OFF \
	-D ENABLE_SQLCIPHER=OFF \
	-D CMAKE_REQUIRE_FIND_PACKAGE_QGpgmeQt6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Sql=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Concurrent=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6QuickWidgets=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Holidays=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Contacts=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6Akonadi=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6IdentityManagementCore=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KChart6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_aqbanking=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_gwenhywfar=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_gwengui-cpp=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_gwengui-qt6=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_LibIcal=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_PlasmaActivities=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_Doxygen=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build

for plugin in ofximporter kbanking; do
	test -e "$PKG/usr/lib/qt6/plugins/kmymoney_plugins/$plugin.so"
done
