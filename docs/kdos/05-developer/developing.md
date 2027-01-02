# Developing

This chapter takes you from a fresh clone to a system you can boot, and then shows the shortest build
for each kind of change. [How KDOS is built](how-kdos-is-built.md) tells the same build as one story,
and [The build system](build-system.md) explains the machinery. KDOS's own words are in the
[glossary](../06-reference/glossary.md).

```sh
git clone https://github.com/kunaldawn/kdos && cd kdos
git config core.hooksPath script/hooks    # the pre-push check, once per clone
make fetch                                # every source; needs the network
make build                                # build/iso-build/kdos.iso; many hours
make run                                  # boot it in a virtual machine
```

After a change, rebuild only what changed: see [Rebuilding one thing](#rebuilding-one-thing).

## What a development machine needs

The build runs in a container, so you need no compiler for Rust, Go, Node, Python or Haskell, and no
step needs `sudo`. Take the rows for the steps you run:

| Need | For |
|---|---|
| Docker or Podman, rootful or rootless | `make build`, vendor bundles, the rig, `make plasmatest` |
| `curl`, `sha256sum`, `xz` | `make fetch`, `make sdk-pull` |
| `git`, `curl`, Python 3 | The pre-push hook |
| A C compiler | `make fetch-check`, `make snapshots`, `make updates`, `ports/publish`, `testing/preflight.sh`, `testing/selftest.sh` |
| `fuser` (psmisc) | The check that no virtual machine is using the ISO. Without it nothing stops a build from rewriting one in use |
| QEMU, `/usr/share/ovmf/OVMF.fd`, `/dev/kvm` | `make run`, `make rundisk` |
| Docker and the NVIDIA Container Toolkit | `make run-hw`, `make rundisk-hw` |
| `/dev/kvm` and a container engine | [The rig](testing.md#the-qemu-rig). Rootless Podman needs the crun runtime for it, or an ACL on `/dev/kvm` naming you |
| The SDK image and a binhost of this tree | `make plasmatest`; see [The machine where nothing is skipped](testing.md#the-machine-where-nothing-is-skipped) |

The first `make build` also needs the network, for the builder image of about 650 MB. After
that, and after `make fetch`, the build itself uses no network.

**Disk.** The upstream sources for the current tree take about 42.7 GB in `ports/.srccache/`. A
complete build adds about 70 GB under `build/`, and a [binhost](../06-reference/glossary.md#binhost)
about 18 GB more. [Snapshots](build-system.md#snapshots) take more again, and are off unless you ask
for them.

**Permission to use Docker, or rootful Podman, is equivalent to root on that machine.** With a rootful
engine `build/fs` also belongs to root, so reading or deleting it takes root or a container.

## Getting the source

`git clone` gives you the recipes, the patches and KDOS's own code. `make fetch` downloads the
upstream sources and checks each against the `sha256 =` line of its recipe. Run it again after you
pull or switch branches: it downloads only what is new. `make fetch-check` tells you offline whether
anything is missing or damaged.

The hook that `core.hooksPath` turns on stops a push that would break the tree for others. See
[The pre-push check](#the-pre-push-check).

## The first build

```sh
make build
```

On a terminal it first asks whether to start fresh or from a snapshot; press `Enter` for a first
build. Run it in `tmux` or `screen`, because a build dies with the shell that started it. For plain
lines in a log file, use `make build BUILD_ARGS=--plain > build.log`.

These variables go on the command line, as in `make build KDOS_JOBS=8`. The first four change how the
build runs and not what it produces:

| Variable | Effect |
|---|---|
| `KDOS_JOBS=N` | How many compile jobs run at once, and a CPU cap of the same size. The default is every thread, held to one job for each 2 GiB of memory. Lower it when a large port is killed for lack of memory |
| `KDOS_CPU_SHARES=N` | The build's weight against other programs, `256` by default |
| `KDOS_CCACHE=0` | Turns the compiler cache off |
| `KDOS_PKG_STORE=1` | Reuses a package built before from exactly the same inputs. `check` builds it all the same and logs any difference. Use `0`, the default, or `check` for a release |
| `KDOS_MAKE_BINHOST=1` | Keeps every package, as a signed binhost in `build/binhost/` |
| `KDOS_NO_BINHOST='<reason>'` | On a `release/*` branch or a release tag `make build` refuses to start without `KDOS_MAKE_BINHOST=1`. This lets one run through |
| `KDOS_IMAGE=full` | Puts every package on the ISO, not only the [base](../03-architecture/packaging.md#the-base-image) |
| `KDOS_ISO_COMP=zstd:3` | Packs the image faster and larger. For the rig, never for a release |
| `KDOS_ISO_GATE=0` | Allows a base ISO over the release limit |
| `KDOS_ISO_SOURCES=1` | Writes `build/iso-build/kdos-sources.iso`, with the sources on it |
| `KDOS_ISO_OFFLINE=1` | Writes the [offline media](#the-offline-media). Needs a binhost of the same build, and does not go with `KDOS_ISO_SOURCES=1` |
| `KDOS_PACK_KDOS=1` | Puts this system on the ISO as a base pack, so that `kdos-box create ports base=pack:kdos` gives you a clean KDOS to build ports in |
| `KDOS_SDK_IMAGE=1` | Writes the [SDK image](build-system.md#the-sdk-image) |

[The build system](build-system.md#env--i-means-every-variable-must-be-named) lists the rest with
their values and defaults.

If `make build` says that the ISO is in use, shut the virtual machine down, or override it with
`ALLOW_ISO_IN_USE=1`. The guest would then get I/O errors.

### Container engines and the builder image

`KDOS_ENGINE=docker` or `podman` chooses the engine. Unset, `script/lib/engine.sh` takes Docker when
its daemon answers, and Podman otherwise. `make run-hw` always uses Docker.

`KDOS_BUILDER` chooses the image the build runs in:

- **`kdos`**, the default, is the KDOS SDK that `ports/sdk.idx` pins by size and SHA-256. `make build`
  downloads it once, and a file that does not match the pin is deleted. The pinned SDK comes from an
  earlier release than the tree.
- **`alpine`** builds `os-dev` from the `Dockerfile`. This trusts no KDOS binary, and is the way to
  check that the packages come out the same in either image.

```sh
make build KDOS_ENGINE=podman
make build KDOS_BUILDER=alpine
make sdk-load SDK_FILE=build/sdk/kdos-sdk-v0.3.tar.xz      # an SDK of your own
make build KDOS_SDK=localhost/kdos-sdk:v0.3
make sdk-shell                                             # a root shell in the builder image
```

`KDOS_SDK_BASE` replaces the download address with a mirror, or with a `file://` directory that holds
`<release>/<asset>`.

## The phases

The build runs thirteen phases in order, from `00_cross` to `70_image`. You name them in options such
as `--phases` and `--continue-from`, by directory (`41_system`) or short name (`system`).
[The build system](build-system.md#phases) lists them and what each one builds.

## Make targets

`make help` lists every target. `make check` runs every check that needs no build. To pass options to the
tool behind a target, set its variable: `SELFTEST_CC`, `PLASMATEST_ARGS`, `KFSCHECK_ARGS`, `ATSPI_ARGS`,
`SESSION_ARGS`, `PROBE_ARGS`, `QUICK_ARGS` or `UPDATECOMPAT_ARGS`.

| Target | Does |
|---|---|
| `build` | The whole build. `BUILD_ARGS` reaches the [orchestrator](build-system.md#flags) |
| `fetch`, `fetch-check` | Download every source; say offline what is missing or damaged |
| `sdk-pull`, `sdk-load`, `sdk-shell` | Download the pinned SDK; load the archive `SDK_FILE`; open a shell in the builder image |
| `snapshots` | List the phase snapshots |
| `updates` | Look for newer upstream releases, for all ports, or for one with `PORTUP_ARGS="--check curl"` ([Checking for new versions](writing-ports.md#checking-for-new-versions)) |
| `run`, `rundisk` | Boot the ISO, or the disk `build/kdos.qcow2` |
| `run-hw`, `rundisk-hw` | The same with the host's graphics card |
| `debug-boot` | Boot the kernel and initramfs directly, with the serial console on your terminal |
| `cleandisk` | Replace `build/kdos.qcow2` with an empty disk of `KDOS_DISK` |
| `cleanbuild` | Empty `build/` except `snapshots`, `ccache`, `pkgstore`, `keys` and `binhost-key` |
| `clean` | Empty `build/` except `keys` and `binhost-key` |
| `check`, `preflight`, `selftest`, `selftest-asan`, `plasmatest` | The checks; [Testing](testing.md) says what each proves |
| `docscheck`, `anchorcheck`, `booknav`, `kfscheck`, `sitecheck` | The checks of the two books and the site |
| `phaseclosure`, `clicheck`, `defaultscheck`, `xdgcheck`, `lnfcheck`, `aboutcheck`, `atspi-selftest`, `updatecompat` | The other checks that `check` runs |
| `depdrift`, `debuginfo`, `unowned`, `linkcheck`, `entrycheck`, `netnames` | Checks of a finished `build/fs`, which need read access to it |
| `booknav-write` | Rewrite the chapter footers of both books |
| `book` | Render *KDOS from Scratch* into `build/kfs` |
| `book-data` | Rewrite that book's data, `docs/kfs/data`, from a built tree |
| `book-stamp` | Rewrite `docs/kfs/data/recipes.stamp` alone; needs no build |
| `site` | Write `README.md` and the pages of kdos.dev |
| `quick` | Rebuild the ports in `QUICK` and patch them into a booted ISO ([The fast loop](testing.md#the-fast-loop)) |
| `session-probe`, `shots`, `atspi` | Boot the ISO in the rig: measure and check the session, photograph it, or compare its accessibility trees |
| `rig-image`, `devdeps-image` | Build the rig's container; build the development container and run the self-test in it |
| `publish`, `publish-dry`, `publish-check`, `publish-plan`, `publish-describe`, `publish-rehome`, `publish-retire`, `publish-orphans` | The [source archive](writing-ports.md#publishing-sources). `PORTS` and `PUBLISH_ARGS` narrow them |
| `release-image`, `release-check`, `freeze`, `release`, `release-publish`, `audit-release` | [Cutting a release](#cutting-a-release); each takes `TAG` |

**`make clean` cannot remove `build/fs`** after a rootful build, because it belongs to root, and the
next build runs on the old tree. Remove it from a container:

```sh
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" rm -rf /b/fs
podman unshare rm -rf build/fs          # under rootless Podman
```

**Run `make book-stamp` after every change to a recipe, a `kfs.md`, a phase list, `ports/shelves`,
`ports/sources.idx`, `fs/etc/os-release` or a file that a page of *KDOS from Scratch* includes.** The
stamp covers all of them, and `kfscheck` and the pre-push hook fail while it is stale. After a build,
run `make book-data` instead.

`make book` takes about two minutes. It uses the pandoc and typst inside `BUILDFS`, `build/fs` by
default; `KFS_PANDOC` and `KFS_TYPST` name others:

```sh
make book BUILDFS=../kdos/build/fs
make book KFS_PANDOC=pandoc KFS_TYPST=typst
```

`KFSGEN_ARGS` and `KFSRENDER_ARGS` reach the two halves of the renderer.

**To build several ports at once**, pass `--port-jobs`:

```sh
make build BUILD_ARGS="--port-jobs 3"
```

2 or 3 is the useful range. It helps in phases with many small ports, and costs memory. See
[Building a package phase by level](build-system.md#building-a-package-phase-by-level).

## Running the result

```sh
make run                       # plain graphics
make run-hw                    # the host's graphics card
make run KDOS_RES=2560x1440    # another screen size; the default is 1920x1080
```

The guest gets 4 GB of memory, every CPU, a network and, where your QEMU can play sound, a sound
card. Its serial console prints on your terminal.

With plain graphics KWin draws in software, and [Phosphor
mode](../02-user-guide/theming.md#phosphor-mode) refuses to start. `make run-hw` has it.
`KDOS_QEMU_DISPLAY` changes that window: `gtk,gl=es` makes the guest follow its size, and
`egl-headless` shows none.

`make run` attaches `build/kdos.qcow2`, a sparse disk of 192 GB that it creates when missing, or of
the size `KDOS_DISK` gives. Two system slots need at least 30.5 GiB with the default swap and
26.5 GiB with none. After you install to the disk, `make rundisk` boots it.

To debug an early boot, run `make debug-boot`. It shows only kernel errors. For every kernel message,
choose `KDOS Live (verbose)` in the boot menu under `make run`.

## Where the build puts things

| Path | Holds |
|---|---|
| `build/fs` | The root filesystem. Owned by root |
| `build/iso-build/` | `kdos.iso`, and `kdos-sources.iso`, `kdos-full.iso` or `volumes/` when asked for |
| `build/logs/<phase>/` | One [log](build-system.md#step-logs) for each step |
| `build/snapshots/` | The [snapshots](build-system.md#snapshots), and `timings.json` |
| `build/.snap-lineage/` | What the next snapshot is compared with |
| `build/ccache/` | The compiler cache, up to 20 GB |
| `build/pkgstore/` | The package store; `build/logs/pkgstore-check.log` is [what its check found](testing.md#reading-pkgstore-checklog) |
| `build/mark/`, `build/cross/`, `build/tmp/` | The markers, toolchain and scratch of the first two phases |
| `build/image-upper/`, `image-work/`, `image-root/`, `image-stage.ok` | The [image stage](build-system.md#the-image-stage). Owned by root |
| `build/image-ports/` | The ports tree that goes onto the image |
| `build/image-ledger` | [Every package on the image](build-system.md#the-image-ledger-and-the-size-gate), largest first |
| `build/binhost/` | The signed binhost. Each run adds to it |
| `build/binhost-superseded/` | Packages that newer ones replaced. Nothing reads it |
| `build/keys/`, `build/binhost-key/` | The signing keys. **Back these up:** every installed machine trusts them |
| `build/sdk/` | SDK archives, downloaded or made |
| `build/kdos-base/` | The base pack |
| `build/kfs/`, `build/site/` | *KDOS from Scratch* and kdos.dev, rendered |
| `build/release/<tag>/`, `build/freeze/` | What a release uploads, and its list of sources |
| `build/fetch-home/` | The home directory of the fetch container |
| `build/kdos.qcow2` | The virtual machine's disk |
| `build/.kdosbuild`, `build/.devplan.json` | The compiled orchestrator, and the last [build plan](build-system.md#build-plans) |

**Do not change the owner of `build/fs`.** That clears every setuid bit, and the next image would
refuse every password and start no container.

Some tools keep compiled helpers under `ports/`: `.kpkgbin/`, `.portup` and `.portup-tools/`. They
run only with the C library they were built against. When you have run `ports/fetch`, `ports/publish`
or `ports/update` yourself inside an Alpine container, delete the three before you run them on your
machine, and the other way round. Otherwise every recipe is reported as unreadable, or the shell says
`No such file or directory`. Delete files a container left as root from a container.

`ports/.srccache/` is not one of these. It is plain data, and works everywhere.

## Where sources come from

Git holds no upstream source. `make fetch`, through `ports/fetch`, looks for each file a recipe names
in this order, and takes the first copy whose SHA-256 is right:

1. The port's own directory.
2. The cache, `ports/.srccache/`.
3. The [source archive](../06-reference/glossary.md#source-archive): the releases `sources-1`,
   `sources-2` and on of `kunaldawn/kdos`, where `ports/sources.idx` says which file is where.
4. The recipe's `source =` address.
5. For a [vendor bundle](../06-reference/glossary.md#vendor-bundle) only, generation
   [in a container](build-system.md#fetching-sources-in-a-container).

```sh
ports/fetch curl                       # one port, by its bare name
ports/fetch --check                    # offline: what is missing or damaged
ports/fetch --tree ../other-checkout   # fetch for another checkout, with this one's cache
```

A stopped download continues at the next run. The cache survives `make clean`, and deleting it costs
a full download and nothing else. Port directories hold hard links into it, so it takes no extra
space on the same filesystem.

A file with no hash yet, right after you change `version =`, comes from upstream only, with a
warning. When you move to another version, the next fetch removes the old file from the port
directory if the cache has it. Another copy stays, and `testing/preflight.sh` lists it: delete it,
because a file no `sha256 =` line names changes the
[recipe hash](../03-architecture/packaging.md#e--the-recipe-hash) and rebuilds the port.

Each line of `ports/sources.idx` is a hash, a release, the asset's name there and the file's own
name. A file larger than 1900 MiB is stored in parts, and its line ends with their hashes. The
archive keeps what old recipes name, so an old checkout can still be built after upstream has gone.
[Publishing sources](writing-ports.md#publishing-sources) says how a new source gets there.

| Variable | Effect |
|---|---|
| `KDOS_SOURCES_BASE` | Where the archive is. Empty uses upstream only; a directory is read as `<dir>/<tag>/<asset>` |
| `KDOS_SOURCES_REPO` | The repository that holds it, `kunaldawn/kdos` |
| `KDOS_SOURCES_INDEX` | The index, `ports/sources.idx` |
| `KDOS_SRCCACHE` | The cache. Point two checkouts at one path to share it |
| `FETCH_JOBS` | Ports fetched at once: 8 under `make`, 1 for `ports/fetch` alone |
| `KDOS_FETCH_HOST=1` | Make vendor bundles with your machine's toolchains, with no container |
| `KDOS_FETCH_BUILDER=debian` | Make them in the Debian image instead of the SDK |
| `KDOS_ALLOW_UNVERIFIED=1` | No warning for a file with no hash |

### The pre-push check

The hook makes four checks before each push and stops at the first that fails:

| Check | Fix | Skip with |
|---|---|---|
| Every port is at `ports/core/<shelf>/<name>/`, on a listed shelf, and its name is unique | Move or rename the port | `KDOS_SKIP_LAYOUT_CHECK=1` |
| Every new or changed patch has a `Subject:` line | Add one | `KDOS_SKIP_PATCH_CHECK=1` |
| The books, the recipe stamp and `README.md` match the tree | `make book-stamp`, `make site` | `KDOS_SKIP_BOOK_CHECK=1` |
| Every source a new recipe names, and the SDK that is pinned, can be downloaded | `ports/publish <port>`, then commit `ports/sources.idx` | `KDOS_SKIP_PUBLISH_CHECK=1` |

The book check reads your working copy, so push from a checkout of what you are pushing. The last
check needs the network, and refuses the push when it cannot reach the archive.

`core.hooksPath` replaces `.git/hooks` entirely, including hooks of your own there. See also
[the pre-push hook](writing-ports.md#the-pre-push-hook).

## Rebuilding one thing

A full build takes hours, and almost no change needs one. Find what you changed:

| Changed | Run |
|---|---|
| Something under `fs/` | `make build BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"` |
| One port | `make build BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"` |
| KDOS's desktop code, or a Plasma module that `50_desktop` lists | `make build BUILD_ARGS="--phases 50_desktop,70_image --rebuild <port>"` |
| A KDE Frameworks release | `make build BUILD_ARGS="--continue-from 41_system"` |
| A Plasma or Gear release | `make build BUILD_ARGS="--continue-from 43_toolkits"` |
| The book, or the installer | `make build BUILD_ARGS="--phases 41_system,70_image"` |
| A library under `src/libs/` | `make build BUILD_ARGS="--phases 10_bootstrap,41_system,42_graphics,43_toolkits,50_desktop,70_image --steps 10_bootstrap:120_kpkg.sh,10_bootstrap:130_kinstall.sh"` |
| Only the image steps | `make build BUILD_ARGS="--phases 70_image"` |
| The same, for the rig | `make build KDOS_ISO_COMP=zstd:3 BUILD_ARGS="--phases 70_image"` |
| `site/` | `make site` |
| Many things, since a build of a known commit | [`testing/passplan.sh <commit>`](#everything-since-a-build) |
| Nothing: resume a run you quit | `make build BUILD_ARGS="--continue-from <the phase it stopped in>"` |

**Add `KDOS_MAKE_BINHOST=1` to every one of these when you keep a binhost.** Without it the package
you rebuild is not kept, and the binhost goes on offering the old one.

Leave `70_image` out when you only want the package. To look at a change in a running system without
an image, use [the fast loop](testing.md#the-fast-loop).

**Which phase?** The one whose list names the port:

```sh
grep -rlx '<port>' script/phases/*/packages*
```

When two lists name it, use the later one only, since a selected phase rebuilds the port each time it
installs it. `gmp`, `mpfr`, `mpc` and `xxhash` are on no list, and `20_selfhost` installs them.

**A change in `src/libs/` rebuilds every program of KDOS's own**, not only those that use the library.
They need no `--rebuild`. The two `10_bootstrap` steps in that row are for `kpkg` and `kinstall`; leave
them out when your change touches neither. To compile the installer into the tree again after a
change of its own, name its step: `--steps 10_bootstrap:130_kinstall.sh`.

**A KDE release moves as a family.** Change every recipe of KDE Frameworks, of Plasma or of Gear in
one change; preflight refuses a tree with two releases of one family. Then make sure that what is
tied to that release still builds: the patches to its modules, and for Plasma `kdos-discover`,
`ksystemstats-kdos` and `plasmoid-kdos-privacy`. `ls ports/core/*/*/*.patch src/*/*/*.patch` lists
the patches, and `testing/plasmatest.sh` builds and tests KDOS's Qt ports.

**The book on a machine** is the port `kdos-doc`. It renders `docs/kdos` to `/usr/share/doc/kdos` and
makes a manual page for each KDOS command, from its row in
[the command index](../06-reference/command-index.md) and the section that row links. That gives the
book four rules, and the build or the self-test fails on a breach:

- A row links the section that documents the command, never a whole chapter. A manual page has at most
  5,000 words.
- The linked section must exist.
- A preformatted line in such a section has at most 72 columns.
- The row's description becomes the page's NAME line, so it must make sense read alone.

*KDOS from Scratch* is the port `kdos-kfs`. It is not on the base image; a machine adds it with
`sudo kdos update install kdos-kfs`.

**kdos.dev and `README.md` have one source**, the pages under `site/`. Edit those and run `make site`.
An edit to `README.md` alone is undone by the next run.

- `site/home.md` is the homepage, `site/pages/NAME.md` the page `/NAME/`, and `site/news/TAG.md` a
  release's page. `site/menu.md` is the menu, and also the bar above both books.
- A link starts with `page:`, `book:`, `kfs:`, `repo:` or `asset:`. A number is a `{{NAME}}` that the
  script reads from the tree. A dead link or an unknown name stops the run. The comment at the top of
  `script/site/mksite.py` describes both, and the page blocks.
- The pictures in `site/assets/art/` are generated. When their inputs change, run
  `python3 site/art/genart.py`, which needs Pillow. `--check` says whether they are current, and
  `--fonts` also writes the web fonts.
- To look at the result, run `python3 -m http.server -d build/site`.

A push to `main` renders the site and both books and publishes them
(`.github/workflows/books.yml`). The pandoc and typst versions in that file follow the two ports, so
change them together. The repository's Pages source must be *GitHub Actions*.

### Everything since a build

When `build/fs` was built from one commit and the checkout has moved on by many, let the planner
work out what to run:

```console
$ testing/passplan.sh 4dd4a1091
# 10_bootstrap:120_kpkg.sh  (src/libs/libkpkg/kp_vercmp.c)
# 41_system: 11 port(s) — kdos-bb kdos-boxinit kdos-doc kdos-icons …
# continue from 41_system (kdos-bb)
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--phases 10_bootstrap --steps 10_bootstrap:120_kpkg.sh"
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--continue-from 41_system"
```

It reads git and builds nothing. Run the `make` commands it prints, in that order, from a terminal.

- `--make VAR=VALUE` adds a variable to every command, and `--last VAR=VALUE` to the last one only.
- `-v` lists every port with the path that made it count.
- A `# not planned:` line names a change that no command covers: the build machinery, a toolchain
  step, or a port that was removed.

**When a library's soname changes, build from scratch instead.** A port whose own recipe did not
change is not rebuilt, and would still look for the old library.

### Building from scratch

`--fresh` does not build from nothing: it runs every phase on the tree you have, and skips what is
done. To start from nothing, first delete the old tree from a container:

```sh
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" rm -rf \
    /b/fs /b/mark /b/cross /b/tmp /b/logs /b/iso_root /b/iso-build /b/initramfs \
    /b/initramfs.cpio.gz /b/ucode /b/ucode.cpio /b/image-upper /b/image-work \
    /b/image-root /b/image-stage.ok
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS=--fresh
```

**Do not use `make cleanbuild` or `make clean` for this.** Both also delete `build/release`,
`build/binhost` and `build/image-ledger`, and the next release needs the slot images in
`build/release`.

The old snapshots describe the old tree. Delete them too, unless you want to go back to it. This
keeps `timings.json`:

```sh
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" \
    sh -c 'rm -rf /b/snapshots/[0-9][0-9]_* /b/snapshots/.held /b/.snap-lineage'
```

Expect the build to take a day or more. Give the same variables each time you restart it, as in
`make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--continue-from <phase>"`.

## Things to avoid while a build runs

- **Do not edit a port while it is being built.** The package would be compiled from a mix of the two
  versions. An edit to a port that is still waiting is fine.
- **Do not run an early phase again with `--snapshot` on a tree that is past it.** The early phase's
  snapshot would be replaced by the later tree. Resume with `--continue-from` and the phase the run
  stopped in.
- **Do not start a long build from a shell that may close.**

## Working without a build at all

```sh
testing/preflight.sh                  # the wiring: recipes, lists, scripts
testing/selftest.sh                   # the libraries, daemons and programs in C
testing/devdeps-image.sh plasmatest   # the Qt code, in the development image
```

The first two take a few minutes each and catch most mistakes that a build would find hours later.
[Testing](testing.md#what-each-tool-proves) says what each check proves.

## When a build fails

1. Read the log of the failed step, under `build/logs/<phase>/`. In the failure panel, `O` opens it.
2. Look the error up in [Build troubleshooting](build-troubleshooting.md).
3. If a configure script failed, read the port's `config.log`. The source of a failed port stays in
   `build/fs/var/cache/kpkg/work/<name>/<name>-<version>/`, which only root can read.
   `C compiler cannot create executables` rarely means what it says; the log has the real error.
4. Run `testing/preflight.sh` for a missing dependency or an unlisted port.

Fix the cause while the failure panel is open and press `R`. The phase runs again with your fix, and
the build goes on. After you have quit, use `--continue-from`. See
[Retrying a failed phase](build-system.md#retrying-a-failed-phase).

## Cutting a release

This is for whoever publishes KDOS. A release is a git tag `v<digit>…` and the GitHub release of that
tag, which holds the base ISO, the signed recipe tree, a list of source hashes and a signed checksum
list. Beside it go two pre-releases that machines update from: the binhost, and the slot image.
[Publishing a release](../03-architecture/packaging.md#publishing-a-release) explains how a machine
reads them.

```sh
kpkg keygen build/keys/kdos-release         # once, ever, and before the build
$EDITOR ports/RELEASE fs/etc/os-release     # the notes, and VERSION and VERSION_ID without the v
git add ports/RELEASE fs/etc/os-release && git commit -m "RELEASE: <tag>"
git tag <tag> && git push origin <tag>
git switch --detach <tag>
git status --porcelain                      # must print nothing
make fetch && make build KDOS_MAKE_BINHOST=1
grep 'names release' build/logs/70_image/*_ports.sh.log
make release-image TAG=<tag>                # the slot image
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--phases 70_image --steps 70_image:110_iso.sh"
testing/rclanes.sh build/rc                 # as root: the release as a candidate
make updatecompat                           # the last release's update client reads it
make release-check TAG=<tag>                # uploads nothing
make release TAG=<tag> PUBLISH_ARGS=--dry-run
make release TAG=<tag>                      # a draft
make release-publish TAG=<tag>              # public and Latest
```

Uploading needs a token in `$KDOS_SOURCES_TOKEN` or `~/.config/kdos/sources-token`, which only you may
be able to read.

**Before the build:**

- Make the key first. The image carries its public half, and an image built without it accepts no
  recipe tree.
- `ports/RELEASE` is the release's notes, at most 16 KiB of Markdown with no top-level title.
- The tag must be the only release tag on the commit, and no branch on `origin` may have its name.
- Any change in the checkout, an untracked file included, makes an image that names no release. The
  `grep` above must print `/ports/TREE names release <tag>`.
- After a version bump on a tree that is built already, run `10_bootstrap:000_file_system.sh` again,
  or the build stops with `FATAL: release <tag> but /etc/os-release says …`.
- Keep the compiler version and the flags in `script/env/` the same as in the last release. Machines
  judge the new packages by that [hash](../03-architecture/packaging.md#b--the-build-config-hash),
  and with another one `kdos update` refuses the update. Compare `grep -m1 '^B:'
  build/binhost/PACKAGES` with the last release's.

**Every build of a release needs `KDOS_MAKE_BINHOST=1`**, narrow rebuilds and restarts included. The
ISO and the binhost of one build belong together: the ISO carries the base alone, and everything else
is installed from the binhost. A run without the flag leaves an old package there, and the next run
stops with `FATAL: /kdos/build/binhost is not this tree's build`.

**The ISO step runs twice** because the ISO records the slot image it belongs to, and that image is
made from the finished build. A machine installed from an ISO without the record cannot take the next
release as a [delta](../06-reference/glossary.md#delta).

**If the ISO is over 2,040 MiB** the build fails. Take something out of `ports/base`;
[the image ledger](build-system.md#the-image-ledger-and-the-size-gate) shows what is large.
`KDOS_ISO_GATE=0` only makes an image you cannot release.

**If a bump does not build**, go back to the released recipe with
`ports/update --revert --from <last release's tag> --reason <text> <port>` and rebuild the port
([Reverting a bump](writing-ports.md#reverting-a-bump)). Without `--from` you get the recipe of v0.2.
Never copy an old package into
`build/binhost`: it is linked against the old libraries.

**`make release-check`** prints each item as `ok` or `FAILED` with what to do, and exits 1 when one
failed. It checks the tag and a clean tree, the version, the notes, the `/etc` lists of earlier
releases, the binhost, the slot image, the keys, the ISO's size and its record, and the candidate. It
also fails when the security database, `src/system/kdos-tools/secdb/secdb.txt`, is 120 days old or
more.

**The slot image.** `make release-image` writes `build/release/<tag>/image` with the same engine and
builder image as the build. Use the engine that built `build/fs`. It makes no delta. For one, run the
script as root and name the earlier release's image directory, which you kept in `build/release`:

```sh
script/release-image.sh --root build/fs --upper build/image-upper --out build/release/<tag>/image \
    --key build/keys/kdos-release.key --version <tag> --prev build/release/<earlier tag>/image
```

`--prev-root <dir>`, the earlier release's unpacked root, makes the delta smaller.

**The candidate.** An installed machine reads the new release with the update program it already has.
`testing/rclanes.sh build/rc` therefore writes the build as an update source in `build/rc`, and
`make updatecompat` runs the published client against it
([updatecompat.sh](testing.md#updatecompatsh)). With no candidate `make updatecompat` passes without
having run the client, so look for `build/rc` first. `rclanes.sh` needs root, for which you can use
the builder container. There it must run the tree's own `kpkg`, which `KPKG_BIN` names:

```sh
docker run --pull=never --rm --privileged --network none -v "$PWD:/workspace" -w /workspace \
    -e OWNER="$(id -u):$(id -g)" "$(script/lib/sdk.sh builder)" sh -c 'cp build/fs/usr/bin/kpkg /root/kpkg &&
    touch /root/kpkg && KPKG_BIN=/root/kpkg bash testing/rclanes.sh build/rc; chown -R "$OWNER" build/rc'
```

**`make release`** checks everything again, signs it and uploads a draft that only the repository's
writers see. Nothing is uploaded when a check fails.

- Run it again after an interruption: what is uploaded already is kept.
- An asset there with other contents stops it with exit 2. Delete that asset by hand, and only while
  the release is a draft.
- The binhost and the slot image become public at once, as the pre-releases `binhost-<tag>-01` and on,
  and `image-<tag>`.
- `--no-binhost`, `--no-image` and `--unsigned` leave a part out, and `--sdk <path>` adds the SDK
  image. Pass any of them in `PUBLISH_ARGS`.
- The notes are made from `ports/RELEASE`. Read them first in `build/release/<tag>/notes.md`, which
  the dry run writes.

**`make release-publish`** makes the draft public and Latest, and then checks that it can be reached.
From then on a run that would change its checksum list is refused. Machines are offered the release the
next time somebody looks for updates. GitHub then renders *KDOS from Scratch* from the tag and attaches
it to the release.

If you released an SDK with `--sdk`, commit its pin to `ports/sdk.idx` now, as
`<sha256> <size> <tag> kdos-sdk-<tag>.tar.xz localhost/kdos-sdk:<tag>`. The next tree then builds in it.

**How people check a download.** The release's notes give these commands, and the key id to compare:

```sh
grep ' kdos-<tag>.iso$' SHA256SUMS | sha256sum -c
{ printf 302a300506032b6570032100; cut -d' ' -f2 kdos-release.pub; } | xxd -r -p > kdos-release.der
awk '$2=="<keyid>"{print $3}' SHA256SUMS.sig | xxd -r -p > SHA256SUMS.sig.bin
openssl pkeyutl -verify -pubin -keyform DER -inkey kdos-release.der -rawin -in SHA256SUMS \
    -sigfile SHA256SUMS.sig.bin
```

On KDOS, `KPKG_KEYRING=<dir holding kdos-release.pub> kpkg verify-pkg SHA256SUMS` does the signature
check. A key downloaded beside the list proves only that the two agree, so compare the key id with a
copy you got another way.

**The source list.** `make freeze TAG=<tag>` writes `build/freeze/sources-<tag>.sha256`, every source
the tag's recipes name, and fails when the archive lacks one. `make release` does this by itself.

Leave GitHub's immutable releases **off** on `kunaldawn/kdos`. They would close each volume of the
source archive at its first publication.

### The offline media

A release can carry its packages for machines with no network: the full offline ISO, and volumes that
a FAT32 stick holds ([what each is](../03-architecture/packaging.md#the-offline-media)). Make them
after the live ISO, from the same tag, and add them while the release is still a draft:

```sh
make build KDOS_MAKE_BINHOST=1 KDOS_ISO_OFFLINE=1 \
    BUILD_ARGS="--phases 70_image --steps 70_image:112_offline.sh"
M="--volumes build/iso-build/volumes --full-iso build/iso-build/kdos-full.iso"
make release TAG=<tag> PUBLISH_ARGS="$M --dry-run"
make release TAG=<tag> PUBLISH_ARGS="$M"
make release-publish TAG=<tag> PUBLISH_ARGS="$M"
```

**Pass the same two options on every later run for the tag**, `make release-publish` included. A run
without them is refused, because its checksum list would leave the files out.

Together the two take a little over twice the size of the binhost. The step stops with a `FATAL:`
line when the live ISO and the binhost do not belong together. `script/app-volumes.sh <binhost dir>
<output dir>` writes the volumes alone, with no container.

The full ISO is uploaded in parts. People download it with the script the release carries, which
checks every part, continues a stopped download and joins them:

```sh
sh kdos-get-full.sh <tag>
```

It needs curl or wget, OpenSSL 3 and `xxd`. `-d DIR` names the directory, `-k KEYID` another key, and
`--remove-parts` deletes the parts at the end.

### Auditing a published release

```sh
make audit-release TAG=<tag>
```

This needs no token and changes nothing. It fails unless the release is Latest, its checksum list and
update index download from the tag's address, and no public release of that title sits on an
`untagged-<hex>` tag. Machines read the tag's address, so a release GitHub has detached from its tag
is broken for them even though its page opens.

### Withdrawing a release

```sh
ports/publish --withdraw <tag> --dry-run     # what would go
ports/publish --withdraw <tag>               # type <tag> to confirm
```

This deletes the release, its binhost and slot image, any detached draft of it and their tags from
GitHub. **There is no way back.** It exits 1 and names what is left when something did not go; run it
again. Delete the tag in your clone with `git tag -d <tag>`.

A machine that already fetched the release keeps it. To fix a public release, publish a new tag.

## Writing for the books

These rules hold for every page of both books and for every `kfs.md`. A page that is hard to read
is a bug, like one that is wrong.

1. **The command first.** What to type, then what it does, then the one thing that can go wrong.
2. **One idea to a paragraph**, three sentences at most. Use a list only for a list.
3. **Give a reason only where a reader would otherwise do it wrong**, in one or two sentences.
4. **The main case first.** Then the exceptions, one line each: the condition, then what happens.
5. **Say "you", use the present tense, pick the short word.**
6. **Do not define what every Linux user knows**: file, directory, process, daemon, root, `PATH`,
   exit status, standard error, signal, compile. The preface says the reader knows them.
7. **Define a KDOS word in the glossary only.** Link its first use on a page.
8. **State a fact on its owner's page only** (the table below). Elsewhere, one sentence and a link.
9. **Quote a message only if the reader must act on it.**
10. **Name no function, struct field or JSON key** outside Part VI and the library chapters.
11. **Leave out** what the page is about to say ("This section covers…"), measurements, and what was
    tested. What does not work goes in [Known gaps](../06-reference/known-gaps.md), in one line.
12. **Write no history.** State the rule that holds now and what breaks without it.

Before:

> When a command finishes it leaves a number behind, its exit status, which a script can read. Most
> subcommands follow one exit-status convention, so a script can test the answer without parsing
> text. Asking for help is not a usage error, so `kdos <subcommand> --help` exits 0.

After:

> `kdos <subcommand> --help` prints the usage and exits 0. A subcommand exits 0 when done, 1 when it
> found something or failed, and 2 on wrong usage. One that differs says so in its section.

### Which page owns a fact

| Subject | Owner | Elsewhere |
|---|---|---|
| Updating, the steps | [updating](../../kfs/16-wiki/updating.md), and the short list in [Administration](../02-user-guide/administration.md) | `kdos-command.md`: synopsis, options, exit codes |
| How an update is built, signed and fetched | [Packaging](../03-architecture/packaging.md) | `discover.md`: what the window shows |
| A/B slots: choosing, counting, confirming | [Boot and init](../03-architecture/boot-and-init.md) | [the wiki page](../../kfs/16-wiki/ab-slots-and-rollback.md): what to type |
| `rcS`, the boot order, supervision | [Boot and init](../03-architecture/boot-and-init.md) | |
| A root daemon | [Daemons](../04-programs/daemons.md) | |
| Installing, for a person | [Installation](../02-user-guide/installation.md) | |
| The installer's pages, answer file, dumps | [kinstall](../04-programs/kinstall.md) | |
| Running services | [Administration](../02-user-guide/administration.md) | the wiki's service pages: detail |
| Using boxes | [Applications](../02-user-guide/applications.md) | [the wiki page](../../kfs/16-wiki/boxes.md): tasks |
| Packs and composition | [Packs and boxes](../03-architecture/packs-and-boxes.md) | `kdos-appbox.md`: commands and profiles |
| Build commands | this chapter | `how-kdos-is-built.md`: one walk-through |
| Phases, snapshots, plans | [The build system](build-system.md) | |
| Configuration keys, sockets, paths | [Configuration](../06-reference/configuration.md), [Filesystem and IPC](../06-reference/filesystem-and-ipc.md) | |
| What does not work | [Known gaps](../06-reference/known-gaps.md) | |
| Why it is so | [Decisions](../01-philosophy/decisions.md), [Principles](../01-philosophy/principles.md) | |
| Why a port is built so | its [`kfs.md`](writing-ports.md#the-ports-note-kfsmd) | |
| What a word means | the two glossaries | |

The base image carries this book and not *KDOS from Scratch*. So `administration.md` keeps every
command a person needs to get back online, go back to the other slot, add a user and read a log.

### Changing a page

1. Run `python3 testing/factdiff.py PAGE` after the edit. It lists the facts the page does not
   state any more (see [factdiff.py](testing.md#factdiffpy)). Give each a place, or a reason to go.
2. Have someone else read the old page beside the new one. The list finds tokens, not meaning.
3. Keep the page under [its word limit](testing.md#bookbudgetpy). Then run
   `python3 testing/bookbudget.py --lower`, so the page cannot grow back.

## See also

- [How KDOS is built](how-kdos-is-built.md): the whole build as one story, from clone to ISO
- [How KDOS differs](../01-philosophy/how-kdos-differs.md): why the sources are pinned and the
  build is self-hosting, compared with other distributions
- [The ports catalogue](../06-reference/ports-catalogue.md): every port, by shelf and phase
- [The build system](build-system.md): phases, snapshots, build plans, the chroot
- [Writing ports](writing-ports.md): adding or changing a recipe, and publishing its sources
- [Build troubleshooting](build-troubleshooting.md): recurring failures, by symptom
- [Testing](testing.md): what to run before believing a change
- [The C libraries](c-libraries.md): what KDOS programs are built on
- [Getting started](../02-user-guide/getting-started.md): the same build, from a user's side

<!-- book-nav -->
---

*Part V — Building and developing, chapter 31.* Previous: [30. How KDOS is built](how-kdos-is-built.md) · [Contents](../README.md) · Next: [32. The build system](build-system.md)
