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

tar xf "$PORT_SRC/$name-vendor-$version.tar.xz"
patch -p1 -i "$PORT_SRC/openssl4-lock.patch"
for _c in openssl-$_openssl openssl-sys-$_openssl_sys; do
	_sum=$(sha256sum "$PORT_SRC/$_c.tar.gz")
	rm -rf "vendor/${_c%-*}"
	cp -a "$SRC_ROOT/$_c" "vendor/${_c%-*}"
	printf '{"files":{},"package":"%s"}' "${_sum%% *}" \
		> "vendor/${_c%-*}/.cargo-checksum.json"
done

export RUSTFLAGS="-C target-feature=-crt-static"
export LIBCLANG_PATH=/usr/lib
export CARGO_NET_OFFLINE=true
export CARGO_PROFILE_RELEASE_DEBUG=0

meson setup build --prefix=/usr --sysconfdir=/etc --libdir=lib \
	--buildtype=release \
	-Dprofile=default
meson compile -C build
readelf -d build/src/shortwave | grep -q 'NEEDED.*\[libsqlite3\.so\.0\]'
readelf -d build/src/shortwave | grep -q 'NEEDED.*\[libglycin-2\.so\.0\]'
readelf -d build/src/shortwave | grep -q 'NEEDED.*\[libssl\.so'
DESTDIR=$PKG meson install --no-rebuild -C build

desktop-file-edit \
	--set-key=StartupWMClass --set-value=de.haeckerfelix.Shortwave \
	"$PKG/usr/share/applications/de.haeckerfelix.Shortwave.desktop"
