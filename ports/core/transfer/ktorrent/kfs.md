## About

KTorrent is KDE's BitTorrent client, a program that downloads and shares files over BitTorrent.
The protocol, the DHT, the trackers and the disk work are [libktorrent](#port-libktorrent). A
tracker is a server that tells a client which peers share a torrent, and the DHT (distributed
hash table) lets peers find each other without one. KTorrent is the window around that library,
and a set of plugins:

- torrent search and RSS feeds in a web view;
- an IP filter;
- transfer statistics;
- a bandwidth scheduler;
- UPnP port mapping;
- local peer discovery over DNS-SD;
- a scanner that adds torrents dropped in a folder;
- a media player for files still downloading;
- shutdown when all transfers finish.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Requires [kdoctools](#port-kdoctools), which
  builds the handbook. Upstream asks for it as an optional component.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextWidgets=ON` — Requires
  [ktextwidgets](#port-ktextwidgets), for the IP filter plugin. The same reasoning covers every
  plugin flag below. Each plugin is built only when its library is found, and upstream looks for
  every one as optional, so a missing library drops a plugin with no error. Once the library is
  required, a missing one stops the configure.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Plotting=ON` — The statistics plugin's graphs, through
  [kplotting](#port-kplotting).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Syndication=ON` — Passed with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Core5Compat=ON`. Together they cover the RSS feed plugin. It
  reads feeds through [syndication](#port-syndication), and it also links Qt 5 compatibility
  classes from [qt6-qt5compat](#port-qt6-qt5compat).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebEngineWidgets=ON` — The search plugin and the feed
  plugin's article view, through [qt6-qtwebengine](#port-qt6-qtwebengine).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DNSSD=ON` — The Zeroconf plugin, which finds peers for the
  same torrent on the local network through [kdnssd](#port-kdnssd).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Completion=ON` — The UPnP plugin, which asks the router to
  forward the listening ports. Its dialog uses [kcompletion](#port-kcompletion).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Multimedia=ON` — Passed with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6MultimediaWidgets=ON` and
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Taglib=ON`. Together they cover the media player plugin. It
  plays audio and video files of a torrent through [qt6-qtmultimedia](#port-qt6-qtmultimedia)
  and reads their tags with [taglib](#port-taglib).
- `-D BUILD_WITH_GEOIP=OFF` — Builds no peer country column. With the option on, the torrent
  details plugin links [libmaxminddb](#port-libmaxminddb). The first time it starts without a
  database, it downloads DB-IP's country database from download.db-ip.com, a request to a third
  party that nobody asked for. With the option off, the plugin builds without the lookup.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The torrent details panel (status, files, peers, trackers, web seeds) is the infowidget plugin,
which builds on musl, the C library KDOS uses, as it is.

The shutdown plugin asks the session over D-Bus to log out, suspend or power off
(`org.kde.LogoutPrompt`, `org.freedesktop.PowerManagement`). Only the Plasma session answers
those requests.

The configure also looks for KF6ItemViews, for a scripting plugin this release does not have.
Nothing reads the result, so the lookup is left unpinned.

KTorrent listens for peers on TCP and UDP ports of its own. Incoming connections need those ports
opened in the firewall, and UPnP opens them on a router only.
