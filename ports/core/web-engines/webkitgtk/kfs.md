## About
The WebKit engine for GTK 3, the `webkit2gtk-4.1` API. [wxwidgets](#port-wxwidgets), and through it KiCad and
PrusaSlicer, and [GnuCash](#port-gnucash) show web pages with it. [webkitgtk6](#port-webkitgtk6) is the GTK 4
build.

## Flags
- `-DUSE_GTK4=OFF` — The GTK 3 API.
- `-DENABLE_BUBBLEWRAP_SANDBOX=ON` — Runs the processes that handle web pages in a
  [bubblewrap](#port-bubblewrap) sandbox. Never turn it off.
- `-DENABLE_WEBDRIVER=ON` — Both APIs install `WebKitWebDriver` at one path, so only this port builds it.
- `-DENABLE_JOURNALD_LOG=OFF` — There is no journald.
- `-DENABLE_GAMEPAD=OFF`, `-DENABLE_SPEECH_SYNTHESIS=OFF`, `-DUSE_LIBBACKTRACE=OFF`, `-DUSE_VULKAN=OFF` — The
  libraries they need are not ports.
- `-DUSE_SYSTEM_SYSPROF_CAPTURE=OFF` — Uses the bundled copy; sysprof is not a port.
- `-DUSE_WOFF2=OFF` — FreeType decodes WOFF2 fonts itself.
- `-DENABLE_SWIFT_DEMO_URI_SCHEME=OFF`, `-DENABLE_BACK_FORWARD_LIST_SWIFT=OFF` — Need a Swift compiler.
- `-fuse-ld=lld` — Links with [lld](#port-lld).

## Patches
- `x11-include-order.patch` — Includes `X11/Xlib.h` after WebKit's headers in `PointerLockManagerX11.cpp`. Its macros clash with names in bmalloc.

## Notes
- Without the two `.pc` files that `build.sh` checks, wxWidgets builds with no web view and reports nothing.
- Keep this recipe and webkitgtk6's in step. They differ only in `-DUSE_GTK4`, `-DENABLE_WEBDRIVER` and the `.pc`
  checks.
