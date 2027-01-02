# Gawk

Gawk is GNU awk, and `/usr/bin/awk` on KDOS. Configure scripts and GCC's build run it constantly.

**Source:** the [gawk](#port-gawk) port\
**Approximate build time:** 0.3 SBU

## Installation of gawk

<!-- kfs:include script/phases/10_bootstrap/065_gawk.sh lines=23-42 pin=985a780b7e83 -->

### The meaning of the configure options

`--sysconfdir=/etc`
: Install the login script in `/etc/profile.d`.

`--without-readline`, `--without-mpfr`
: Do without line editing in the debugger and without `gawk -M`. Neither library is in the root yet.

The [other switches](intro.md#the-shape-of-a-step) are the ones every step shares.

The `rm` deletes two files that the port leaves out of its package. No package would ever own them.

## Contents of gawk

**Installed programs:** [`awk`]{.idx} (a link to `gawk`), [`gawk`]{.idx}, `gawk-<version>` and
[`gawkbug`]{.idx}; [`grcat`]{.idx} and [`pwcat`]{.idx} in `/usr/libexec/awk`

**Installed files:** the extensions in `/usr/lib/gawk`, the awk library in `/usr/share/awk`,
[`/etc/profile.d/gawk.sh`]{.idx} and [`gawkapi.h`]{.idx}

## Built again later

The [gawk](#port-gawk) port, in `20_selfhost`, is built with readline and MPFR. Its package takes over
these files.

## See also

- [The base userland](../../kdos/03-architecture/packaging.md#the-base-userland): which package owns `awk`

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 19.* Previous: [18. Findutils](064-findutils.md) · [Contents](../README.md) · Next: [20. Grep](066-grep.md)
