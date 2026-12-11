# Binutils

GNU binutils is a set of tools that a compiler such as GCC relies on. It holds the assembler, which
turns assembly language into machine code, and the linker, which joins compiled pieces into a
finished program or library. It also holds the tools that read and rewrite object files, the
compiled pieces themselves. The programs are `as`, `ld`, `ar`, `nm`, `objdump`, `readelf`, `strip`
and the rest.

You already have one binutils, in `build/cross`. It is part of the
[cross toolchain](../17-appendices/glossary.md#cross-toolchain), and it runs only in the container.
This step builds a second, native one. The cross toolchain compiles it, so it runs on KDOS and
produces programs for KDOS. With it in place, the GCC of the [next step](100-gcc.md) has an
assembler and a linker to call once the build moves inside `build/fs`.

`090_binutils.sh` builds it from the [binutils](#port-binutils) port's source tarball, the
compressed archive of the source code. This is the same source as
[Part II's cross binutils](../02-cross/binutils.md).

**Source:** the archive of the [binutils](#port-binutils) port\
**Installs into:** `build/fs/usr`\
**Approximate build time:** 1.1 SBU

## Installation of binutils

The step unpacks the port's tarball and builds in a separate `build` directory, as binutils'
own documentation recommends:

<!-- kfs:include script/phases/10_bootstrap/090_binutils.sh lines=24-47 pin=35abf5a2a15d -->

In order, the script runs `configure` with the options explained below, compiles with `make`, and
installs into `build/fs` with `make DESTDIR=$SYSROOT install`. The two `rm -f` lines then delete
files the install leaves behind. Each has its own section below.

### The meaning of the configure options

`--host=$KDOS_TARGET`
: The tools run on KDOS. No `--target` is given, so the target defaults to the host, and the tools
  produce code for `x86_64-kdos-linux-musl` as well. Because host and target are the same, the
  programs are installed under their plain names (`/usr/bin/ld`, not `x86_64-kdos-linux-musl-ld`).

`--prefix=/usr`
: The programs go to `/usr/bin`. binutils also installs a second copy of its main tools, and the
  linker scripts, under its tool directory, `/usr/x86_64-kdos-linux-musl/`.

`--disable-nls`
: Build no message catalogues. A message catalogue is a file of translations of a program's
  messages.

`--disable-werror`
: Never treat a compiler warning as an error, whatever the source's own default. A warning the
  cross compiler raises then does not stop the build.

`--disable-multilib`
: Build nothing for a second ABI such as `-m32`. An ABI is the binary convention compiled code
  follows, and `-m32` selects the 32-bit one. KDOS has a 64-bit userland only.

`--enable-new-dtags`
: This option chooses how `ld` records a run-time search path, the list of directories a program
  carries to say where its shared libraries are. When a link is given one, `ld` writes it as
  `DT_RUNPATH` instead of the older `DT_RPATH`. The two tags matter to the loader, the program that
  finds and loads those libraries when a program starts. glibc's loader lets `LD_LIBRARY_PATH`
  override a `RUNPATH` but not an `RPATH`. The loader on KDOS is
  [musl](../../kdos/06-reference/glossary.md#musl)'s. It reads the two tags alike and searches
  `LD_LIBRARY_PATH` before either.

`--enable-gprofng=no`
: Do not build the gprofng profiler. binutils already leaves it out on a musl target. The switch
  states that choice in the script.

`--enable-default-hash-style=gnu`
: The linker writes only the GNU symbol hash table (`.gnu.hash`). A symbol hash table is the index
  the loader uses to look up a function or variable by name. binutils' default on Linux is `both`,
  which also writes the older SysV `.hash`.

`--enable-shared` is not given, so `libbfd`, `libopcodes`, `libctf`, `libctf-nobfd` and
`libsframe` are built as static archives. Each has a libtool archive (`.la`) beside it, a small
text file that describes the library to the libtool build helper.

### Removing the libtool archives

The first `rm -f` line deletes those five `.la` files, for two reasons:

- They are installed outside any package, so nothing later removes them.
- libtool copies an `.la` file's dependency list into every library linked against it. Left in
  place, every later build that linked `libbfd` or `libopcodes` would inherit them.

### Removing the Windows tools' manual pages

The last `rm` deletes the manual pages of `dlltool`, `windres` and `windmc`. The install writes
these pages although those programs are built only for Windows targets.

The binutils port deletes the same three pages from its package. These copies would therefore be
adopted by no package and outlive every install.

The step then removes the source and touches `build/mark/bootstrap/binutils`. That creates an empty
marker file. When the script starts and finds it, the step exits without building again, unless
`KDOS_REPLAY` is set to `1` (see [Marks and KDOS_REPLAY](intro.md#marks-and-kdos_replay)).

## Built again later

binutils comes back in two later phases, this time as a package:
`20_selfhost` builds the [binutils](#port-binutils) port as its fifth list entry, and
`30_foundation` names it again so a changed recipe is rebuilt there. The package adopts
`/usr/bin/ld` and the other programs this step installed.

The port build differs from this one in several ways:

- It is native to the [chroot](../17-appendices/glossary.md#chroot)'s own triple,
  `x86_64-pc-linux-musl`, the name that tells build tools which kind of system they build for. It
  installs with `tooldir=/usr`, so it writes no tree under a target name. The
  `x86_64-kdos-linux-musl` tool directory this step created belongs to no package; the
  [gcc](#port-gcc) package's install hook deletes it.
- It builds shared libraries (`--enable-shared`), the LTO plugin and plugin support
  (`--enable-lto`, `--enable-plugins`), and `--enable-64-bit-bfd`. LTO is link-time optimisation,
  in which the compiler optimises the whole program when it is linked.
- It passes `--enable-deterministic-archives`, so `ar` writes zero timestamps and owners. Packages
  built twice from the same tree need that to come out byte-identical.
- It links the system zlib and xxhash (`--with-system-zlib`, `--with-xxhash`) and turns off zstd,
  debuginfod and msgpack support.
- It passes none of `--enable-new-dtags`, `--enable-gprofng=no` or
  `--enable-default-hash-style=gnu`, so the packaged `ld` takes binutils' own defaults for them.
- It installs the manual pages of the tools by hand from the source's `doc` directories.

## See also

- [Bash](080-bash.md), the step before this one, and [GCC](100-gcc.md), the step after it
- [The binutils port](#port-binutils): its version, source and contents
- [The toolchain rebuilt as packages](../../kdos/05-developer/how-kdos-is-built.md#the-toolchain-rebuilt-as-packages-20_selfhost):
  why `20_selfhost` builds binutils again

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 25.* Previous: [24. Bash](080-bash.md) · [Contents](../README.md) · Next: [26. GCC](100-gcc.md)
