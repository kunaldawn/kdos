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

LIBS="$PORT_SRC/../../libs"

gcc $CFLAGS -O2 -std=gnu11 -D_GNU_SOURCE -Wall -Wextra \
	-I"$LIBS/libkbase" -I"$LIBS/libkpkg" -I"$LIBS/libksig" -I"$PORT_SRC" \
	-o kpkg \
	"$PORT_SRC"/*.c "$LIBS"/libkbase/*.c "$LIBS"/libkpkg/*.c \
	"$LIBS"/libksig/*.c "$LIBS"/libksig/monocypher/*.c $LDFLAGS

install -Dm755 kpkg "$PKG/usr/bin/kpkg"
for t in kpkgadd kpkgbuild kpkgdel kpkgdepends; do
	ln -s kpkg "$PKG/usr/bin/$t"
done

install -Dm755 "$PORT_SRC/etc-defaults" "$PKG/usr/lib/kdos/etc-defaults"
conf="$PKG/usr/share/kdos/etc-default/$name/etc/kpkg.conf"
install -Dm644 /dev/null "$conf"
printf '%s\nFACETS="${KPKG_FACETS:-run}"\n' \
	"$(awk '!/^FACETS=/' "$PORT_SRC/kpkg.conf")" > "$conf"

install -Dm644 "$LIBS/libksig/monocypher/LICENCE.md" \
	"$PKG/usr/share/licenses/$name/monocypher-LICENCE.md"
