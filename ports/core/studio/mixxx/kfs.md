## About

Mixxx is a DJ's mixing program: decks with beat matching and key detection, a library, effects,
recording, broadcasting, and mappings for a few hundred controllers.

## Flags

- `-D BUILDTIME=OFF` — no build date, so that two builds are equal.
- `-D QML=OFF` — upstream calls it experimental.
- `-D DOWNLOAD_MANUAL=OFF` — no download during the build.
- `-D MOLD_SUPPORT=OFF`, `-D LLD_SUPPORT=OFF` — otherwise the linker that is installed is used.
- `-D FAAD=OFF` — [ffmpeg](#port-ffmpeg) reads AAC.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_DjInterop=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KeyFinder=ON` — stop
  when the port is missing, instead of downloading the library.
- `-D hidapi_LIBRARY=/usr/lib/libhidapi-hidraw.so` — configure otherwise asks for hidapi's libusb
  library, which the port does not build.
- `-D RUBBERBAND=ON`, and the other features — named, because most turn themselves off without their
  library.
- `-D INSTALL_USER_UDEV_RULES=ON` — let the user at the desk open the controllers.

## Notes

- [libdjinterop](#port-libdjinterop) must have exactly the version in `LIBDJINTEROP_VERSION` of
  Mixxx's `CMakeLists.txt`. Bump the two together.
- [gtest](#port-gtest) is needed although no test is built: Mixxx's headers include it.
- Upstream's desktop entry stops the sound server first. PipeWire shares the card, so `build.sh`
  makes `Exec=` the program itself.
