## About
Stella emulates the Atari 2600, with a debugger for its processor and cartridges. It uses SDL 2
through [sdl2-compat](#port-sdl2-compat). You supply the cartridge ROMs.

## Flags
- `--with-sdl-prefix="$SRC_ROOT/sdl-shim"` — Where configure finds `sdl2-config`. The tree has none,
  so `build.sh` writes a stand-in there that asks `pkg-config`.
- `--enable-release` — Build with every optimisation, which is off by default.

## Notes
A missing zlib, libpng or SQLite does not stop configure. Without SQLite it compiles its own copy,
and without the others it drops PNG snapshots and zipped ROMs. Keep all three in `depends`.
