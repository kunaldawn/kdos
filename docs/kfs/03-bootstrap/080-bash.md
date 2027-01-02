# Bash

kpkg runs every `build.sh` with bash, and configure scripts run under `/bin/sh`, which on KDOS is bash
too.

**Source:** the [bash](#port-bash) port, without its patches\
**Approximate build time:** 0.5 SBU

## Installation of bash

<!-- kfs:include script/phases/10_bootstrap/080_bash.sh lines=24-46 pin=d5499a5633a8 -->

### The meaning of the configure options

`--with-curses`
: Take the terminal functions from ncurses.

`--enable-readline`, `--with-installed-readline`
: Build in line editing, and link the [readline](070-readline.md) of the last step instead of the copy
  in bash's source.

`--without-bash-malloc`
: Use musl's `malloc`, as every other program does.

The [other switches](intro.md#the-shape-of-a-step) are the ones every step shares.

After the install, the script deletes the HTML manuals, which the bash package would never take over.
It then makes `sh` a link to `bash`. `/bin` is a link to `usr/bin`, so `/bin/sh` and `/bin/bash` work
as well.

## Contents of bash

**Installed program:** [`bash`]{.idx}, and its link [`sh`]{.idx}

## Built again later

The [bash](#port-bash) port, in `30_foundation`, applies the upstream patches and takes over both
files. It also makes an interactive shell read `/etc/bash.bashrc`, which this copy does not.

## See also

- [What a port build is](../../kdos/05-developer/how-kdos-is-built.md#what-a-port-build-is): how kpkg runs a `build.sh` with this shell

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 24.* Previous: [23. Readline](070-readline.md) · [Contents](../README.md) · Next: [25. Binutils](090-binutils.md)
