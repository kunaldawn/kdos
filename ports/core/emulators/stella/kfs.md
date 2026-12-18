## About

Stella is an emulator for the Atari 2600 Video Computer System: a program that runs that
console's games on a PC. It has a built-in debugger for the 6507, the console's processor, and
for the cartridge's bank switching. The player supplies the cartridge ROMs.

It is an SDL 2 program. SDL is a library that gives a program its window, input and sound; here
[sdl2-compat](#port-sdl2-compat) provides the SDL 2 interface on top of SDL 3. Stella has its own
launcher and menus and uses no toolkit (a library of ready-made buttons and menus).

## Flags

- `--with-sdl-prefix="$SRC_ROOT/sdl-shim"` — Tells configure, the script that prepares the build,
  where to look for `sdl2-config`. configure takes SDL's flags only from that script and has no
  other route, and `sdl2-config` does not exist here. So `build.sh` writes a small one into
  `$SRC_ROOT/sdl-shim` that answers `--cflags`, `--libs` and `--version` from pkg-config, which
  reads sdl2-compat's `Provides: sdl2`.
- `--enable-release` — Builds with every optimisation, for a release. Upstream leaves it off by
  default.
- `--enable-gui` — This switch and `--enable-sound`, `--enable-debugger`, `--enable-joystick`,
  `--enable-cheats`, `--enable-png`, `--enable-zip`, `--enable-windowed` and `--enable-shared` are
  upstream's defaults, named here. They are the built-in interface, sound, the debugger,
  joysticks, cheat codes, PNG snapshots, zipped ROMs, windowed modes and a dynamically linked
  binary.

## Notes

zlib, libpng and SQLite come from the system, and all three are in `depends`. SQLite is the store
for settings and ROM properties. A missing one does not stop configure:

- Without SQLite, it compiles the copy in `src/lib/sqlite` instead.
- Without libpng, it drops PNG snapshots.
- Without zlib, it drops both PNG snapshots and zipped ROMs.

In the last two cases it prints only `disabled`.

PlusROM cartridges reach a high-score server over HTTP from inside the game. On a machine with no
network the cartridge runs and its upload fails. Nothing else in Stella goes online.

Upstream's menu entry is replaced for `StartupWMClass`, the key that ties a window to its menu
entry: SDL's Wayland app_id, the name a window reports to the desktop, is the executable's name,
`stella`.
