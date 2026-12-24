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

cmake -S prboom2 -B build -G Ninja \
	-DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX=/usr \
	-DCMAKE_INSTALL_LIBDIR=lib \
	-DENABLE_PACKAGING=OFF \
	-DSTRICT_FIND=ON \
	-DWITH_FLUIDSYNTH=ON \
	-DWITH_IMAGE=ON \
	-DWITH_MAD=ON \
	-DWITH_PORTMIDI=ON \
	-DWITH_VORBISFILE=ON \
	-DWITH_XMP=ON
cmake --build build
DESTDIR=$PKG cmake --install build
install -Dm644 prboom2/COPYING "$PKG/usr/share/licenses/$name/COPYING"

cat > "$PKG/usr/share/applications/dsda-doom.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=DSDA-Doom
GenericName=First Person Shooter
Comment=Play Doom and Boom-compatible maps, with demo recording for speedruns
Exec=dsda-doom %F
Icon=dsda-doom
Terminal=false
StartupWMClass=dsda-doom
Categories=Game;ActionGame;
MimeType=application/x-doom-wad;
Keywords=first;person;shooter;doom;boom;mbf;prboom;freedoom;
DESKTOP
chmod 644 "$PKG/usr/share/applications/dsda-doom.desktop"
