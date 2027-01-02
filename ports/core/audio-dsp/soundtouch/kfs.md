## About

SoundTouch changes the [tempo and pitch]{.idx} of an audio stream, each without the other.
[tenacity](#port-tenacity) uses it for its change-tempo and change-pitch effects, and
[easyeffects](#port-easyeffects) links it. The `soundstretch` command does the same to a WAV file.

## Patches

- `no-fast.patch` — Compiles with `-O3` instead of `-O3 -ffast-math`, which would change the results of the floating-point arithmetic.
