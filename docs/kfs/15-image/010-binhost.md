# The binary host

This page is for anyone who builds KDOS and wants to publish what the build compiled, so that
other KDOS machines can install those packages without compiling them.

A [binary host]{.idx} (binhost) is a directory of prebuilt packages with a signed index over them.
The index is a list of the packages, and the signature lets a machine check that the list comes
from the holder of a key it trusts. A KDOS machine that trusts the binhost's key installs from it,
with `kdos update install` or `kpkg binhost`, instead of building from source.
[kpkg](../17-appendices/glossary.md#kpkg) is the KDOS package manager, the program that builds and
installs software.

A published binhost is the package repository of a release. The ISO carries only the
[base](017-stage.md), which is a subset of the built packages. A machine installs everything else
from the binhost of the release that its `/ports/TREE` names.

The binhost is written by the first [step](../17-appendices/glossary.md#step) of the image
[phase](../17-appendices/glossary.md#phase), `script/phases/70_image/010_binhost.sh`:

- On an ordinary build the step does nothing.
- With `make build KDOS_MAKE_BINHOST=1` it moves every package the build kept into `build/binhost/`
  and signs an index over them.

The step runs on `build/fs`, the root the build produces, before [the stage](017-stage.md) is
trimmed to the base. That is why it sees every package. This page shows the step, the key it signs
with, and which packages end up in the directory.

## Switching it on

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=67-70 pin=73a5f902efa6 -->

You switch the step on with `KDOS_MAKE_BINHOST`, a variable you give on the `make build` command
line. It reaches the step through the `Makefile` and `script/chroot/exec.sh`, the script that
enters the [chroot](../17-appendices/glossary.md#chroot). With any value but `1`, the step prints
the line above and exits.

Set the flag for the whole build, not only for this phase, because it also decides whether
packages are kept at all:

- `exec.sh` turns the same value into `KPKG_KEEP_CACHE` for every chroot command.
- With `KPKG_KEEP_CACHE` set, each `kpkg install` keeps the package it installs in
  `/var/cache/kpkg/packages` instead of deleting it. A kept package is compressed with the heavier
  `xz -9` setting (see [Anatomy of a kpkg install](../04-chroot/kpkg-install.md#package)).
- A package reused from the [package store](../17-appendices/glossary.md#package-store), where the
  build keeps packages it has made, is copied into the cache as well.
- A [port](../17-appendices/glossary.md#port) that is already installed and current is skipped by
  kpkg, so it contributes nothing.

On your machine, this command runs the build with the flag set:

```bash
make build KDOS_MAKE_BINHOST=1
```

## The signing key

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=72-82 pin=79afd37a89a5 -->

The index is signed with a key pair: a private half that makes signatures and a public half that
checks them. `kpkg keygen` makes the pair once, in `build/binhost-key/`, and every later run signs
with the same key.

- The private half is `kdos-binhost.key`. kpkg writes it with mode 0600, which lets only its owner
  read or write it, and refuses to overwrite an existing one.
- The public half is `kdos-binhost.pub`. The step copies it beside the packages. A machine trusts
  the binhost by holding a copy of it in `/etc/kdos/keys`.

Neither half enters the image, because `build/` is not part of the root.

Keep the key directory. If you delete `build/binhost-key/`, the next run makes a new key, and every
machine holding the old public half then refuses the index. `make clean` and `make cleanbuild`
keep the directory, as they keep `build/keys/` with the kernel's module-signing key and the
release-signing key. Only removing the directory by hand makes a new key.

## Moving the packages

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=84-96 pin=19babb00269e -->

The step moves every package in the cache into `build/binhost/`, replacing a file of the same
name. Because the packages are moved, not copied, `build/fs`'s cache is empty for the next build in
either image mode. Under `KDOS_IMAGE=base`, `020_cleanup.sh` empties only the stage's cache, never
`build/fs`'s.

The directory accumulates from run to run:

- Packages left by earlier runs stay.
- An incremental build adds only the packages it installed.
- A run in which nothing was built adds nothing.
- The step stops with an error only when the whole directory holds no package.

An older package left by an earlier run is indexed beside its successor, but with an empty `E:`
field. `E:` holds the [recipe hash](../17-appendices/glossary.md#recipe-hash), a fingerprint of
a port's build files. The index takes each package's recipe hash from the ports tree at the moment
the index is written, by package name (see [The index](#the-index)). It gives the hash only to the
file whose version and release match the recipe. The step then moves every file with an empty `E:`
out of the directory (see [Superseded packages](#superseded-packages)), so you never have to clear
old files by hand for the binhost to serve the current recipes.

The hash cannot catch one case: a package of the current version and release that was built from
an earlier state of the recipe. That happens when a run without the flag rebuilt the port after the
run that kept it. The kept file would carry the current hash. [The gate](#the-gate) stops the
phase on it. The next run with the flag that rebuilds the port moves the new package into the
directory, where it replaces the old file of the same name.

To get a binhost that holds nothing but this tree's builds, start from an empty `build/binhost/`
and run a build that installs every port, which means a build from an empty tree. Empty the tree
first, as [Starting from nothing](../01-preparing/build-tree.md#starting-from-nothing) describes.
Then remove the old binhost and build everything with the flag set:

```bash
rm -rf build/binhost
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS=--fresh
```

## The index

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=98-120 pin=382fd72f815f -->

The index is what a machine reads to learn which packages the binhost holds. `kpkg index --sign`
writes three things over every package in the directory:

- the index, `PACKAGES`, which is made of blocks of lines called stanzas;
- the index's signature, `PACKAGES.sig`;
- a `.sig` signature beside each package.

### Build-only needs

Some ports are needed to build other ports and not to run the system; `ports/buildonly` lists
them. The `N:` line of each stanza names the build-only ports that package needs at run time.
`--buildonly /ports/buildonly`, with `PKGDB_DIR` at the build tree's database, makes the index
write that line for each package file whose version and release are the ones installed there:

1. kpkg reads the package's run-time needs record, `/var/lib/kpkg/db/.needs/<name>`.
2. It resolves each need to the installed package that provides it.
3. It keeps the providers that `ports/buildonly` lists.

`kdos update install` follows a dependency into a build-only port only where the `N:` line names
it, so a prebuilt `kcharselect` does not pull in `cmake`. The line has three states:

- An `N:` line with names means the package needs those build-only ports at run time.
- An empty `N:` means "measured, needs none".
- A stanza with no `N:` at all is unmeasured. It keeps every edge, which means every dependency
  into a build-only port is followed, and it fails [the gates](087-gates.md) when it belongs to a
  current package.

### Reading the index back

`kpkg verify-index` then reads the index back with `KPKG_KEYRING` pointed at `build/binhost-key/`.
The one key the index was signed with is then the only key trusted, exactly as a client holding
that key would read it. A failed verification stops the phase.

### Which machines can use it

Two fields of the index limit which machines can use it:

| Field | Taken from | What a client must match |
|---|---|---|
| `B:`, the build-config hash | The environment the index is written in, which is the chroot's | The same compiler and the same `CC`, `CFLAGS`, `CXXFLAGS`, `LDFLAGS` and `KDOS_TARGET` when it runs `kpkg binhost`, or every package reads as a different build config. `kdos update install --source` builds under `/etc/kdos/chroot.env` for that reason. |
| `E:`, the recipe hash | The `PORT_REPO` the step sets: `/ports/core` and the four areas of `src/` at `/kdos/src` | The same recipe. A machine finds KDOS's own recipes under `/ports/src/<area>`, the copies [105_ports.sh](105-ports.md) stages, computes the same hash, and so takes a program of KDOS's own prebuilt like any other port. |

The index format and the rules a client applies are in
[The binary host](../../kdos/03-architecture/packaging.md#the-binary-host) and
[Signing](../../kdos/03-architecture/packaging.md#signing).

## Superseded packages

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=122-158 pin=030a919fdf55 -->

A [superseded]{.idx} package is one that no recipe in the tree makes. In the index it is a package
stanza whose `E:` is empty. That is either a file of an older version or release than its
recipe's, or a file of a port the tree has no recipe for. A stanza with an `O:` line is a
[delta](../../kdos/06-reference/glossary.md#delta), a file that holds only the difference between
two packages. A delta is never superseded, whatever its base. No client takes a superseded package
and no release publishes one.

The step moves each superseded package, with its `.sig`, to `build/binhost-superseded/`. That
directory sits beside `build/binhost/` and not inside it, because `kpkg index` lists every package
in the one flat directory it is given.

The step then indexes and verifies again. `PACKAGES`, the catalogue and the release index below
are therefore all written over the same files, and a published `PACKAGES` never names a file the
release does not carry. If every package in the directory is superseded, the phase stops.

The step prints the name of each file it moves. If it moves one by mistake (a current package whose
recipe `kpkg` could not read), move that file and its `.sig` from `build/binhost-superseded/` back
into `build/binhost/` before the next run.

## The gate

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=160-171 pin=86ec9ae4a5a3 -->

The gate is a check that the binhost matches what this build installed. `ports/binhostcheck` holds
the directory against the tree and the build's package database. It stops the phase when either
of its two checks finds a port, and prints a `FAIL` line for each kind with the first 40 names
under it:

| Finding | What it means |
|---|---|
| `missing` | A port of `/ports/core` or the four `src/` areas, not listed in `ports/unbuilt`, has no current stanza: no stanza with an `E:` and no `O:`. The build never kept a package of that recipe, because the port was installed without `KDOS_MAKE_BINHOST=1`. |
| `stale` | The port's current stanza is not the package the tree installed: the port is not installed, the installed version or release differs, `/var/lib/kpkg/db/.pkgsha/<name>` is not the stanza's `C:` (other bytes), `/var/lib/kpkg/db/.recipe/<name>` is not its `E:` (another recipe), either record is absent, or the index holds two current stanzas for the port. |

You fix both by rebuilding the named ports with the flag set. The exception is a package the tree
does not install: fix that one by moving its file and `.sig` out of `build/binhost/` instead. The
rebuild command takes the phase whose list names the port, and the port:

```bash
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
```

## The catalogue

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=173-194 pin=3b85a50dfbf5 -->

The catalogue is what lets Discover, the Plasma software centre, show the packages a binhost can
add. Discover lists them from an AppStream catalogue that sits beside the index. AppStream is the
freedesktop.org standard that software centres read to learn each application's name, description
and icon:

- A client asks for it as `binhost/swcatalog/xml/kdos-binhost.xml` and keeps it at that path under
  `/var/lib/kdos/binhost`. `kdos update fetch` downloads it through the release index below and
  verifies it against the same keys.
- The step writes it as `swcatalog--xml--kdos-binhost.xml`, a flat name, because a GitHub release
  asset cannot sit in a directory.
- It is written by `kdos-discover-catalog --origin kdos-binhost`, from the
  [kdos-discover](#port-kdos-discover) port, and names each package the index lists that this tree
  has installed. A package file in the directory whose package this tree does not have stays in
  the index and gets no catalogue entry (component).
- `kpkg sign` signs it with the index's key.

Each component carries its icon inline, base64-encoded in the custom value `KDOS::IconData`. The
icon travels with the catalogue because the machine reading the catalogue has not installed the
package the icon comes in. Discover writes it to its icon cache.

The icon is taken from this tree's hicolor theme or `/usr/share/pixmaps`. It is the icon the
metainfo names, else the desktop entry's `Icon=`. The metainfo is an application's own AppStream
description of itself, and the desktop entry is the file that tells the desktop how to show and
start it. The step takes the first of these forms that exists:

1. the icon at 64x64;
2. the icon at 48x48;
3. the scalable icon;
4. a larger PNG, scaled to 64x64;
5. a smaller PNG.

No icon over 32 KiB is taken.

A tree without `kdos-discover-catalog` gets an index and no catalogue, and Discover then offers
nothing from the binhost. How each component is read is on
[The software catalogue](086-swcatalog.md).

## The release index

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=196-214 pin=4ec3c65163a3 -->

The release index tells a machine where each file of the binhost is, and how large it is and what
its SHA-256 checksum is. It carries this tree's packages and no others: the same set `PACKAGES`
lists.

A package larger than one GitHub release asset stops the phase, and the step names the file. It
stops because a machine takes a package whole and the release could not carry it. The limit is
`SRC_PART_SIZE` from `ports/srclib.sh`: 1,900 MiB unless `KDOS_PART_SIZE` names another.

<!-- kfs:include script/phases/70_image/010_binhost.sh lines=215-228 pin=24628b21d926 -->

`kdos update` never asks for a binhost file by its name alone. It asks the [release index]{.idx},
`kdos-update.idx`, where the file is, and keeps the file only if it has the size and SHA-256 the
index gives.

The step writes the release index last, over every file in the directory but the index itself and
the public key:

| File | Path a client asks for |
|---|---|
| Each package, signature sidecar and delta | `binhost/<name>` |
| The package index and its signature | `binhost/PACKAGES`, `binhost/PACKAGES.sig` |
| The catalogue and its signature | `binhost/swcatalog/xml/kdos-binhost.xml` and `.sig` |

Every entry has the release `-`, which means "beside the index". `ports/releaselib.sh` is the
writer, the same one `ports/publish --release` uses for a release.

The index also carries a `version`, which says which tree it belongs to:

- When the image is built from a clean tagged checkout, it is the release tag (`KDOS_GIT_RELEASE`,
  which [the recipe tree](105-ports.md) stamps into `/ports/TREE` too).
- Otherwise it is the short commit hash the build records, cut to twelve characters. That is what
  a machine whose `/ports` names no release calls its tree.

`kdos update` refuses an index whose version differs from its tree's.

`kpkg sign` signs the release index with the binhost key, and `kpkg verify-pkg` reads it back
against that key alone. A machine trusting `kdos-binhost.pub` can therefore use the directory,
copied to a USB stick or served as it is, as the place `binhost =` names in
`/etc/kdos/update.conf`.

The published form spreads the files over releases `binhost-<tag>-01`, `-02`, … of at most 1,000
assets each. The format and the published form are described in
[The release index](../../kdos/03-architecture/packaging.md#the-release-index) and
[Publishing a release](../../kdos/03-architecture/packaging.md#publishing-a-release).

## What it leaves

Nothing on the image. On your machine:

| Directory | Holds |
|---|---|
| `build/binhost/` | The packages, `PACKAGES`, `PACKAGES.sig`, the per-package signatures, `kdos-binhost.pub`, the catalogue with its signature, and `kdos-update.idx` with its signature; every name flat |
| `build/binhost-superseded/` | The superseded packages the step moved out, with their signatures |
| `build/binhost-key/` | The key pair |

With `KDOS_ISO_OFFLINE=1`, [112_offline.sh](112-offline.md) makes the offline media from
`build/binhost/`. With `KDOS_ISO_SOURCES=1`, `110_iso.sh` also puts a copy of `build/binhost/` on the medium, under
`/sources/binhost`. It does so only when the same build sets `KDOS_MAKE_BINHOST=1` and the
directory holds an index. A binhost left behind by an earlier opt-in build stays off the medium.

## See also

- [The binary host](../../kdos/03-architecture/packaging.md#the-binary-host): the index, the tests a client applies and `kpkg binhost`
- [Signing](../../kdos/03-architecture/packaging.md#signing): the key rules
- [Publishing a release](../../kdos/03-architecture/packaging.md#publishing-a-release): how `ports/publish --release` puts this directory in a release
- [The package store](015-pkgstore.md): the other cache of built packages, used during a build

<!-- book-nav -->
---

*Part XV. The image, chapter 364.* Previous: [Part XV. The image](intro.md) · [Contents](../README.md) · Next: [365. The package store](015-pkgstore.md)
