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

export WORKRAVE_BUILD_DATETIME="$(date -u -d "@$SOURCE_DATE_EPOCH" +%Y-%m-%dT%H:%M:%S+00:00)"
cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_INSTALL_SYSCONFDIR=/etc \
	-D CMAKE_BUILD_TYPE=Release \
	-D WITH_UI=Gtk+3 \
	-D WITH_CCACHE=OFF \
	-D WITH_TESTS=OFF \
	-D WITH_DBUS=ON \
	-D WITH_WAYLAND=ON \
	-D WITH_GSTREAMER=ON \
	-D WITH_PULSE=ON \
	-D WITH_DBUSMENU=ON \
	-D WITH_APPINDICATOR=ON \
	-D WITH_INDICATOR=OFF \
	-D WITH_GNOME_CLASSIC_PANEL=OFF \
	-D WITH_GNOME_SHELL=OFF \
	-D WITH_MATE=OFF \
	-D WITH_XFCE4=OFF \
	-D CMAKE_CXX_STANDARD_LIBRARIES=-lintl \
	-D CMAKE_REQUIRE_FIND_PACKAGE_fmt=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_spdlog=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_Git=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
rm -r "$PKG/etc" "$PKG/usr/share/cinnamon"
rm "$PKG"/usr/lib/libworkrave-*private-1.0.so*
install -Dm644 "$PORT_SRC/workrave.gschema.override" \
	"$PKG/usr/share/glib-2.0/schemas/50_workrave.gschema.override"
