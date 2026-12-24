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

meson setup build --prefix=/usr --libdir=lib --buildtype=release \
	-Ddocs=disabled \
	-Dintrospection=disabled \
	-Davahi=enabled \
	-Dsystemdsystemunitdir= \
	-Dsysusersdir= \
	-Dudevrulesdir=/usr/lib/udev/rules.d
meson compile -C build
DESTDIR=$PKG meson install --no-rebuild -C build
rm -r "$PKG/usr/lib/udev"
