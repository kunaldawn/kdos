## About

sdl2-compat provides SDL 2 for the programs that were written for it. It installs:

- the SDL 2 library, `libSDL2-2.0.so.0`;
- SDL 2's headers;
- `SDL2Config.cmake`, for `find_package(SDL2)`;
- `sdl2-compat.pc`, whose `Provides: sdl2` is how pkgconf answers a lookup for `sdl2`.

The library is a thin layer that answers every SDL 2 call through [sdl3](#port-sdl3). It loads
`libSDL3.so.0` at run time, so an SDL 2 program gets SDL 3's drivers: the Wayland video driver,
PipeWire audio and the controller support.

Every SDL 2 port in KDOS links this SDL 2. It is also the base of the SDL 2 satellites
([sdl2-image](#port-sdl2-image), [sdl2-ttf](#port-sdl2-ttf), [sdl2-mixer](#port-sdl2-mixer)) and of
[sdl12-compat](#port-sdl12-compat), which serves SDL 1.2 programs through it.

## Flags

- `-DSDL2COMPAT_TESTS=OFF` — Builds none of the SDL 2 test programs. Upstream builds them by
  default when sdl2-compat is the top-level project.
- `-DSDL2COMPAT_STATIC=OFF` — Builds no static `libSDL2.a` link library. This is upstream's
  default, named here.
- `-DSDL2COMPAT_X11=OFF` — Builds without libX11. That leaves out three things:
  `SDL_VIDEO_DRIVER_X11` in the installed configuration header, the X11 event hook behind SDL 2's
  `SDL_SYSWMEVENT`, and the per-program workarounds that send named programs to SDL's X11 driver.
  Upstream's default is on, with `find_package(X11 REQUIRED)`. The flag goes with
  [sdl3](#port-sdl3)'s `-DSDL_X11=OFF`. With SDL 3 built without X11 the hooks could never be
  filled, and a program that tests the define would take an X11 path that cannot run. The two flags
  therefore go on together or not at all.

## Notes

`build.sh` deletes `/usr/bin/sdl2-config`, a script that prints the compiler flags for SDL 2 with
an install prefix written into it. With no `sdl2-config`, a consumer that pkg-config cannot answer
fails at configure instead of taking the prefix the script hardcodes.

Some ports have a build that runs `sdl2-config` itself. Such a port either gives the build a shim
script that runs `pkg-config sdl2` (`grafx2` and `stella` do), or passes the flags from pkgconf as
make variables (`neverball`).
