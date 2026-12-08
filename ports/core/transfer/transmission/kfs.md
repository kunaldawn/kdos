## About

Transmission is a BitTorrent client, a program that downloads and shares files over the
BitTorrent protocol. It comes as several front ends over one engine, libtransmission. The port
builds:

- `transmission-daemon`, a background service, with its web interface;
- `transmission-remote`, which drives a daemon;
- `transmission-cli`, which downloads on its own;
- the `transmission-create`, `-edit` and `-show` tools for torrent files;
- `transmission-qt`, the Qt 6 desktop client.

## Flags

- `-D BUILD_SHARED_LIBS=OFF` — CMake's default library type, static, where the library's code is
  copied into each program. libtransmission is declared static in any case, and with
  `-D INSTALL_LIB=OFF` neither it nor its headers are installed: every program links it in.
- `-D ENABLE_DAEMON=ON` — and `ENABLE_CLI`, `ENABLE_UTILS`, `ENABLE_QT`: build the daemon,
  `transmission-cli` (off by default upstream), the utilities (`transmission-create`, `-edit`,
  `-remote` and `-show`) and the Qt client.
  `-D USE_QT_VERSION=6` builds that client against Qt 6 rather than whichever Qt configure finds
  first. Upstream's defaults are on for the daemon and the utilities and `AUTO` for the Qt
  client.
- `-D ENABLE_GTK=OFF` — and `-D ENABLE_MAC=OFF`: no GTK client and no macOS client; the Qt client
  is the desktop one. Both are `AUTO` upstream, which would build the GTK client whenever its
  libraries are installed.
- `-D REBUILD_WEB=OFF` — does not rebuild the web interface's generated assets, a step that runs
  npm and needs network access. This is upstream's default. The release tarball carries the
  assets built under `web/public_html`, and `-D INSTALL_WEB=ON` installs them.
- `-D INSTALL_DOC=ON` — installs the manual pages and documentation.
- `-D ENABLE_NLS=ON` — native language support, which is the translations of the interface.
  `build.sh` then deletes every Qt translation catalogue but the English ones; kpkg's
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)
  removes the same catalogues from every package.
- `-D ENABLE_TESTS=OFF` — no unit tests, which upstream builds by default.
- `-D ENABLE_UTP=ON` — µTP, BitTorrent's UDP-based transport.
- `-D ENABLE_WERROR=OFF` — and `-D RUN_CLANG_TIDY=OFF`: compiler warnings do not stop the build,
  and clang-tidy, a code checker, is not run (`AUTO` upstream, which runs it when found).
- `-D WITH_CRYPTO=openssl` — names the crypto library, [openssl](#port-openssl), rather than the
  first of ccrypto, OpenSSL, wolfSSL and mbedTLS, in that order, that configure finds.
- `-D WITH_SYSTEMD=OFF` — no systemd start-up notification in the daemon; KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
- `-D WITH_INOTIFY=ON` — watches directories for new `.torrent` files with inotify, the kernel's
  way of telling a program that a file changed.
- `-D WITH_APPINDICATOR=OFF` — no AppIndicator tray icon, which only the GTK 3 client uses.
- `-D USE_SYSTEM_EVENT2=ON` — and `USE_SYSTEM_DEFLATE`, `USE_SYSTEM_PSL`, `USE_SYSTEM_MINIUPNPC`:
  link [libevent](#port-libevent), [libdeflate](#port-libdeflate), [libpsl](#port-libpsl) and
  [miniupnpc](#port-miniupnpc) from their ports instead of the copies under `third-party/`.
- `-D USE_SYSTEM_DHT=OFF` — and `USE_SYSTEM_UTP`, `USE_SYSTEM_B64`, `USE_SYSTEM_NATPMP`: build the
  DHT, libutp, libb64 and libnatpmp copies under `third-party/`, none of which is a port.

## Notes

Upstream installs the logo as SVG only, as `transmission-qt.svg`.

The recipe writes its own `transmission-qt.desktop`, the desktop entry that puts the program in
the application launcher. The window's app id, the name a window gives the desktop so it can be
matched to its entry, is the binary's name, `transmission-qt`. The entry repeats it in
`StartupWMClass`.

The entry claims no MIME type, so it is not offered as the program that opens a kind of file.
[qBittorrent](#port-qbittorrent) is the client that claims `.torrent` files and `magnet:` links.
