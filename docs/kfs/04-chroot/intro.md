# The chroot and kpkg

<!-- kfs:order entering kpkg-install -->

This part explains how KDOS builds its packages once the bootstrap is over. The bootstrap is the
`10_bootstrap` stage of the build, described in [Part III](../03-bootstrap/intro.md). Read this
part if you build KDOS yourself, or if you want to understand what a package page in this book is
telling you.

The bootstrap leaves a small working system in `build/fs`. That directory is the
[target tree](../../kdos/06-reference/glossary.md#target-tree): the root filesystem the build
assembles. A root filesystem is the directory tree a running system sees as `/`.

From the `20_selfhost` [phase](../../kdos/06-reference/glossary.md#phase) on, every package is built
inside that tree. A phase is one stage of the build. Three things take part in building a package:

- The [chroot](../../kdos/06-reference/glossary.md#chroot). A chroot is a directory tree that
  a process is made to treat as `/`, the top of its file system. The build enters the tree as a
  chroot, and so compiles KDOS inside the system it is assembling.
- [kpkg](../../kdos/06-reference/glossary.md#kpkg), KDOS's package manager. It builds each package
  and installs it.
- The [recipe](../../kdos/06-reference/glossary.md#recipe): the files that describe how to build
  one package. Recipes are under `ports/`, or under `src/` for KDOS's own programs.

This part has two chapters:

- [Entering the chroot](entering.md) shows how the build enters the tree: what it mounts and which
  environment variables it lets through. Environment variables are the named settings a program
  inherits from whatever started it.
- [Anatomy of a kpkg install](kpkg-install.md) follows one `kpkg install` through every step it
  takes.

The package pages in the rest of the book describe those steps for one
[port](../17-appendices/glossary.md#port) each. A port is one piece of software as the repository
describes it. This part explains the steps themselves, once.

## See also

- [Packaging](../../kdos/03-architecture/packaging.md): ports, packages, the solver and the recipe hash
- [Writing ports](../../kdos/05-developer/writing-ports.md): the recipe format
- [Part V](../05-selfhost/intro.md): the first package phase

<!-- book-nav -->
---

*Part IV. The chroot and kpkg.* Previous: [30. What the bootstrap leaves](../03-bootstrap/what-you-have.md) · [Contents](../README.md) · Next: [31. Entering the chroot](entering.md)
