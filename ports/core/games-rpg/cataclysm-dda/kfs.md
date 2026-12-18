## About

[Cataclysm: Dark Days Ahead]{.idx} is a turn-based survival roguelike, the kind of game in which
a dead character stays dead. It is set after a catastrophe, in a procedurally generated world,
one the game builds by rule rather than from a fixed map. The player scavenges, crafts, builds
and fights through an open map that is simulated as they move.

This port is the game's tiles build, `cataclysm-tiles`. It draws through SDL2 with graphical
tilesets and plays sound. It is not the curses build, which plays in a terminal. The port also
installs `zzip`, upstream's tool for compressing and expanding save files.

## Flags

- `WARNINGS` — sets the compiler's warning flags. The recipe sets it to `-Wall -Wextra`, which
  replaces upstream's list. That list starts with `-Werror`, which turns every warning into an
  error, so with it any warning a newer compiler adds would stop the build.
- `RELEASE=1` — asks for an optimised build. The Makefile's default is a debug build.
- `TILES=1` — together with `SOUND=1`, selects the SDL2 tiles build, with music and sound effects
  through [sdl2-mixer](#port-sdl2-mixer). Sound needs the tiles build.
- `LOCALIZE=0` — together with `LANGUAGES=`, builds without gettext, the translation library, and
  compiles no translations. The game is then English only, like the rest of the system.
- `USE_XDG_DIR=1` — keeps saves and settings in the XDG base directories under the user's home
  (`~/.local/share/cataclysm-dda`, `~/.config/cataclysm-dda`) rather than beside the program.
- `DYNAMIC_LINKING=1` — asks for the system libraries to be linked dynamically, that is, loaded
  from their shared files when the game starts. On Linux the Makefile links them dynamically
  whatever this says; the variable changes the link only in a Windows build.
- `BACKTRACE=0` — turns off the crash backtrace, the list of function calls a program prints when
  it crashes. Upstream's default is on, and its Linux backtrace code uses `execinfo.h`, a header
  that musl, the C library KDOS builds with, does not have.
- `PCH=0` — compiles without precompiled headers, header files the compiler parses once and
  saves for reuse. Upstream's Makefile turns them on by default.
- `TESTS=0` — together with `RUNTESTS=0`, neither builds the test program nor runs it.
- `ASTYLE=0` — together with `LINTJSON=0`, skips the source-style check and the JSON format check
  that a `RELEASE=1` build runs first. Neither check changes what is built. The style check runs
  `astyle`, which is not a port. The JSON check compiles upstream's JSON formatter and runs it
  over every data file.

## Patches

- `flatbuffers.patch` — Changes three things in the copy of FlatBuffers in `src/third-party`. First, it defines `FLATBUFFERS_LOCALE_INDEPENDENT` to `0` in `util.h`, so number parsing uses plain `strtod`, `strtoll` and `strtoull` instead of the `_l` variants, which take an explicit C locale; musl declares `strtod_l` and `strtof_l` but not `strtoll_l` or `strtoull_l`. Second, it comments out the include of `cata_error_locale_dependent.h`, a header the Cataclysm project adds to its copy; when the locale-independent functions are off, that header stops the build with `#error` on any platform but Cygwin. Third, it comments out the `count_` assignment in the copy-assignment operator of FlatBuffers' `span`. With the patch, number parsing follows the C library's current locale.
- `pathmax.patch` — Defines `PATH_MAX` as `4096` in the bundled zstd's `common/zstd_internal.h`. No file in this release's `src` or `tools` names `PATH_MAX`, so the definition has no effect on this version's build.
- `make.patch` — In the `install` rules of `Makefile` and `lang/Makefile`, replaces `install --mode=` with `install -m` and `cp -R --no-preserve=ownership` with `cp -R`. The tree's `cp` and `install` are GNU coreutils', which accept both forms, and `cp -R` without `-p` keeps no ownership in the first place, so the patched rules install the same files with the same modes.
- `zzip-ldflags.patch` — Adds `$(LDFLAGS)`, the variable that carries the linker flags, to the link line of `zzip`, which otherwise takes only the compile flags. Without it `zzip` links without the tree's `-z,now`, and the package lint warns that it lacks `BIND_NOW` (see [What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).

## Notes

`build.sh` runs `make` twice: once to build and once as `make install`. Its `mk` function passes
the same variables to both runs, because the Makefile decides what to install from them. An
install run without `TILES=1` and `SOUND=1` would leave out the tilesets and the sound data.

Upstream installs a scalable SVG icon and a desktop entry, the file that puts a program in the
menu. The desktop's icon lookup reads PNGs only (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).
So `build.sh` does three things:

- It removes the SVG.
- It renders a 256-pixel PNG from the SVG with `rsvg-convert` from [librsvg](#port-librsvg).
- It replaces the entry with one that adds `StartupWMClass=cataclysm-tiles`. That value is the
  window's Wayland app id, the name a window reports to the desktop. SDL's default for it is the
  executable's name.
