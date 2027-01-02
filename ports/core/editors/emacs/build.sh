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

./configure --prefix=/usr --sysconfdir=/etc --localstatedir=/var --libexecdir=/usr/lib \
	--disable-build-details \
	--with-pgtk \
	--with-cairo \
	--with-harfbuzz \
	--with-native-compilation=no \
	--with-tree-sitter \
	--with-modules \
	--with-threads \
	--with-sound=alsa \
	--with-file-notification=inotify \
	--with-dbus \
	--with-gsettings \
	--with-gnutls \
	--with-zlib \
	--with-xml2 \
	--with-sqlite3 \
	--with-lcms2 \
	--with-rsvg \
	--with-jpeg \
	--with-png \
	--with-tiff \
	--with-gif \
	--with-webp \
	--without-mailutils \
	--without-pop \
	--without-libotf \
	--without-gpm \
	--with-systemduserunitdir=no \
	--without-libsystemd \
	--without-selinux \
	--without-imagemagick \
	--without-gconf \
	--without-xwidgets

make -C lisp bootstrap-clean
make -C leim gen-clean
make -C admin/charsets gen-clean
make -C admin/grammars gen-clean
make -C admin/unidata clean gen-clean
make -C doc/misc orgclean
rm -rf info
shipped=$(find . -name '*.elc' -o -name '*loaddefs.el' -o -name '*.info')
if [ -n "$shipped" ]; then
	printf 'generated files of the archive are still here:\n%s\n' "$shipped" >&2
	exit 1
fi

make src
fixed=
if setarch -R true 2>/dev/null; then
	fixed="setarch -R"
fi
$fixed make -j1
make DESTDIR=$PKG install
rm $PKG/usr/share/emacs/$version/etc/emacs.service
