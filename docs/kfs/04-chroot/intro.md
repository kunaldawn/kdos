# The chroot and kpkg

<!-- kfs:order entering kpkg-install -->

From `20_selfhost` on, every package is built inside `build/fs`, the small system the bootstrap made.
This part explains that once, so that a package page needs to show only what is its own.

- [Entering the chroot](entering.md): how the build runs a command with `build/fs` as `/`. That is a
  [chroot](../17-appendices/glossary.md#chroot). The chapter also shows how to open a shell there.
- [Anatomy of a kpkg install](kpkg-install.md): every step of one `kpkg install`, from the
  [recipe](../17-appendices/glossary.md#recipe) to the installed files.

Recipes are under `ports/`, and under `src/` for KDOS's own programs.

## See also

- [Packaging](../../kdos/03-architecture/packaging.md): ports, packages, the solver and the recipe hash
- [Writing ports](../../kdos/05-developer/writing-ports.md): the recipe format

<!-- book-nav -->
---

*Part IV. The chroot and kpkg.* Previous: [30. What the bootstrap leaves](../03-bootstrap/what-you-have.md) · [Contents](../README.md) · Next: [31. Entering the chroot](entering.md)
