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

export XML_CATALOG_FILES=/etc/xml/catalog

./configure \
	--prefix=/usr --libexecdir=/usr/lib \
	--disable-glibtest \
	--disable-rofiles-fuse \
	--enable-introspection=no \
	--enable-man \
	--with-curl \
	--with-openssl \
	--with-gpgme \
	--without-soup \
	--without-soup3 \
	--without-composefs \
	--without-selinux \
	--without-avahi \
	--without-libmount \
	--without-libsystemd
make
make DESTDIR=$PKG install

rm -r "$PKG/etc/grub.d" "$PKG/usr/lib/ostree" "$PKG/usr/lib/libostree"
