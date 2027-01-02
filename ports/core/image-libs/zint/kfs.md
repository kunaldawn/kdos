## About
Zint makes barcodes of many kinds, from Code 128 and EAN to QR Code and the postal codes. The port
is the library, the `zint` command and Zint Barcode Studio, a Qt 6 window.

## Flags
- `-DZINT_QT6=ON` — The default looks for Qt 5.
- `-DZINT_USE_GS1SE=OFF` — libgs1encoders is not a port. By default it is linked when found.
- `-DZINT_UNINSTALL=OFF` — Add no `uninstall` target.

## Patches
- `shared-libqzint.patch` — Builds `libQZint` as a shared library, which upstream builds static.

## Notes
A missing Qt component is only a status message, and the window is then not built.

Upstream installs no desktop entry or icon, so `build.sh` does. `StartupWMClass` must be the app_id
that Qt makes from the program's domain, `uk.org.zint.zint-qt`.
