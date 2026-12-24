## About

libtorrent-rasterbar is a library that speaks BitTorrent, the protocol for sharing files directly
between many computers. Arvid Norberg wrote it in C++ on Boost.Asio, a networking library, and it
comes with its Python binding, which lets a Python program call the library.

Two torrent clients use it as their engine. [qbittorrent](#port-qbittorrent) links the library.
[deluge](#port-deluge) has a daemon that drives it through the binding.

## Notes

The port stays on the 2.0 series because Deluge needs it. Deluge 2.2.0 is written against the 2.0
Python API. Its core:

- sets `ignore_resume_timestamps`, `cache_size`, `cache_expiry` and `half_open_limit`;
- names the encryption levels `lt.enc_level.plaintext`, `rc4` and `both`;
- reads `torrent_status.paused`.

A 2.0 build with deprecated functions on, which is the CMake default, is ABI version 1 and keeps
every one of those names. An ABI, or application binary interface, is the set of names and
layouts a compiled library offers the programs that use it. 2.1 builds ABI version 2, which drops
them, and `deluged` stops at start with `unknown name in settings_pack`. qBittorrent builds
against either series.

`series = 2.0` in `kpkgbuild` keeps the checker, `ports/update`, on the 2.0 series. The key moves
when a Deluge release supports 2.1.

The library's soname, the name a program records for a shared library it is linked against, names
its series (`libtorrent-rasterbar.so.2.0`). A change of series therefore needs qBittorrent's
`release` bumped in the same change; a `qbittorrent` linked against the other series does not
start.

`-Dpython-install-system-dir=ON` puts the binding in the system Python's `site-packages` rather
than under the CMake prefix, and `-Dpython-egg-info=ON` writes its egg-info, the metadata that
records an installed Python package, beside it, so pip and `importlib.metadata` see an installed
`libtorrent`. `-Dgnutls=OFF` keeps OpenSSL as the TLS library, which is upstream's default.
