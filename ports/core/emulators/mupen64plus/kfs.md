## About
Mupen64Plus is a Nintendo 64 emulator: a core, a console program and the plugins that the core
loads. It has no ROM browser, so its desktop entry only opens ROM files.

## Flags
- `CC="gcc -std=gnu11"` — Put the C standard in the compiler's name, because two plugins add
  `CFLAGS` to their C++ lines.
- `PLUGINDIR=/usr/lib/mupen64plus`, `SHAREDIR=/usr/share/mupen64plus` — Compiled in, so every
  component gets the same values.
- `SDL_CFLAGS`, `SDL_LDLIBS` — The makefiles otherwise ask `sdl2-config`, which
  [sdl2-compat](#port-sdl2-compat) removes.
- `MINIZIP_CFLAGS`, `MINIZIP_LDLIBS` — The core includes `<unzip.h>`, and minizip's pkg-config file
  names the directory above it.
- `PIE=1` — By default the makefile decides from the compiler's output.
- `LDCONFIG=true` — Run no `ldconfig` on the staging tree.

## Patches
- `fix-null-usage.patch` — Replaces a cast of `NULL` to an integer in Glide64mk2, which does not
  compile as C++ with musl.

## Notes
Glide64mk2 links `-lGL`, and every other component `-lOpenGL`. It calls extension functions that
`libOpenGL` does not export, and musl resolves every symbol at load, so the plugin would not load at
all.

Export `CFLAGS`; on the `make` line it would replace every `CFLAGS +=` in the makefiles.

A missing libsamplerate or speexdsp drops its resampler with only a warning. Keep both in `depends`.
