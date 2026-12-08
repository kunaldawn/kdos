## About
This is [WebKitGTK]{.idx}, the GTK port of the WebKit web engine, built for GTK 4. A program uses
it to show web content inside one of its own windows, which is called a web view. This build
provides the `webkitgtk-6.0` and `javascriptcoregtk-6.0` APIs, for GTK 4 programs with a web
view.

It is built from the same source tarball as [webkitgtk](#port-webkitgtk), the GTK 3 build, with
the same switches apart from `-DUSE_GTK4` and `-DENABLE_WEBDRIVER`. That port's page explains
every switch. The switches that turn a feature off are repeated below. The two ports install side
by side.

## Flags
- `-DUSE_GTK4=ON` — build for GTK 4, which is the 6.0 API.
- `-DENABLE_WEBDRIVER=OFF` — do not build `WebKitWebDriver`, the program that lets a test tool
  drive the engine. It has one installed path for both APIs, so only the GTK 3 build installs it.
- `-DENABLE_JOURNALD_LOG=OFF` — do not log to journald, systemd's log service. KDOS has no
  systemd, so no journald runs to receive the log.
- `-DENABLE_GAMEPAD=OFF` — with `-DENABLE_SPEECH_SYNTHESIS=OFF`: leave out the Gamepad API
  (libmanette) and speech synthesis (Flite or Spiel); none of the three is a port.
- `-DUSE_WOFF2=OFF` — build without libwoff2; the tree's FreeType decodes WOFF2 fonts itself.
- `-DUSE_SYSTEM_SYSPROF_CAPTURE=OFF` — use WebKit's own copy of `libsysprof-capture`; sysprof is
  not a port.
- `-DUSE_LIBBACKTRACE=OFF` — build without libbacktrace, which is not a port.
- `-DUSE_VULKAN=OFF` — build without Vulkan support, which needs the Volk loader, not a port.
- `-DENABLE_SWIFT_DEMO_URI_SCHEME=OFF` — with `-DENABLE_BACK_FORWARD_LIST_SWIFT=OFF`: leave out
  the features written in Swift. They need the Swift compiler `swiftc`, which is not a port.
- `-DENABLE_MINIBROWSER=OFF` — with `-DENABLE_API_TESTS=OFF` and `-DENABLE_DOCUMENTATION=OFF`:
  do not build the MiniBrowser test program, the API tests or the gi-docgen reference.
- `-fuse-ld=lld` — added to `LDFLAGS`: link with LLVM's [lld](#port-lld) instead of GNU ld. The
  linker is the tool that joins compiled pieces into a finished library or program.

## Patches
- `x11-include-order.patch` — moves `#include <X11/Xlib.h>` after the WebKit headers in `PointerLockManagerX11.cpp`. Macros from `X11/X.h` collide with definitions in WebKit's bmalloc code, so Xlib must come after them.
