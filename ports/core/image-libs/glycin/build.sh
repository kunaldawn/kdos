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

tar xf $PORT_SRC/${name}-vendor-${version}.tar.xz
export RUSTFLAGS="-C target-feature=-crt-static"
export LIBCLANG_PATH=/usr/lib
export CARGO_NET_OFFLINE=true

meson setup build --prefix=/usr --sysconfdir=/etc --libdir=lib --libexecdir=libexec \
	--buildtype=release \
	-Dprofile=release \
	-Dglycin-loaders=true \
	-Dloaders=glycin-heif,glycin-image-rs,glycin-jxl,glycin-svg \
	-Dlibglycin=true \
	-Dlibglycin-gtk4=true \
	-Dglycin-thumbnailer=true \
	-Dintrospection=true \
	-Dvapi=true \
	-Dcapi_docs=false \
	-Dtests=false
meson compile -C build
DESTDIR=$PKG meson install --no-rebuild -C build
