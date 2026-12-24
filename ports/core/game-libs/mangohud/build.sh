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

meson setup build --prefix=/usr --libdir=lib \
	--buildtype=release \
	-Duse_system_spdlog=enabled \
	-Dwith_nvml=disabled \
	-Dwith_xnvctrl=disabled \
	-Dwith_x11=enabled \
	-Dwith_wayland=enabled \
	-Dwith_dbus=enabled \
	-Dmangoplot=disabled \
	-Dmangoapp=false \
	-Dmangohudctl=false \
	-Ddynamic_string_tokens=false \
	-Dtests=disabled
meson compile -C build
DESTDIR=$PKG meson install --no-rebuild -C build
