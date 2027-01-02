## About

KOSMIndoorMap draws the floors, platforms and shops of a station or airport from OpenStreetMap data.
Itinerary and Kongress use it.

## Flags

- `-D USE_KPUBLICTRANSPORT=ON` — Requires [kpublictransport](#port-kpublictransport), for the live
  departures module Itinerary imports.
- `-D CMAKE_DISABLE_FIND_PACKAGE_recastnavigation=ON` — No route finding inside a building; the
  library is not a port.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Protobuf=ON`, `-D CMAKE_DISABLE_FIND_PACKAGE_OsmTools=ON` — Both
  serve only tools that are not installed.

## Notes

Keep [kservice](#port-kservice) and [kcoreaddons](#port-kcoreaddons) in `depends`. Without them,
"edit in OSM editor" drops out in silence. The QML also
imports [kirigami](#port-kirigami) and [kcontacts](#port-kcontacts).
