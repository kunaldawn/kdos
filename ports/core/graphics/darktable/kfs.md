## About
darktable keeps a catalogue of photographs and develops camera raw files. It never changes the
original: the edits are stored beside it. `darktable-cli` develops from a shell, and
`darktable-chart` makes colour tables from a photographed chart.

## Flags
- `-D BINARY_PACKAGE_BUILD=ON` — Build for any x86-64 processor. Without it the program is tuned to the build machine and crashes on an older one.
- `-D RAWSPEED_ENABLE_WERROR=OFF` — The bundled raw decoder stops on any compiler warning.
- `-D DONT_USE_INTERNAL_LIBRAW=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_libraw=ON` — Use [libraw](#port-libraw). Without the second, darktable builds its own copy when that is not found.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_OSMGpsMap=ON` — Without it a missing [osm-gps-map](#port-osm-gps-map) drops the map view with only a message.
- `-D USE_GRAPHICSMAGICK=OFF`, `-D USE_IMAGEMAGICK=ON` — Read FITS, GIF and other formats through [imagemagick](#port-imagemagick). Upstream's default is GraphicsMagick.
- `-D USE_COLORD=OFF` — colord is not a port.
- `-D USE_KWALLET=OFF`, `-D USE_LIBSECRET=OFF` — No password store for the logins of web exports.
- `-D TESTBUILD_OPENCL_PROGRAMS=OFF` — The test needs LLVM. The driver compiles the GPU programs when they run.
- `-D BUILD_CMSTEST=OFF` — The tool reads display profiles through X11.

## Patches
- `no-graphite.patch` — Takes the Graphite passes out of the `#pragma GCC optimize` lists, because GCC is built without isl and refuses them. No flag can: a pragma overrides the command line.

## Notes
`build.sh` writes its own desktop entry. Upstream's gives the window's name as `darktable`, and it is
`org.darktable.darktable`.
