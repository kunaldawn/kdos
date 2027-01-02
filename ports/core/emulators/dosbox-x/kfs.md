## About
DOSBox-X emulates a PC for DOS and for Windows 3.x and 9x, and also the NEC PC-98, PCjr and Tandy.
It aims at accurate hardware, not only at games. It uses SDL 2 through
[sdl2-compat](#port-sdl2-compat).

## Flags
- `--enable-sdl2` — By default configure looks for SDL 1 first. `--enable-sdl3` wants a newer SDL 3
  than the [sdl3](#port-sdl3) port.
- `--disable-x11` — Leave out the Xlib keyboard and screen queries.

## Notes
The tag archive has no `configure`, so `build.sh` runs `./autogen.sh`.

A missing optional library drops its feature with at most a warning. Only `depends` keeps them in:
[sdl2-net](#port-sdl2-net), [libpcap](#port-libpcap), [libslirp](#port-libslirp),
[fluidsynth](#port-fluidsynth), [ffmpeg](#port-ffmpeg) and [duktape](#port-duktape) among them.

`build.sh` deletes the `.lng` translations itself, because kpkg removes only message catalogues.

Upstream's desktop entry has a `StartupWMClass` that ends in a space, which matches no window. Keep
KDOS's own.
