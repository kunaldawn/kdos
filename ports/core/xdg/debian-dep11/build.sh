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

install -Dm644 "$name-$version.yml.gz" "$PKG/usr/share/swcatalog/yaml/debian-trixie-main.yml.gz"
install -dm755 "$PKG/usr/share/swcatalog/icons/debian-trixie-main/64x64"
tar -xzf "$PORT_SRC/$name-icons-$version.tar.gz" -C "$PKG/usr/share/swcatalog/icons/debian-trixie-main/64x64" --no-same-owner
chmod 644 "$PKG/usr/share/swcatalog/icons/debian-trixie-main/64x64/"*
