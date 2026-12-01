# Preparing

<!-- kfs:order host-container sources fs-overlay build-tree kdosbuild -->

This part is for anyone about to build KDOS from its repository. It prepares everything the build
needs before the first compiler runs.

The build is divided into [phases](../../kdos/06-reference/glossary.md#phase), numbered stages
such as `00_cross` and `41_system`, and most phases install
[ports](../../kdos/06-reference/glossary.md#port), one recipe per upstream package. Nothing that goes into KDOS is
compiled on your machine directly. Every phase runs inside one container image, the builder: the
KDOS SDK of the previous release, or `os-dev`, built on Alpine from the repository's own
`Dockerfile`. That container has no network, so every upstream source
is fetched beforehand, checked against its recipe and kept by its hash.

The chapters of this part cover, in order:

1. the container engine and the builder image, and why a container is the only supported build host;
2. the sources, and the archive that keeps a copy of each one;
3. the `fs/` overlay, the files that become the new root's first contents;
4. the layout of `build/`, where everything the build makes is kept;
5. `kdosbuild`, the program that runs every phase in order.

By the end of the part you have a clone, every source fetched and verified, and a command that
builds the whole system. The parts after it follow that command phase by phase.

## See also

- [How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md): the same journey told once, end to end
- [Developing](../../kdos/05-developer/developing.md): build targets and the narrow iteration loops
- [Part II](../02-cross/intro.md): the first phase

<!-- book-nav -->
---

*Part I. Preparing.* Previous: [Reading a package page](../00-front/reading-a-package-page.md) · [Contents](../README.md) · Next: [1. The build host and the builder image](host-container.md)
