# Make

Almost every build ends in a call to make. From `20_selfhost` on the build runs inside `build/fs`,
where the container's make is out of reach.

**Source:** the [make](#port-make) port\
**Approximate build time:** 0.1 SBU

## Installation of make

<!-- kfs:include script/phases/10_bootstrap/110_make.sh lines=24-36 pin=b9bf33298357 -->

### The meaning of the configure options

`--without-guile`
: Do not look for GNU Guile, which make can embed for `$(guile …)`. The root has none.

The [other switches](intro.md#the-shape-of-a-step) are the ones every step shares.

## Contents of make

**Installed program:** [`make`]{.idx}

**Installed header:** `/usr/include/gnumake.h`

## Built again later

The [make](#port-make) port, in `30_foundation`, is built inside the chroot with the
[release flags](../../kdos/05-developer/writing-ports.md#the-release-flags). It compiles as `gnu99`, as
this step does. Its package takes over these files.

## See also

- [Part III](intro.md): the bootstrap, and what every step has in common

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 27.* Previous: [26. GCC](100-gcc.md) · [Contents](../README.md) · Next: [28. kpkg](120-kpkg.md)
