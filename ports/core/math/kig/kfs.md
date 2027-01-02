## About
Kig is KDE's interactive geometry program: drag a point, and everything built on it moves.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_BoostPython=ON` — Without Boost.Python, Kig loses its Python scripts and only
  the summary says so.

## Notes
- **Rebuild it when [python3](#port-python3) moves to a new minor version.** Kig loads the Python library by
  the file name it was built with, and scripts do not start otherwise.
- **It does not open GeoGebra files.** That import needs a part of Qt 5 that Qt 6 does not have.
