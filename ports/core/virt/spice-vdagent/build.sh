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

LIBSYSTEMD_LOGIN_CFLAGS="-I/usr/include/elogind" \
LIBSYSTEMD_LOGIN_LIBS="-lelogind" \
./configure --prefix=/usr --sysconfdir=/etc --localstatedir=/var \
	--with-session-info=systemd \
	--with-init-script=none \
	--with-gtk=yes \
	--with-gtk4=no \
	--enable-pciaccess \
	--disable-static-uinput
make
make DESTDIR="$PKG" install
