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

meson setup build --prefix=/usr --sysconfdir=/etc --libdir=lib \
	--buildtype=release \
	-Dlibburn=enabled \
	-Dlibisofs=enabled \
	-Dcdrdao=true \
	-Dgrowisofs=true \
	-Dcdrtools=false \
	-Dcdrkit=false \
	-Dplaylist=enabled \
	-Dpreview=enabled \
	-Dsearch=disabled
meson compile -C build
DESTDIR=$PKG meson install --no-rebuild -C build

find "$PKG/usr/share/help" -mindepth 1 -maxdepth 1 ! -name C -exec rm -rf {} +

cat > "$PKG/usr/share/applications/brasero.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Disc Burner (Brasero)
GenericName=Disc Burner and Copier
Comment=Create and copy CDs and DVDs
TryExec=brasero
Exec=env GDK_BACKEND=x11 brasero %U
Icon=brasero
Terminal=false
StartupNotify=true
StartupWMClass=Brasero
Categories=GTK;AudioVideo;DiscBurning;
Keywords=disc;cdrom;dvd;burn;audio;video;copy;brasero;
Actions=Image;Disc;Audio;

[Desktop Action Image]
Name=Burn an Image File
Exec=env GDK_BACKEND=x11 brasero --image

[Desktop Action Disc]
Name=Copy a Disc
Exec=env GDK_BACKEND=x11 brasero --copy

[Desktop Action Audio]
Name=Create an Audio Project
Exec=env GDK_BACKEND=x11 brasero --audio
DESKTOP
chmod 644 "$PKG/usr/share/applications/brasero.desktop"
