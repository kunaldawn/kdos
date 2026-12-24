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

./configure \
	--prefix=/usr \
	--sysconfdir=/etc \
	--localstatedir=/var \
	--enable-gpl \
	--enable-lzma \
	--enable-zstd \
	--enable-seccomp \
	--disable-libscrypt \
	--disable-systemd \
	--enable-asciidoc \
	--enable-manpage \
	--disable-html-manual \
	--disable-unittests
make
for _lib in libevent liblzma libzstd libseccomp libcap; do
	readelf -d src/app/tor | grep -q "NEEDED.*\[$_lib[.-]"
done
make DESTDIR=$PKG install
rm -f "$PKG/usr/bin/torify" "$PKG/usr/share/man/man1/torify.1"
install -dm700 "$PKG/var/lib/tor"

install -Dm644 /dev/stdin "$PKG/usr/share/tor/tor-service-defaults-torrc" <<'TORRC'
User tor
DataDirectory /var/lib/tor
TORRC

install -d "$PKG/etc/init.d"
cat > "$PKG/etc/init.d/69_tor.sh" <<'KDOS_SH'
#!/bin/bash
. /etc/init.d/service_helper

NAME="tor"
DAEMON="/usr/bin/tor"
CONF="/etc/tor/torrc"
DEFAULTS="/usr/share/tor/tor-service-defaults-torrc"

case "$1" in
    start)
        [ ! -x "$DAEMON" ] && { echo "[SKIP] $NAME: $DAEMON not found"; exit 0; }
        if [ ! -e "$CONF" ]; then
            echo "[SKIP] $NAME: no $CONF (/etc/tor/torrc.sample is the template)"
            exit 0
        fi
        if ! getent passwd tor >/dev/null; then
            echo "[SKIP] $NAME: no tor account (the port's postinstall makes it)"
            exit 0
        fi
        echo "[KDOS] Starting $NAME..."
        supervise "$NAME" "$DAEMON" --defaults-torrc "$DEFAULTS" -f "$CONF" \
            --RunAsDaemon 0
        ;;
    stop)   stop_service "$NAME" ;;
    status) check_status "$NAME" ;;
    *)      echo "Usage: $0 {start|stop|status}"; exit 1 ;;
esac
KDOS_SH
chmod 755 "$PKG/etc/init.d/69_tor.sh"
