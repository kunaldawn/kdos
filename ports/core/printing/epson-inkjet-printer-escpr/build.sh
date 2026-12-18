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


bsdtar -xOf "$_rpm" "$name-$version-1.tar.gz" | tar -xz --strip-components=1
patch -p1 --no-backup-if-mismatch -i "$PORT_SRC/implicit-declarations.patch"

autoreconf -fi
./configure \
	--prefix=/usr \
	--disable-static \
	--with-cupsfilterdir=/usr/lib/cups/filter \
	--with-cupsppddir=/usr/share/ppd
make
make DESTDIR=$PKG install
