## About

KItinerary is a library that extracts travel bookings from the documents they arrive in. It
reads:

- confirmation mails in HTML or plain text;
- PDF tickets and boarding passes;
- Apple Wallet passes;
- iCalendar files;
- the barcodes on railway and airline tickets (UIC 918.3 and 918.9, the ERA FCB and SSB layouts,
  IATA boarding passes, VDV e-tickets).

It turns them into schema.org reservations with its own airport, station and country data, and
merges what several documents say about one trip.

KMail's itinerary formatter in kdepim-addons and KDE Itinerary are built on it.
`kitinerary-extractor`, under `/usr/lib/libexec/kf6`, runs an extraction from the command line.

## Flags

- `-D BUILD_TOOLS=OFF` — Build none of upstream's development tools under `src/tools`, which
  install nothing.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Mime=ON` — Take KMime, the library that reads mail messages,
  from its Frameworks package. The configure asks for `KF6Mime` first and falls back to the
  PIM-era `KPim6Mime`. Required, the first search cannot fail and carry on, so the fallback can never
  be taken. [kmime](#port-kmime) installs `KF6Mime`.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_libphonenumber=ON` — Make
  [libphonenumber](#port-libphonenumber) a requirement. Upstream looks for it as optional, which means a
  missing copy is not an error. Without it a phone number in a booking is kept as text, neither
  normalised nor placed in a country.
- `-D CMAKE_DISABLE_FIND_PACKAGE_OsmTools=ON` — Never look for OsmTools. It only regenerates the
  airport database from OpenStreetMap, and the tarball carries the generated data.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

PDF documents are read through [poppler](#port-poppler)'s private `OutputDev` headers. The
configure stops with `Poppler was not build with ENABLE_UNSTABLE_API_ABI_HEADERS!` unless
poppler installs them. The poppler port builds with `ENABLE_UNSTABLE_API_ABI_HEADERS=ON`. Those
headers carry no stable ABI (application binary interface, the compiled layout a program built
against them depends on), so a poppler bump rebuilds this port.

The configure also requires each of these:

- [zxing-cpp](#port-zxing-cpp) decodes barcodes.
- [kpkpass](#port-kpkpass) opens Apple Wallet passes.
- [libxml2](#port-libxml2) parses HTML.
- [openssl](#port-openssl) checks the signatures of European railway tickets.

The bundled airport, station and country tables are generated from Wikidata and OpenStreetMap
and are licensed ODbL-1.0. Extraction reaches no network.
