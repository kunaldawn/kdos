## About

Kalzium is KDE's periodic table of the elements. It shows each element's properties, isotopes and
spectrum, and it has a molar mass calculator, a chemical equation solver, and a 3D molecule
viewer and editor.

The viewer is built on [openbabel](#port-openbabel) and [avogadrolibs](#port-avogadrolibs). The
equation solver is OCaml code that uses the [ocaml-facile](#port-ocaml-facile) constraint
library.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`; the image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wl,--strip-debug` — Tells the linker to drop debug sections, the data a debugger uses, from
  the program it writes. The OCaml runtime that the equation solver links into `kalzium` is a
  static archive compiled with debug information, which no compile flag of this build reaches
  (see
  [What kpkg does around build.sh](../../../../docs/kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_OpenBabel3=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_AvogadroLibs=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Eigen3=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_OCaml=ON` and `-D CMAKE_REQUIRE_FIND_PACKAGE_Libfacile=ON`: make
  each of those `find_package` calls fail configure when its package is missing. All five are
  optional upstream. The molecule editor (`compoundviewer`) is built only when Open Babel,
  AvogadroLibs and [eigen](#port-eigen) are all found, and the equation solver only when OCaml
  and facile are. Either one is otherwise left out with only a status line.

## Patches

`avogadro2-layers.patch` makes the Molecular Editor draw. avogadrolibs 2 has scene plugins (Ball
and Stick, Licorice, Van der Waals, Wireframe), and its layer manager keeps, per molecule,
whether each one is enabled. A molecule the manager was never given enables none, so the view
stays empty. With the patch, `KalziumGLWidget` hands every molecule it shows to an
`Avogadro::QtGui::LayerModel`, enables the plugin whose name the Style box shows, and reapplies
it on each new molecule. The patch also gives the view the palette's opaque Base colour as its
background, read again on a palette change. The scene's default is transparent, which a Wayland
surface shows as a hole through to the window behind. The patch is to be offered upstream at
`education/kalzium`.

`kiosk-get-new.patch` hides the molecule viewer's "Download New Molecules" button when KNewStuff
is not allowed. KNewStuff is KDE's framework for downloading extra content from inside a program,
and it is off on KDOS (`[KDE Action Restrictions][$i] ghns=false` in
`/usr/share/kdos/xdg/kdeglobals`). But the button is a plain one that opens the KNewStuff dialog,
and the key does not reach a plain button. Unpatched, the button would stay on the viewer and
open a page that only says downloading is not allowed. The patch hides it under the same check
KNewStuff's own buttons make.

## Notes

The equation solver and facile are compiled by `ocamlopt -output-obj` into one object,
`solver.o`, which goes into the `kalzium` executable itself. The link adds the OCaml runtime
archive, `libasmrun.a`, from the directory `ocamlc -where` reports. `FindLibfacile` looks for
facile in the same directory.

Translations are not built (`KF_SKIP_PO_PROCESSING`), and the package prune removes the
translated handbooks; see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).

Both menu entries are replaced with ones the recipe writes. The main one gives
`StartupWMClass=org.kde.kalzium`, the Wayland app_id `KAboutData` sets; the app_id is the name a
window announces, and the desktop uses it to match the window to its entry.

The second entry is the `chemical/x-cml` handler, which opens a file in the molecule editor.
Upstream's handler writes `-molecule %f`. `QCommandLineParser` reads that as `-m` with the value
`olecule`, and the file is never opened. The replacement writes `--molecule %f`.
