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

patch -p1 -i "$PORT_SRC/user-installation-default.patch"
patch -p1 -i "$PORT_SRC/system-remote-without-helper.patch"

meson setup build --buildtype=release \
	--prefix=/usr --sysconfdir=/etc --localstatedir=/var --libdir=lib --libexecdir=/usr/lib \
	-Dsystem_bubblewrap=bwrap \
	-Dsystem_dbus_proxy=xdg-dbus-proxy \
	-Dsystem_fusermount=fusermount3 \
	-Dsystem_helper=disabled \
	-Dsystemd=disabled \
	-Dselinux_module=disabled \
	-Dmalcontent=disabled \
	-Dwayland_security_context=enabled \
	-Ddconf=enabled \
	-Dlibzstd=enabled \
	-Dseccomp=enabled \
	-Dxauth=enabled \
	-Dgir=disabled \
	-Dgtkdoc=disabled \
	-Ddocbook_docs=disabled \
	-Dman=enabled \
	-Dtests=false
meson compile -C build
DESTDIR=$PKG meson install --no-rebuild -C build

rm -r "$PKG/usr/lib/systemd" "$PKG/usr/lib/tmpfiles.d" \
	"$PKG/usr/bin/flatpak-bisect" "$PKG/usr/bin/flatpak-coredumpctl"
