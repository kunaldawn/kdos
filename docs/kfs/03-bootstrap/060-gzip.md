# Gzip

gzip is a program that makes files smaller and restores them again. Its compressed files end in
`.gz`. Many upstream sources still ship as `.tar.gz`, and `tar` calls `gzip` to read them, so
gzip is in the root before the first port is built. The root is `build/fs`, the directory tree
that becomes the KDOS system. A [port](../17-appendices/glossary.md#port) is one piece of software
that KDOS builds from a recipe.

This page shows the commands of `script/phases/10_bootstrap/060_gzip.sh` and explains them.

**Source:** the archive of the [gzip](#port-gzip) port\
**Installs into:** `build/fs/usr`\
**Approximate build time:** 0.2 [SBU](../17-appendices/glossary.md#sbu)

## Installation of gzip

<!-- kfs:include script/phases/10_bootstrap/060_gzip.sh lines=24-33 pin=651f8ca9bfd0 -->

After unpacking the source, the step builds gzip with three commands:

- `./configure` inspects the build environment and writes the makefiles to match it.
- `make` compiles gzip.
- `make DESTDIR=$SYSROOT install` copies the result into the root.

gzip is configured in its source directory, as its own build expects.

### The meaning of the configure options

`--host=$KDOS_TARGET`, `--build=$(build-aux/config.guess)`
: Together these two options make a cross build, which means building programs for a system
  other than the one the build runs on. `--host` names the system gzip will run on, and `--build`
  names the system doing the compiling. gzip is compiled by the
  [cross toolchain](../17-appendices/glossary.md#cross-toolchain), and configure runs no test
  program (see [Part III](intro.md#the-shape-of-a-step)). `config.guess` is a script that prints
  the type of the machine it runs on. gzip keeps `config.guess` in `build-aux/`, as every
  gnulib-based package from here to `068_sed.sh` does. gnulib is a collection of portable source
  code that GNU packages copy into their own source trees.

`--prefix=/usr`
: Install under `/usr`.

## Contents of gzip

**Installed programs:** [`gzip`]{.idx}, [`gunzip`]{.idx}, [`zcat`]{.idx}, [`uncompress`]{.idx}, [`gzexe`]{.idx}, [`zcmp`]{.idx}, [`zdiff`]{.idx},
[`zegrep`]{.idx}, [`zfgrep`]{.idx}, [`zforce`]{.idx}, [`zgrep`]{.idx}, [`zless`]{.idx}, [`zmore`]{.idx} and [`znew`]{.idx}. Most of them are
shell scripts around `gzip`.

Two of gzip's scripts page through a compressed file, `zmore` and `zless`, and the build treats
them differently:

- `zmore` is always installed.
- `zless` is installed only when configure finds `less` on the `PATH` it runs with. The `PATH` is
  the list of directories the shell searches for programs.

Here that `PATH` is the container's, whose busybox provides `less`. The container is the Alpine
system the build runs in, and busybox is a single program that supplies many small command-line
tools. So `make install` puts `zless` and its manual page `zless.1` in the root.

The [gzip](#port-gzip) port's page describes each program.

## Built again later

The [gzip](#port-gzip) port, in `30_foundation`, rebuilds gzip natively, which means on the
system it will run on, inside the [chroot](../17-appendices/glossary.md#chroot). That build passes
`--prefix=/usr` alone.
[kpkg](../17-appendices/glossary.md#kpkg), the KDOS package manager, then adopts the files this
step installed, so they become files of the gzip package.

Apart from the two switches of the cross build, the two builds run the same commands, and both
install `zless`:

- This step's configure looks for `less` in the container and finds busybox's.
- The port's configure looks in the chroot. The port names [less](#port-less) in its `depends`,
  so `less` is always installed there before gzip is built, in whatever order the rest of the
  phase runs.

The package therefore carries every file this step installed, `zless` included, and adopts them
all (see [What the bootstrap leaves behind](intro.md#what-the-bootstrap-leaves-behind)).

## See also

- [Part III](intro.md): the bootstrap, the phase this step belongs to
- [Tar](061-tar.md): the program that calls this one

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 14.* Previous: [13. Xz](050-xz.md) · [Contents](../README.md) · Next: [15. Tar](061-tar.md)
