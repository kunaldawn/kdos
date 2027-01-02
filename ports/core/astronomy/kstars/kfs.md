## About
[KStars]{.idx} is KDE's planetarium. Its Ekos half runs an observatory: it drives the telescope, camera
and focuser through [libindi](#port-libindi), and points the telescope by solving photographs with
[stellarsolver](#port-stellarsolver).

## Flags
- `-D CMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -g0"` — Cancels the `-g` that KStars adds itself.
- `-D BUILD_KSTARS_LITE=OFF`, `-D BUILD_PYKSTARS=OFF` — No phone program and no Python module.
- `-D ENABLE_SENTRY=OFF` — Sends no crash reports to KDE's Sentry server.
- `-D CMAKE_DISABLE_FIND_PACKAGE_LibXISF=ON` — No XISF pictures, whether or not that library is installed.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_INDI=ON` — Without libindi KStars would build with no Ekos and only say so
  in its summary. The switches beside it do the same for the other libraries.

## Notes
The entry's `StartupWMClass` is `org.kde.kstars`, the Wayland app id. Upstream's value is the X11 one.
