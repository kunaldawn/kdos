# Grep

GNU grep searches text for lines that match a pattern. Nearly every configure script, makefile
and build script runs it.

This step builds grep without Perl-compatible regular expressions, the pattern style that
`grep -P` accepts. The library those patterns need is not yet in the root, the new system being
assembled in `build/fs`. The step is a cross build: the compiler runs in the build container and
produces a grep for KDOS.

This page shows the commands of `script/phases/10_bootstrap/066_grep.sh` and explains them.

**Source:** the archive of the [grep](#port-grep) port\
**Installs into:** `build/fs/usr`\
**Approximate build time:** 0.4 [SBU](../17-appendices/glossary.md#sbu)

## Installation of grep

The script unpacks the source, configures it, compiles it with `make`, and installs the result
into the root:

<!-- kfs:include script/phases/10_bootstrap/066_grep.sh lines=23-35 pin=83e3c8e0f08a -->

### The meaning of the configure options

`--host=$KDOS_TARGET`, `--build=$(build-aux/config.guess)`, `--prefix=/usr`
: A cross build, installed under `/usr` (see [Part III](intro.md#the-shape-of-a-step)).

`--disable-nls`
: Build no message catalogues. A message catalogue is a file that holds a program's messages
  translated into another language.

`--disable-perl-regexp`
: Build without `grep -P`. Perl-compatible patterns need the PCRE2 library, which is not in the
  root. If you run `-P` with this build, grep reports that it is not supported. Basic, extended
  and fixed-string patterns work as usual.

## Contents of grep

**Installed programs:** [`grep`]{.idx}, and [`egrep`]{.idx} and [`fgrep`]{.idx}, two shell scripts that
warn that they are obsolescent and then run `grep -E` and `grep -F`.

The [grep](#port-grep) port's page describes each program.

## Built again later

The [grep](#port-grep) port builds grep again in the `30_foundation` phase, with two
differences:

- The port depends on [pcre2](#port-pcre2) and passes `--enable-perl-regexp` in place of
  `--disable-perl-regexp`, so `grep -P` works and `grep` links `libpcre2-8`.
- The build is native: it runs inside the new system instead of being cross-compiled.

Otherwise it is the same build. [kpkg](../17-appendices/glossary.md#kpkg), the KDOS package
manager, adopts the files this step installed, so they belong to the grep package from then on.

## See also

- [Part III](intro.md): the bootstrap, which shows this step's script whole
- [Patch](067-patch.md): the next step

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 20.* Previous: [19. Gawk](065-gawk.md) · [Contents](../README.md) · Next: [21. Patch](067-patch.md)
