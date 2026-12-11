## About
[WebKitGTK]{.idx} is the GTK port of the WebKit web engine, with JavaScriptCore, the engine that
runs a page's JavaScript. A web engine is the part of a browser that loads a page and draws it. A
program uses WebKitGTK to show web content inside one of its own windows, which is called a web
view.

This port builds it for GTK 3 against [libsoup3](#port-libsoup3), the HTTP library. That
combination is the `webkit2gtk-4.1` and `javascriptcoregtk-4.1` API. The port also installs
`WebKitWebDriver`, the program that lets a test tool drive the engine through the WebDriver
protocol.

GTK 3 programs with a web view use it:

- [wxwidgets](#port-wxwidgets)'s `wxWebView`, and through it KiCad and PrusaSlicer;
- OrcaSlicer, through the static wxWidgets it builds for itself;
- GnuCash.

The same source tarball builds the GTK 4 API, `webkitgtk-6.0`, as
[webkitgtk6](#port-webkitgtk6).

## Flags
- `-DUSE_GTK4=OFF` — build for GTK 3. With libsoup 3, that is the 4.1 API. wxWidgets finds its
  web view through `webkit2gtk-4.1.pc` and `webkit2gtk-web-extension-4.1.pc`. These are
  pkg-config files, which tell another build where a library is and how to link it. When they
  are missing wxWidgets builds without a web view, so `build.sh` checks that both are installed.
- `-DENABLE_WAYLAND_TARGET=ON` — with `-DENABLE_X11_TARGET=ON`: build both windowing targets.
  GDK, GTK's windowing layer, picks Wayland first at run time.
- `-DENABLE_BUBBLEWRAP_SANDBOX=ON` — run the web processes inside a
  [bubblewrap](#port-bubblewrap) sandbox, which limits what a web page's code can reach on the
  machine. The sandboxed processes reach D-Bus, the desktop's message bus, through
  [xdg-dbus-proxy](#port-xdg-dbus-proxy). `-DBWRAP_EXECUTABLE` and `-DDBUS_PROXY_EXECUTABLE` name
  the two programs by their installed paths rather than leaving CMake to search for them.
- `-DENABLE_WEBDRIVER=ON` — build and install `WebKitWebDriver`. It has one installed path for
  both APIs, so only this port builds it; [webkitgtk6](#port-webkitgtk6) turns it off.
- `-DENABLE_JOURNALD_LOG=OFF` — do not log to journald, systemd's log service. KDOS has no
  systemd, so no journald runs to receive the log
  (see [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
- `-DENABLE_GAMEPAD=OFF` — with `-DENABLE_SPEECH_SYNTHESIS=OFF`: leave out the Gamepad API, which
  needs libmanette, and speech synthesis, which needs Flite or Spiel. None of the three is a
  port. Both features are on by upstream's default, and configure stops when the library is
  missing.
- `-DUSE_WOFF2=OFF` — build without libwoff2, a library that decodes WOFF2 web fonts. The tree's
  FreeType is built with brotli and decodes WOFF2 fonts itself.
- `-DUSE_SYSTEM_SYSPROF_CAPTURE=OFF` — use the copy of `libsysprof-capture` that WebKit carries in
  its own source; sysprof is not a port.
- `-DUSE_LIBBACKTRACE=OFF` — build without libbacktrace, which is not a port.
- `-DUSE_VULKAN=OFF` — build without Vulkan support, which needs the Volk loader, not a port.
- `-DENABLE_SWIFT_DEMO_URI_SCHEME=OFF` — with `-DENABLE_BACK_FORWARD_LIST_SWIFT=OFF`: leave out
  the features written in Swift. They need the Swift compiler `swiftc`, which is not a port, and
  gcc cannot build them.
- `-DUSE_SYSTEM_UNIFDEF=ON` — use the [unifdef](#port-unifdef) port rather than building WebKit's
  copy.
- `-DUSE_GSTREAMER=ON` — with `-DENABLE_VIDEO=ON` and `-DENABLE_WEB_AUDIO=ON`: play HTML media
  and Web Audio through [GStreamer](#port-gstreamer) and its plugin sets.
- `-DUSE_GBM=ON` — with `-DUSE_LIBDRM=ON`, `-DUSE_LIBHYPHEN=ON`, `-DUSE_LIBSECRET=ON`,
  `-DUSE_AVIF=ON`, `-DUSE_JPEGXL=ON`, `-DUSE_LCMS=ON` and `-DENABLE_SPELLCHECK=ON`: turn on
  buffers shared with the GPU through GBM and libdrm, hyphenation, password storage through
  libsecret, AVIF and JPEG XL images, colour management, and spell checking through enchant.
  Each is on by upstream's default and stops configure when its library is missing. Naming each
  one here keeps the feature from following a changed default.
- `-DENABLE_MINIBROWSER=OFF` — with `-DENABLE_API_TESTS=OFF` and `-DENABLE_DOCUMENTATION=OFF`:
  do not build the MiniBrowser test program, the API tests or the gi-docgen reference.
- `-DCMAKE_SKIP_RPATH=ON` — write no run path into the libraries and programs. A run path is a
  list of directories, stored in a binary, where it looks for its shared libraries. None is
  needed because everything they link is in `/usr/lib`.
- `-fuse-ld=lld` — added to `LDFLAGS`: link with LLVM's [lld](#port-lld) instead of GNU ld. The
  linker is the tool that joins compiled pieces into a finished library or program.

## Patches
- `x11-include-order.patch` — moves `#include <X11/Xlib.h>` after the WebKit headers in `PointerLockManagerX11.cpp`. Macros from `X11/X.h` collide with definitions in WebKit's bmalloc code, so Xlib must come after them.

## Notes
`webkitgtk` and `webkitgtk6` are built from the same tarball. Their `build.sh` files differ only
in `-DUSE_GTK4`, `-DENABLE_WEBDRIVER` and the two `.pc` checks.
