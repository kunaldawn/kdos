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

python3 pkgutils.py sample

pip3 install --ignore-installed --no-deps --no-index --no-build-isolation --root=$PKG --prefix=/usr .

install -Dm644 -t "$PKG/usr/share/applications" setup/data/novelwriter.desktop
install -Dm644 setup/data/x-novelwriter-project.xml "$PKG/usr/share/mime/packages/novelwriter.xml"
install -d "$PKG/usr/share/icons"
cp -r setup/data/hicolor "$PKG/usr/share/icons/"
install -Dm644 -t "$PKG/usr/share/licenses/$name" setup/LICENSE-Apache-2.0.txt
