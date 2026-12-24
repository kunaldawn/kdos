# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   KD's Homebrew Linux Distro
# ---------------------------------

autoconf
patch -p1 -i "$PORT_SRC/flex27-yyread.patch"

export LDFLAGS="$LDFLAGS -Wl,--strip-debug"
./configure --prefix=/usr \
	--with-solver='z3 --in' \
	--disable-jemalloc \
	--disable-tcmalloc \
	OBJCACHE=ccache
make
make DESTDIR=$PKG install
