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


pip3 install --ignore-installed --no-deps --no-index --root=$PKG --prefix=/usr "$_wheel"
install -Dm644 "$PKG"/usr/lib/python3*/site-packages/yt_dlp_ejs-$version.dist-info/licenses/LICENSE \
    "$PKG/usr/share/licenses/$name/LICENSE"
head -n 51 "$PKG"/usr/lib/python3*/site-packages/yt_dlp_ejs/yt/solver/lib.min.js \
    > "$PKG/usr/share/licenses/$name/NOTICE"
