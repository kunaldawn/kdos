## About

libdjinterop reads and writes the library databases of DJ players, Denon's Engine format among
them. [mixxx](#port-mixxx) exports a library with it.

## Flags

- `-D SYSTEM_SQLITE=ON` — Links [sqlite](#port-sqlite) instead of compiling the copy in the source.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Boost=ON` — Boost is used by the tests only, which
  `-D BUILD_TESTING=OFF` leaves out.

## Notes

The version is the one [mixxx](#port-mixxx) asks for exactly, so the two are bumped together. A
newer libdjinterop makes Mixxx's configure stop.
