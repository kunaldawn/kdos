# Sweeping orphaned packages

This page explains how the build keeps a package off the image once its port has been deleted from
the tree. A [port](../17-appendices/glossary.md#port) is the directory that holds a package's
recipe: a `kpkgbuild` file and a `build.sh`. Read this page if you remove a port, or if the image
phase, `70_image`, refuses to sweep.

The build tree, `build/fs`, is built incrementally. A package that one build installs stays
installed through every later build unless something removes it. So when you delete a port from
the tree, its package stays behind, with its programs, libraries and service files. Nothing in a
package phase notices.

The step `script/phases/70_image/040_orphans.sh` removes two kinds of package before the image is
made:

- every installed package that has no recipe;
- every package whose recipe `ports/unbuilt` lists.

The sections below show how the step finds the recipes, the two cases in which it refuses to
run so that a broken lookup cannot empty the image, and what it removes.

## Where it looks for a recipe

<!-- kfs:include script/phases/70_image/040_orphans.sh lines=29-46 pin=1d210d8327cf -->

`REPOS` is the list of places a recipe can be: every repository a phase's `PORT_REPO` names, and
`src/libs`. The function `has_port` takes a package name and looks for a `kpkgbuild` in two
places in each repository: directly under the repository, and one [shelf]{.idx} down. A
[shelf](../17-appendices/glossary.md#shelf) is the subject directory a port is filed under, as
`cli` in `ports/core/cli/pv`. This is the same search
[kpkg](../17-appendices/glossary.md#kpkg), the package manager, makes itself, so
`ports/core/cli/pv` and `src/system/kdos-tools` are both found by name. See
[Where kpkg looks for a port](../../kdos/05-developer/build-system.md#where-kpkg-looks-for-a-port).

The list is written out in the script, and it must hold every place a recipe can be. If a
repository or a shelf level is missing from it, every package from there looks orphaned, and the
sweep would uninstall them all. To catch that, `testing/preflight.sh` fails when the list leaves
out a `src/` area that holds a recipe.

## The refusals

<!-- kfs:include script/phases/70_image/040_orphans.sh lines=48-75 pin=b45c37bc3f81 -->

A package is an orphan in either of two cases:

- no recipe has its name;
- its name is in `ports/unbuilt`, the list of recipes no phase builds.

A package of the second kind can only be left over from a build made before the port was listed
there. Without the sweep it would ship.

The step stops the phase before it removes anything when `/ports/core` holds no recipe at all.
That means a broken bind mount rather than an empty distribution. A bind mount makes a directory
appear at a second path, and here it is how the ports tree becomes visible to the step.

The step also stops when more than half the installed packages would go:

<!-- kfs:include script/phases/70_image/040_orphans.sh lines=77-83 pin=298e87d46e48 -->

Retiring half the system in one pass is never a port removal. It is a lookup that misses a whole
repository or shelf level. In both cases, sweeping would ship an image with most of the system
missing, so the step stops with an error instead.

## The removal

<!-- kfs:include script/phases/70_image/040_orphans.sh lines=85-101 pin=fd834092d466 -->

The step lists each orphan in the log and then removes it with [`kpkgdel`]{.idx}. That command
deletes the files the package's database entry names, and the entry itself.

A package can fail to remove, for instance because its manifest is damaged. The manifest is the
list of the package's paths that its database entry holds. The step reports the failure
with `[WARN]`, leaves the package in place, and the phase goes on. One damaged package does not stop the
image from being made.

## Why it runs here

The sweep runs before the hardware database, the manual index and the font cache are built. That
way an orphan's udev rules (the files that tell the system how to set up a device), manual pages
and fonts are not indexed into an image that does not carry them. It also runs before
[087_gates.sh](087-gates.md) checks the tree.

Files under `fs/` need no sweep. `000_file_system.sh` keeps a manifest of them and removes a path
that `fs/` has dropped.

## What it leaves

Every package the step removes is gone from the root the step runs in and from that root's package
database, `/var/lib/kpkg/db`, and so from the image. The root is the directory tree the step sees
as `/`. Which root that is depends on `KDOS_IMAGE`:

- Under `KDOS_IMAGE=base` that root is the [image stage](017-stage.md). The orphan stays installed
  in `build/fs`. A package with no recipe is outside the base, so `017_stage.sh` has usually
  removed it from the stage before the sweep runs.
- Under `KDOS_IMAGE=full` the root is `build/fs`, and the orphan is gone for good.

The log names each package removed. On a tree that matches the recipes, it prints
`no orphaned packages`.

## See also

- [Sweeping orphaned packages](../../kdos/05-developer/build-system.md#sweeping-orphaned-packages): the same rules in the build-system chapter
- [Upgrades and removals](../../kdos/03-architecture/packaging.md#upgrades-and-removals): what `kpkgdel` does
- [Files gone from fs/ are removed](../03-bootstrap/000-file-system.md#files-gone-from-fs-are-removed): the counterpart for `fs/`

<!-- book-nav -->
---

*Part XV. The image, chapter 368.* Previous: [367. The application launchers](030-launchers.md) · [Contents](../README.md) · Next: [369. Stamping the build identity](045-identity.md)
