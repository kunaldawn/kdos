## About

Marble is KDE's virtual globe and world atlas. It shows the Earth, the Moon and other bodies in
Atlas, satellite and OpenStreetMap views, with search, routing and position tracking.

The port builds three programs that share one library:

- `marble`, the KDE application;
- `marble-behaim`, the Behaim globe of 1492;
- `marble-maps`, a Kirigami map-and-navigation front end.

## Flags

- `-DKDE_INSTALL_USE_QT_SYS_PATHS=ON`, `-DKDE_INSTALL_LIBDIR=lib` — Set the install layout that
  every KDE application here shares (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).
- `-DCMAKE_INSTALL_SYSCONFDIR=/etc` — Names `/etc` as the configuration directory, so anything
  the install puts there lands in `/etc` and not under `/usr`. This release installs nothing
  there.
- `-DKF_SKIP_PO_PROCESSING=ON` — Makes `ki18n_install` return at once, so the `.mo` catalogs in
  `po/`, which hold the translated interface text, are not built. The flag does not reach
  Marble's Qt catalogs in `poqm/` or the translated handbooks that `kdoctools_install` builds
  from `po/`. Both of those are built, and kpkg's language rule keeps them out of the package,
  as the image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-DBUILD_QT_AND_KDE=OFF` — Builds one main program, not both a plain Qt one and a KDE one. With
  [kparts](#port-kparts) found, the one built is the KDE application in `src/apps/marble-kde`,
  whose program is `marble`. Without it, the plain Qt `marble-qt` would be built instead.
- `-DBUILD_MARBLE_APPS=ON` — Builds the applications, which is upstream's default. Behaim and
  Marble Maps are built with it whenever KConfig, KI18n and KCoreAddons are found. They need
  [kirigami](#port-kirigami) at run time.
- `-DMOBILE=OFF`, `-DBUILD_TOUCH=OFF` — Upstream's defaults, named here. `MOBILE` replaces
  the desktop data set with tiles pre-cut for handheld devices, and `BUILD_TOUCH` builds the
  touch-friendly variant.
- `-DBUILD_MARBLE_TOOLS=OFF`, `-DBUILD_MARBLE_EXAMPLES=OFF` — Leave out the file-conversion tools
  and the C++ examples of the library. Both are upstream's defaults.
- `-DBUILD_WITH_DBUS=ON` — Builds the D-Bus interface of the Marble widget, upstream's default on
  Linux. D-Bus is the message bus that desktop programs use to call each other.
- `-DWITH_DESIGNER_PLUGIN=OFF` — Leaves out the Marble widget plugin for Qt Designer, Qt's
  interface editor. The plugin is on by default.
- `-DWITH_libgps=ON`, `-DWITH_libshp=ON`, `-DWITH_ZLIB=ON` — Ask by name for three optional
  packages: positions from [gpsd](#port-gpsd), shapefiles through [shapelib](#port-shapelib), and
  the system [zlib](#port-zlib). Marble probes each of these with a macro that makes an option
  `WITH_<name>`, on by default, and carries on when the package is not found. Without
  gpsd or shapelib the feature is left out, and without zlib the copy in `src/3rdparty/zlib` is
  built instead. The loop after configure checks that gpsd's and shapelib's libraries, `protoc`
  and KRunner were found, so a missing one fails the build instead of shipping a Marble without
  it.
- `-DWITH_Phonon4Qt6=OFF` — Builds without Phonon, KDE's multimedia library, which gives the
  routing plugin spoken turn instructions.
- `-DWITH_Plasma=ON` — Searches for [libplasma](#port-libplasma). This is upstream's default,
  named here, and `-DCMAKE_REQUIRE_FIND_PACKAGE_Plasma=ON` makes the package a requirement. With
  it Marble installs the World Clock widget and the World Map wallpaper, both QML packages over
  Marble's own QML module. Without it, `src/plasma` skips them without an error.
- `-DWITH_libwlocate=OFF` — Builds without libwlocate, which gives a position from nearby WLAN
  networks. libwlocate is not a port.

## Notes

The `KF6Runner_DIR` check stands for the KRunner plugin, which looks up places and coordinates
typed into KRunner and opens them in Marble. `src/plasmarunner` builds it only when
[krunner](#port-krunner) is found, through the same macro as the options above, so no
`CMAKE_REQUIRE_FIND_PACKAGE_` switch reaches it.

The `protoc` check stands for the OpenStreetMap PBF reader, which Marble builds only when
[protobuf](#port-protobuf) is found, with [abseil-cpp](#port-abseil-cpp) beside it in `depends`.

Behaim and Marble Maps install their icons only as SVG, in `hicolor/scalable`, which Plasma draws
as it is. The `[ -f … ]` checks after the install fail the build if the main program's PNG icon
or either SVG is missing, since each desktop entry names one of them. A desktop entry is the
`.desktop` file that puts a program in the application menu.

All three of upstream's desktop entries are replaced by ones that add `StartupWMClass`. KAboutData
gives each program its desktop file name, and so its Wayland app_id, the name a window reports
to the desktop: `org.kde.marble` for the globe, and `org.kde.marble.behaim` and
`org.kde.marble.maps` for the two that set theirs explicitly. The globe's entry keeps the `geo:`
and `worldwind:` link handlers.
