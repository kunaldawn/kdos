## About

qBittorrent is a BitTorrent client on Qt 6 and [libtorrent-rasterbar](#port-libtorrent-rasterbar).
It opens torrent files and `magnet:` links. `qbittorrent-nox` is the same program without a window,
driven through its web interface.

## Flags

- `-D GUI=$_gui` — One build makes one program, so `build.sh` builds twice and takes only
  `qbittorrent-nox` and its page from the second.
- `-D STACKTRACE=OFF` — No crash handler that prints a backtrace.

## Notes

Bump `release` when libtorrent-rasterbar changes series, which changes its soname. The desktop entry
is replaced: upstream's `StartupWMClass` is not the window's app id.
