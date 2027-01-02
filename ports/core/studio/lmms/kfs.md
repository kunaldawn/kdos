## About

LMMS makes music from patterns: a song editor, a beat editor, a piano roll and a mixer, with
built-in synthesisers, a sampler and LADSPA effects. It is built against Qt 5.

## Flags

- `-DCMAKE_CXX_FLAGS` — adds Cairo's include path, which the headers of [fltk](#port-fltk) need; see
  [FLTK's headers needing Cairo's](../../../../docs/kdos/05-developer/build-troubleshooting.md#fltks-headers-needing-cairos).
- `-DFORCE_VERSION=$version` — otherwise git is asked.
- `-DWANT_QT5=ON` — the default is Qt 4.
- `-DWANT_WEAKJACK=OFF` — link pipewire's JACK library.
- `-DWANT_CARLA=OFF`, `-DWANT_SNDIO=OFF` — not ports.
- `-DWANT_VST=OFF` — needs Wine.

## Patches

- `fix-cmake-policy.patch` — Sets policies `CMP0026` and `CMP0050` to `NEW`, because CMake 4 refuses `OLD`, and reads one target's path through `$<TARGET_FILE:bin2res>` as that requires.

## Notes

- `-DBASHCOMP_PKG_PATH` must start with `$PKG`. The install writes there without `DESTDIR`, so a
  plain path would change the live tree.
- A `WANT_` switch whose library is missing is dropped with a status line only. `build.sh` checks
  `lmmsconfig.h` after configure and two plugins after the install; add a check with each new
  switch.
