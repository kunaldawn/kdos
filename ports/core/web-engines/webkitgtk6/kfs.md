## About
The WebKit engine for GTK 4, the `webkitgtk-6.0` API. [webkitgtk](#port-webkitgtk) builds the GTK 3 API from
the same source, and its page explains the other switches.

## Flags
- `-DUSE_GTK4=ON` — The GTK 4 API.
- `-DENABLE_WEBDRIVER=OFF` — webkitgtk installs `WebKitWebDriver` at the same path.

## Patches
- `x11-include-order.patch` — Includes `X11/Xlib.h` after WebKit's headers in `PointerLockManagerX11.cpp`. Its macros clash with names in bmalloc.
