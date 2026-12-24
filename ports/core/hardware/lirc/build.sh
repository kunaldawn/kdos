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

patch -p1 -i "$PORT_SRC/0001-lirc.org-Remove-non-free-advertising.patch"
patch -p1 -i "$PORT_SRC/0008-fix-event-time-on-32bit.patch"
patch -p1 -i "$PORT_SRC/0010-lirc-add-include-for-major.patch"
patch -p1 -i "$PORT_SRC/musl-gcc14.patch"
patch -p1 -i "$PORT_SRC/py3-keep-client-so.patch"

export CFLAGS="$CFLAGS -g0" CXXFLAGS="$CXXFLAGS -g0"
./configure --prefix=/usr --sysconfdir=/etc --localstatedir=/var --runstatedir=/run \
	--libdir=/usr/lib --disable-static \
	--enable-devinput \
	--enable-uinput \
	--with-lockdir=/run/lock \
	--with-systemdsystemunitdir=no \
	--without-x
make
make DESTDIR=$PKG install
test -e "$PKG"/usr/lib/lirc/plugins/atilibusb.so

_site=$(python3 -c 'import sys, sysconfig; print(sysconfig.get_path("purelib", vars={"base": sys.argv[1]}))' "$PKG/usr")
install -m644 python-pkg/lirc/config.py -t "$_site/lirc"
PYTHONDONTWRITEBYTECODE=1 PYTHONPATH="$_site" LD_LIBRARY_PATH="$PKG/usr/lib" \
	python3 -c 'import lirc.client, lirc.config'
test -e "$_site/lirc/_client.so"

rm -rf "$PKG/lib/systemd" "$PKG/usr/lib/systemd" "$PKG/var/run"

install -d "$PKG/etc/init.d"
cat > "$PKG/etc/init.d/64_lircd.sh" <<'KDOS_SH'
#!/bin/bash
. /etc/init.d/service_helper

NAME="lircd"
DAEMON="/usr/sbin/lircd"

case "$1" in
    start)
        [ ! -x "$DAEMON" ] && { echo "[SKIP] $NAME: $DAEMON not found"; exit 0; }
        found=
        for d in /dev/lirc* /sys/class/rc/rc*; do
            [ -e "$d" ] && found=1
        done
        if [ -z "$found" ]; then
            echo "[SKIP] $NAME: no infrared receiver"
            exit 0
        fi
        install -d -m 755 /run/lirc
        echo "[KDOS] Starting $NAME..."
        supervise "$NAME" "$DAEMON" --nodaemon
        ;;
    stop)   stop_service "$NAME" ;;
    status) check_status "$NAME" ;;
    *)      echo "Usage: $0 {start|stop|status}"; exit 1 ;;
esac
KDOS_SH
chmod 755 "$PKG/etc/init.d/64_lircd.sh"

rm -rf "$PKG/usr/bin/lirc-setup" "$PKG"/usr/lib/python3*/site-packages/lirc-setup \
	"$PKG/usr/share/man/man1/lirc-setup.1"
