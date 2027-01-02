## About

Furnace writes music for the sound chips of old consoles, computers and arcade machines, and
emulates each of them. It draws its own interface on SDL2.

## Flags

- `-DSYSTEM_SDL2=ON`, and the other `SYSTEM_` ones — link the ports, not the copies under `extern/`.
- `-DWITH_JACK=OFF` — otherwise on whenever pipewire's JACK library is installed.
- `-DUSE_BACKWARD=OFF` — needs `<execinfo.h>`, which musl does not have.
- `-DWITH_LOCALE=OFF`, `-DUSE_MOMO=OFF` — no translations.
- `-DWITH_DEMOS=OFF` — upstream says the demo songs are not under the GPL.

## Notes

- The tag archive has empty submodule directories. `adpcm` is not a port, so it is the second
  source, and `build.sh` copies it into `extern/adpcm/`. On a bump, take the commit upstream names.
- The source names the bundled RtMidi header by its path. Without the patch, `SYSTEM_RTMIDI` swaps
  only the library.
- `StartupWMClass` is `org.tildearrow.furnace`, which the program sets itself.
