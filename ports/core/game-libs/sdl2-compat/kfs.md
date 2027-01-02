## About

sdl2-compat is the SDL 2 of every SDL 2 program in KDOS: the library, the headers and the CMake and
pkg-config files. It answers each call through [sdl3](#port-sdl3), which it opens at run time, so
those programs get SDL 3's Wayland, PipeWire and controller drivers.

## Flags

- `-DSDL2COMPAT_TESTS=OFF` — Builds no test programs.
- `-DSDL2COMPAT_X11=OFF` — Goes with `-DSDL_X11=OFF` in [sdl3](#port-sdl3): turn both on together or
  neither. With this one alone, a program takes an X11 path that cannot run.

## Notes

`build.sh` deletes `sdl2-config`, which prints a prefix written into it. A port whose build runs it
gives the build a shim that calls `pkg-config sdl2`, as `grafx2` and `stella` do, or passes the
flags as make variables, as `neverball` does.
