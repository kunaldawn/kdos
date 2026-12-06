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

kdos-sfx render "$PKG/usr/share/sounds/kdos/stereo"
kdos-sfx render "$PKG/usr/share/sounds/kdos-winter/stereo" --voice winter

install -Dm644 "$PORT_SRC/index.theme" "$PKG/usr/share/sounds/kdos/index.theme"
install -Dm644 "$PORT_SRC/winter.theme" "$PKG/usr/share/sounds/kdos-winter/index.theme"
