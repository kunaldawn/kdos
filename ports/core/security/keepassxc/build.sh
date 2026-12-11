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

patch -p1 -i "$PORT_SRC/app-id.patch"

cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D CMAKE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D KEEPASSXC_BUILD_TYPE=Release \
	-D WITH_TESTS=OFF \
	-D WITH_GUI_TESTS=OFF \
	-D KPXC_FEATURE_DOCS=ON \
	-D KPXC_FEATURE_UPDATES=OFF \
	-D KPXC_FEATURE_NETWORK=OFF \
	-D KPXC_FEATURE_FDOSECRETS=ON \
	-D KPXC_FEATURE_BROWSER=ON \
	-D KPXC_FEATURE_SSHAGENT=ON \
	-D WITH_X11=ON \
	-D CMAKE_REQUIRE_FIND_PACKAGE_Readline=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build

find "$PKG/usr/share/keepassxc/translations" -name 'keepassxc_*.qm' \
	! -name 'keepassxc_en.qm' ! -name 'keepassxc_en_US.qm' ! -name 'keepassxc_en_GB.qm' \
	-delete

install -d "$PKG/usr/lib/mozilla/native-messaging-hosts"
cat > "$PKG/usr/lib/mozilla/native-messaging-hosts/org.keepassxc.keepassxc_browser.json" <<'JSON'
{
    "name": "org.keepassxc.keepassxc_browser",
    "description": "KeePassXC integration with native messaging support",
    "path": "/usr/bin/keepassxc-proxy",
    "type": "stdio",
    "allowed_extensions": [
        "keepassxc-browser@keepassxc.org"
    ]
}
JSON
chmod 644 "$PKG/usr/lib/mozilla/native-messaging-hosts/org.keepassxc.keepassxc_browser.json"
