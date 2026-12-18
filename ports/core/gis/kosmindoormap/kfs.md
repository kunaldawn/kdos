## About

KOSMIndoorMap is a library that draws the inside of a building from OpenStreetMap (OSM) data:
the floors of a railway station or an airport, platforms, shops, toilets, lifts and the paths
between them. It fetches and caches OSM tiles, styles them with MapCSS and renders them with
QPainter. It offers the result to QML, Qt's language for writing user interfaces, as
`org.kde.kosmindoormap`. The module has an element-information view, and takes opening hours
from [kopeninghours](#port-kopeninghours). Itinerary and Kongress show station and venue maps
through it.

## Flags

- `-D USE_KPUBLICTRANSPORT=ON` — Makes [kpublictransport](#port-kpublictransport) a requirement
  and not a recommendation. With it the QML module `org.kde.kosmindoormap.kpublictransport` is
  built. That module overlays real-time departures, platforms and rental vehicles on the map,
  and Itinerary imports it. Without the flag, a missing kpublictransport would drop the module
  with only a warning.
- `-D BUILD_STANDALONE_APP=OFF` — Builds no `kosmindoormap-app`, the demonstration and test
  viewer. Upstream's default is the same. The switch is pinned so the package never ships it.
- `-D CMAKE_DISABLE_FIND_PACKAGE_recastnavigation=ON` — Stops CMake from looking for Recast
  Navigation, so there is no indoor routing. Recast Navigation is not a port. Turning the search
  off means a copy of it that turns up in the build root cannot change what this port builds.
  Without Recast Navigation, `KOSMIndoorRouting` is built with `HAVE_RECAST=0` and has no
  navigation mesh, and the map offers no route between two points.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Protobuf=ON` — Builds no OSM PBF reader. Upstream builds it as
  a static plugin that only the uninstalled command-line tools and the demonstration app link.
- `-D CMAKE_DISABLE_FIND_PACKAGE_OsmTools=ON` — Stops the search for `osmconvert` and
  `osmfilter`. They only regenerate data tables that the tarball ships already generated.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`. The
  package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

[flex](#port-flex) and [bison](#port-bison) generate the MapCSS parser at build time, and the
configure step requires both. It also requires [kopeninghours](#port-kopeninghours),
[kirigami-addons](#port-kirigami-addons) 1.6.0 or newer and Qt's private GUI headers, which
[qt6-qtbase](#port-qt6-qtbase) installs.

The "edit in OSM editor" action looks up JOSM's desktop entry through KService. Upstream finds
KService and KCoreAddons with `OPTIONAL_COMPONENTS`, and no switch can turn that into a
requirement. [kservice](#port-kservice) and [kcoreaddons](#port-kcoreaddons) are therefore in
`depends`, which puts both in the build root before this port configures. Nothing in `build.sh`
checks that they were found.

Map data comes from `maps.kde.org` tile servers at run time. It is fetched only when an
application shows a map.

The QML views import Kirigami, Kirigami Addons, `org.kde.kpublictransport` and
`org.kde.contacts` (an address in the element information). That is why
[kirigami](#port-kirigami) and [kcontacts](#port-kcontacts) are in `depends`.
