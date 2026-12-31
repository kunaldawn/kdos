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
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D OPTIMIZE=portable \
	-D BUILD_TESTING=OFF \
	-D BUILD_BENCH=OFF \
	-D BUILDTIME=OFF \
	-D CCACHE_SUPPORT=OFF \
	-D MOLD_SUPPORT=OFF \
	-D LLD_SUPPORT=OFF \
	-D QT6=ON \
	-D QML=OFF \
	-D DOWNLOAD_MANUAL=OFF \
	-D FFMPEG=ON \
	-D STEM=ON \
	-D ENGINEPRIME=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_DjInterop=ON \
	-D KEYFINDER=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_KeyFinder=ON \
	-D LOCALECOMPARE=ON \
	-D PORTMIDI=ON \
	-D RUBBERBAND=ON \
	-D LILV=ON \
	-D OPUS=ON \
	-D MAD=ON \
	-D MODPLUG=ON \
	-D WAVPACK=ON \
	-D FAAD=OFF \
	-D QTKEYCHAIN=ON \
	-D HID=ON \
	-D hidapi_LIBRARY=/usr/lib/libhidapi-hidraw.so \
	-D BULK=ON \
	-D BATTERY=ON \
	-D BROADCAST=ON \
	-D VINYLCONTROL=ON \
	-D INSTALL_USER_UDEV_RULES=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build

desktop-file-edit \
	--set-key=Exec --set-value="mixxx %F" \
	--remove-key=Version \
	"$PKG/usr/share/applications/org.mixxx.Mixxx.desktop"
