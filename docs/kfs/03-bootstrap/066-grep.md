# Grep

Nearly every configure script and makefile runs grep.

**Source:** the [grep](#port-grep) port\
**Approximate build time:** 0.4 SBU

## Installation of grep

<!-- kfs:include script/phases/10_bootstrap/066_grep.sh lines=23-35 pin=83e3c8e0f08a -->

### The meaning of the configure options

`--disable-perl-regexp`
: Build without `grep -P`, which needs the PCRE2 library. It is not in the root yet.

The [other switches](intro.md#the-shape-of-a-step) are the ones every step shares.

## Contents of grep

**Installed programs:** [`grep`]{.idx}, and [`egrep`]{.idx} and [`fgrep`]{.idx}, two scripts that
warn that they are obsolete and run `grep -E` and `grep -F`

## Built again later

The [grep](#port-grep) port, in `30_foundation`, links [pcre2](#port-pcre2), so `grep -P` works. Its
package takes over these files.

## See also

- [Part III](intro.md#the-shape-of-a-step): this step's script, shown whole

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 20.* Previous: [19. Gawk](065-gawk.md) · [Contents](../README.md) · Next: [21. Patch](067-patch.md)
