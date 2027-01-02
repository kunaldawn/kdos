# Repository layout

This chapter says where everything is in the KDOS source tree. How the pieces become a bootable image is in
[How KDOS is built](../05-developer/how-kdos-is-built.md), the commands are in
[Developing](../05-developer/developing.md), and the files of a *running* system are in
[Filesystem and IPC](filesystem-and-ipc.md).

## The tree

```
kdos/
├── docs/       the two books: kdos/ is this one, kfs/ is KDOS from Scratch
├── ports/      the recipes for upstream software, and the tools that fetch its sources
├── src/        KDOS's own programs
├── fs/         files copied as they are into the system
├── script/     the build
├── testing/    the tests, and the virtual-machine rig
├── site/       kdos.dev and README.md, from one source
└── build/      everything the build writes; ignored by git
```

Most changes go to one of these places:

| To change | Look in |
|---|---|
| An upstream program KDOS builds | `ports/core/<shelf>/<name>/` |
| A program KDOS wrote | `src/<area>/<name>/` |
| A file under `/etc`, or a KDE default | `fs/` |
| What is built, and when | `script/phases/` |
| This book | `docs/kdos/` |
| The homepage or the README | `site/`, never `README.md` itself |

## The port repositories

A *port* is a directory with a recipe in it: `kpkgbuild`, which describes the program, and `build.sh`, which
builds it. Five directories hold ports, in one format. In the last four a port is directly at
`<directory>/<name>/`:

| Directory | Holds |
|---|---|
| `ports/core/<shelf>/<name>/` | Upstream software, Plasma and the KDE applications included |
| `src/system/` | The package manager, the `kdos` command, packs and boxes, the installer, the two books as packages |
| `src/art/` | Icons, wallpapers, sounds, the login theme, the boot splash and the programs that generate them |
| `src/desktop/` | KDOS's parts of the Plasma desktop |
| `src/daemons/` | The system daemons |

