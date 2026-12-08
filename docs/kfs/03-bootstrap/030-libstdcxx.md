# libstdc++

[libstdc++]{.idx} is the C++ standard library that comes with GCC, the GNU Compiler Collection. A
program written in C++ needs it both when it is compiled, for the standard headers, and when it is
linked, for the library itself. The bootstrap has C++ programs to build, the native GCC among them,
and this step is what lets them be compiled and linked.

The [cross toolchain](../17-appendices/glossary.md#cross-toolchain) does not have the library yet.
The cross GCC of [Part II](../02-cross/gcc.md) was built without it, because libstdc++ needs a C
library and there was none at the time. The previous step put musl, the C library KDOS uses, in
`build/fs`. This step can therefore build libstdc++, and it builds it from the same GCC source.

This page shows the commands of `script/phases/10_bootstrap/030_libstdc++.sh` and explains each
switch, including the one that puts the library's headers outside the root. The root is `build/fs`,
the directory tree that becomes the KDOS system.

**Source:** the archive of the [gcc](#port-gcc) port\
**Installs into:** `build/fs/usr/lib`, and its headers into `build/cross`\
**Approximate build time:** 1.4 SBU

The build time is in [SBU](../17-appendices/glossary.md#sbu), the standard build unit this book
uses for every build time.

## Installation of libstdc++

<!-- kfs:include script/phases/10_bootstrap/030_libstdc++.sh lines=24-43 pin=e988f112532c -->

The commands do four things:

1. `extract_port_source` unpacks the source archive of the [`gcc`]{.idx} port, and
   `get_port_version` reads the version from that port's recipe. The version is needed because GCC
   keeps its C++ headers in a directory named after it.
2. The configure script prepares the build. The one that is run is the script in `libstdc++-v3/`,
   the library's own directory inside the GCC source. That is why only the library is built, not
   the compiler.
3. `make DESTDIR=$SYSROOT install` builds the library and installs it. `make install` builds what
   it installs, so no separate `make` comes first. `DESTDIR` is put in front of every install path,
   and `$SYSROOT` is `build/fs`, so `/usr` here means `build/fs/usr`.
4. `rm -v` deletes four files the install leaves behind. The section
   [Removing the libtool archives](#removing-the-libtool-archives) explains why.

### The meaning of the configure options

`--host=$KDOS_TARGET`
: The system the library will run on. The library runs on KDOS, so it is compiled by the cross
  compiler, `x86_64-kdos-linux-musl-g++`, against musl.

`--build=$(../config.guess)`
: The machine the build runs on. That is the container, and GCC's own `config.guess` script
  supplies its name.

`--prefix=/usr`
: Install the library under `/usr`.

`--disable-multilib`, `--disable-nls`
: Build for one ABI and without message catalogues, as for the
  [cross compiler](../02-cross/gcc.md#the-meaning-of-the-configure-options). An ABI (application
  binary interface) is the set of conventions compiled code follows to call other compiled code.
  Message catalogues are the files that hold a program's messages translated into other languages.

`--disable-libstdcxx-pch`
: Do not build precompiled headers, which are headers the compiler has parsed ahead of time and
  saved. They are large, and they only make C++ compiles faster.

`--with-gxx-include-dir=/../cross/$KDOS_TARGET/include/c++/$GCC_VER`
: Where the C++ headers go. This is the switch that puts them outside the root:

  - Under `DESTDIR=$SYSROOT` the path becomes
    `build/fs/../cross/x86_64-kdos-linux-musl/include/c++/<version>`.
  - That is the same directory as `build/cross/x86_64-kdos-linux-musl/include/c++/<version>`,
    which is where the cross `g++` looks for its standard headers.

  The headers are for that compiler, so they go with it. The root gets its own copy from the
  native GCC in step 100. The path works because `script/env/host.env` puts `build/cross` beside
  `build/fs`.

## Removing the libtool archives

The last command deletes the libtool archives: `libstdc++.la`, `libstdc++exp.la`,
`libstdc++fs.la` and `libsupc++.la`. A libtool archive is a small text file that libtool, a tool
many packages use to build libraries, writes beside a library to describe it.

There are two reasons to delete them here:

- Each records paths from this build, and libtool would copy those paths into every library later
  linked through it.
- No package will ever own them, so nothing else would remove them (see
  [Part III](intro.md#what-the-bootstrap-leaves-behind)).

The path in the command is `/usr/lib64`, although the files end up in `/usr/lib`. The two name the
same place, for these reasons:

- Without the `gcc` port's `t-linux64-lib.patch`, which only the native builds apply, GCC's
  library directory on x86-64 is `lib64`. The cross compiler that builds this step was built
  without the patch, so the install writes to `/usr/lib64`.
- The `fs/` copy of step 000 made `/usr/lib64` a link to `lib`, so the files are in `/usr/lib` all
  the same.

`rm -v` has no `-f`, so the step fails if any of the four is missing. One would be missing only if
the install had gone somewhere else.

## Contents of libstdc++

**Installed libraries:**

- [`libstdc++.so`]{.idx} and [`libstdc++.a`]{.idx}, the C++ standard library.
- [`libsupc++.a`]{.idx}, the language support half alone (exceptions, RTTI, `new` and `delete`).
  RTTI is run-time type information, which lets a running program ask what type an object is.
- [`libstdc++exp.a`]{.idx} and [`libstdc++fs.a`]{.idx}, the experimental and filesystem
  extensions.

**Installed headers:** `build/cross/x86_64-kdos-linux-musl/include/c++/<version>`, outside the root,
with the sources of the C++ `std` module, `bits/std.cc` and `bits/std.compat.cc`, among them.

**Other files:**

- `libstdc++.modules.json` in `/usr/lib`, the manifest that tells a compiler where the `std`
  module's sources are.
- The `libstdc++.so.6.*-gdb.py` hook beside the library, which the [native GCC](100-gcc.md) step
  deletes.
- The gdb pretty-printers in `/usr/share/gcc-<version>/python`. A pretty-printer is a script that
  lets the gdb debugger show a C++ standard library object in a readable form.

## Built again later

libstdc++ has no [port](../17-appendices/glossary.md#port) of its own. The copy this
step installs is not the last one, because the library is built again as part of GCC, twice:

- The [native GCC](100-gcc.md) of step 100 builds it with the compiler and installs it into
  `build/fs`, with its headers in `/usr/include/c++/<version>` in the root.
- The [gcc](#port-gcc) port, in `20_selfhost`, does the same inside the
  [chroot](../17-appendices/glossary.md#chroot). It differs from this step in three ways:
  - It applies `t-linux64-lib.patch`, so its libraries go to `/usr/lib` directly.
  - It applies `libstdcxx-generic-locale-names.patch`, so `std::locale("")` accepts any locale
    name musl accepts instead of only `C` and `POSIX`.
  - It moves the `libstdc++.so.6.*-gdb.py` pretty-printer hook to
    `/usr/share/gdb/auto-load/usr/lib`, where gdb will load it.

  [kpkg](../17-appendices/glossary.md#kpkg), the KDOS package manager, adopts the files
  this step installed in `/usr/lib` as the `gcc` package's.

## See also

- [Part III](intro.md): the bootstrap, and where this step sits in it
- [Cross GCC, pass 1](../02-cross/gcc.md): the compiler built without this library
- [Native GCC](100-gcc.md): the compiler built with it
- [Syncing fs/](../../kdos/05-developer/build-system.md#syncing-fs): why `/usr/lib64` is a link to `lib`

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 11.* Previous: [10. musl libc](020-musl-libc.md) · [Contents](../README.md) · Next: [12. Ncurses](040-ncurses.md)
