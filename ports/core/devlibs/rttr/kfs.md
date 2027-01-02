## About

RTTR is a run-time reflection library for C++: a program registers its classes, then finds and uses
them by name. No port depends on it.

## Flags

- `-DBUILD_INSTALLER=ON` — Turns on every install rule. Without it `ninja install` installs nothing.
- `-DBUILD_WITH_STATIC_RUNTIME_LIBS=OFF` — Builds no second library with `libstdc++` linked in.
- `-DBUILD_BENCHMARKS=OFF` — Builds no benchmarks.
- `-DBUILD_PACKAGE=OFF` — Makes no CPack archives.

## Patches

- `permission.patch` — Installs the public headers readable by everyone, and not by their owner alone.

## Notes

The patch covers the headers only. Upstream installs the licence and the README readable by their
owner alone too, and the `chmod` in `build.sh` corrects those.