A port is always named by its bare name, such as `mesa`, and a name is used once across all five. The package
manager searches the directories in `PORT_REPO`, which
[`kpkg.conf`](configuration.md#etckpkgconf) sets and the build's phases widen. Ports in `src/desktop` and
`src/daemons` can only be built in the phase `50_desktop`. How many there are, and every upstream one, is in
[the ports catalogue](ports-catalogue.md).

Applications that run in boxes are not ports. They are lines in `src/system/kdos-appbox/catalogue`.

### ports/core and its shelves

A shelf is a subject, such as `toolchain` or `games-board`. It only files the port: to move one, `git mv` its
directory. That changes no package and rebuilds nothing. Four ports, `digikam`, `fluidr3-gm-sf3`,
`meshtastic-firmware` and `rnode-firmware`, are also named by path in `.gitignore`, so edit that line with the
move.

The list of shelves, `ports/shelves`, is closed.
[Choosing a shelf](../05-developer/writing-ports.md#choosing-a-shelf) says where a new port goes, and
`testing/preflight.sh` fails for a port that is on no listed shelf, at another depth, or under a name already
taken.

A port's directory holds:

| File | Is |
|---|---|
| `kpkgbuild` | The recipe. Parsed, never run |
| `build.sh` | The build, in bash |
| `postinstall.sh` | Optional. Runs on the machine after an install |
| `*.patch` | Optional patches |
| `kfs.md` | Optional. The port's notes in *KDOS from Scratch*. Editing it rebuilds nothing |
| Other small files | Configuration and data the recipe uses |
| The upstream archive | Put there by `make fetch`, and not in git |

These files sit beside `core/`:

| File under `ports/` | Is |
|---|---|
| `fetch`, `publish`, `update` | The tools behind `make fetch`, `make publish` and `make updates`. `publish` also puts up a release |
| `sources.idx` | Where the source archive keeps each file. Commit it with the recipe that needs it |
| `sdk.idx` | The KDOS SDK image the build runs in |
| `RELEASE` | The notes of the version being built, 16 KiB at most. What's New shows them |
| `base` | What the installation medium carries |
| `buildonly`, `buildheaders` | Dependencies the medium leaves out, and those of them whose headers a build needs |
| `groups` | The application groups `kdos update install` and the installer offer |
| `sdk` | What the SDK image carries |
| `unbuilt` | Recipes no phase builds, on purpose |
| `accounts` | The fixed number of every system account |
| `noncommercial` | Ports whose terms forbid selling them |
| `holds-v0.3`, `removed-v0.3` to `removed-v0.5`, `kept-v0.3` to `kept-v0.5` | Ports held back at a version, dropped from the tree, or kept as they are on a one-slot machine, each with its reason |
| `srclib.sh`, `releaselib.sh` | Shell code shared by the tools above |
| `binhostcheck` | Checks a prebuilt-package host against the tree |
| `hackage-vendor`, `fwupd-snapshot`, `Containerfile.fetch` | Make the source bundles of Haskell ports and of the firmware update list, and the image that bundles are made in when the SDK's compilers are not this tree's versions |

### The src areas

`src/` has six areas, and nothing else may be there. Put a new program in the first that fits:

1. `src/libs/` — a C library
2. `src/devtools/` — a tool that runs only on the build host
3. `src/desktop/` — a page, widget, effect or program that is part of the Plasma desktop
4. `src/daemons/` — a system daemon
5. `src/art/` — a picture, a theme or a generator
6. `src/system/` — everything else

A port must be exactly at `src/<area>/<name>/`, because its `build.sh` reaches the libraries as
`$PORT_SRC/../../libs`.

| `src/libs/` | Does |
|---|---|
| `libkbase` | Memory, strings, files, processes, the trash |
| `libkbuild` | Phases, build plans and snapshots |
| `libkcolor` | The accents' colours |
| `libkpack` | The pack format |
| `libkpkg` | The package database and the dependency solver |
| `libkproc` | Reads `/proc` and `/sys` |
| `libksig` | Ed25519 signatures. Carries Monocypher, unmodified |
| `libktui` | The terminal interface |
| `libkxdg` | Desktop entries and file types |
| `selftest.c` | Their tests |

| `src/system/` | Is |
|---|---|
| `kdos-kpkg` | The package manager |
| `kdos-tools` | The `kdos` command, the `ksvc` supervisor, `kdos-bootctl`, `kdos-getty` and other small tools, in one program |
| `kdos-base-files` | `fs/` as a package |
| `kdos-installer`, `kinstall-core` | `kinstall`, the terminal installer, and the part it shares with the graphical one |
| `kdos-appbox` | Starting, building and managing boxes |
| `kdos-boxinit`, `kdos-boxsock` | Process 1 in a box, and its tagged Wayland socket |
| `kdos-pack` | Makes, signs and compares packs |
| `kdos-stubld` | Explains why a program built for glibc does not start here |
| `kdos-doc`, `kdos-kfs` | This book, which the image carries, and *KDOS from Scratch*, which you install |

| `src/art/` | Is |
|---|---|
| `kdos-theme` | Generates the colour schemes, Konsole profiles, wallpapers and greeter colours |
| `kdos-icons`, `kdos-wallpapers`, `kdos-sounds` | The icon themes, the wallpapers and the sound theme |
| `kdos-sddm-theme` | The login screen |
| `kdos-splash` | The boot splash |
| `kdos-addons` | Extra wallpapers, schemes, scripts and widgets, so that none has to be downloaded |
| `kdos-bb` | The ASCII-art demo |

| `src/desktop/` | Is |
|---|---|
| `kcm-kdos-boxes`, `kcm-kdos-firewall`, `kcm-kdos-health`, `kcm-kdos-look`, `kcm-kdos-system` | The System Settings pages. `kcm-kdos-boxes/app` is the Boxes application |
| `kdos-appimage` | The window an AppImage opens in, and its picture in Dolphin |
| `kded-kdos` | Keeps the accent in step with Plasma |
| `kdos-plasma-look` | The global themes, the Plasma style and the desks |
| `kdos-about`, `kdos-welcome` | About KDOS, and the pages of the Welcome Center |
| `kdos-discover` | Discover's KDOS source and the update notifier |
| `kdos-runner`, `kdos-notice` | KDOS in KRunner, and the system's notifications |
| `kdos-kwin-motion`, `kwin-effect-kdos-keys`, `kwin-script-kdos-runraise`, `kwin-script-kdos-window-memory` | The KWin effects and scripts |
| `plasmoid-kdos-checklist`, `plasmoid-kdos-privacy` | The checklist and the privacy lamps |
| `ksystemstats-kdos` | The KDOS sensors and page of System Monitor |
| `kio-library` | `library:/`, the offline library in Dolphin |
| `kdos-transcribe`, `kdos-webapps`, `kdos-migrate` | Transcribe, Web Apps, and Move from Windows |
| `kdos-installer-gui` | The graphical installer |

| `src/daemons/` | Is |
|---|---|
| `kdos-powerd` | The firewall's services, and the accent before login |
| `kdos-energyd` | How much energy each application uses |
| `kdos-oomd` | Acts before memory runs out |
| `kdos-packd` | Mounts packs |
| `kdos-settingsd` | The host name, time, language and keyboard |
| `kdos-sysupdated` | System updates for Discover |
| `kdos-mdnsd` | `.local` names |

`src/devtools/` holds `kdosbuild`, which runs the build, and `kdos-portup`, which looks for new upstream
versions. Both are compiled when they are first needed.

## The fs directory

`fs/` mirrors the root of the system: `fs/etc/hosts` becomes `/etc/hosts`. The package `kdos-base-files`
installs it.

| Under `fs/` | Holds |
|---|---|
| `etc/` | The system's configuration. Each file is described in [Configuration](configuration.md) |
| `etc/init.d/`, `etc/service.disabled/` | The service scripts, and the services that are off |
| `etc/skel/` | What a new home starts with |
| `usr/share/kdos/xdg/` | KDOS's defaults for the KDE programs |
| `usr/share/kdos/boot/` | The boot menu's pictures |
| `usr/local/bin/`, `usr/local/sbin/`, `usr/local/lib/kdos/` | Shell programs, among them `kdos-dm` and `kdos-session-wrapper` |
| `root/` | Root's home |

`fs/` carries no Python and no compiled program.

## The script directory

`script/phases/` holds the thirteen phases of the build, run in the order of their numbers:

| Phase | Builds |
|---|---|
| `00_cross` | A cross compiler |
| `10_bootstrap` | A minimal system, and `kpkg` and `kinstall` for the first time |
| `20_selfhost` | The toolchain, now by itself and as packages |
| `30_foundation`, `31_compilers` | Basic libraries, and the other compilers |
| `40_lang` | Languages |
| `41_system` | The system |
| `42_graphics`, `43_toolkits` | The graphics stack, and Qt, GTK and the other toolkits |
| `44_apps` | Applications |
| `50_desktop` | Plasma and KDOS's parts of it |
| `60_kernel` | The kernel |
| `70_image` | The ISO |

The first two phases run scripts in the build container, and the rest run in a chroot of the new system. Each
directory has a `phase.env` and either step scripts or a list of ports: one `packages.txt`, or a `packages.d/`
with a file per shelf. A phase must name every port it installs; `testing/phaseclosure.py` checks.
[The build system](../05-developer/build-system.md) explains how a phase runs.

| Elsewhere in `script/` | Is |
|---|---|
| `kdosbuild.sh` | What `make build` starts |
| `env/` | The environment the phases share: `common.env`, `host.env`, `chroot.env`, and `config.site` for configure scripts |
| `bin/` | Wrappers for `ninja` and `meson`. Never installed |
| `chroot/enter.sh` | Opens a shell in the build's chroot |
| `chroot/exec.sh` | Runs a step there. A variable must be named in it to reach the chroot |
| `lib/engine.sh`, `lib/sdk.sh` | Choose the container engine and the SDK image |
| `lib/port.sh` | Reads a recipe before `kpkg` exists |
| `lib/imageset.py` | Works out what the medium carries. `--why <port>` says why a port is on it |
| `lib/accounts.py`, `lib/ociimage.py`, `lib/imagerecord.sh`, `lib/offline.sh` | The accounts' numbers, the SDK image, the image record and the offline media |
| `book/` | Renders *KDOS from Scratch* |
| `site/mksite.py` | Writes `README.md` and kdos.dev |
| `hooks/pre-push` | Checks a push. See [below](#where-the-upstream-sources-are) |
| `release-check.sh`, `release-image.sh`, `app-volumes.sh`, `kdos-get-full.sh` | Make and check a release, its slot image, its application volumes and its full ISO |
| `etc-pristine.sh`, `etc-measured/` | The `/etc` files each release shipped, by hash |
| `migrate-phase-names.sh` | Renames an old `build/` tree's phases |

## The library rule

The nine libraries in `src/libs/` are never installed or linked as libraries. Each program's recipe compiles
the source files it needs into the program. They link nothing but the C library, and must stay that way: `kpkg`
and `kinstall` are built before any other library exists.

So editing a library rebuilds every port of KDOS's own. What each one offers is in
[The C libraries](../05-developer/c-libraries.md).

## How the build sees the tree

`make build` runs in a container with no network. The checkout is at `/workspace` there, read-only except
`build/`. From `20_selfhost` on, each step runs in a chroot of `build/fs`, and sees:

| Checkout | In the chroot |
|---|---|
| `ports/` | `/ports`, and `/kdos/ports` |
| `src/`, `script/`, `fs/`, `build/` | The same names under `/kdos` |
| `docs/`, `testing/`, `Makefile`, `Dockerfile` | The same, read-only |

So an error that names `/kdos/src/system/kdos-tools` is about `src/system/kdos-tools`.

With `KDOS_ISO_SOURCES=1`, the build also writes `kdos-sources.iso`, a medium that carries `src/`, `script/`,
`fs/` and `ports/` with every fetched source under `sources/`.

## Where the upstream sources are

Upstream archives are not in git, so a fresh clone has recipes without sources. This puts them in place:

```sh
make fetch          # needs the network
make fetch-check    # offline: what is missing or wrong
```

A recipe names each file by its SHA-256. `make fetch` looks in the port's directory, then in
`ports/.srccache/`, then in the KDOS archive on GitHub, and last at the upstream address. See
[Where sources come from](../05-developer/developing.md#where-sources-come-from).

**If your recipe names a new file, upload it** with `ports/publish <port>` and commit the line it adds to
`ports/sources.idx`. Otherwise nobody else may be able to fetch it. See
[Publishing sources](../05-developer/writing-ports.md#publishing-sources).

A git hook refuses a push that forgets this, or that breaks the ports layout, the patch headers or the books.
Turn it on once in each clone:

```sh
git config core.hooksPath script/hooks
```

This replaces `.git/hooks`, so a hook you have there stops running. What it checks, and the variable that skips
each check, are in [The pre-push check](../05-developer/developing.md#the-pre-push-check).

## The testing directory

Start with `make check`. Every harness is described in [Testing](../05-developer/testing.md).

| Under `testing/` | Checks |
|---|---|
| `preflight.sh` | The tree's wiring: recipes, lists and scripts |
| `selftest.sh` | The libraries and KDOS's C programs |
| `plasmatest.sh` | The Qt code, in the development image |
| `docscheck.sh`, `anchorcheck.py`, `booknav.py`, `bookcounts.py`, `kfscheck.py` | The books |
| `bookbudget.py`, `bookbudget.tsv` | That no page or port's note is longer than its limit |
| `factdiff.py` | What an edited page does not say any more |
| `phaseclosure.py`, `clicheck.py`, `recipemeta.py`, `optdeps.py`, `visible-entries.allow` | The phases' lists, tab completion, recipe metadata, unused features, and the menu |
| `defaultscheck.py`, `xdgcheck.sh`, `lnfcheck.py`, `chordcheck.py`, `mimecheck.py`, `monofont.py` | KDOS's defaults for Plasma |
| `unowned.py`, `linkcheck.py`, `entrycheck.py`, `depdrift.py`, `pyimports.py`, `debuginfo.py`, `accountcheck.py`, `firmwarecheck.py`, `firmware.allow`, `netnames.sh`, `treescan.py` | A built system |
| `updatecompat.sh`, `rclanes.sh`, `volumetest.sh` | A release and its updates |
| `catcheck.py`, `catsizes.py`, `appsweep.sh`, `appreport.sh`, `packlane.sh`, `flatpak-check.sh` | Boxed applications |
| `kconfigdiff.py`, `hwcheck.py`, `netcheck.sh`, `wifi-hwsim.sh` | A new kernel's options, `kdos hardware`, and the network |
| `vnc-shot.py`, `rig-image.sh`, `quick.sh`, `quickpatch.sh`, `qemu-hw/`, `qemu-audio.sh`, `Dockerfile.qemu` | The rig: a booted KDOS, driven and photographed |
| `atspi/`, `flows/`, `bootcheck/`, `bios-boot.sh`, `install-to-disk.sh`, `install-fail.sh`, `hostcheck.sh`, `plasma-probe.sh`, `session-cost.sh`, `aboutcheck.sh`, `oomd-fire.sh`, `usability.sh`, `usability.md` | A running system |
| `siteshots.sh` | Nothing: it takes the homepage's pictures |
| `devdeps`, `devdeps-image.sh`, `Dockerfile.devdeps` | The development image |
| `passplan.sh`, `test_runner.py`, `report_gen.py` | What to rebuild since a commit, and building single ports |
| `fixtures/`, `notes/` | Recorded inputs and measurements |

## Generated and ignored

git ignores these, and a fresh clone has none of them:

| Path | Holds |
|---|---|
| `build/` | The system being built, logs, snapshots, caches, signing keys and the ISO. See [Where the build puts things](../05-developer/developing.md#where-the-build-puts-things) |
| Archives in `ports/core/*/*/` | Fetched sources |
| `ports/.srccache/` | The same, by hash. Safe to delete, at the cost of fetching again |
| `ports/.kpkgbin/`, `ports/.portup`, `ports/.portup-tools/` | Compiled helpers |
| `ports/.update-cache.json`, `ports/sources.idx.lock`, `ports/sources.idx.tmp.*` | Scratch of the tools |
| `testing/logs/`, `testing/test_results.json`, `__pycache__/`, `.claude/` | Scratch |
| `docs/`, except `kdos/`, `kfs/` and `screenshots/` | Notes of your own. A new documentation directory needs a line in `.gitignore` |

**`build/` holds your signing keys**, in `build/keys/`. `make clean` keeps them, but deleting the directory by
hand does not.

Files in `build/fs`, in the `build/image-*` directories and in `build/podman` belong to root. Read or delete
them from a container, or with `sudo`.

**If you switch between building in a container and on the host**, delete the compiled helpers first. One made
for musl does not run on glibc, nor the other way round, and the error does not say why. A container run as
root leaves them owned by root, so delete them from a container.

## Files at the root

| File | Is |
|---|---|
| `README.md` | The front page. Written from `site/`, so edit it there and run `make site` |
| `CONTRIBUTING.md` | How a change lands |
| `SECURITY.md` | Which releases get fixes, and how to report a vulnerability |
| `CLAUDE.md` | Rules and workflow for coding assistants |
| `Makefile` | Every command. `make help` lists them |
| `Dockerfile`, `.dockerignore` | The Alpine build image, used with `KDOS_BUILDER=alpine` |
| `LICENSE` | The licence |
| `CNAME` | `kdos.dev` |
| `.gitignore`, `.gitattributes` | git's settings |
| `.github/workflows/checks.yml` | The checks that need no build, on every push and pull request |
| `.github/workflows/books.yml` | Builds and publishes kdos.dev, and attaches *KDOS from Scratch* to a release |
| `.github/ISSUE_TEMPLATE/` | The issue forms |
| `kdos.png`, `kdos.xcf` | The mascot |

In `site/`, `home.md` is the homepage and the start of the README, `pages/` and `news/` are the other pages, and
`menu.md` is the menu.

**If you change `kdos.png`**, run these on the host, in this order, and commit what they write. The build does
not. `penguin.h`, the penguin of the boot splash, has no generator: crop it by hand first.

| Run | Writes |
|---|---|
| `src/art/kdos-splash/genlogo.py` | `fs/usr/share/kdos/logo.txt`, the terminal logo, from `src/art/kdos-splash/penguin.h` |
| `src/art/kdos-icons/genmarks.py` | `src/art/kdos-icons/marks/`. Needs Pillow |
| `src/art/kdos-bb/genimg.py` | `src/art/kdos-bb/src/kdostux.c`. Needs Pillow and a C compiler |
| `site/art/genart.py` | `site/assets/art/`. Needs Pillow |

Copy the mascot to `fs/usr/share/kdos/kdos.png` too. The boot menu's pictures in `fs/usr/share/kdos/boot/` are
not made from it: `genbanner.py` in `src/art/kdos-splash/` repaints only the captions of `kdos-banner.png`, and
`genbackdrop.py` draws `kdos-backdrop.png` from that.

## What must never exist

`fs/etc/X11/`. KDOS has no Xorg server, and the one X server, Xwayland, needs nothing there. `kpkg` refuses a
package that installs it. See
[Principles](../01-philosophy/principles.md#no-xorg-server-and-one-carve-out).

## See also

- [Architecture overview](../03-architecture/overview.md) — the three rings this tree builds
- [How KDOS is built](../05-developer/how-kdos-is-built.md) — from these directories to an ISO
- [Writing ports](../05-developer/writing-ports.md) — the recipe format
- [The ports catalogue](ports-catalogue.md) — every recipe under `ports/core/`
- [The programs](../04-programs/README.md) — what the directories under `src/` make
- [Filesystem and IPC](filesystem-and-ipc.md) — the layout of a running system

<!-- book-nav -->
---

*Part VI — Reference, chapter 42.* Previous: [41. Filesystem and IPC](filesystem-and-ipc.md) · [Contents](../README.md) · Next: [43. Known gaps](known-gaps.md)
