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

export KBUILD_BUILD_TIMESTAMP="$(LC_ALL=C date -u -d "@${SOURCE_DATE_EPOCH:-0}")"
export KBUILD_BUILD_USER=kdos
export KBUILD_BUILD_HOST=kdos
export KBUILD_BUILD_VERSION=1

make mrproper

cp $PORT_SRC/kdos-logo-mono.pbm drivers/video/logo/kdos-logo-mono.pbm

cp $PORT_SRC/kdos.config .config
KCONFIG_WERROR=1 KCONFIG_WARN_UNKNOWN_SYMBOLS=1 make olddefconfig

if grep -E '^(CONFIG_[A-Za-z0-9_]+=|# CONFIG_[A-Za-z0-9_]+ is not set$)' $PORT_SRC/kdos.config | grep -vxFf .config; then
	echo "ERROR: kdos.config sets the lines above and olddefconfig did not keep them" >&2
	exit 1
fi

for opt in CONFIG_RUST CONFIG_DRM_PANIC_SCREEN_QR_CODE CONFIG_DEBUG_INFO_BTF CONFIG_DEBUG_INFO_BTF_MODULES CONFIG_SQUASHFS_ZSTD CONFIG_SQUASHFS_XZ; do
	grep -qx "$opt=y" .config || { echo "ERROR: $opt was dropped by olddefconfig" >&2; exit 1; }
done

modkey=/kdos/build/keys/linux-module-signing.pem
if [ -d /kdos/build ]; then
	if [ ! -s "$modkey" ]; then
		mkdir -p "${modkey%/*}"
		( umask 077; openssl req -new -nodes -utf8 -sha512 -days 36500 -batch -x509 \
			-config $PORT_SRC/x509.genkey -newkey ec -pkeyopt ec_paramgen_curve:secp384r1 \
			-outform PEM -out "$modkey.new" -keyout "$modkey.new" )
		mv "$modkey.new" "$modkey"
	fi
	./scripts/config --set-str CONFIG_MODULE_SIG_KEY "$modkey"
fi

make HOSTCFLAGS="-D__attribute_const__= -D__always_inline=inline" bzImage modules
make INSTALL_MOD_PATH=$PKG INSTALL_MOD_STRIP=1 DEPMOD=/bin/true modules_install

v4l2lb=$SRC_ROOT/v4l2loopback-$_v4l2loopback
patch -d "$v4l2lb" -p1 -i "$PORT_SRC/v4l2loopback-zero-buffers.patch"
make M="$v4l2lb" modules
make M="$v4l2lb" INSTALL_MOD_PATH=$PKG INSTALL_MOD_STRIP=1 DEPMOD=/bin/true modules_install
install -Dm644 "$v4l2lb/COPYING" "$PKG/usr/share/licenses/$name/v4l2loopback/COPYING"

wl=$SRC_ROOT/broadcom-wl
mkdir "$wl"
mv "$SRC_ROOT/Makefile" "$SRC_ROOT/lib" "$SRC_ROOT/src" "$wl/"
patch -d "$wl" -p1 -i "$PORT_SRC/wl-linux-7.patch"
make M="$wl" modules
alias=$(modinfo -F alias "$wl/wl.ko")
if [ -n "$alias" ]; then
	echo "ERROR: wl.ko carries a module alias, and udev would load it beside other cards' drivers" >&2
	exit 1
fi
make M="$wl" INSTALL_MOD_PATH=$PKG INSTALL_MOD_STRIP=1 DEPMOD=/bin/true modules_install
install -Dm644 "$wl/lib/LICENSE.txt" "$PKG/usr/share/licenses/$name/broadcom-wl/LICENSE.txt"
install -Dm644 "$PORT_SRC/70-kdos-broadcom-wl.rules" "$PKG/usr/lib/udev/rules.d/70-kdos-broadcom-wl.rules"

krel=$(make -s kernelrelease)
if [ ! -d "$PKG/lib/modules/$krel/kernel" ]; then
	echo "ERROR: no modules were installed for $krel, the release this kernel reports" >&2
	exit 1
fi
rm -f "$PKG/lib/modules/$krel/build"
rm -f "$PKG/lib/modules/$krel/source"

mkdir -p $PKG/boot
cp arch/x86/boot/bzImage $PKG/boot/vmlinuz-kdos
cp System.map $PKG/boot/System.map-$krel

make INSTALL_HDR_PATH=$PKG/usr headers_install
