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

export PATH="/usr/lib/qt6/bin:$PATH"
./configure --prefix=/usr --sysconfdir=/etc --libdir=/usr/lib --disable-static \
	--enable-system-certs \
	--disable-binreloc \
	--disable-nls \
	--with-tls=gnutls \
	--with-guis="qt6 gtk3"
make QT_CXXFLAGS="-DQT_NO_DEBUG $(pkg-config --cflags Qt6Widgets)" QT_LIBS="$(pkg-config --libs Qt6Widgets)"
make DESTDIR=$PKG install
