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

meson setup build --buildtype=release \
	--prefix=/usr --sysconfdir=/etc --libdir=lib --libexecdir=lib \
	-Dbackend-headless=true \
	-Dbackend-wayland=true \
	-Dbackend-drm=false \
	-Dbackend-x11=false \
	-Dbackend-rdp=false \
	-Dbackend-vnc=false \
	-Dbackend-pipewire=false \
	-Dbackend-default=headless \
	-Drenderer-gl=false \
	-Drenderer-vulkan=false \
	-Dxwayland=false \
	-Dsystemd=false \
	-Dshell-desktop=true \
	-Dshell-ivi=false \
	-Dshell-kiosk=false \
	-Dshell-lua=false \
	-Dcolor-management-lcms=true \
	-Dimage-jpeg=false \
	-Dimage-webp=false \
	-Dtools=debug \
	-Ddemo-clients=false \
	-Dsimple-clients=[] \
	-Dtests=false \
	-Ddoc=false
meson compile -C build
DESTDIR=$PKG meson install --no-rebuild -C build
rm -r "$PKG/usr/share/wayland-sessions"
