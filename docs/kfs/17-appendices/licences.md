# Licences

A licence is the set of terms under which you may use, copy and pass on a piece of software. This
appendix lists every licence the [*ports*](glossary.md#port) of KDOS are distributed under, with
every port under each. Use it to find what a package may be used and redistributed under, or
which ports share a licence.

Each licence appears under its SPDX identifier, a standard short name such as `MIT`. The appendix
is generated from the [*recipes*](glossary.md#recipe) each time the book is rendered, so it covers
every recipe in the tree, including those no [*phase*](glossary.md#phase) builds.

## Where a licence is recorded

A licence is recorded in two places: as a short expression in the recipe, and as the full text
installed with the package.

### The expression in the recipe

Every recipe states its licence in its `license =` key, as an
[SPDX licence expression](https://spdx.github.io/spdx-spec/v2.3/SPDX-license-expressions/). An
expression is one or more identifiers from the [SPDX licence list](https://spdx.org/licenses/),
joined in these ways:

- `AND` joins the identifiers when the package holds code under each.
- `OR` joins them when the package may be taken under either.
- `WITH` attaches an exception, a grant that relaxes the licence before it. The GCC runtime
  library exception is one: it relaxes the licence for the runtime code GCC links into the
  programs it compiles.

An identifier that begins `LicenseRef-` names a licence the SPDX list does not have.

You see the expression in two places. Each package page shows it in its *Licence* row, and
`kpkg info` prints it as `License:`.

### The texts in the package

The licence texts themselves are installed with the packages, in `/usr/share/licenses/<name>/`.
kpkg, the package manager, removes some kinds of file from every package under its size policy,
and that policy never prunes this directory. The texts get there in one of three ways:

- **kpkg copies them.** kpkg looks in the top directory of the source for every file whose name
  starts with `LICENSE`, `LICENCE`, `COPYING`, `COPYRIGHT` or `NOTICE`, in any case, and copies
  it. It also copies the files of a top-level directory so named, such as REUSE's `LICENSES/`. A
  source file that only starts like one, `license.c` or `COPYING.in`, is code or a template and is
  not copied.
- **The recipe installs them.** Some sources keep the text somewhere else, such as `doc/COPYING`,
  a section of a README or the comment that opens a header like `lua.h`. The port's `build.sh`,
  the script that builds it, installs that text. It also handles a licence the source only names:
  the `build.sh` copies the text from a package already in the tree, as `tessdata-eng` takes the
  Apache-2.0 text OpenSSL ships.
- **There is none to install.** Two kinds of port install nothing there (`sqlite`, `snooze`,
  `iana-etc`, `debian-dep11`, `fwupd-snapshot`). The first is a source that holds no text and is
  under no licence that asks for one: public-domain or CC0 code and data. The second is data
  published under terms no file of it carries.

See [What kpkg does around build.sh](../../kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh).

### KDOS's own licence

KDOS's own MIT text is the repository's `LICENSE`. On every image it is
`/usr/share/licenses/kdos/LICENSE`. Each package of our own whose licence names `MIT` carries a
`LICENSE` link to that file in its `/usr/share/licenses/<name>/`. The link is there on the image
and in a package from the [*binhost*](glossary.md#binhost), the directory of prebuilt packages,
alike. See [KDOS's licence text](../03-bootstrap/000-file-system.md#kdoss-licence-text).

`/usr/share/kdos/SOURCES` names the commit the image was built from and the archive releases that
hold every upstream source.

## Every licence

The list below works on identifiers, so each expression is split into its identifiers first:

- A port under `MIT OR Apache-2.0` is listed under both.
- A port is counted once under an identifier, however often its expression names it.

The licences come first, most-used first, and the exceptions after them.

<!-- kfs:licences -->

## See also

- [kpkgbuild](../../kdos/05-developer/writing-ports.md#keys-the-package-manager-reads): the `license =` key and how to write it
- [Reading a package page](../00-front/reading-a-package-page.md#the-header): where a page shows its licence
- [What is built from source](../../kdos/05-developer/writing-ports.md#what-is-built-from-source): the few things that are not

<!-- book-nav -->
---

*Part XVII. Appendices, chapter 452.* Previous: [451. Build times](sbu.md) · [Contents](../README.md) · Next: [453. Glossary](glossary.md)
