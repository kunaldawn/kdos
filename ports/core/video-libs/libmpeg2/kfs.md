## About
Decodes the video of DVDs and older television broadcasts.
[gst-plugins-ugly](#port-gst-plugins-ugly), [VLC](#port-vlc), [ScummVM](#port-scummvm) and
[Amiberry](#port-amiberry) use it.

## Flags
- `--without-x` — No X11 output in `mpeg2dec`, which here writes only to files.
- `--disable-sdl` — Otherwise it is built whenever [sdl12-compat](#port-sdl12-compat) is installed.

## Patches
- `gcc-15.patch` — Gives the bundled `getenv` and `getopt` declarations their arguments. GCC 15 compiles C23, where empty brackets mean no arguments.
