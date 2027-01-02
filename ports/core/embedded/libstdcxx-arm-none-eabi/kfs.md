## About

The C++ standard library for bare-metal ARM, the second build of
[gcc-arm-none-eabi](#port-gcc-arm-none-eabi)'s source, made once [picolibc](#port-picolibc-arm-none-eabi) exists. [picotool](#port-picotool) needs it.

## Flags

- `--enable-multilib`, `--with-multilib-list=rmprofile` — the same as the compiler's, or the libraries land where it does not look.
- `--with-native-system-header-dir=/include` — where picolibc's headers are; without it the build stops at `fixincludes`.
- `--with-picolibc`, `--without-newlib` — configure tests for newlib first, and `--with-newlib` would win.
- `--with-headers=no` — takes `<stdio.h>` out of configure's tests.
- `--enable-hosted-libstdcxx` — the whole library; the switches above default to the freestanding part.
- `--disable-libstdcxx-verbose` — keeps the demangler and stdio out of each firmware that can throw.
- `CXXFLAGS_FOR_TARGET` — `-Os` and one section per function, and none of the host's flags.

## Patches

- `picolibc-long-double-math.patch` — defines `HAVE_ACOSL` and the other `long double` functions for picolibc; without them the C++23 `std` module does not compile.

## Notes

- make ignores a failed `std` module and would ship a `libstdc++.modules.json` for nothing.
  `build.sh` looks for that line in the log and stops.
- Install from `arm-none-eabi/libstdc++-v3`. The top-level target also installs `libgcc`, which the
  compiler's package owns.
- Bump it together with the compiler: the two share the archive and the `group`.
