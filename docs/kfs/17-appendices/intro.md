# Appendices

<!-- kfs:unphased -->
<!-- kfs:order build-shapes flag-glossary sbu licences glossary -->

The appendices are for looking things up rather than reading in order. Turn here when a package
page passes a switch you do not recognise, when you want to know how long part of the build will
take before you start it, or when you need to know which licence a port is under.

- [Canonical build shapes](build-shapes.md): the usual form of a `build.sh` for each build
  system, and what kpkg and the phase have already set up before a recipe's first line runs.
- [Flag glossary](flag-glossary.md): the configure, meson, CMake, cargo, go and pip switches the
  recipes pass most often, the compiler and linker flags, and make, with why KDOS passes each.
- [Build times](sbu.md): every measured build time, phase by phase, in standard build units.
  The tables are generated each time the book is rendered, from the book's snapshot of a built
  tree.
- [Licences](licences.md): every licence the ports are distributed under, with the ports under
  each, generated from the recipes each time the book is rendered.
- [Glossary](glossary.md): the KDOS terms this book uses, each with a link to its full
  definition.

The last chapter of this part holds the pages of the ports that are in the tree but that no phase
list names; that chapter's opening says why each one is kept.

## See also

- [The ports catalogue](../../kdos/06-reference/ports-catalogue.md): every port, by shelf and phase
- [Known gaps](../../kdos/06-reference/known-gaps.md): what does not exist

<!-- book-nav -->
---

*Part XVII. Appendices.* Previous: [447. Recovering an unbootable system](../16-wiki/recovering-an-unbootable-system.md) · [Contents](../README.md) · Next: [448. Canonical build shapes](build-shapes.md)
