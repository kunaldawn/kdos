## About
KDE's periodic table, with a molar mass calculator, an equation solver and a 3D molecule editor. The
editor is built on [openbabel](#port-openbabel) and [avogadrolibs](#port-avogadrolibs). The solver is
OCaml code on [ocaml-facile](#port-ocaml-facile).

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_OpenBabel3=ON` — This and the four `REQUIRE` switches after it stop
  configure on a missing library. Otherwise the molecule editor or the equation solver is left out.

## Notes
- `-Wl,--strip-debug` is needed because the OCaml runtime, a static archive, holds debug information
  that no compiler flag reaches.
- Without `avogadro2-layers.patch` the molecule editor shows an empty view: avogadrolibs 2 draws only
  molecules registered with its layer manager.
- Both menu entries are written by `build.sh`. The `chemical/x-cml` one must say `--molecule %f`.
  Upstream's `-molecule %f` is read as `-m olecule`, and the file never opens.
