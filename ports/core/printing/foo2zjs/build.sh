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
patch -p1 --no-backup-if-mismatch -i "$PORT_SRC/openprinting-20261211.patch"
patch -p1 --no-backup-if-mismatch -i "$PORT_SRC/firmware-message.patch"

make -o manual.pdf PREFIX=/usr MODTIME="date -u -d @$SOURCE_DATE_EPOCH +%F" all

install -d "$PKG/usr/share/cups/model/foo2zjs"
make -j1 -o manual.pdf PREFIX="$PKG/usr" MODEL="$PKG/usr/share/cups/model/foo2zjs" \
	install-prog install-crd install-ppd install-man
find "$PKG/usr/share/cups/model/foo2zjs" -name '*.ppd.gz' -exec gunzip {} +
find "$PKG/usr/share/cups/model/foo2zjs" -name '*.ppd' -exec gzip -n9 {} +

install -d "$PKG/usr/lib/cups/filter"
ln -s /usr/bin/command2foo2lava-pjl "$PKG/usr/lib/cups/filter/"
ln -s psicc "$PKG/usr/bin/foo2zjs-icc2ps"

install -d "$PKG/usr/lib/firmware/hp"
install -Dm755 hplj1000 "$PKG/usr/lib/udev/hplj1000"
for _model in hplj1005 hplj1018 hplj1020 hpljP1005 hpljP1006 hpljP1007 hpljP1008 hpljP1505 hpljP1505n; do
	ln -s hplj1000 "$PKG/usr/lib/udev/$_model"
done
install -Dm644 hplj10xx.rules "$PKG/usr/lib/udev/rules.d/85-hplj10xx.rules"
