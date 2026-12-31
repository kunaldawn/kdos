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

./configure \
	--prefix=/usr \
	--libdir=/usr/lib \
	--mandir=/usr/share/man \
	--infodir=/usr/share/info \
	--enable-shared \
	--disable-rpath \
	--enable-threads=yes \
	--enable-boehm=system \
	--enable-libatomic=included \
	--enable-gmp=system \
	--enable-unicode=32 \
	--enable-c99complex=yes \
	--enable-manual=info \
	--with-dffi=system \
	--with-tcp=yes \
	--with-serve-event=yes \
	--with-clos-streams=yes \
	--with-asdf=yes \
	--with-cmp=yes \
	--with-debug-cflags=no \
	--with-x=no
make
make DESTDIR=$PKG install
