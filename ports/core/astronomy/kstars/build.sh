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

patch -p1 -i "$PORT_SRC/default-scheme-icons.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D CMAKE_C_FLAGS_RELEASE="-O3 -DNDEBUG -g0" \
	-D CMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -g0" \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D BUILD_TESTING=OFF \
	-D KF_SKIP_PO_PROCESSING=ON \
	-D BUILD_WITH_QT6=ON \
	-D BUILD_KSTARS_LITE=OFF \
	-D BUILD_PYKSTARS=OFF \
	-D ENABLE_SENTRY=OFF \
	-D CCACHE_SUPPORT=OFF \
	-D CMAKE_REQUIRE_FIND_PACKAGE_CFitsio=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_INDI=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Nova=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_LibRaw=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_WCSLIB=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Graphs=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6GraphsWidgets=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Keychain=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_LibXISF=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build

desktop-file-edit \
	--set-key=StartupWMClass --set-value=org.kde.kstars \
	--set-key=Keywords --set-value='astronomy;planetarium;stars;planets;sky;telescope;ekos;indi;fits;' \
	"$PKG/usr/share/applications/org.kde.kstars.desktop"
