# Build times

Use this page to judge what a rebuild will cost before you start it.

## The unit

One [SBU]{.idx} is the time the first step of the whole build, `00_cross/binutils`, took. A port at
2.0 SBU took twice as long. To estimate a port on your machine, time that step there and multiply.
[Build times and the SBU](../00-front/conventions.md#build-times-and-the-sbu) says what else moves a
figure.

The figures come from `build/snapshots/timings.json`, which every build adds to, through
`make book-data`. Nothing else measures a build: the logs hold no durations.

## Reading the tables

- **A port that is missing** was never measured in that tree, because every run found it built or took
  it from the [package store](glossary.md#package-store).
- **A phase that was measured in part** says how many of its ports were. The phase costs more than the
  sum shown.
- **A figure marked `*`** was measured on another machine than the SBU, or names none, so it is only a
  rough guide.
- **0.1** is the smallest figure shown.

The scripts of `00_cross` and `10_bootstrap` are not ports. Their chapters in Parts II and III give
their times.

## The measured times

<!-- kfs:sbu -->

## See also

- [Step timings](../../kdos/05-developer/build-system.md#step-timings): how the build records them
- [What a build costs](../../kdos/05-developer/how-kdos-is-built.md#what-a-build-costs): the whole build, in hours and disk space

<!-- book-nav -->
---

*Part XVII. Appendices, chapter 456.* Previous: [455. Flag glossary](flag-glossary.md) · [Contents](../README.md) · Next: [457. Licences](licences.md)
