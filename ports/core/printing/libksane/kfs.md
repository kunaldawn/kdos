## About

libksane is a scanner widget for Qt 6 programs. A widget is a ready-made piece of user interface
that a program places in its own window. This one holds everything needed to scan: the device
selector, the option panels, the preview and the scan button. It is built over
[ksanecore](#port-ksanecore), which does the talking to the scanner.

In KDOS, [skanlite](#port-skanlite) is that widget in a window, and
[kolourpaint](#port-kolourpaint) and [digikam](#port-digikam) acquire pictures through it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. KDOS passes
  it because the image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Wallet=ON` — Stops the build unless [kwallet](#port-kwallet)
  is found. kwallet is where the widget keeps the passwords of scanners that ask for one. Upstream
  looks for it as optional, and without it the password is asked for each time the device is
  opened.
