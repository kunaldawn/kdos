## About
Qrca is KDE's QR and barcode reader for the camera, and makes QR codes from text. It opens links,
imports contacts and joins Wi-Fi networks.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6NetworkManagerQt=ON` — Stop when
  [networkmanager-qt](#port-networkmanager-qt) is missing. Without it the Wi-Fi action is left out
  silently.

## Notes
The scanner needs `org.kde.prison.scanner`, which [prison](#port-prison) has only when it is built
against Qt Multimedia.
