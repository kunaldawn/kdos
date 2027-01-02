## About

Pencil2D makes hand-drawn 2D animation, with bitmap and vector layers, onion skinning and a sound
track.

## Flags

- `QMAKE_CFLAGS+="$CFLAGS"` — qmake reads no flags from the environment; the C++ and link flags are
  passed the same way.

## Patches

- `no-palette-mime-glob.patch` — Removes a MIME type that claims every `*.xml` file.

## Notes

Movie and GIF import and export run the `ffmpeg` program, so [ffmpeg](#port-ffmpeg) is a run-time
dependency the build does not check.
