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

tar xf $PORT_SRC/${name}-vendor-${version}.tar.xz
patch -p1 -i "$PORT_SRC/system-libwebp.patch"
patch -p1 -i "$PORT_SRC/plain-svg-icon.patch"
export RUSTFLAGS="-C target-feature=-crt-static"
export LIBCLANG_PATH=/usr/lib
export CARGO_NET_OFFLINE=true
export CARGO_PROFILE_RELEASE_DEBUG=0

meson setup build --prefix=/usr --sysconfdir=/etc --libdir=lib \
	--buildtype=release \
	-Dprofile=default \
	-Ddisable-glycin-sandbox=false
meson compile -C build
readelf -d build/src/fractal | grep -q 'NEEDED.*\[libsqlite3\.so\.0\]'
readelf -d build/src/fractal | grep -q 'NEEDED.*\[libwebp\.so'
readelf -d build/src/fractal | grep -q 'NEEDED.*\[libglycin-2\.so\.0\]'
DESTDIR=$PKG meson install --no-rebuild -C build

desktop-file-edit \
	--set-key=StartupWMClass --set-value=org.gnome.Fractal \
	--set-key=GenericName --set-value='Matrix Chat' \
	--set-key=Comment --set-value='Chat over Matrix, with end-to-end encryption' \
	"$PKG/usr/share/applications/org.gnome.Fractal.desktop"
