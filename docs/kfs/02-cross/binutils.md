# Cross binutils

Binutils holds the linker, the assembler and the other tools for object files. It is built first,
because the cross GCC needs its assembler and linker. Its build time is also the unit this book
[measures in](../00-front/conventions.md#build-times-and-the-sbu).

**Source:** the [binutils](#port-binutils) port\
**Installs into:** `build/cross`\
**Approximate build time:** 1 SBU, by definition

## Installation of cross binutils

Unpack the source, then configure, compile and install it from a separate `build` directory, as the
binutils documentation asks:

<!-- kfs:include script/phases/00_cross/00_binutils.sh lines=24-39 pin=514c2d0cae2a -->

`extract_port_source` unpacks a port's archive into `build/tmp` and prints the directory it made
(see [How a step finds its source](../03-bootstrap/intro.md#how-a-step-finds-its-source)).

### The meaning of the configure options

`--target=$KDOS_TARGET`
: Write code for `x86_64-kdos-linux-musl`, and put that name in front of every installed program.

`--with-sysroot=$SYSROOT`
: Look for the target's libraries in `build/fs`, never in the container.

`--prefix=$CROSS_SYSROOT`
: Install under `build/cross`.

`--disable-nls`
: Build no translated messages.

`--disable-werror`
: Do not stop when the container's compiler gives a warning.

`--disable-multilib`
: Build for 64-bit x86 alone. It changes nothing in binutils and matches the GCC step.

`--enable-new-dtags`
: Record a run path as `DT_RUNPATH`, not as the older `DT_RPATH`.

`--enable-gprofng=no`
: Leave out the gprofng profiler. This is already the default for a musl target.

`--enable-default-hash-style=gnu`
: Write only the GNU symbol hash table into programs and libraries. musl reads it, and would never
  use the older one.

## Contents of cross binutils

**Installed programs**, in `build/cross/bin`, each with `x86_64-kdos-linux-musl-` in front:
[`addr2line`]{.idx}, [`ar`]{.idx}, [`as`]{.idx}, [`c++filt`]{.idx}, [`elfedit`]{.idx},
[`gprof`]{.idx}, [`ld`]{.idx}, [`ld.bfd`]{.idx}, [`nm`]{.idx}, [`objcopy`]{.idx},
[`objdump`]{.idx}, [`ranlib`]{.idx}, [`readelf`]{.idx}, [`size`]{.idx}, [`strings`]{.idx} and
[`strip`]{.idx}

**Installed directory:** `build/cross/x86_64-kdos-linux-musl`, with the linker scripts and a second
copy of the main tools under their plain names. The cross GCC finds its assembler and linker there.

The [binutils](#port-binutils) port's page describes each program.

## Built again later

The same source is built twice more. [Native binutils](../03-bootstrap/090-binutils.md), in the
bootstrap, runs on KDOS. The [binutils](#port-binutils) port, in `20_selfhost`, is the one KDOS
ships; it adds shared libraries, linker plugins and LTO.

The port keeps binutils' own hash-style default, so a program it links carries both hash tables.
`readelf -S` shows which tables a file has.

## See also

- [Cross GCC, pass 1](gcc.md): the compiler that drives these tools
- [Part II](intro.md): the cross toolchain and its environment

<!-- book-nav -->
---

*Part II. The cross toolchain, chapter 6.* Previous: [Part II. The cross toolchain](intro.md) · [Contents](../README.md) · Next: [7. Cross GCC, pass 1](gcc.md)
