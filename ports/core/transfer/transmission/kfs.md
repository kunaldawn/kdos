## About

Transmission is a BitTorrent client: the Qt 6 window `transmission-qt`, the daemon with its web
interface, `transmission-cli` and the torrent file tools. [qBittorrent](#port-qbittorrent) is the
one that opens torrent files and `magnet:` links.

## Flags

- `-D ENABLE_CLI=ON` — Builds `transmission-cli`, off by default.
- `-D ENABLE_GTK=OFF` — `AUTO` would build a GTK client whenever its libraries are installed.
- `-D USE_QT_VERSION=6` — Otherwise configure takes the first Qt it finds.
- `-D WITH_CRYPTO=openssl` — configure would take the first of four libraries.
- `-D USE_SYSTEM_EVENT2=ON` — With `DEFLATE`, `PSL` and `MINIUPNPC`, links the ports.
- `-D USE_SYSTEM_DHT=OFF` — With `UTP`, `B64` and `NATPMP`, builds bundled copies of libraries that
  are not ports.

## Notes

Keep `-D REBUILD_WEB=OFF`. Rebuilding the web interface runs npm over the network; the release
tarball carries it built.
