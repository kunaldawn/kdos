# Gzip

Gzip unpacks `.gz` files. Many sources are `.tar.gz` archives, and `tar` calls `gzip` to read them.

**Source:** the [gzip](#port-gzip) port\
**Approximate build time:** 0.2 SBU

## Installation of gzip

<!-- kfs:include script/phases/10_bootstrap/060_gzip.sh lines=24-33 pin=651f8ca9bfd0 -->

The switches are the ones [every step shares](intro.md#the-shape-of-a-step).

## Contents of gzip

**Installed programs:** [`gunzip`]{.idx}, [`gzexe`]{.idx}, [`gzip`]{.idx}, [`uncompress`]{.idx},
[`zcat`]{.idx}, [`zcmp`]{.idx}, [`zdiff`]{.idx}, [`zegrep`]{.idx}, [`zfgrep`]{.idx},
[`zforce`]{.idx}, [`zgrep`]{.idx}, [`zless`]{.idx}, [`zmore`]{.idx} and [`znew`]{.idx}

`zless` is installed only when configure finds `less`, which here depends on the builder image.

## Built again later

The [gzip](#port-gzip) port, in `30_foundation`, builds the same programs inside the chroot, and its
package takes over these files. It depends on [less](#port-less), so it always has `zless`.

## See also

- [Tar](061-tar.md): the program that calls this one

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 14.* Previous: [13. Xz](050-xz.md) · [Contents](../README.md) · Next: [15. Tar](061-tar.md)
