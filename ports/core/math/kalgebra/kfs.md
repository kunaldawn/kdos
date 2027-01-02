## About
[KAlgebra]{.idx} is KDE's graph calculator, built on [analitza](#port-analitza). The port has the desktop
window, `kalgebramobile` for touch screens, and `calgebra` for the terminal.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Plasma=ON` — Without [libplasma](#port-libplasma) the plotting widget is dropped.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebEngineWidgets=ON` — Without it the desktop window is dropped.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Readline=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Curses=ON` — Without them `calgebra`
  is dropped.

## Notes
- **Upstream drops a program without an error.** The two `test -x` lines stop the build when
  `kalgebra` or `calgebra` is missing. Nothing checks `kalgebramobile`.
- **The entries are ours.** They set the window class, and do not claim `application/x-kalgebra`, which is
  defined nowhere.
