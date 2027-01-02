## About

libtorrent-rasterbar is the BitTorrent engine of [qbittorrent](#port-qbittorrent) and, through its
Python binding, of [deluge](#port-deluge).

## Flags

- `-Dpython-install-system-dir=ON` — Puts the binding in `site-packages`.
- `-Dpython-egg-info=ON` — Lets pip see it.

## Notes

- **Stay on 2.0** (`series = 2.0`) until Deluge supports 2.1. With 2.1 `deluged` stops at start with
  `unknown name in settings_pack`.
- A change of series changes the soname. Bump qbittorrent's `release` in the same change, or it does
  not start.
