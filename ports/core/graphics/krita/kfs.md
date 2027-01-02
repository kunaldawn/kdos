## About

Krita is KDE's painting program, for illustration, comics and frame-by-frame animation, with Python
scripting. The port builds it on Qt 6.

## Flags

- `-D ALLOW_UNSTABLE=QT6` — Upstream calls the Qt 6 build unstable, and configure stops without it.
- `-D ENABLE_UPDATERS=OFF` — No check for new releases.
- `-D KRITA_QT_HAS_ENTER_LEAVE_PATCH=OFF` — With the two like it, keeps workarounds for patches
  [qt6-qtbase](#port-qt6-qtbase) lacks; `ON` loses those events.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WaylandClient=ON` — With its like, stops the build when a
  format, filter or engine would drop out.

## Notes

- **WebP and libjpeg-turbo must not have a `REQUIRE` switch.** Their config files reject the
  components Krita asks for, and a required search fails although both are there. The two `grep`
  lines check them. See
  [A requirement a find module misreads](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-requirement-a-find-module-misreads).
- The FFTW patch makes Krita use `pkg-config`, because FFTW's CMake file names targets it does not
  define.
- `SIPMacros.cmake` fixes the sip ABI at 13.8. A [python3-pyqt6](#port-python3-pyqt6) that needs a
  newer one breaks the `krita` module.
- `_dir` is the first three parts of the version, the name of upstream's directory even for a
  four-part release.
- `build.sh` removes the `krita_*.desktop` entries, each of which claims a common image type.
- `/etc/xdg/kritarc` makes PNG the default export. Without it `picture.png` is saved as
  `picture.png.kra`.
