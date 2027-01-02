# Sweeping orphaned packages

`build/fs` is kept from one build to the next. When you delete a port from the tree, its package stays
installed. This step removes, before the image is made, every package that no recipe describes, and
every one whose recipe `ports/unbuilt` lists.

## Where it looks for a recipe

<!-- kfs:include script/phases/70_image/040_orphans.sh lines=33-46 pin=8429c974928b -->

`REPOS` names every place a recipe can be. A port sits directly in one of them or one
[shelf](../17-appendices/glossary.md#shelf) down. If you add a repository or a `src/` area, add it here
too, or the step removes every package from it. `testing/preflight.sh` fails when a `src/` area with a
recipe is missing from the list.

## The refusals

<!-- kfs:include script/phases/70_image/040_orphans.sh lines=51-55 pin=d347afcc6f3f -->

<!-- kfs:include script/phases/70_image/040_orphans.sh lines=80-83 pin=cbf5418de27d -->

The step removes nothing and stops the phase in two cases: when it finds no recipe under
`/ports/core`, and when more than half of the installed packages would go. Nobody deletes that many
ports at once, so the lookup itself must be broken, for example by a missing mount.

## The removal

<!-- kfs:include script/phases/70_image/040_orphans.sh lines=90-99 pin=3efdb4e20366 -->

[`kpkgdel`]{.idx} deletes the package's files and its database entry. A package that cannot be removed
gets a `[WARN]` line, stays, and does not stop the build.

A file dropped from `fs/` needs no sweep: `000_file_system.sh` removes it.

## Why it runs here

It runs before the indexes are built, so that they hold nothing from a removed package, and before
[087_gates.sh](087-gates.md).

## What it leaves

The log names each package removed, or says `no orphaned packages`.

With `KDOS_IMAGE=base`, the package goes from the [stage](017-stage.md) and stays in `build/fs`. Most
orphans are gone already, because a package with no recipe is outside the base. With `KDOS_IMAGE=full`
it is removed from `build/fs` for good.

## See also

- [Sweeping orphaned packages](../../kdos/05-developer/build-system.md#sweeping-orphaned-packages): the same rules in the build-system chapter
- [Upgrades and removals](../../kdos/03-architecture/packaging.md#upgrades-and-removals): what `kpkgdel` does

<!-- book-nav -->
---

*Part XV. The image, chapter 372.* Previous: [371. The application launchers](030-launchers.md) · [Contents](../README.md) · Next: [373. Stamping the build identity](045-identity.md)
