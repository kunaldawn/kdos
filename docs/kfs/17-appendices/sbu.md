# Build times

This appendix tells you how long each part of the build takes. Use it before you start a piece of
work, to judge what it will cost: a phase to rebuild, a port to change, or the whole build on a
slower machine. A [port](glossary.md#port) is one piece of software as the tree describes it, and
a [phase](glossary.md#phase) is one stage of the build.

The page lists every build time the book's snapshot of a built tree holds, phase by phase and in
build order. The sections below say what the unit is and where the figures come from. The tables
follow. They open with the tree they were measured on, the machine that measured the unit, and
which package phases have measured ports.

## The unit

A time is given in [SBUs]{.idx term="SBU"}, standard build units. One SBU is the time the first
[step](glossary.md#step) of the whole build took. That step is the cross binutils,
`00_cross/binutils`. Every other figure is a step's own time divided by it.

A figure is therefore a proportion of one machine's speed, and it is not a time. A port shown at
2.0 SBU took twice as long as the cross binutils did on the machine that built both. To estimate
a port on your own machine, time `00_cross/binutils` there and multiply.

Other things move a figure too: the job count, the compiler cache, whether the step did any work
and which run measured it.
[Build times and the SBU](../00-front/conventions.md#build-times-and-the-sbu) explains each of
them.

The figures get onto this page in three steps:

1. kdosbuild, the build orchestrator, records each step's seconds in
   `build/snapshots/timings.json`, keyed by phase and step; see
   [Step timings](../../kdos/05-developer/build-system.md#step-timings).
2. `make book-data` divides each port's figure by the SBU and writes it into
   `docs/kfs/data/packages.tsv`.
3. The book renderer builds the tables below from that file.

Some steps do no work, because their port was installed and current, or because it came from the
[package store](glossary.md#package-store), where the build keeps packages it has made. Such a
step keeps the figure of the last run that did work. A port missing from the tables is therefore
one whose build no run of that tree measured. A figure below 0.1 SBU is shown as 0.1.

The scripts of `00_cross` and `10_bootstrap` are steps, not ports, so their times are not part of
the snapshot's package table. Their chapters in Parts II and III give each one's time.

## Figures from different runs

The figures in one snapshot need not all come from one build. Each run merges its times into
`timings.json` and does not replace the file, so the figures come from every run that built a port
of that tree. A `--continue-from` or `--rebuild` run adds the ports it built and leaves the other
ports' figures as an earlier run measured them. That has three consequences for the tables:

- A phase whose ports no run measured has no table. [The measured times](#the-measured-times)
  names the phases that have one before its tables, and the phases that do not after them.
- A phase only some of whose ports were measured says how many were. Its sum is then less than
  the phase really costs.
- A port is looked up under the phase whose list names it now. If the port has moved to another
  phase's list since it was measured, its figure is taken from the one other package phase that
  holds a figure for it.

kdosbuild also files each figure under the machine of the run that measured it. It records the
processor, the CPUs the build could run on, the memory and `KDOS_JOBS`. The stamp at the top of
the tables names the SBU's machine.

A port figure from another machine, or one that names no machine, is marked `*` in the tables,
and its package page says so. The mark is there because the figure was divided by an SBU it was
not shown to be measured beside.

A figure names no machine when the kdosbuild that recorded it filed none. If the SBU's own figure
is one of those, no figure can be shown to share its machine. The opening of
[The measured times](#the-measured-times) then says so, and the figures are not marked.

Nothing but `timings.json` measures a port's build. The logs cannot give you a time, so there is
no use trying to recover one from them:

- An install log, `build/logs/<phase>/<n>_<port>.install.log`, carries no time.
- `build/logs/snapshots.log` stamps each of kdosbuild's notices (a phase's start, a snapshot, a
  restore, a retry, a failure) with the moment it was written, but records no duration.
- A log's file times are not a duration either, because a later run rewrites the log in place.
  Its birth time stays that of the first run. Its modification time is that of the last run,
  which may only have found the port already built.

## The measured times

<!-- kfs:sbu -->

## See also

- [Typographical conventions](../00-front/conventions.md#build-times-and-the-sbu): what an SBU is, and what moves a figure
- [kdosbuild](../01-preparing/kdosbuild.md#step-timings): where each step's seconds are recorded
- [What a build costs](../../kdos/05-developer/how-kdos-is-built.md#what-a-build-costs): the whole build, in hours and disk space
- [The package store](../../kdos/03-architecture/packaging.md#the-package-store): when a port is installed from a stored package instead of built

<!-- book-nav -->
---

*Part XVII. Appendices, chapter 451.* Previous: [450. Flag glossary](flag-glossary.md) · [Contents](../README.md) · Next: [452. Licences](licences.md)
