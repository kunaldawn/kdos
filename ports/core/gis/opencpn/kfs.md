## About

OpenCPN is a chart plotter for boats: S-57, S-63 and raster charts, GPS, AIS and routes. The package
carries a world coastline, tide data and the manual, so it opens a chart with no download.

## Flags

- `-DOCPN_BUNDLE_DOCS=ON` — Installs the manual.
- `-DOCPN_USE_WEBVIEW=OFF` — Shows the help in wxWidgets' own HTML widget, not WebKitGTK.
- `-DOCPN_BUILD_TEST=OFF` — Builds no tests.
- `-DCMAKE_IGNORE_PATH` — Hides GLEW's CMake package,
  [which gives no library path](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application).
- `-DOCPN_TARGET_TUPLE` — The platform name. Left empty, the configure runs `lsb_release` and stops.
- `-Wl,--strip-debug` — The bundled plugins add their own `-g`.

## Patches

- `mdns.patch` — Includes `<sys/select.h>` for `select()`, which musl declares only there.
- `system-shapelib.patch` — Removes a `USE_CPL` define that makes the system's `shapefil.h` include GDAL headers, which clash with the ones OpenCPN carries.
- `udev-rule-destdir.patch` — Installs the udev rule of the SGLock charts dongle into the package. Upstream copies it into the running system.

## Notes

OpenCPN sets `GDK_BACKEND=x11` for itself under Wayland unless `OCPN_DISABLE_X11_GDK_BACKEND` is
set, so its window runs under Xwayland. `StartupWMClass=opencpn` matches its X11 class.
