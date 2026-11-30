# The chroot and kpkg

<!-- kfs:order entering kpkg-install -->

The bootstrap leaves a small working system in `build/fs`, the [target tree](../../kdos/06-reference/glossary.md#target-tree).
From the `20_selfhost` [phase](../../kdos/06-reference/glossary.md#phase) on, every package is built
inside that tree, entered as a [chroot](../../kdos/06-reference/glossary.md#chroot), by KDOS's
package manager [kpkg](../../kdos/06-reference/glossary.md#kpkg). Each package comes from a
[recipe](../../kdos/06-reference/glossary.md#recipe) under `ports/`, or under `src/` for KDOS's own
programs.

This part is for anyone who builds KDOS or wants to read a package page with understanding. It
has two chapters:

- [Entering the chroot](entering.md) shows how the build enters the tree: what it mounts and which
  environment variables it lets through.
- [Anatomy of a kpkg install](kpkg-install.md) follows one `kpkg install` through every step it
  takes.

The package pages in the rest of the book describe those steps for one port each; this part
explains the steps themselves, once.

## See also

- [Packaging](../../kdos/03-architecture/packaging.md): ports, packages, the solver and the recipe hash
- [Writing ports](../../kdos/05-developer/writing-ports.md): the recipe format
- [Part V](../05-selfhost/intro.md): the first package phase

<!-- book-nav -->
---

*Part IV. The chroot and kpkg.* Previous: [30. What the bootstrap leaves](../03-bootstrap/what-you-have.md) · [Contents](../README.md) · Next: [31. Entering the chroot](entering.md)
