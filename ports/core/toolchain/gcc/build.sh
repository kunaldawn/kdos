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

patch -p1 --no-backup-if-mismatch -i "$PORT_SRC/t-linux64-lib.patch"
patch -p1 --no-backup-if-mismatch -i "$PORT_SRC/libstdcxx-generic-locale-names.patch"

mkdir -v build
cd       build

../configure \
	--prefix=/usr \
	--libexecdir=/usr/lib \
	--enable-languages=c,c++,fortran,lto \
	--disable-bootstrap \
	--with-system-zlib \
	--without-zstd \
	--without-isl \
	--enable-linker-build-id \
	--disable-nls \
	--disable-multilib \
	--enable-threads=posix \
	--enable-__cxa_atexit \
	--enable-default-pie \
	--enable-default-ssp \
	--enable-host-pie \
	--enable-host-bind-now \
	-with-pkgversion="KDOS" \
	CFLAGS_FOR_TARGET="${CFLAGS/-std=gnu[0-9][0-9]/}" \
	CXXFLAGS_FOR_TARGET="$CXXFLAGS" \
	LDFLAGS_FOR_TARGET="$LDFLAGS"
make
make DESTDIR=$PKG install

install -m644 ../gcc/doc/{gcc,g++,gfortran}.1 -t "$PKG/usr/share/man/man1"
install -d "$PKG/usr/share/info"
install -m644 ../gcc/doc/{gcc,gccint,cpp,cppinternals}.info ../gcc/fortran/gfortran.info \
	-t "$PKG/usr/share/info"
rm -f "$PKG/usr/share/info/gccinstall.info"

ln -sv /usr/bin/gcc $PKG/usr/bin/cc

install -d "$PKG/usr/share/gdb/auto-load/usr/lib"
mv "$PKG"/usr/lib/libstdc++.so.*-gdb.py "$PKG/usr/share/gdb/auto-load/usr/lib/"

find "$PKG/usr/bin" "$PKG/usr/lib" -type f -print0 |
	while IFS= read -r -d '' f; do
		IFS= read -r -n 4 magic < "$f" || :
		case $magic in
		$'\177ELF' | '!<ar') strip --strip-debug --enable-deterministic-archives "$f" ;;
		esac
	done
