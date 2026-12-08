# Appendices

<!-- kfs:unphased -->
<!-- kfs:order build-shapes flag-glossary sbu licences glossary -->

The appendices are for looking things up. You do not need to read them in order.

Every [*phase*](glossary.md#phase), a stage of the build, has a part of this book to itself. Every
[*port*](glossary.md#port), one piece of software as the tree describes it, has a package page.
Turn to the appendices when:

- a package page passes a switch you do not recognise;
- you want to know how long part of the build will take before you start it;
- you need to know which licence a port is under.

There are five appendices:

- [Canonical build shapes](build-shapes.md) shows the usual form of a `build.sh` for each build
  system. A `build.sh` is the shell script in a port that holds its build commands. The appendix
  also says what kpkg, the package manager, and the phase have already set up before a
  [*recipe*](glossary.md#recipe)'s first line runs.
- [Flag glossary](flag-glossary.md) explains the configure, meson, CMake, cargo, go and pip
  switches the recipes pass most often. It also covers the compiler and linker flags, and make.
  For each one it says why KDOS passes it.
- [Build times](sbu.md) lists every measured build time, phase by phase. The times are in
  standard build units ([*SBU*](glossary.md#sbu)): one unit is the time the first step of the
  whole build took. The tables are generated each time the book is rendered, from the book's
  snapshot of a built tree.
- [Licences](licences.md) lists every licence the ports are distributed under, with the ports
  under each. It is generated from the recipes each time the book is rendered.
- [Glossary](glossary.md) lists the KDOS terms this book uses, each with a link to its full
  definition.

The last chapter of this part holds the pages of the ports that are in the tree but that no phase
list names. A phase list, also called a [*package list*](glossary.md#package-list), is the list of
ports a phase installs. That chapter's opening says why each of those ports is kept.

## See also

- [The ports catalogue](../../kdos/06-reference/ports-catalogue.md): every port, listed by shelf and by phase
- [Known gaps](../../kdos/06-reference/known-gaps.md): what does not exist

<!-- book-nav -->
---

*Part XVII. Appendices.* Previous: [447. Recovering an unbootable system](../16-wiki/recovering-an-unbootable-system.md) · [Contents](../README.md) · Next: [448. Canonical build shapes](build-shapes.md)
