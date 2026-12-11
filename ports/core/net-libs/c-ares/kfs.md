## About

c-ares is a C library that looks up names in DNS, the system that turns a host name into an
address, without making the program wait. The queries are asynchronous: a program sends lookups
and reads the answers from its own event loop, without a thread blocked in `getaddrinfo`, the C
library's own lookup function. c-ares reads `/etc/resolv.conf` and `/etc/hosts` itself. The
package also installs two small query programs, `adig` and `ahost`.

Three ports in the tree use it:

- [nodejs](#port-nodejs) is built `--shared-cares` against this library in place of the copy in
  Node's own source tree.
- [wireshark](#port-wireshark) uses it to resolve the addresses in a capture to names.
- [aria2](#port-aria2), built `--with-libcares`, resolves the hosts of its downloads with it.

[curl](#port-curl) can use c-ares as its resolver and is not built that way: it uses its threaded
resolver.

## Flags

- `-DCMAKE_C_FLAGS_RELEASE` — set to `"$CFLAGS -DNDEBUG"`, it replaces CMake's Release flags, `-O3
  -DNDEBUG`. Those come after the tree's `CFLAGS` (the compiler options every port is built with)
  on the compile line, and would raise the library to `-O3`, a higher optimisation level. With
  the replacement the library is compiled at the tree's own level with assertions still off. A
  recipe that sets the Release flags keeps `-DNDEBUG` in them, as
  [cmake](../../../../docs/kdos/05-developer/writing-ports.md#cmake)
  in Writing ports says.
- `-DCMAKE_INSTALL_LIBEXECDIR=lib` — the `GNUInstallDirs` location for helper programs, the ones
  other programs run and users do not. c-ares's CMake build installs nothing there, so this
  switch does not change the package.
