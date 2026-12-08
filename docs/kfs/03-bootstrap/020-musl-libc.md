# musl libc

[musl]{.idx} is KDOS's C library. A C library is the code almost every program links to reach the
kernel: opening files, allocating memory, starting processes. musl puts all of it in one file,
`libc.so`:

- the standard C functions;
- the POSIX interfaces, the standard set of operating-system functions that Unix-like systems
  share;
- the thread library;
- the [dynamic linker]{.idx}, the program that loads the shared libraries a program needs when it
  starts.

With musl in `build/fs`, the root being built, the cross compiler can link a complete program for
the first time, and every later step depends on that.

This page shows the commands of `script/phases/10_bootstrap/020_musl_libc.sh`, explains its
switches, and lists what it installs.

**Source:** the archive of the [musl](#port-musl) port\
**Installs into:** `build/fs/usr` and the dynamic linker's link in `build/fs/lib`\
**Approximate build time:** 0.1 [SBU](../17-appendices/glossary.md#sbu)

## Installation of musl

The step unpacks the musl source, configures it, compiles it, and installs it into the root being
built:

<!-- kfs:include script/phases/10_bootstrap/020_musl_libc.sh lines=23-31 pin=b9246aeec644 -->

musl's `configure` is its own short script, not autoconf, and takes its options in its own way.
Autoconf is the GNU tool that generates the `configure` script of many other packages.

### The meaning of the configure options

`CROSS_COMPILE=$KDOS_TARGET-`
: The prefix of the tools to build with. musl runs `x86_64-kdos-linux-musl-gcc`,
  `x86_64-kdos-linux-musl-ar` and `x86_64-kdos-linux-musl-ranlib`. These are the
  [cross toolchain](../17-appendices/glossary.md#cross-toolchain) of
  [Part II](../02-cross/intro.md). musl has no `--host`; this variable is how it is cross-compiled.

`--prefix=/usr`
: Install the library in `/usr/lib` and its headers in `/usr/include`.

`--syslibdir=/lib`
: Where the dynamic linker goes. Its path is `/lib/ld-musl-x86_64.so.1`. That path is written
  into every dynamically linked program as its interpreter, the program the kernel starts first
  to load the rest. The path must stay where it is, because a program built against it cannot
  start if the file is somewhere else. `/lib` is musl's default, so this option states it. On
  KDOS `/lib` is a link to `/usr/lib` (see [The file system](000-file-system.md#merged-usr)), and
  the dynamic linker is a link to `libc.so` itself.

The compiler flags come from the environment. `CFLAGS` there is `-O2 -pipe -std=gnu99`, set in
`script/env/host.env`, and it reaches musl's configure. Two things follow:

- The flags name an optimisation level, so musl uses them as they are and compiles none of its
  components at `-O3`.
- The flags come after musl's own on every compile line, so `-std=gnu99` replaces the `-std=c99`
  musl asks for.

The musl [port](../17-appendices/glossary.md#port), which builds musl a second time as a package,
differs here; see [Built again later](#built-again-later) below.

`make DESTDIR=$SYSROOT install` puts the files under `build/fs`, while the paths compiled into the
library stay `/usr` and `/lib`.

## Contents of musl

**Installed libraries:**

- [`libc.so`]{.idx}, which is also the dynamic linker, and [`libc.a`]{.idx}, both in `/usr/lib`.
- [`ld-musl-x86_64.so.1`]{.idx} in `/lib`, a link to `libc.so`.
- [`libcrypt.a`]{.idx}, [`libdl.a`]{.idx}, [`libm.a`]{.idx}, [`libpthread.a`]{.idx},
  [`libresolv.a`]{.idx}, [`librt.a`]{.idx}, [`libutil.a`]{.idx} and [`libxnet.a`]{.idx}, as empty
  archives. musl puts all of its functions in `libc`. The empty archives are there so that a link
  line naming `-lm` or `-lpthread` still succeeds.

**Installed start files:** [`crt1.o`]{.idx}, `Scrt1.o`, [`rcrt1.o`]{.idx}, [`crti.o`]{.idx} and
[`crtn.o`]{.idx} in `/usr/lib`. They hold the code the linker places around `main`. Which of the
first three a program gets depends on how it is linked:

- `crt1.o` for a program that is not position-independent;
- `Scrt1.o` for a [PIE]{.idx}, a position-independent executable, which can be loaded at any
  address in memory;
- `rcrt1.o` for a static PIE.

**Installed headers:** the C library's headers in `/usr/include`, beside the kernel's.

## Built again later

This build is a first copy, made with the cross compiler. The [musl](#port-musl) port, in
`20_selfhost`, rebuilds musl inside the [chroot](../17-appendices/glossary.md#chroot) with the
bootstrap's native compiler. [kpkg](../17-appendices/glossary.md#kpkg), the KDOS package manager,
adopts the files this step installed:
the port installs over them, and they become files the musl package owns (see
[Adopting: kpkgadd](../04-chroot/kpkg-install.md#adopting-kpkgadd)).

`30_foundation` lists musl as well. It builds musl again only when the port's recipe has changed
since `20_selfhost` installed it.

The port's build differs in four ways:

- It applies `tz-reload.patch`. With the patch, a program that calls `tzset()` re-reads
  `/etc/localtime`, or the file `TZ` names, when that file has been replaced since it was loaded,
  so the program picks up a new zone. A program that only converts times, or whose `TZ` is a zone
  name or a POSIX rule, keeps the zone it loaded. This step builds musl without the patch.
- It gives no `CROSS_COMPILE` and no `--syslibdir`. It builds natively, and the dynamic linker's
  place is the same default.
- It passes `--enable-optimize`, so musl compiles its internal code, `malloc` and its string
  functions at `-O3`. The plain configure above does not.
- It installs `/usr/sbin/ldconfig`, a script that does nothing and exits 0. musl's dynamic linker
  keeps no cache to rebuild. The script is there to answer the makefiles and install scripts that
  run `ldconfig` after installing a library.

## See also

- [Part III](intro.md): the bootstrap
- [Linux API headers](010-linux-headers.md): the headers musl is compiled against
- [libstdc++](030-libstdcxx.md): the next library, built on this one
- [How KDOS differs](../../kdos/01-philosophy/how-kdos-differs.md): what building on musl means for the system

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 10.* Previous: [9. Linux API headers](010-linux-headers.md) · [Contents](../README.md) · Next: [11. libstdc++](030-libstdcxx.md)
