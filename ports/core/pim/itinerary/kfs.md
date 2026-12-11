## About

KDE Itinerary is a travel assistant. It collects a trip's train and flight tickets, boarding
passes, hotel and event bookings into one timeline. [kitinerary](#port-kitinerary) and
[kpkpass](#port-kpkpass) read them from PDFs, Apple Wallet passes, e-mails and barcodes.

Around the bookings it shows:

- live departures and alternative connections from [kpublictransport](#port-kpublictransport);
- station and airport maps from [kosmindoormap](#port-kosmindoormap);
- opening hours from [kopeninghours](#port-kopeninghours);
- the weather;
- vaccination certificates from [khealthcertificate](#port-khealthcertificate).

It is a Kirigami application from KDE's convergent set. Kirigami is KDE's toolkit for
applications that work at any screen size.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KHealthCertificate=ON` — Makes the health-certificate manager's
  library a requirement: CMake stops unless it finds the package. Upstream looks for it as optional
  and drops the manager without it.
- `-D CMAKE_DISABLE_FIND_PACKAGE_QuotientQt6=ON` — Tells CMake never to look for libQuotient, the
  Matrix library behind sharing a trip or a location into a Matrix room. Upstream treats it as
  optional. It is not a port: its encryption is built on libolm, which is unmaintained and has
  advisories that will never be fixed. With the search pinned off, a copy that appears in the
  build root later cannot change this build.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Solid=ON` — With `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Crash=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6FileMetaData=ON` and `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6KIO=ON`:
  makes requirements of the four frameworks that upstream asks for as optional components. Solid
  drives the screen brightness while a barcode is shown. KCrash handles crashes.
  [kfilemetadata](#port-kfilemetadata) and [kio](#port-kio) are what the port's metadata extractor
  and thumbnailer plugins for travel documents are built against. Each feature is dropped without
  its framework.
- `-D CMAKE_DISABLE_FIND_PACKAGE_QMapLibre=ON` — Tells CMake never to look for QMapLibre, the
  vector-map renderer behind the trip map view. Its library, maplibre-native-qt, is not a port.
  With the search pinned off, a copy that appears in the build root later cannot change this
  build. Adding the map view is a change to this recipe.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The English-only
  rule that applies to every package would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The program links `Qt6::CorePrivate`, Qt's private API, which Qt does not keep stable between
releases. The port is therefore rebuilt with every Qt release, as every port that uses a private
Qt header is.

Live departures, journey search, map tiles and the weather come from public network services when
the person opens those views. The timeline itself and every imported document stay on the
machine.

The configure step, where CMake checks what the build needs, also looks for LibIcal and the
Selenium AT-SPI driver. They are used only on Android and in the GUI tests, so neither changes
this build.

The screen-brightness control talks to PowerDevil's `org.kde.Solid.PowerManagement` interface.
The Plasma session provides it, so it is not in `depends`, the recipe's list of the ports this
one needs. Sending a ticket to a phone goes through KDE Connect's D-Bus service when it is
running.

The desktop entry claims PDF, HTML, JSON, calendar and `geo:` links among its types, as upstream
writes it. Which program opens each by default is set in the desktop's `mimeapps.list`, not here.
