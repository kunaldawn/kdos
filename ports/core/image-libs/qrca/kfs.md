## About

Qrca reads QR codes and barcodes through the camera, and makes QR codes from text. What it does
with a scanned code depends on the content:

- a URL opens;
- a contact (vCard or MeCard) is imported through [kcontacts](#port-kcontacts);
- a Wi-Fi code joins the network it names.

It is a Kirigami application. It reads the camera with
[qt6-qtmultimedia](#port-qt6-qtmultimedia), and [prison](#port-prison) decodes and draws the
codes.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6NetworkManagerQt=ON` — Makes
  [networkmanager-qt](#port-networkmanager-qt) required. It is what joins a Wi-Fi network from its
  code. Upstream asks for it as an optional component, and without it leaves out the Wi-Fi action
  and the hidden `org.kde.qrca.wifi.desktop` entry that the network applet starts. Once it is
  required, a missing one stops the configure.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The scanner page imports `org.kde.prison.scanner`. prison builds that module because it is built
against Qt Multimedia.

A Wi-Fi code is joined through NetworkManager over D-Bus, the message bus that programs use to
talk to each other. Joining therefore works only while NetworkManager runs and polkit lets the
person add a connection.
