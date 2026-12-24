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
	--sysconfdir=/etc \
	--localstatedir=/var \
	--disable-static \
	--disable-rpath \
	--enable-gui \
	--without-x \
	--without-gd \
	--without-libotf \
	--with-fontconfig \
	ac_cv_lib_Xft_XftDrawCreate=no \
	ac_cv_prog_HAVE_ISPELL=no
make
make DESTDIR=$PKG install
rm -f "$PKG/usr/lib/m17n/1.0/libmimx-anthy.so" \
	"$PKG/usr/bin/m17n-edit" "$PKG/usr/bin/m17n-view" "$PKG/usr/bin/m17n-dump"
