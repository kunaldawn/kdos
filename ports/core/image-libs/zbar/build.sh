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

meson setup build \
	--prefix=/usr \
	--libdir=lib \
	--buildtype=release \
	-Dlibrary_type=shared \
	-Dgtk=no \
	-Dqt=false \
	-Djava=disabled \
	-Dpython=no \
	-Dgir=false \
	-Dx11=enabled \
	-Dxshm=enabled \
	-Dxv=disabled \
	-Dvideo=true \
	-Dimagemagick=enabled \
	-Dgraphicsmagick=disabled \
	-Djpeg=enabled \
	-Ddbus=enabled \
	-Ddoc=true \
	-Dnls=enabled \
	-Dbuild_tests=false
grep -q '^#define HAVE_LIBV4L2_H 1' build/config.h
meson compile -C build
DESTDIR=$PKG meson install --no-rebuild -C build
test -e "$PKG/usr/share/man/man1/zbarimg.1"

install -d "$PKG/usr/share/applications"
cat > "$PKG/usr/share/applications/zbarcam.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Barcode Scanner
GenericName=QR and Barcode Reader
Comment=Read QR codes and barcodes held up to the camera
Exec=zbarcam
Icon=camera-web
Terminal=true
NoDisplay=true
Categories=AudioVideo;Video;
Keywords=qr;barcode;scan;camera;zbar;
DESKTOP
chmod 644 "$PKG/usr/share/applications/zbarcam.desktop"
