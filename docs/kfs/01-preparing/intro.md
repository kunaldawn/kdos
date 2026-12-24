# Preparing

<!-- kfs:order host-container sources fs-overlay build-tree kdosbuild -->

This part is for anyone about to build KDOS from its repository. It prepares everything the build
needs before the first compiler runs. A compiler is a program that turns source code into
programs the machine can run.

## How the build is arranged

The build is divided into [phases](../../kdos/06-reference/glossary.md#phase). A phase is a
numbered stage, such as `00_cross` and `41_system`. Most phases install
[ports](../../kdos/06-reference/glossary.md#port). A port is a recipe for building one upstream
package, where "upstream" means the project that wrote and publishes that software.

Nothing that goes into KDOS is compiled on your machine directly. Every phase runs inside a
container, which is an isolated environment with its own set of files and programs, started from
a saved image. The build uses one container image for every phase, called the builder. The
builder is one of two images:

- the KDOS SDK of the previous release, which holds KDOS's own build tools. The file
  `ports/sdk.idx` pins it by its SHA-256.
- `os-dev`, built on Alpine from the repository's own `Dockerfile`. The build uses it under
  `KDOS_BUILDER=alpine`, or when `ports/sdk.idx` pins no SDK.

That container has no network, so every upstream source is fetched beforehand and checked against
its recipe. Each source is then kept by its hash, a fingerprint computed from the file's contents
that changes if the file changes.

## What the chapters cover

The chapters of this part cover, in order:

1. the container engine and the builder image, and why a container is the only supported build host;
2. the sources, and the archive that keeps a copy of each one;
3. the `fs/` overlay, the files that become the new root's first contents;
4. the layout of `build/`, where everything the build makes is kept;
5. `kdosbuild`, the program that runs every phase in order.

By the end of the part you have three things: a clone of the repository, every source fetched and
verified, and a command that builds the whole system. The parts after it follow that command
phase by phase.

## See also

- [How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md): the same journey, told once from start to finish
- [Developing](../../kdos/05-developer/developing.md): the build targets, and quicker ways to rebuild one thing while you work
- [Part II](../02-cross/intro.md): the first phase

<!-- book-nav -->
---

*Part I. Preparing.* Previous: [Reading a package page](../00-front/reading-a-package-page.md) · [Contents](../README.md) · Next: [1. The build host and the builder image](host-container.md)
