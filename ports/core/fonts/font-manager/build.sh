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
	-Dmanager=true \
	-Dviewer=true \
	-Dsearch-provider=false \
	-Dadwaita=false \
	-Dwebkit=false \
	-Dlibarchive=true \
	-Dyelp-doc=false \
	-Denable-nls=false \
	-Dunihan=true \
	-Dnautilus=false \
	-Dnemo=false \
	-Dthunar=false \
	-Dgtk-doc=false \
	-Dreproducible=true \
	-Dapp-armor=false
meson compile -C build
DESTDIR=$PKG meson install --no-rebuild -C build

cat > "$PKG/usr/share/applications/com.github.FontManager.FontManager.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Font Manager
GenericName=Font Manager
Comment=Browse, compare, enable and disable installed fonts
Exec=font-manager %u
Icon=com.github.FontManager.FontManager
Terminal=false
StartupNotify=true
StartupWMClass=com.github.FontManager.FontManager
Categories=GTK;Utility;Graphics;
Keywords=font;typeface;glyph;character;preview;compare;
EOF
cat > "$PKG/usr/share/applications/com.github.FontManager.FontViewer.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Font Viewer
GenericName=Font Viewer
Comment=Preview a font file and install it for this user
Exec=/usr/libexec/font-manager/font-viewer %u
Icon=com.github.FontManager.FontViewer
Terminal=false
StartupNotify=true
StartupWMClass=com.github.FontManager.FontViewer
MimeType=font/ttf;font/otf;font/collection;
Categories=GTK;Utility;Graphics;
Keywords=font;typeface;glyph;preview;install;
EOF
chmod 644 "$PKG/usr/share/applications/com.github.FontManager.FontManager.desktop" \
	"$PKG/usr/share/applications/com.github.FontManager.FontViewer.desktop"
