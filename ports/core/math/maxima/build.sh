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

patch -p1 -i "$PORT_SRC/ecl-split-ldflags.patch"
patch -p1 -i "$PORT_SRC/packaged-share-binaries.patch"
patch -p1 -i "$PORT_SRC/ecl-lisp-extension.patch"

./configure \
	--prefix=/usr \
	--sysconfdir=/etc \
	--libexecdir=/usr/lib \
	--mandir=/usr/share/man \
	--infodir=/usr/share/maxima/$version/info \
	--enable-ecl \
	--with-default-lisp=ecl
make
make DESTDIR=$PKG install
rm "$PKG/usr/share/applications/Xmaxima.desktop" \
	"$PKG/usr/share/metainfo/net.sourceforge.maxima.xmaxima.appdata.xml"

for _package in draw numericalio linearalgebra graphs affine fmin_cobyla bf_fmin_cobyla minpack \
	hompack lapack lbfgs colnew dlsode fftpack5 nelder_mead decfp fft gentran; do
	./maxima-local --very-quiet --quit-on-error --batch-string="load(\"$_package\")\$"
done
_objects=$(dirname binary/*/ecl/*/share/draw)
_installed="$PKG/usr/lib/maxima/$version/binary-ecl/share"
(cd "$_objects" && find . -name '*.fas' -exec install -Dm755 {} "$_installed/{}" \;)
test -e "$_installed/draw/gnuplot.fas"
