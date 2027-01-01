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

patch -p1 -i "$PORT_SRC/no-uinput-grant.patch"

pip3 install --ignore-installed --no-deps --no-index --no-build-isolation --root=$PKG --prefix=/usr .

cat > "$PKG/usr/share/applications/solaar.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Solaar
GenericName=Logitech Device Manager
Comment=Pair Logitech wireless keyboards and mice, and change their settings
TryExec=solaar
Exec=solaar
Icon=solaar
Terminal=false
StartupNotify=true
StartupWMClass=solaar
Categories=GTK;Utility;
Keywords=logitech;unifying;bolt;lightspeed;receiver;mouse;keyboard;battery;dpi;
DESKTOP
chmod 644 "$PKG/usr/share/applications/solaar.desktop"
