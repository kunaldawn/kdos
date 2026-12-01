# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   KD's Homebrew Linux Distro
# ---------------------------------

mkdir build && cd build
../nspr/configure --prefix=/usr --libdir=/usr/lib \
	--with-mozilla --with-pthreads --enable-64bit --enable-ipv6 \
	--enable-optimize --disable-debug
make
make DESTDIR="$PKG" install

rm -f "$PKG"/usr/lib/*.a "$PKG"/usr/bin/compile-et.pl "$PKG"/usr/bin/prerr.properties

install -Dm644 "$SRC/nspr/LICENSE" "$PKG/usr/share/licenses/$name/LICENSE"
