## About

SoundTouch changes the [tempo and pitch]{.idx} of an audio stream in real time. It can change
each independently of the other, so music plays faster at the same pitch or higher at the same
speed, or both together as a playback-rate change.

The package installs `libSoundTouch` and `soundstretch`, a command that applies the same
processing to a WAV file. In KDOS, [tenacity](#port-tenacity) links it for its change-tempo and
change-pitch effects, and [easyeffects](#port-easyeffects) links it too.

## Flags

- `-DBUILD_SHARED_LIBS=ON` — Build `libSoundTouch.so`, a shared library that programs load when
  they start. The project leaves the choice to CMake, whose default is a static archive, a
  library that is copied into each program when it is built.
- `-DINTEGER_SAMPLES=OFF` — Process 32-bit float samples, upstream's default, rather than 16-bit
  integers.
- `-DOPENMP=OFF` — No parallel processing through OpenMP, a compiler feature that spreads a loop
  over several threads. Off is upstream's default. Its README gives the reason: managing the
  threads costs run time, and real-time processing that has the CPU to spare gains nothing from
  it.
- `-DNEON=OFF` — No code path for NEON, the vector instruction set of ARM processors. Upstream's
  default is on, and it is taken only on an ARM processor, so on x86_64 the switch changes
  nothing.
- `-DSOUNDSTRETCH=ON` — Build and install the `soundstretch` command (the default).
- `-DSOUNDTOUCH_DLL=OFF` — Do not build `SoundTouchDLL`, the C wrapper library around the C++ API
  (the default).

## Patches

- `no-fast.patch` — Compiles with `-O3` alone instead of `-O3 -ffast-math`. Fast-math lets the compiler drop NaN and infinity handling and reorder floating-point sums, so the output would differ from the arithmetic the source states.
