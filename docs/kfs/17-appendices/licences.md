# Licences

This appendix lists every licence the [ports](glossary.md#port) are distributed under, with the ports
under each. It is generated from the recipes, so it covers every port in the tree, including those no
phase builds.

## Where a licence is recorded

Each [recipe](glossary.md#recipe) has a `license =` line with an
[SPDX expression](https://spdx.github.io/spdx-spec/v2.3/SPDX-license-expressions/):

- `A AND B`: the package holds code under each;
- `A OR B`: you may take it under either;
- `A WITH B`: the exception `B` relaxes the licence `A`.

A name that begins `LicenseRef-` is not in the [SPDX list](https://spdx.org/licenses/). The package
page shows the expression, and so does `kpkg info <port>`.

The texts are installed in `/usr/share/licenses/<name>/`. kpkg copies every file from the top of the
source whose name starts with `LICENSE`, `LICENCE`, `COPYING`, `COPYRIGHT` or `NOTICE`, and the files
in a directory so named. A recipe installs the text itself when the source keeps it elsewhere. A few
ports, such as `sqlite` and `iana-etc`, have no text to install.

KDOS's own code is under the MIT licence: `LICENSE` in the repository, and
`/usr/share/licenses/kdos/LICENSE` on a machine.

`/usr/share/kdos/SOURCES` on a machine names the commit its image was built from, and the archive
releases that hold every upstream source.

## Every licence

A port under `MIT OR Apache-2.0` is listed under both. The licences come first, the most used at the
top, and the exceptions after them.

<!-- kfs:licences -->

## See also

- [Keys the package manager reads](../../kdos/05-developer/writing-ports.md#keys-the-package-manager-reads): how to write `license =`
- [What kpkg does around build.sh](../../kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh): how the texts are copied
- [What is built from source](../../kdos/05-developer/writing-ports.md#what-is-built-from-source): the few things that are not

<!-- book-nav -->
---

*Part XVII. Appendices, chapter 457.* Previous: [456. Build times](sbu.md) · [Contents](../README.md) · Next: [458. Glossary](glossary.md)
