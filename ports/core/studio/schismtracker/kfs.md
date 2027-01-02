## About

Schism Tracker writes music as Impulse Tracker did, in its text-mode interface, and plays IT, S3M,
XM and MOD files. It draws the interface on [SDL3](#port-sdl3).

## Flags

- `--with-sdl3`, `--without-sdl2`, `--without-sdl12` — one video and audio path; the tree's older
  SDLs run on SDL3 anyway.
- `--enable-sdl3-linking`, and the other `-linking` ones — link the library instead of loading it at
  run time, so that the package's dependencies are visible.
- `--without-gstreamer` — libavformat already reads those formats.
- `--without-jack` — no JACK output.

## Patches

- `version.patch` — Takes the version from `$SCHISM_VERSION` when it is set; without git it would be the time of the build.

## Notes

- The tag archive has no `configure`. `autoreconf -fi` writes it and reads the version at that
  moment, so set `SCHISM_VERSION` on that line.
- `build.sh` replaces upstream's desktop entry and icons, whose name is not the window's app id,
  `schismtracker`.
