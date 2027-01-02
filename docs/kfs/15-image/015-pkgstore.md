# The package store

This step keeps the [package store]{.idx}, `build/pkgstore`, under its size limit. When the store is
on, a build keeps a copy of every package there, and installs it again instead of compiling when
neither the port nor its dependencies changed.
[The package store](../../kdos/03-architecture/packaging.md#the-package-store) explains how it decides
that.

## The step

<!-- kfs:include script/phases/70_image/015_pkgstore.sh lines=19-27 pin=0059c4b5c36d -->

`kpkg store gc` deletes the packages used least recently until the rest fits. A package is used when
a build takes it or makes it again. An entry with no `META` file was never finished, and is deleted
whatever the size.

### Turning the store on

The store is off by default. Turn it on, here with a limit of 30 GB:

```bash
make build KDOS_PKG_STORE=1 KDOS_PKG_STORE_MAX=30G
```

| `KDOS_PKG_STORE` | Effect |
|---|---|
| `0`, or anything not below | Off |
| `1` | On |
| `check` | Builds every port anyway and compares the result with the stored package |

`KDOS_PKG_STORE_MAX` is a number of bytes, with `K`, `M`, `G` or `T` for a power of 1024. The default
is `60G`. A limit smaller than one build's packages makes the next build compile some of them again.

## Why it runs here

By now the build has used every package it needs, so what the step deletes first is what this build
did not use.

`make clean` removes the whole store. `make cleanbuild` keeps it.

## What it leaves

Nothing on the image: the store stays under `build/` on your machine.

## See also

- [The package store](../../kdos/03-architecture/packaging.md#the-package-store): the key and check mode
- [Caches and the package store](../01-preparing/build-tree.md#caches-and-the-package-store): the directory on your machine

<!-- book-nav -->
---

*Part XV. The image, chapter 367.* Previous: [366. The binary host](010-binhost.md) · [Contents](../README.md) · Next: [368. The image stage](017-stage.md)
