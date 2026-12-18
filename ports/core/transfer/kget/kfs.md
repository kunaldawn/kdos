## About

KGet is KDE's download manager. It keeps a queue of transfers, and each transfer can:

- pause, resume and survive a restart;
- be split into segments across several connections or mirrors;
- be checked against a checksum or a signature;
- sit in a group that has its own speed limit and destination folder.

KGet fetches HTTP and FTP downloads through
[KIO](../../../../docs/kdos/06-reference/glossary.md#kio), KDE Frameworks' network-transparent
file access. It also fetches Metalink files and BitTorrent downloads, and a Dolphin service menu
sends links to it. [qbittorrent](#port-qbittorrent) is the torrent client the desktop opens by
default; KGet's torrent support is for downloads queued here.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_SQLite3=ON` — Makes [sqlite](#port-sqlite) a requirement, so the
  transfer history is kept in an SQLite store. Upstream marks it recommended and falls back to an
  XML file.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes [kdoctools](#port-kdoctools) a
  requirement. It builds the handbook, and upstream looks for it as optional. Once it is
  required, a missing one stops the configure instead of leaving the handbook out.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Gpgmepp=ON` — Passed with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_QGpgmeQt6=ON`. Together they make [gpgmepp](#port-gpgmepp) and
  [qgpgme](#port-qgpgme) requirements. KGet uses them to check a download against its OpenPGP
  signature. Upstream marks them recommended and builds without signature checks when GpgME++ is
  missing.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KTorrent6=ON` — Makes [libktorrent](#port-libktorrent) a
  requirement. Upstream marks it recommended and leaves the BitTorrent transfer plugin out
  without it.
- `-D CMAKE_DISABLE_FIND_PACKAGE_LibMms=ON` — Tells the configure never to look for libmms, so
  the MMS stream plugin is never built. libmms has had no release since 2014 and is not a port.
  It is on the list of optional dependencies the KDE port defers. Each of those is pinned off so
  that a later port changes this build on purpose.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The port installs a D-Bus activation file for `org.kde.kget`. Such a file tells the session bus,
the channel desktop programs use to call each other, which program to start when that name is
asked for. This one names the program by path, with no `SystemdService=` line, so the session bus
starts it directly.

"Shut down when downloads finish" asks the Plasma session's `org.kde.PlasmaShutdown` service, and
does nothing outside that session. A Gear port names no session port in `depends`.

Credentials for a site are kept in [kwallet](#port-kwallet).
