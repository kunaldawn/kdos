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


make PREFIX=/usr SCRIPT_PATH=/usr/share/vpnc-scripts/vpnc-script
make PREFIX=/usr DESTDIR=$PKG \
	SCRIPT_PATH=/usr/share/vpnc-scripts/vpnc-script install

rm -rf "$PKG/usr/lib/systemd" "$PKG/etc/vpnc/default.conf"
