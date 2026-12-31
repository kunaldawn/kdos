## About

Mixxx is a DJ's mixing program: decks with beat matching and key detection, a library, effects,
recording, internet broadcasting, and mappings for a few hundred controllers.

## Flags

- `-D OPTIMIZE=portable` — Upstream's default. It compiles for every x86-64 processor; `native`
  would compile for the one in the build machine.
- `-D BUILDTIME=OFF` — No build date in the program, so two builds give the same file.
- `-D QML=OFF` — No QML interface, which upstream marks experimental.
- `-D DOWNLOAD_MANUAL=OFF` — No download during the build. The Help menu opens the manual on the
  web.
- `-D CCACHE_SUPPORT=OFF` — with `-D MOLD_SUPPORT=OFF` and `-D LLD_SUPPORT=OFF`: each is on when
  its tool is installed, so the tools present would otherwise choose the linker.
- `-D FFMPEG=ON` — Reads AAC and the other formats through [ffmpeg](#port-ffmpeg), which is why
  `-D FAAD=OFF` leaves out a second AAC decoder. `-D STEM=ON`, for tracks with separate drum, bass
  and vocal parts, needs it too.
- `-D ENGINEPRIME=ON` — with `-D CMAKE_REQUIRE_FIND_PACKAGE_DjInterop=ON`: exports a library to
  Denon's players through [libdjinterop](#port-libdjinterop). Without the port at the exact version
  Mixxx names, its build downloads one; the second switch stops the configure instead.
- `-D KEYFINDER=ON` — with `-D CMAKE_REQUIRE_FIND_PACKAGE_KeyFinder=ON`: key detection by
  [libkeyfinder](#port-libkeyfinder), with the same reason for the second switch.
- `-D PORTMIDI=ON` — and `-D HID=ON`, `-D BULK=ON`: controllers over MIDI, HID and plain USB.
- `-D hidapi_LIBRARY=/usr/lib/libhidapi-hidraw.so` — Mixxx links [hidapi](#port-hidapi)'s hidraw
  library, the only one the port builds. Its configure first asks for the libusb one, which it
  never links on Linux, and stops without it.
- `-D RUBBERBAND=ON` — and `-D LILV=ON`, `-D OPUS=ON`, `-D MAD=ON`, `-D MODPLUG=ON`,
  `-D WAVPACK=ON`, `-D QTKEYCHAIN=ON`, `-D BATTERY=ON`, `-D VINYLCONTROL=ON`,
  `-D LOCALECOMPARE=ON`: each feature by name, because most turn themselves off when their library
  is not found.
- `-D BROADCAST=ON` — Streaming to an Icecast server. It uses `libshout-idjc` from Mixxx's source,
  a fork that is not the libshout other programs link.
- `-D INSTALL_USER_UDEV_RULES=ON` — Installs the udev rule that gives the user at the desk the
  controllers' HID and USB nodes. It lists makers and models, and grants nothing else.

## Notes

[libdjinterop](#port-libdjinterop) stays at the version `LIBDJINTEROP_VERSION` names in Mixxx's
`CMakeLists.txt`, and is bumped with it.

Upstream's desktop entry starts Mixxx through a shell and `pasuspender`, which stops the sound
server so that Mixxx can open the card. The sound server here is PipeWire, which shares the card,
so `build.sh` makes `Exec=` the program itself.

[gtest](#port-gtest) is needed although no test is built: Mixxx's own headers include
`gtest/gtest_prod.h`.
