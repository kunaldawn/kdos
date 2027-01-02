# Preparing

<!-- kfs:order host-container sources fs-overlay build-tree kdosbuild -->

This part prepares what the build needs before the first compiler runs.

KDOS is built in [phases](../17-appendices/glossary.md#phase), from `00_cross` to `70_image`. Every
phase runs inside one container with no network, so your machine needs only Docker or Podman, disk
space, and the sources fetched beforehand. In short:

```bash
make fetch        # download and check every source
make build        # build everything
```

On a `release/*` branch or a release tag, `make build` stops until you add `KDOS_MAKE_BINHOST=1` to
it; [The build host](host-container.md#how-make-build-starts-the-container) says why.

The chapters explain, in order:

1. the container, and the image it starts from;
2. the sources, and the archive that keeps a copy of each;
3. `fs/`, the files that come from no package;
4. `build/`, where everything the build makes is kept;
5. `kdosbuild`, the program that runs the phases.

The parts after this one follow `make build` phase by phase.

## See also

- [How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md): the whole build as one story
- [Developing](../../kdos/05-developer/developing.md): the build targets, and quicker ways to rebuild one thing
- [Part II](../02-cross/intro.md): the first phase

<!-- book-nav -->
---

*Part I. Preparing.* Previous: [Reading a package page](../00-front/reading-a-package-page.md) · [Contents](../README.md) · Next: [1. The build host and the builder image](host-container.md)
