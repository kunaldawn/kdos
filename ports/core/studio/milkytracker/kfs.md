## About

MilkyTracker writes music as Fast Tracker II did: notes in a grid, saved as XM or MOD modules. It
draws its own interface on SDL2.

## Flags

- `-DCMAKE_DISABLE_FIND_PACKAGE_JACK=ON` — otherwise JACK output follows whether pipewire is
  installed.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_LHASA=ON`, `-DCMAKE_REQUIRE_FIND_PACKAGE_ZZIPLIB=ON` — stop when a
  library for packed modules is missing, instead of leaving it out.

## Patches

- `milkytracker-cmake4.patch` — Removes `cmake_policy(SET CMP0004 OLD)`, which CMake 4 refuses; it worked around a bug in SDL2 before 2.0.5.

## Notes

- Without [rtmidi](#port-rtmidi) configure prints `MIDI support disabled` and goes on. Keep it in
  `depends`.
- The install has no icon and no desktop entry. `build.sh` adds both.
