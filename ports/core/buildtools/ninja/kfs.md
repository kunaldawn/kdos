## About
Ninja runs the build files that Meson and CMake write. It is among the first ports of
`30_foundation`. The build calls it through the wrapper `script/bin/ninja`, which sets the job
count; see
[The phase environment](../../../../docs/kdos/05-developer/build-system.md#the-phase-environment).

## Flags
- `--bootstrap` — Build it with the compiler and Python alone, without an installed ninja.
- `env -u CFLAGS` — `configure.py` puts `CFLAGS` and `CXXFLAGS` on every C++ line. This keeps
  `-std=gnu11` off it.

## Notes
`configure.py` has no install rule, so `build.sh` copies the program and the shell completions.
