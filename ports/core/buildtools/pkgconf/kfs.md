## About
pkgconf is the tree's [pkg-config]{.idx}: it reads the `.pc` files of libraries and prints the flags
to build against them. Every build system calls it, so it is in the opening run of `30_foundation`.
[muon](#port-muon) builds it.

## Flags
- `-Ddefault_library=both` — Build `libpkgconf` as a static archive too.
- `-Dwith-pkg-config-dir` — Search `/usr/lib/pkgconfig` and `/usr/share/pkgconfig`, whatever library
  directory muon picks.
- `-Dwith-system-libdir` — Print no `-L` for `/lib` or `/usr/lib`, which are one directory. The
  default is the second alone.
- `-Dwith-system-includedir` — Print no `-I` for `/usr/include`.

## Notes
Upstream installs no `pkg-config`, the name every build calls. Keep the two `ln` lines.
