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

for p in ffmpeg-avfft qt6-widgets-private color-dialog-crash webvtt-cue-crash null-waveform-times open-vtt-argument dark-duration-colour bundled-icon-colour; do
	patch -p1 -i "$PORT_SRC/$p.patch"
done

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D QT_MAJOR_VERSION=6 \
	-D BUILD_TESTING=OFF \
	-D KF_SKIP_PO_PROCESSING=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_ICU=ON \
	-D CMAKE_DISABLE_FIND_PACKAGE_PocketSphinx=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build

rm "$PKG/usr/share/mime/packages/subtitlecomposer.xml"
cat > "$PKG/usr/share/mime/packages/subtitlecomposer.xml" <<'MIME'
<?xml version="1.0" encoding="UTF-8"?>
<mime-info xmlns="http://www.freedesktop.org/standards/shared-mime-info">
	<mime-type type="application/x-vobsub">
		<comment>VobSub subtitle index</comment>
		<sub-class-of type="text/plain"/>
		<generic-icon name="text-x-generic"/>
		<magic priority="50">
			<match type="string" value="# VobSub index file" offset="0"/>
		</magic>
	</mime-type>
	<mime-type type="application/x-pgs">
		<comment>Blu-ray subtitles</comment>
		<generic-icon name="text-x-generic"/>
		<magic priority="50">
			<match type="big32" value="0x50470000" mask="0xffffff00" offset="0"/>
		</magic>
		<glob pattern="*.sup"/>
	</mime-type>
</mime-info>
MIME

rm "$PKG/usr/share/applications/org.kde.subtitlecomposer.desktop"
cat > "$PKG/usr/share/applications/org.kde.subtitlecomposer.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Subtitle Composer
GenericName=Subtitle Editor
Comment=Write, time and translate subtitles against the video
Exec=subtitlecomposer %f
Icon=subtitlecomposer
Terminal=false
StartupWMClass=org.kde.subtitlecomposer
MimeType=application/x-subrip;text/x-ssa;text/vtt;text/x-microdvd;text/x-mpsub;text/x-subviewer;application/x-vobsub;application/x-pgs;
Categories=Qt;KDE;AudioVideo;AudioVideoEditing;
Keywords=subtitle;caption;srt;ssa;ass;vtt;sub;timing;waveform;translate;
DESKTOP
chmod 644 "$PKG/usr/share/mime/packages/subtitlecomposer.xml" \
	"$PKG/usr/share/applications/org.kde.subtitlecomposer.desktop"
