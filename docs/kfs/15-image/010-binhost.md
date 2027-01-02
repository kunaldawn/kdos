# The binary host

This step saves every package the build made in `build/binhost/` and signs an index over them. The
result is a [binary host]{.idx}, or [binhost](../17-appendices/glossary.md#binhost): other KDOS
machines install from it instead of compiling. A release's binhost is its package repository, because
the ISO carries only the [base](017-stage.md).

## Switching it on

The step does nothing unless you ask for it:

```bash
make build KDOS_MAKE_BINHOST=1
```

Set the flag on every build and not only for this phase. It also tells `kpkg` to keep each package it
builds, and a package built without it is not in the binhost. On a `release/*` branch or a release
tag, `make build` refuses to start without the flag.

## The signing key

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=72-82 pin=79afd37a89a5 -->

The first run makes a key pair in `build/binhost-key/`, and later runs use it again. The public half,
`kdos-binhost.pub`, goes beside the packages. A machine trusts the binhost when that file is in its
`/etc/kdos/keys`.

**Keep `build/binhost-key/`.** With a new key, every machine that holds the old public half refuses
the index. `make clean` and `make cleanbuild` keep the directory. Only its owner can read
the private half, and neither half goes into the image.

## Moving the packages

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=84-96 pin=19babb00269e -->

Packages of earlier runs stay, so a narrow build adds only what it built. The step fails only when the
directory holds no package at all.

For a binhost with nothing but this tree's builds, start from
[an empty build tree](../01-preparing/build-tree.md#starting-from-nothing), remove the old binhost,
and build everything:

```bash
rm -rf build/binhost
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS=--fresh
```

## The index

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=112-120 pin=3fca74366af0 -->

`kpkg index` writes `PACKAGES`, its signature `PACKAGES.sig`, and a `.sig` for each package.
`verify-index` then reads the index back with only this key trusted, as a client would, and the phase
stops if that fails.

Each package's entry records three things that decide who may use it:

- `B:`, a hash of the compiler and its flags;
- `E:`, the [recipe hash](../17-appendices/glossary.md#recipe-hash), which only the package of the
  recipe's current version and release gets;
- `N:`, the ports of `ports/buildonly` that the package needs at run time. An install takes a
  build-only port only when this line names it. An entry with no `N:` line was never measured, and
  [the gates](087-gates.md) fail on it.

[The binary host](../../kdos/03-architecture/packaging.md#the-binary-host) gives the whole format and
the rules a client applies.

## Superseded packages

A [superseded]{.idx} package is an older version, or one whose recipe is gone. Its `E:` is empty, and
no machine takes it. The step prints its name, moves it with its `.sig` to
`build/binhost-superseded/`, and writes the index again. It stops if that leaves no package.

If it moved a current package by mistake, move the file and its `.sig` back into `build/binhost/`
before the next run.

## The gate

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=168-171 pin=6abdc9c8b5dd -->

The step stops when the binhost is not what this tree built. It names up to 40 ports under each word:

| Finding | Means |
|---|---|
| `missing` | No package of the port's current recipe was kept |
| `stale` | The package is not the one this tree installed |

Both mean that the port was built without the flag. Build it again:

```bash
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
```

For a package the tree does not install, move its file and `.sig` out of `build/binhost/` instead.

## The catalogue

Discover lists what a binhost offers from an AppStream catalogue. `kdos-discover-catalog`, from
[kdos-discover](#port-kdos-discover), writes it for each package that is both in the index and
installed in this tree, and `kpkg sign` signs it. The icons are inside the file, because the machine
that reads it does not have the packages yet. No icon over 32 KiB is taken. Without the program there
is no catalogue, and Discover offers nothing from this binhost.

The file is `swcatalog--xml--kdos-binhost.xml`, because a GitHub release holds no directories. A
machine asks for it as `binhost/swcatalog/xml/kdos-binhost.xml`.

## The release index

The [release index]{.idx}, `kdos-update.idx`, is written and signed last. It gives the size and
SHA-256 of every file here, and the path a machine asks for it by. `kdos update` takes no file it does
not name.

Its `version` is the release tag when the checkout is clean and tagged, and otherwise the first twelve
characters of the commit. `kdos update` refuses an index whose version is not its own tree's.

A package larger than one release asset stops the step. The limit is 1,900 MiB, or `KDOS_PART_SIZE`.

## What it leaves

Nothing on the image. In `build/` on your machine:

| Directory | Holds |
|---|---|
| `binhost/` | The packages and signatures, `PACKAGES`, `kdos-binhost.pub`, the catalogue and `kdos-update.idx` |
| `binhost-superseded/` | The packages moved out |
| `binhost-key/` | The key pair |

You can serve `binhost/` or copy it to a USB stick as it is. Name it with `binhost =` in a machine's
`/etc/kdos/update.conf`. [112_offline.sh](112-offline.md) makes the offline media from it. With
`KDOS_ISO_SOURCES=1` in the same build, it is also on the medium, in `/sources/binhost`.

## See also

- [The binary host](../../kdos/03-architecture/packaging.md#the-binary-host): the index format and the keys
- [Publishing a release](../../kdos/03-architecture/packaging.md#publishing-a-release): how this directory becomes a release
- [The package store](015-pkgstore.md): the other store of built packages, used during a build

<!-- book-nav -->
---

*Part XV. The image, chapter 366.* Previous: [Part XV. The image](intro.md) · [Contents](../README.md) · Next: [367. The package store](015-pkgstore.md)
