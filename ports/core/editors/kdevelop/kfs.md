## About
KDE's IDE, strongest on C and C++, whose code model is [clang](#port-clang)'s. It drives
[gdb](#port-gdb), [lldb](#port-lldb) and [cppcheck](#port-cppcheck).

## Flags
- `-D CMAKE_C_STANDARD=23`, `-D CMAKE_C_EXTENSIONS=ON` — KDE's default is strict C99. The CMake
  plugin's lexer includes Qt headers, which need `static_assert`, and calls `fileno` and `strdup`.
- `-D BUILD_BENCHMARKS=OFF` — Built by default in an optimised build.
- `-D BUILD_executeplasmoid=OFF` — The launcher for Plasma's `plasmoidviewer`.
- `-D BUILD_ghprovider=OFF` — The GitHub project provider, an online service.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KompareDiff2=ON` — This and the other seven `REQUIRE` switches stop
  configure when a library is missing. Without them the build goes on and drops patch review, the
  documentation view, "attach to process" or qmake support.
- `-D CMAKE_DISABLE_FIND_PACKAGE_SubversionLibrary=ON` — This and the other six `DISABLE` switches
  hide libraries and programs that are not ports.

## Notes
`build.sh` writes the menu entry. Its name and its `StartupWMClass` must stay `org.kde.kdevelop`, the
app_id of the window.
