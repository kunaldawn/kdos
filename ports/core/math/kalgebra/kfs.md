## About
[KAlgebra]{.idx} is KDE's graph calculator. It evaluates expressions and plots functions in 2D and
3D, and it is built on the [analitza](#port-analitza) maths library.

The port installs three front ends:

- `kalgebra`, the desktop window;
- `kalgebramobile`, the touch interface, written with Kirigami, KDE's toolkit for interfaces that
  fit phones as well as desktops;
- `calgebra`, a calculator for the terminal.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. KDOS passes
  it because the image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Plasma=ON` — stops the configure if [libplasma](#port-libplasma) is
  missing. Upstream installs the Graph plasmoid under `plasmoids/`, a desktop and panel widget that
  plots a function, only when it finds libplasma. Otherwise it drops the plasmoid without an error.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebEngineWidgets=ON` — stops the configure if QtWebEngine's
  widgets are missing. Upstream builds the desktop window only when KDocTools,
  Qt6WebEngineWidgets, KConfigWidgets, KWidgetsAddons and KIO are all found. Otherwise it drops the
  window without an error.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Readline=ON` — with `-D CMAKE_REQUIRE_FIND_PACKAGE_Curses=ON`:
  stops the configure if [readline](#port-readline) or [ncurses](#port-ncurses) is missing. These
  are the two libraries `calgebra` needs. Upstream treats both as optional and leaves `calgebra`
  out without them.

## Notes
The two `test -x` lines after the install fail the build when `kalgebra` or `calgebra` is missing
from the package. Without them, a configure that dropped either program would finish without an
error.

Both desktop entries, the files that put a program in the application launcher, are KDOS's own,
written over upstream's. They differ from upstream's in two ways:

- They add `StartupWMClass`, matching the Wayland app id `org.kde.<program>` that KAboutData sets,
  so the task manager can match each window to its entry.
- They claim no MIME type, which is the name of a file type. Upstream's entries claim
  `application/x-kalgebra`, which the shared MIME database does not define.
