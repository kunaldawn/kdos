# libstdc++

[libstdc++]{.idx} is the C++ standard library, and part of GCC. The cross GCC was built without it
because there was no C library yet. With musl in place it can be built, and then the cross compiler
can compile C++ programs, the native GCC among them.

**Source:** the [gcc](#port-gcc) port\
**Installs into:** `build/fs/usr/lib`, and its headers into `build/cross`\
**Approximate build time:** 1.4 SBU

## Installation of libstdc++

Run the configure script in `libstdc++-v3/`, not GCC's top one, so that only the library is built:

<!-- kfs:include script/phases/10_bootstrap/030_libstdc++.sh lines=24-43 pin=e988f112532c -->

`make install` also builds what it installs, so there is no separate `make`.

### The meaning of the configure options

`--host`, `--build`, `--prefix`, `--disable-nls`
: A cross build, as in [every step](intro.md#the-shape-of-a-step).

`--disable-multilib`
: Build for 64-bit x86 alone.

`--disable-libstdcxx-pch`
: Build no precompiled headers. They are large and only make compiling faster.

`--with-gxx-include-dir=/../cross/$KDOS_TARGET/include/c++/$GCC_VER`
: Put the C++ headers where the cross `g++` looks for them. After `DESTDIR` the path is
  `build/cross/x86_64-kdos-linux-musl/include/c++/<version>`, outside the root. The root gets its own
  copy from the [native GCC](100-gcc.md).

### Removing the libtool archives

The `rm` deletes four `.la` files. They record paths of this build, and libtool would copy those into
every library linked later. No package would ever own them (see
[What the bootstrap leaves behind](intro.md#what-the-bootstrap-leaves-behind)).

The command names `/usr/lib64` because this GCC installs there. In `build/fs` that is a link to `lib`.

## Contents of libstdc++

**Installed libraries:** [`libstdc++.so`]{.idx} and [`libstdc++.a`]{.idx}, the C++ standard library;
[`libsupc++.a`]{.idx}, its language support alone; [`libstdc++exp.a`]{.idx} and
[`libstdc++fs.a`]{.idx}, the experimental and filesystem parts

**Installed headers:** `build/cross/x86_64-kdos-linux-musl/include/c++/<version>`

## Built again later

libstdc++ has no port of its own. The [native GCC](100-gcc.md) builds it again for the root, and so does
the [gcc](#port-gcc) port in `20_selfhost`, whose package takes over the files installed here. The
port's copy also accepts every locale name musl accepts; this one accepts only `C` and `POSIX`.

## See also

- [Cross GCC, pass 1](../02-cross/gcc.md): the compiler built without this library

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 11.* Previous: [10. musl libc](020-musl-libc.md) · [Contents](../README.md) · Next: [12. Ncurses](040-ncurses.md)
