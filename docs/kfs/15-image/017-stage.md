# The image stage

The build installs every package into `build/fs`. The ISO carries only the
[base]{.idx term="base image"}: the ports `ports/base` names and everything they need. A machine
installs the rest from the release's [binhost](../17-appendices/glossary.md#binhost). This step makes
the [stage]{.idx term="image stage"} the ISO is made from, and cuts it down to the base.

**Reads:** `ports/base`, `ports/buildonly`, `ports/groups` and the recipes\
**Writes:** the stage, whose changes go to `build/image-upper`

## The overlay

The stage is an [overlay](../../kdos/06-reference/glossary.md#overlay) over `build/fs`, which
`script/chroot/exec.sh` mounts at `build/image-root`. Removing a package here leaves `build/fs` as it
was, for the next build and the binhost.

This step starts the stage afresh. It writes `build/image-stage.ok` when it has finished, and every
later step is refused without that file. If you meet that error, run the whole phase again.

## KDOS_IMAGE=full

To put every installed package on the ISO, for a machine that will have no network, build with:

```bash
make build KDOS_IMAGE=full BUILD_ARGS="--phases 70_image"
```

There is no stage then. This step records the build's environment ([below](#the-facets)) and stops,
and the later steps change `build/fs` itself.

## The refusal

<!-- kfs:include script/phases/70_image/017_stage.sh lines=95-99 pin=c952a50d4071 -->

The removal below would delete most of the build if it ran on `build/fs`, so the step stops unless `/`
is an overlay.

## The removal

<!-- kfs:include script/phases/70_image/017_stage.sh lines=101-120 pin=126982674695 -->

[`script/lib/imageset.py`]{.idx} works out which packages stay. It starts from the names in
`ports/base` and follows each recipe's `depends =` line. `--check` stops the step on a name that
does not exist, and on a boxed application in `src/system/kdos-appbox/catalogue` that is also a
port. `--drop` lists the packages to remove. `kpkg remove` checks no dependency, and its output is
in `build/logs/70_image/stage-remove.log`.

A line of `ports/base` is one of these:

| Line | Means |
|---|---|
| port names | Those ports |
| `src <area>` | Every recipe under `src/<area>` |
| `phase <dir>` | Every port in that phase's list |

### The build-only list

A `depends =` line does not say whether a port is needed to build or to run. [`ports/buildonly`]{.idx}
lists the compilers, build systems, headers and generators that no running program uses, and the step
does not follow a dependency into them. A port that `ports/base` names itself stays.

Do not list a port that a program on the image runs or loads. `llvm` is not listed, because Mesa loads
it, and neither is `gcc`, whose package holds `libstdc++`.

### Putting a port on the medium

Add its name to `ports/base` and run the image phase again:

```bash
make build BUILD_ARGS="--phases 70_image"
```

To ask why a port is there or is not, run `python3 script/lib/imageset.py --why <port>`.

## The facets

<!-- kfs:include script/phases/70_image/017_stage.sh lines=122-129 pin=7880d690e92d -->

`record_build_env` writes [`/etc/kdos/chroot.env`]{.idx}: the compiler's name and version, its flags,
and every other setting a recipe's result depends on. `kdos update` loads it before each `kpkg` it
runs. Without it, the machine would count as another build configuration, no prebuilt package would
match, and a port built there could come out different. The autoconf site file and the `ninja` and
`meson` wrappers go to `/usr/share/kdos/build` for the same reason.

[`kpkg facets --strip`]{.idx term="facets"} then removes the files only a compiler or a programmer
reads: headers, static libraries, `-l` links, build-system files, manual sections 0, 2 and 3, and
documentation. gcc's compiler goes too.
[Facets](../../kdos/03-architecture/packaging.md#facets) lists the rules.

The last lines set `FACETS` to `run` in `/etc/kpkg.conf`, so later installs on the medium, and on
every machine installed from it, leave the same files out. On such a machine:

```bash
kpkg facets --list zlib                  # what zlib was installed without
sudo kdos update install --dev zlib      # put those files back
```

## What proves the base whole

Nothing in this step runs the base. [087_gates.sh](087-gates.md) stops the build when something that
stayed needs something that went. The usual causes are a dependency the recipe does not declare, and a
port wrongly listed in `ports/buildonly`. A library or port that a program loads by name needs a
`runtime =` line in the recipe.

## What it leaves

`build/image-upper`, `build/image-work` and the mount point `build/image-root`. They belong to root,
like `build/fs`.

## See also

- [The base image](../../kdos/03-architecture/packaging.md#the-base-image): what the base leaves out, and how to install it
- [Installing software](../16-wiki/updating.md#installing-software): adding a package to a machine
- [Entering the chroot](../04-chroot/entering.md#the-image-stage): how the stage is mounted

<!-- book-nav -->
---

*Part XV. The image, chapter 368.* Previous: [367. The package store](015-pkgstore.md) · [Contents](../README.md) · Next: [369. The account numbers](018-accounts.md)
