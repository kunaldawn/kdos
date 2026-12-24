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

install -d "$PKG/usr/share/rime-data"
install -m644 *.yaml "$PKG/usr/share/rime-data/"
install -m644 "$SRC_ROOT/rime-essay-$_essay/essay.txt" "$PKG/usr/share/rime-data/"
for d in luna-pinyin-$_luna stroke-$_stroke bopomofo-$_bopomofo cangjie-$_cangjie terra-pinyin-$_terra; do
	install -m644 "$SRC_ROOT/rime-$d"/*.yaml "$PKG/usr/share/rime-data/"
done
