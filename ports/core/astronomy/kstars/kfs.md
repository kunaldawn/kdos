## About
[KStars]{.idx} is KDE's planetarium. It draws the sky as it is seen from any place at any time, with
stars, planets, comets, asteroids, satellites and deep-sky objects, and it has tools for planning a
night: rise and set times, conjunctions, eclipses and an observing list.

Its second half is **Ekos**, which runs an observatory. Ekos connects to the telescope, camera,
focuser and guider through [libindi](#port-libindi), points the telescope by solving photographs
with [stellarsolver](#port-stellarsolver), focuses, guides, and takes a planned sequence of
exposures. The simulators in libindi stand in for every device, so a session can be tried with no
hardware; focusing and plate solving cannot, because the simulated camera sees no stars.

## Flags
- `-D CMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -g0"` — Compiles without debugging information. KStars adds
  `-g` to the flags itself, and `-g0`, which comes later on the command line, turns it off again.
- `-D BUILD_KSTARS_LITE=OFF` — Builds the desktop program and not the one for phones.
- `-D BUILD_PYKSTARS=OFF` — Builds no Python module.
- `-D ENABLE_SENTRY=OFF` — Leaves out crash reports sent to KDE's Sentry server.
- `-D CMAKE_DISABLE_FIND_PACKAGE_LibXISF=ON` — Leaves out PixInsight's XISF picture format, whose library
  is not a port. The FITS viewer reads FITS, camera raw files and the common picture formats.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_INDI=ON` — Stops the build when libindi is not found. KStars would
  otherwise build without Ekos and say so only in its configuration summary. The switches beside
  it do the same for the FITS, raw, coordinate, plotting and password libraries.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations, because the image is
  English only.

## Notes
The package carries the star and object catalogues the sky map opens with. Larger star catalogues,
pictures of objects and the index files for plate solving are downloads that KStars offers from
its own menus.

The desktop entry's `StartupWMClass` is set to `org.kde.kstars`, the Wayland app_id KStars gives
its windows; upstream's value is the X11 one. It also gets the words people search for.

KStars can draw a planet and its moons in a window of their own through a program named `xplanet`,
which is not a port. Its settings page stays, and the drawing appears once such a program is there.
