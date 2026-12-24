## About

libqaccessibilityclient is a Qt client for the AT-SPI accessibility bus, the channel on which
applications describe their interface to assistive tools such as screen readers. The library
lists the applications on the bus, walks their accessible objects, and reports focus, caret and
selection changes.

KWin links it (`KWIN_BUILD_QACCESSIBILITYCLIENT`) for two AT-SPI trackers of its zoom effect:
one follows the keyboard focus and one follows an X11 window's text cursor. On Wayland KWin runs
them only when `KWIN_WAYLAND_ZOOM_FORCE_LEGACY_FOCUS_TRACKING` or
`KWIN_WAYLAND_ZOOM_FORCE_LEGACY_TEXT_CARET_TRACKING` is set. Accessibility Inspector is built on
the library too.

The library is `libqaccessibilityclient-qt6`, found with `find_package(QAccessibilityClient6)`.

## Flags

- `-D BUILD_WITH_QT6=ON` — Builds the library against Qt 6. The project asks ECM, KDE's shared
  set of CMake scripts, for a version older than KDE Frameworks 6, so ECM's `QtVersionOption`
  would otherwise pick Qt 5.

## Notes

Events arrive only while an AT-SPI bus is running and applications publish to it. The bus comes
from [at-spi2-core](#port-at-spi2-core).

Upstream builds the `dumper` example together with the tests, so `BUILD_TESTING=OFF` leaves it
out.
