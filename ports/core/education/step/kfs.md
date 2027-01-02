## About
KDE's interactive physics simulator.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_GSL=ON` — Without [gsl](#port-gsl) its solvers are missing from the
  list.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qalculate=ON` — Without [libqalculate](#port-libqalculate) you cannot
  type a value with its unit.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Python3=ON` — With Python, the build writes every example once for
  each language. kpkg does not recognise those files as translations and would ship them.
