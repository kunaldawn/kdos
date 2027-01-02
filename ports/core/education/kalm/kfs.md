## About
Breathing exercises, each with an animated shape to follow. KDE's.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Crash=ON` — Without [kcrash](#port-kcrash), upstream builds with no
  crash handling.

## Notes
- Upstream adds two targets that rewrite the sources with `clang-format` and `qmlformat` while the
  build compiles them, so two builds could differ. `build.sh` runs `clang-format` and `qml-format`
  first, and then the two find nothing to change.
- The program imports [kirigami](#port-kirigami) at run time, and CMake does not check for it.
