## About
Cantor is KDE's mathematical worksheet: you type a calculation into a cell, and Python, R, Qalculate, Lua,
KAlgebra, [maxima](#port-maxima) or [octave](#port-octave) works it out. Sage and Scilab are offered too,
but are not ports.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Poppler=ON` — Upstream calls it optional and links it always, so the build would
  stop only at the link.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_R=ON` — This and the four beside it each keep one language, which is dropped when
  its library is missing.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Julia=ON` — Julia is not a port.

## Notes
The entry is ours, to set the window class and run plain `cantor`. The last two `test` lines check the icon and
the file type that it names.
