# Licences

This appendix lists every licence the ports of KDOS are distributed under, by its SPDX identifier,
with every port under each. Use it to find what a package may be used and redistributed under, or
which ports share a licence. It is generated from the recipes each time the book is rendered, so it
covers every recipe in the tree, including those no phase builds.

## Where a licence is recorded

Every recipe states its licence in its `license =` key, as an
[SPDX licence expression](https://spdx.github.io/spdx-spec/v2.3/SPDX-license-expressions/): one
or more identifiers from the [SPDX licence list](https://spdx.org/licenses/), joined by `AND`
when the package holds code under each, and by `OR` when it may be taken under either. An
identifier that begins `LicenseRef-` names a licence the SPDX list does not have. `WITH` attaches an
exception, a grant that relaxes the licence before it, as the GCC runtime library exception does
for the runtime code GCC links into the programs it compiles. The expression is what each package page
shows in its *Licence* row, and what `kpkg info` prints as `License:`.

The texts themselves are installed with the packages, in `/usr/share/licenses/<name>/`, a
directory the size policy never prunes. They get there in one of three ways:

- **kpkg copies them.** Every file at the top of the source whose name starts with `LICENSE`,
  `LICENCE`, `COPYING`, `COPYRIGHT` or `NOTICE`, in any case, is copied, along with the files of
  a top-level directory so named, such as REUSE's `LICENSES/`. A source file that only starts like
  one, `license.c` or `COPYING.in`, is code or a template and is not copied.
- **The recipe installs them.** A text the source keeps anywhere else, such as `doc/COPYING`, a
  section of a README or the comment that opens a header like `lua.h`, is installed by the port's
  `build.sh`. So is the licence a source only names: its `build.sh` copies the text from a
  package already in the tree, as `tessdata-eng` takes the Apache-2.0 text OpenSSL ships.
- **There is none to install.** A source that holds no text and is under no licence that asks for
  one, public-domain or CC0 code and data, or data published under terms no file of it carries
  (`sqlite`, `snooze`, `iana-etc`, `debian-dep11`, `fwupd-snapshot`), installs nothing there.

See [What kpkg does around build.sh](../../kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh).

KDOS's own MIT text, the repository's `LICENSE`, is `/usr/share/licenses/kdos/LICENSE` on every
image, and each package of our own whose licence names `MIT` carries a `LICENSE` link to it in
its `/usr/share/licenses/<name>/`, on the image and from the binhost alike; see
[KDOS's licence text](../03-bootstrap/000-file-system.md#kdoss-licence-text).
`/usr/share/kdos/SOURCES` names the commit the image was built from and the archive releases that
hold every upstream source.

## Every licence

An expression is split into its identifiers, so a port under `MIT OR Apache-2.0` is listed under
both, and a port is counted once under an identifier however often its expression names it. The
licences come first, most-used first, and the exceptions after them.

<!-- kfs:licences -->

## See also

- [kpkgbuild](../../kdos/05-developer/writing-ports.md#keys-the-package-manager-reads): the `license =` key
- [Reading a package page](../00-front/reading-a-package-page.md#the-header): where a page shows its licence
- [What is built from source](../../kdos/05-developer/writing-ports.md#what-is-built-from-source): the few things that are not

<!-- book-nav -->
---

*Part XVII. Appendices, chapter 452.* Previous: [451. Build times](sbu.md) · [Contents](../README.md) · Next: [453. Glossary](glossary.md)
