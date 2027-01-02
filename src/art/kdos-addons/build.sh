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

python3 -I "$PORT_SRC/genaddons.py" --kcolor "$LIBS/libkcolor/kcolor.h" \
	--palettes "$PORT_SRC/palettes.txt" --out "$PKG/usr/share"

install_tree() {
	(cd "$1" && find . -type f) | while IFS= read -r _f; do
		install -Dm644 "$1/${_f#./}" "$2/${_f#./}"
	done
}

for _d in "$PORT_SRC"/kwin/*/; do
	_d=${_d%/}
	install_tree "$_d" "$PKG/usr/share/kwin/scripts/${_d##*/}"
done
for _d in "$PORT_SRC"/plasmoids/*/; do
	_d=${_d%/}
	install_tree "$_d" "$PKG/usr/share/plasma/plasmoids/${_d##*/}"
done
for _d in "$PORT_SRC"/wallpapers/*/; do
	_d=${_d%/}
	install_tree "$_d" "$PKG/usr/share/plasma/wallpapers/${_d##*/}"
done

while read -r _a _ _ground _; do
	rsvg-convert -w 3840 -h 2160 -o "winter-$_a.png" \
		"$PKG/usr/share/wallpapers/org.kdos.winter.$_a/contents/images_dark/3840x2160.svg"
	install -d "$PKG/usr/share/kdos/greeter/$_a"
	kdos-theme greeter-picture "winter-$_a.png" "$PKG/usr/share/kdos/greeter/$_a/winter.png" "$_a"
	if [ "$_ground" = light ]; then
		rsvg-convert -w 3840 -h 2160 -o "lock-$_a.png" \
			"$PKG/usr/share/wallpapers/org.kdos.winter.$_a/contents/images/3840x2160.svg"
		kdos-theme lock-picture "lock-$_a.png" "$PKG/usr/share/kdos/greeter/$_a/lock-winter.png" "$_a"
	else
		ln -s winter.png "$PKG/usr/share/kdos/greeter/$_a/lock-winter.png"
	fi
done < <(kdos-theme accents --long)

install -Dm644 "$PORT_SRC/kdos-addons.notifyrc" \
	"$PKG/usr/share/knotifications6/kdos-addons.notifyrc"
install -Dm644 "$PORT_SRC/io.kdos.addons.metainfo.xml" \
	"$PKG/usr/share/metainfo/io.kdos.addons.metainfo.xml"
install -Dm644 "$PORT_SRC/LICENSE.notice" \
	"$PKG/usr/share/licenses/kdos-addons/LICENSE.notice"
