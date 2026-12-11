## About

fortify-headers is a set of C header files that stop a buffer overflow before it writes anything.
A buffer overflow is a program writing more data into a piece of memory than it has room for. The
technique is called [_FORTIFY_SOURCE]{.idx}, and this implementation of it needs no help from the
C library. glibc carries its own; musl, the C library KDOS uses, has none.

These headers sit in front of musl's. Each one, such as `string.h`, works in two steps:

1. It includes musl's header of the same name with `#include_next`.
2. It wraps the functions it checks (`memcpy`, `strcpy`, `read`, `snprintf` and the rest) in
   inline versions. Each wrapper compares the length against the size of the destination the
   compiler can see.

A call that would overrun such an object runs a trap instruction, and the program dies with
`SIGILL` instead of writing past the end.

KDOS turns it on for every port: from `20_selfhost` on, `script/env/chroot.env` compiles with
`-D_FORTIFY_SOURCE=2 -isystem /usr/include/fortify`. That is why this port is the first one
`20_selfhost` installs, ahead even of musl. A port compiled before the headers exist is compiled
unchecked. What the checks cover, what they cost, and which builds escape them is in
[The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags).

The port compiles nothing. `build.sh` applies the two patches and copies `include/*.h` and
`include/sys/*.h` into `/usr/include/fortify`, the same files upstream's `make install` would put
under its own prefix.

## Patches

- `late-feature-macro.patch` — adds a plain prototype in front of each wrapper whose function a feature-test macro gates: `realpath` in `stdlib.h`, `mempcpy`, `strlcat` and `strlcpy` in `string.h`, `getdomainname` and `swab` in `unistd.h`. A feature-test macro, such as `_GNU_SOURCE`, is a name a source file defines to ask the C library's headers to declare extra functions. With the prototype, the wrapper never defines a function that musl's header, read under different feature macros, left undeclared. A source that defines `_GNU_SOURCE` after its first system header then still compiles.
- `lto-no-always-inline.patch` — drops `__always_inline__` from the GCC definition of `_FORTIFY_INLINE`, the attribute set every wrapper is declared with, and keeps `__gnu_inline__` and `__artificial__`; the clang definitions are untouched. The attribute causes a link failure in one case: a program takes the address of a fortified function, and link-time optimisation later turns that into a direct call. GCC cannot inline an `always_inline` body there and stops the link. Without the attribute that one call goes to musl's function unchecked, and every direct call in an optimised build is still inlined and checked. The case and the example, libstdc++'s `std::to_string` passing `vsnprintf`, are in [The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags).

## Notes

The checks work only in optimised code, because they read object sizes that the optimiser works
out. A makefile that replaces `CFLAGS` with a line of its own drops
`-isystem /usr/include/fortify` with it. Such a port builds unchecked, and no error says so.

The programs `10_bootstrap` compiles are built before this port is installed and carry no
fortification. Later phases replace most of them with their ports. `kpkg`, which no port builds,
stays the copy `10_bootstrap` compiled.
