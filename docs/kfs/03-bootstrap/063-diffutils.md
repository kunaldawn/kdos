# Diffutils

Diffutils compares files. Configure scripts and test suites call its programs.

**Source:** the [diffutils](#port-diffutils) port\
**Approximate build time:** 0.4 SBU

## Installation of diffutils

<!-- kfs:include script/phases/10_bootstrap/063_diffutils.sh lines=23-35 pin=7c7562f85d32 -->

### The meaning of the configure options

`gl_cv_func_strcasecmp_works=y`
: Answer a configure test in advance. The test has to run a program, which a cross build cannot do, and
  without an answer configure stops with `cannot run test program while cross compiling`. Any value
  skips the test. Only one that ends in `yes` counts as "works", so with `y` diffutils uses its own
  `strcasecmp`.

The [other switches](intro.md#the-shape-of-a-step) are the ones every step shares.

## Contents of diffutils

**Installed programs:** [`cmp`]{.idx}, [`diff`]{.idx}, [`diff3`]{.idx} and [`sdiff`]{.idx}

## Built again later

The [diffutils](#port-diffutils) port, in `20_selfhost`, is built inside the chroot, where the test
runs. Its package takes over these files.

## See also

- [Part III](intro.md): the bootstrap, and what every step has in common

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 17.* Previous: [16. Coreutils](062-coreutils.md) · [Contents](../README.md) · Next: [18. Findutils](064-findutils.md)
