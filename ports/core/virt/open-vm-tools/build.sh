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

patch -p1 -i "$PORT_SRC/musl.patch"
autoreconf -vif

./configure --prefix=/usr --sysconfdir=/etc --localstatedir=/var \
	--disable-static \
	--without-x \
	--without-kernel-modules \
	--without-pam \
	--disable-vgauth \
	--without-xmlsec1 \
	--without-icu \
	--without-dnet \
	--with-tirpc \
	--with-fuse=fuse3 \
	--enable-resolutionkms \
	--enable-vmwgfxctrl \
	--disable-deploypkg \
	--disable-containerinfo \
	--disable-servicediscovery \
	--disable-salt-minion \
	--disable-libappmonitor \
	--disable-tests \
	--disable-docs \
	--disable-werror \
	--disable-glibc-check \
	--with-udev-rules-dir=/usr/lib/udev/rules.d
make
make DESTDIR="$PKG" install

rm "$PKG/etc/pam.d/vmtoolsd"
rmdir "$PKG/etc/pam.d"
install -Dm644 "$PORT_SRC/tools.conf" "$PKG/etc/vmware-tools/tools.conf"
