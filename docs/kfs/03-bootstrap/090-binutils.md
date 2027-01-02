# Binutils

The cross binutils run only in the container. This step uses the cross compiler to build binutils
again, this time to run on KDOS. The [GCC](100-gcc.md) of the next step calls its assembler and
linker once the build moves inside `build/fs`.

**Source:** the [binutils](#port-binutils) port\
**Approximate build time:** 1.1 SBU

## Installation of binutils

<!-- kfs:include script/phases/10_bootstrap/090_binutils.sh lines=24-47 pin=35abf5a2a15d -->

### The meaning of the configure options

`--host=$KDOS_TARGET`
: Build tools that run on KDOS. Without a `--target` they also write code for the same system, so they
  are installed under their plain names, such as `/usr/bin/ld`.

The other switches mean the same as for the
[cross binutils](../02-cross/binutils.md#the-meaning-of-the-configure-options). Without
`--enable-shared`, `libbfd` and the other libraries are static.

### Removing the libtool archives

The first `rm` deletes the `.la` files of five libraries. No package would ever own them, and libtool
would copy their dependency lists into every library linked against `libbfd` or `libopcodes`.

### Removing the Windows tools' manual pages

The last `rm` deletes the manual pages of three programs that exist only for Windows targets. The
binutils port leaves them out too, so these copies would stay for good.

## Contents of binutils

**Installed programs**, in `/usr/bin`: `addr2line`, `ar`, `as`, `c++filt`, `elfedit`, `gprof`, `ld`,
`ld.bfd`, `nm`, `objcopy`, `objdump`, `ranlib`, `readelf`, `size`, `strings` and `strip`

**Installed directory:** `/usr/x86_64-kdos-linux-musl`, with the linker scripts and a second copy of
the main tools

## Built again later

`20_selfhost` builds the [binutils](#port-binutils) port inside the chroot, and its package takes over
the programs. The port differs in these ways:

- It is built for `x86_64-pc-linux-musl` and puts nothing under a target name. The
  [gcc package's install hook](../05-selfhost/intro.md#what-the-gcc-hook-removes) deletes the
  directory this step made.
- It adds shared libraries, LTO and linker plugins, and links the system's zlib and xxHash.
- `--enable-deterministic-archives` makes `ar` write no times or owners. Without that, a package built
  twice would differ.

## See also

- [The toolchain rebuilt as packages](../../kdos/05-developer/how-kdos-is-built.md#the-toolchain-rebuilt-as-packages-20_selfhost): why `20_selfhost` builds binutils again

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 25.* Previous: [24. Bash](080-bash.md) · [Contents](../README.md) · Next: [26. GCC](100-gcc.md)
