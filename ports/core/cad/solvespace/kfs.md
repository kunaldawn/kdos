## About

[SolveSpace]{.idx} is a parametric CAD program: sketches held by constraints, made into solids and
exported as DXF, STEP or STL. The port builds the Qt 6 window, `solvespace-qt`, and
`solvespace-cli`.

## Flags

- `-DUSE_QT_GUI=ON` — Builds the Qt 6 interface; the default on Linux is GTK 3.
- `-DENABLE_OPENMP=ON` — Spreads the geometry over several cores.
- `-DEIGEN3_INCLUDE_DIRS=/usr/include/eigen3` — [eigen](#port-eigen)'s CMake package does not set
  it, and the build then takes the bundled copy without a word.
- `-DCMAKE_DISABLE_FIND_PACKAGE_SpaceWare=ON` — Would otherwise link [libspnav](#port-libspnav)
  whenever it is installed.

## Patches

- `eigen5-cxx14.patch` — Raises the C++ standard from 11 to 14, which the system Eigen requires.

## Notes

mimalloc and libdxfrw are always the bundled copies. `build.sh` writes over upstream's desktop
entry.
