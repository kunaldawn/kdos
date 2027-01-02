## About

KDE Itinerary keeps a trip's tickets and bookings in one timeline, with live departures, station
maps and the weather. [kitinerary](#port-kitinerary) reads them from mails and PDFs.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Solid=ON`, and the four like it — upstream drops the feature
  silently without the library.
- `-D CMAKE_DISABLE_FIND_PACKAGE_QuotientQt6=ON` — Matrix sharing needs libolm, which is
  unmaintained.
- `-D CMAKE_DISABLE_FIND_PACKAGE_QMapLibre=ON` — not a port.

## Notes

It links Qt's private API. Rebuild it with every Qt release.
