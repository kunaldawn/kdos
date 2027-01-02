## About

KPublicTransport asks public-transport operators for journeys, departures and vehicle layouts.
[ktrip](#port-ktrip), Itinerary and [kosmindoormap](#port-kosmindoormap) use it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6NetworkManagerQt=ON` — Without
  [networkmanager-qt](#port-networkmanager-qt), upstream builds a stand-in that never recognises a
  train's Wi-Fi.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Protobuf=ON`, `-D CMAKE_DISABLE_FIND_PACKAGE_PolyClipping=ON`,
  `-D CMAKE_DISABLE_FIND_PACKAGE_OsmTools=ON` — All three serve only tools that are not installed.

## Notes

[kirigami](#port-kirigami), [kitemmodels](#port-kitemmodels), [qt6-qtlocation](#port-qt6-qtlocation)
and [qt6-qtpositioning](#port-qt6-qtpositioning) are in `depends` for the QML pages. No configure
check names them.
