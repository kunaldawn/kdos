## About

[MLT]{.idx} renders a video editor's timeline. [kdenlive](#port-kdenlive), [shotcut](#port-shotcut)
and [krita](#port-krita) link it, and `melt` plays or renders a project from the command line. Most
of it is modules under `/usr/lib/mlt-7`, each around one library.

## Flags

- `-DCMAKE_DISABLE_FIND_PACKAGE_JACK=ON` — no JACK module; pipewire's JACK library is installed but
  is not in `depends`.
- `-DCLANG_FORMAT=OFF` — its target wants `clang-format` 14 exactly.
- `-DMOD_DECKLINK=OFF` — Blackmagic's driver library is not a port.
- `-DMOD_GLAXNIMATE_QT6=ON` — plays Glaxnimate and Lottie animations; off by default.
- `-DMOD_SPATIALAUDIO=ON` — ambisonic audio through [libspatialaudio](#port-libspatialaudio); off by
  default.
- `-DMOD_OPENCV=OFF` — no motion tracking, because [opencv](#port-opencv) would make Kdenlive too
  large for the installation medium.

## Patches

- `melt-include-missing-system-headers.patch` — Includes `<sys/time.h>` and `<sys/select.h>` in `src/melt/io.c`, which uses `select()`.
- `mlt-man-link-destdir.patch` — Makes the link for `melt.1` inside `$DESTDIR`, not in the live `/usr/share/man/man1`.

## Notes

- `-DGPL=ON` must stay. Without it the Qt, rubberband, vid.stab and other modules are turned off,
  and LADSPA hosting stops configure.
- Without `rtaudio.pc` or [libebur128](#port-libebur128), upstream silently compiles its own copy.
- The libplacebo module is built only because [ffmpeg](#port-ffmpeg) depends on libplacebo. If that
  ends, the module goes silently.
