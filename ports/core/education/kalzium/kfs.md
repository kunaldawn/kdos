## About

Kalzium is KDE's periodic table of the elements: each element's properties, isotopes and
spectrum, a molar mass calculator, a chemical equation solver, and a 3D molecule viewer and
editor. The viewer is built on [openbabel](#port-openbabel) and
[avogadrolibs](#port-avogadrolibs); the equation solver is OCaml code using the
[ocaml-facile](#port-ocaml-facile) constraint library.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`; the image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wl,--strip-debug` — Drop debug sections at the link. The OCaml runtime that the equation
  solver links into `kalzium` is a static archive compiled with debug information, which no
  compile flag of this build reaches (see
  [What kpkg does around build.sh](../../../../docs/kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_OpenBabel3=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_AvogadroLibs=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Eigen3=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_OCaml=ON` and `-D CMAKE_REQUIRE_FIND_PACKAGE_Libfacile=ON`: make
  each of those `find_package` calls fail configure when its package is missing. All five are optional
  upstream: the molecule editor (`compoundviewer`) is built only when Open Babel, AvogadroLibs and
  [eigen](#port-eigen) are all found, and the equation solver only when OCaml and facile are, and
  either is otherwise left out with only a status line.

## Patches

`avogadro2-layers.patch` makes the Molecular Editor draw. avogadrolibs 2 keeps whether a scene
plugin (Ball and Stick, Licorice, Van der Waals, Wireframe) is enabled per molecule in its layer
manager, and a molecule the manager was never given enables none, so the view stays empty. With
the patch, `KalziumGLWidget` hands every molecule it shows to an `Avogadro::QtGui::LayerModel`,
enables the plugin whose name the Style box shows, and reapplies it on each new molecule. It also
gives the view the palette's opaque Base colour as its background, read again on a palette
change; the scene's default is transparent, which a Wayland surface shows as a hole through to
the window behind. It is to be offered upstream at `education/kalzium`.

`kiosk-get-new.patch` hides the molecule viewer's "Download New Molecules" button when KNewStuff
is not allowed. KNewStuff is off on KDOS (`[KDE Action Restrictions][$i] ghns=false` in
`/usr/share/kdos/xdg/kdeglobals`), but the button is a plain one that opens the KNewStuff dialog,
which the key does not reach: it would stay on the viewer and open a page that only says
downloading is not allowed. The patch hides it under the same check KNewStuff's own buttons make.

## Notes

The equation solver and facile are compiled by `ocamlopt -output-obj` into one object,
`solver.o`, which goes into the `kalzium` executable itself. The link adds the OCaml runtime
archive, `libasmrun.a`, from the directory `ocamlc -where` reports, which is also where
`FindLibfacile` looks for facile.

Translations are not built (`KF_SKIP_PO_PROCESSING`), and the package prune removes the
translated handbooks; see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).

Both menu entries are replaced. The main one gives `StartupWMClass=org.kde.kalzium`, the Wayland
app_id `KAboutData` sets. The `chemical/x-cml` handler opens a file in the molecule editor, and
upstream's writes `-molecule %f`: `QCommandLineParser` reads that as `-m` with the value
`olecule`, and the file is never opened. The replacement writes `--molecule %f`.
