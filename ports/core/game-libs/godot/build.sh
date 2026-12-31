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

patch -p1 -i "$PORT_SRC/wayland-first.patch"
patch -p1 -i "$PORT_SRC/one-app-id.patch"
patch -p1 -i "$PORT_SRC/system-export-templates.patch"

export BUILD_NAME=kdos

_common=(
	platform=linuxbsd
	arch=x86_64
	production=yes
	lto=none
	debug_symbols=no
	wayland=yes
	x11=yes
	libdecor=yes
	accesskit=no
	execinfo=no
	engine_update_check=no
	progress=no
	"cflags=$CFLAGS"
	"cxxflags=$CXXFLAGS"
	"linkflags=$LDFLAGS"
)

scons -j"$KDOS_JOBS" "${_common[@]}" \
	target=editor \
	use_sowrap=no \
	use_static_cpp=no \
	builtin_certs=no \
	system_certs_path=/etc/ssl/certs/ca-certificates.crt \
	builtin_brotli=no \
	builtin_embree=no \
	builtin_freetype=no \
	builtin_graphite=no \
	builtin_harfbuzz=no \
	builtin_icu4c=no \
	builtin_libjpeg_turbo=no \
	builtin_libogg=no \
	builtin_libpng=no \
	builtin_libtheora=no \
	builtin_libvorbis=no \
	builtin_libwebp=no \
	builtin_mbedtls=no \
	builtin_miniupnpc=no \
	builtin_pcre2=no \
	builtin_sdl=no \
	builtin_zlib=no \
	builtin_zstd=no

for _target in template_release template_debug; do
	scons -j"$KDOS_JOBS" "${_common[@]}" \
		target=$_target \
		use_sowrap=yes \
		use_static_cpp=yes
done

install -Dm755 bin/godot.linuxbsd.editor.x86_64 "$PKG/usr/bin/godot"
install -Dm755 bin/godot.linuxbsd.template_release.x86_64 \
	"$PKG/usr/lib/godot/export_templates/$version.stable/linux_release.x86_64"
install -Dm755 bin/godot.linuxbsd.template_debug.x86_64 \
	"$PKG/usr/lib/godot/export_templates/$version.stable/linux_debug.x86_64"

install -Dm644 misc/logo/icon.svg "$PKG/usr/share/icons/hicolor/scalable/apps/godot.svg"
install -Dm644 misc/dist/linux/godot.6 "$PKG/usr/share/man/man6/godot.6"
install -Dm644 misc/dist/linux/org.godotengine.Godot.xml \
	"$PKG/usr/share/mime/packages/org.godotengine.Godot.xml"
install -Dm644 misc/dist/linux/org.godotengine.Godot.appdata.xml \
	"$PKG/usr/share/metainfo/org.godotengine.Godot.appdata.xml"

install -d "$PKG/usr/share/applications"
cat > "$PKG/usr/share/applications/org.godotengine.Godot.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Godot Engine
GenericName=Game Engine
Comment=Make 2D and 3D games in a visual editor
TryExec=godot
Exec=godot %f
Icon=godot
Terminal=false
StartupWMClass=Godot
MimeType=application/x-godot-project;
Categories=Development;IDE;
Keywords=game;engine;editor;2d;3d;gdscript;godot;
DESKTOP
chmod 644 "$PKG/usr/share/applications/org.godotengine.Godot.desktop"
