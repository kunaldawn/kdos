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

patch -p1 -i "$PORT_SRC/glob-brace.patch"
patch -p1 -i "$PORT_SRC/reproducible-signature.patch"

latex=no HELP2MAN=: ./configure \
	--prefix=/usr \
	--enable-openmp \
	--with-openexr \
	--with-dl=dl \
	--without-tcmalloc \
	--without-dmalloc
make -C src
make -C src DESTDIR=$PKG install
