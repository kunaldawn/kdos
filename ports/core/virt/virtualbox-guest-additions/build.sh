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

patch -p1 -i "$PORT_SRC/musl.patch"

unset GNUMAKEFLAGS
./configure --only-additions \
	--disable-kmods \
	--with-kbuild=/usr/share/kBuild \
	--nofatal
. ./env.sh
kmk VBOX_ONLY_ADDITIONS=1 \
	VBOX_NO_LEGACY_XORG_X11=1 \
	VBOX_WITH_PAM= \
	VBOX_WITH_TESTCASES= \
	VBOX_WITH_ADDITIONS_SHIPPING_AUDIO_TEST= \
	TOOL_YASM_AS=yasm \
	VBOX_PATH_DOCBOOK_DTD=/usr/share/xml/docbook/xml-dtd-4.5 \
	VBoxService_INCS.linux=/usr/include/utmps \
	"VBoxService_LIBS.linux=utmps skarnet" \
	KBUILD_VERBOSE=2

cd out/linux.amd64/release/bin/additions
install -Dm755 VBoxService "$PKG/usr/sbin/VBoxService"
install -Dm755 mount.vboxsf "$PKG/usr/sbin/mount.vboxsf"
install -Dm755 -t "$PKG/usr/bin" VBoxControl VBoxClient VBoxDRMClient
strip --strip-debug "$PKG/usr/sbin/VBoxService" "$PKG/usr/sbin/mount.vboxsf" \
	"$PKG/usr/bin/VBoxControl" "$PKG/usr/bin/VBoxClient" "$PKG/usr/bin/VBoxDRMClient"
install -Dm644 "$PORT_SRC/60-vboxguest.rules" "$PKG/usr/lib/udev/rules.d/60-vboxguest.rules"
install -Dm755 "$PORT_SRC/vboxclient-session" "$PKG/usr/libexec/vboxclient-session"
install -Dm644 "$PORT_SRC/vboxclient.desktop" "$PKG/etc/xdg/autostart/vboxclient.desktop"
