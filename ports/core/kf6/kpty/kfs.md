## About

KPty runs a program on a pseudo-terminal. [konsole](#port-konsole) runs its shells through it,
[kdesu](#port-kdesu) talks to `sudo`, and [ark](#port-ark) drives interactive archivers.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_UTEMPTER=ON` — libutempter is not a port. Without it, and on musl,
  a terminal tab does not appear in `who`.
