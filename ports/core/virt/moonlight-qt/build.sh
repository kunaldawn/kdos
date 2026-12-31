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

mkdir -p tree
tar xf "$PORT_SRC/$name-$version.tar.gz" -C tree
cd tree
patch -p1 -i "$PORT_SRC/no-mapping-download.patch"

qmake6 moonlight-qt.pro \
	PREFIX=/usr \
	CONFIG+=release \
	CONFIG+=disable-libvdpau \
	CONFIG+=disable-mmal \
	-after CONFIG-=force_debug_info
make release
make INSTALL_ROOT="$PKG" install
install -Dm644 LICENSE "$PKG/usr/share/licenses/$name/LICENSE"
