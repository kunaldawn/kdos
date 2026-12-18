## About

[Yamagi Quake II]{.idx} is an engine for Quake II, a first-person shooter. The engine is the
program that runs the game; the levels, graphics and sounds are separate game data. This engine
keeps the original game's look and play while running on current systems. It can draw with
OpenGL 1.4, OpenGL 3.2 or OpenGL ES 3, or with a software renderer.

The port installs two programs: the client `quake2`, which you play in, and the dedicated server
`q2ded`.

The game data is not free and is not shipped. You copy `baseq2/pak0.pak` and the rest of your own
Quake II into `/usr/share/games/quake2/baseq2`. The comment in the desktop entry names that
directory.

## Flags

- `-D_LARGEFILE64_SOURCE` — appended to `CFLAGS`, the options given to the C compiler. The
  engine's copy of minizip, in `src/common/unzip`, calls `fopen64`, `ftello64` and `fseeko64` on
  every platform but macOS and Haiku. musl, the C library KDOS uses, declares those names only
  when `_LARGEFILE64_SOURCE` is defined.
- `WITH_SDL3=yes` — with `WITH_OPENAL=yes`: build on [sdl3](#port-sdl3), and include the OpenAL
  sound backend. The engine loads the OpenAL library from [openal-soft](#port-openal-soft) while
  it runs, and its `al_driver` setting names that library. Both are upstream's defaults; the
  recipe names them.
- `WITH_CURL=yes` — download over HTTP the files a server's game needs, through cURL. The engine
  loads cURL while it runs too, so [curl](#port-curl) is in `depends`. This is upstream's default;
  the recipe names it.
- `WITH_EXECINFO=no` — no crash backtrace. A backtrace is the list of function calls that were in
  progress when a program crashed. Upstream's default is `yes`, and that code uses `execinfo.h`,
  which musl does not have.
- `WITH_RPATH=no` — no `$ORIGIN/lib` run path. A run path is a list of directories, stored in a
  program, that are searched for its libraries before the system's standard library directories.
  Upstream sets this one by default so that libraries placed in a `lib` directory beside the
  program, such as a patched SDL, are loaded first.
- `WITH_XDG=yes` — keep the user's configuration and saves under the XDG base directories, the
  standard places in a home directory for such files. This is upstream's default; the recipe
  names it.
- `WITH_SYSTEMWIDE=yes` — with `WITH_SYSTEMDIR=/usr/share/games/quake2`: also search a
  system-wide directory for game data and `game.so`, and compile that directory's path into the
  engine. Upstream's default is no system-wide directory at all. `/usr/share/games/quake2` is the
  directory the engine falls back to when `SYSTEMWIDE` is on and no `SYSTEMDIR` is given, so
  `WITH_SYSTEMDIR` names it.

## Notes

The Makefile has no install target, so `build.sh` installs the files by hand. Where they go
follows from how the engine finds them:

- The engine loads its renderer libraries (`ref_gl1.so`, `ref_gl3.so`, `ref_gles3.so`,
  `ref_soft.so`) from the directory its executable is in and from nowhere else.
- It finds `baseq2/game.so` through the same search path as the game data, and that path includes
  the executable's directory.

So the whole `release/` tree is kept together in `/usr/lib/yamagi-quake2`. The engine finds that
directory by reading `/proc/self/exe`, which names the real file rather than the path it was
started by. That lets `/usr/bin` hold plain symbolic links to `quake2` and `q2ded`. Upstream's
`yq2.cfg` goes into the system-wide `baseq2`.

The window's Wayland app id, the name a window gives the desktop to identify its program, is the
executable's name, `quake2`. The desktop entry's `StartupWMClass` names the same.

The entry is `NoDisplay=true`, so the game is not in the application menu. The reason is that
without the data the engine exits on `Couldn't load pics/colormap.pcx` and opens no window and no
dialog, which from a menu would look like nothing happening. Once the data is in place, you start
the game by running `quake2`.
