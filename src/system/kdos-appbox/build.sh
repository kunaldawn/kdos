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

gcc $CFLAGS -O2 -std=c11 -D_GNU_SOURCE -Wall -Wextra \
	-I"$LIBS/libkbase" -I"$LIBS/libktui" -I"$LIBS/libkcolor" \
	-I"$LIBS/libkxdg" -I"$PORT_SRC" -o kdos-appbox \
	"$PORT_SRC/main.c" "$PORT_SRC/util.c" "$PORT_SRC/box.c" \
	"$PORT_SRC/catalogue.c" "$PORT_SRC/store.c" \
	"$PORT_SRC/app.c" "$PORT_SRC/launchers.c" "$PORT_SRC/mimepkg.c" \
	"$PORT_SRC/open.c" "$PORT_SRC/pack.c" \
	"$PORT_SRC/box_cmd.c" "$PORT_SRC/boxjson.c" "$PORT_SRC/boxmake.c" \
	"$PORT_SRC/rundir.c" "$PORT_SRC/keeper.c" \
	"$PORT_SRC/rules.c" "$PORT_SRC/session.c" "$PORT_SRC/throwaway.c" \
	"$PORT_SRC/appimage.c" \
	"$PORT_SRC/boxtest.c" \
	"$LIBS"/libkbase/*.c "$LIBS"/libktui/*.c "$LIBS"/libkcolor/*.c \
	"$LIBS"/libkxdg/*.c $LDFLAGS
install -Dm755 kdos-appbox "$PKG/usr/local/bin/kdos-appbox"
install -Dm755 "$PORT_SRC/run-media.sh" "$PKG/etc/init.d/16_run-media.sh"
install -Dm755 "$PORT_SRC/mqueue.sh" "$PKG/etc/init.d/16_mqueue.sh"
install -Dm644 "$PORT_SRC/catalogue" \
	"$PKG/usr/share/kdos/appstore/catalogue"
install -Dm644 "$PORT_SRC/bases" "$PKG/usr/share/kdos/appstore/bases"
ln -s kdos-appbox "$PKG/usr/local/bin/kdos-box"
ln -s kdos-appbox "$PKG/usr/local/bin/xdg-open"
