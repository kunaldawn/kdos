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

patch -p1 -i "$PORT_SRC/no-auto-update.patch"

export LDFLAGS="$LDFLAGS -Wl,-z,stack-size=8388608"

for host in none gimp3; do
	cmake -S gmic-qt -B build-$host -G Ninja \
		-D CMAKE_INSTALL_PREFIX=/usr \
		-D CMAKE_BUILD_TYPE=Release \
		-D BUILD_WITH_QT6=ON \
		-D ENABLE_SYSTEM_GMIC=ON \
		-D GMIC_QT_HOST=$host \
		-D CMAKE_REQUIRE_FIND_PACKAGE_OpenMP=ON \
		-D CMAKE_REQUIRE_FIND_PACKAGE_X11=ON \
		-Wno-dev
	cmake --build build-$host
	DESTDIR=$PKG cmake --install build-$host
done

install -Dm644 gmic-qt/gmic_qt.desktop "$PKG/usr/share/applications/fr.greyc.gmic_qt.desktop"
for size in 16 32 48 64; do
	install -Dm644 gmic-qt/icons/application/$size-gmic_qt.png \
		"$PKG/usr/share/icons/hicolor/${size}x$size/apps/gmic_qt.png"
done
install -Dm644 gmic-qt/icons/application/gmic_qt.svg \
	"$PKG/usr/share/icons/hicolor/scalable/apps/gmic_qt.svg"
