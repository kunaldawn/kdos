# musl libc

[musl]{.idx} is KDOS's C library. One file, `libc.so`, holds the C and POSIX functions, the thread
library and the [dynamic linker]{.idx}. With it in `build/fs`, the cross compiler can link a complete
program for the first time.

**Source:** the [musl](#port-musl) port\
**Approximate build time:** 0.1 SBU

## Installation of musl

Configure, compile and install musl:

<!-- kfs:include script/phases/10_bootstrap/020_musl_libc.sh lines=23-31 pin=b9246aeec644 -->

### The meaning of the configure options

musl's `configure` is a short script of its own, not autoconf's, so its options differ.

`CROSS_COMPILE=$KDOS_TARGET-`
: The prefix of the tools to build with. musl has no `--host`; this is how it is cross-compiled.

`--prefix=/usr`
: Install the library in `/usr/lib` and its headers in `/usr/include`.

`--syslibdir=/lib`
: Put the dynamic linker at `/lib/ld-musl-x86_64.so.1`. Every program records that path, and none
  starts if the file is not there. `/lib` is a [link to `/usr/lib`](000-file-system.md#merged-usr).

## Contents of musl

**Installed libraries:** [`libc.so`]{.idx} and [`libc.a`]{.idx} in `/usr/lib`;
[`ld-musl-x86_64.so.1`]{.idx}, a link to `libc.so`; and [`libcrypt.a`]{.idx}, [`libdl.a`]{.idx},
[`libm.a`]{.idx}, [`libpthread.a`]{.idx}, [`libresolv.a`]{.idx}, [`librt.a`]{.idx},
[`libutil.a`]{.idx} and [`libxnet.a`]{.idx}. These eight are empty: every function is in `libc`, and
the files only let a link line with `-lm` or `-lpthread` succeed.

**Installed start files**, in `/usr/lib`: [`crt1.o`]{.idx}, `Scrt1.o` (for a [PIE]{.idx}),
[`rcrt1.o`]{.idx} (for a static PIE), [`crti.o`]{.idx} and [`crtn.o`]{.idx}

**Installed headers:** the C library's, in `/usr/include`

## Built again later

The [musl](#port-musl) port, in `20_selfhost`, rebuilds musl inside the chroot, and its package takes
over these files. The port differs in three ways:

- `tz-reload.patch` lets a program that calls `tzset()` notice a changed time zone.
- `--enable-optimize` compiles `malloc` and the string functions at `-O3`.
- It installs `/usr/sbin/ldconfig`, a script that does nothing and succeeds. musl keeps no library
  cache, but many install scripts call `ldconfig`.

## See also

- [Linux API headers](010-linux-headers.md): the headers musl is compiled against
- [How KDOS differs](../../kdos/01-philosophy/how-kdos-differs.md#the-c-library): what musl means for the system

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 10.* Previous: [9. Linux API headers](010-linux-headers.md) · [Contents](../README.md) · Next: [11. libstdc++](030-libstdcxx.md)
