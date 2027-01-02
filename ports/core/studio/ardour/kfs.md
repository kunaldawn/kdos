## About

Ardour records, edits and mixes music on many tracks, with audio, MIDI and LV2 plugins. Its toolkit
is its own fork of GTK 2, which knows only X11, so it runs under Xwayland.

## Flags

- `--optimize` — otherwise waf makes a debug build and empties the tree's compiler flags.
- `--freedesktop` — build the MIME type and the desktop files.
- `--no-phone-home` — do not contact ardour.org at the start.
- `--with-backends=jack,alsa,pulseaudio,dummy` — PipeWire serves the first three.
- `--cxx17` — GCC's default, C++20, gives `u8"…"` a type that the sources do not accept; see
  [`u8` literals under C++20](../../../../docs/kdos/05-developer/build-troubleshooting.md#u8-literals-under-c20).
- `--noconfirm` — ask nothing.

## Patches

- `musl.patch` — Uses glibc's `nftw()` extensions in the file chooser only where `FTW_ACTIONRETVAL` exists; musl has none.

## Notes

- Keep `--no-execstack`. waf otherwise asks for an executable stack, which the package lint refuses.
- configure stops without `itstool`, which comes from `30_foundation` and is not in `depends`.
- `StartupWMClass` is `Ardour-<version>`, after the executable. The major version is in the file
  names (`ardour9`), so a new major version changes `build.sh`.
