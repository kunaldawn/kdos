## About

Oxygen is KDE's look from the KDE 4 years, kept as an alternative to Breeze. Nothing on KDOS
selects it; it is there to be chosen in System Settings.

The port installs:

- the Oxygen widget style for Qt 6 applications, which decides how their buttons, menus and other
  widgets are drawn, with its settings program `oxygen-settings6` and `oxygen-demo6`;
- the Oxygen window decoration for KWin, the title bar and frame it draws around a window;
- six cursor themes (`Oxygen_Black`, `_Blue`, `_White`, `_Yellow`, `_Zion` and `KDE_Classic`);
- three colour schemes;
- the Oxygen and Air Plasma styles;
- the Air and Horos wallpapers;
- three global themes, Oxygen, Oxygen Light and Air, which set all of these at once.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the translations of the style's and the
  decoration's settings. The package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_QT5=OFF` — Builds no Qt 5 widget style. Upstream builds one by default, and the Qt 5
  build needs KDE Frameworks 5, which are not ports. Qt 5 applications are themed through
  [qt5ct](#port-qt5ct) instead.
- `-D BUILD_QT6=ON` — Builds the Qt 6 style and everything else in the package. This is
  upstream's default.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_XCB=ON` — Makes [libxcb](#port-libxcb), a library for talking
  to an X server, a requirement. The style and the decoration use it to pass their properties to
  a window that runs on the X11 platform, which on KDOS is a Qt program under Xwayland. Upstream
  looks for the library as optional and drops that code when it is absent.

## Notes

The global themes are Plasma packages, and they are installed with libplasma's CMake macros. That
makes [libplasma](#port-libplasma) a requirement of the configure step.

The Plasma styles' SVGs are installed compressed as `.svgz`. The build makes them with `gzip -n`
from [gzip](#port-gzip). The `-n` option stores no name and no time in the compressed file, so
the package is the same on every build.

The cursor themes ship as finished XCursor files in the source and are installed as they are.
