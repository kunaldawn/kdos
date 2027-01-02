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

meson setup _build --prefix=/usr --libdir=lib --buildtype=release \
	-Drelocatable-bundle=no \
	-Dopenmp=true \
	-Dexiv2=true \
	-Dlibgit2=true \
	-Dlibraw=true \
	-Dlibtiff=true \
	-Dlibjpeg=true \
	-Dlibjxl=true \
	-Dlibpng=true \
	-Dlibheif=true \
	-Dffmpeg=true \
	-Dlibcurl=true \
	-DlibXISF=true \
	-Dffms2=true \
	-Dcriterion=false \
	-Darch_native=false
meson compile -C _build
DESTDIR=$PKG meson install --no-rebuild -C _build
