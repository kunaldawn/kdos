# The build system

`make build` turns this repository into a root filesystem, `build/fs`, and a bootable image,
`build/iso-build/kdos.iso`. This chapter is the reference for the machinery behind that command. You
need it to resume a build, to narrow one, to debug one, or to change the build itself.

Read [How KDOS is built](how-kdos-is-built.md) first for a walk through one build, and
[Developing](developing.md) for the everyday commands.

## The shape of a build

Four layers take part, each started by the one before it:

1. **`make build`** checks that it is safe to start, makes sure the builder image is present, and
   runs the container.
2. **`script/kdosbuild.sh`**, inside the container, compiles the orchestrator when its sources
   changed, and runs it.
3. **`kdosbuild`**, the orchestrator, runs the phases in order and writes the logs.
4. **The phases** do the work. The first two run in the container itself, the others inside
   `build/fs`.

A [port](../06-reference/glossary.md#port) is a recipe for one package, filed on a
[shelf](../06-reference/glossary.md#shelf) at `ports/core/<shelf>/<name>/`, or directly under a
`src/` area for KDOS's own programs. Package lists and command lines use only its bare name.

### What `make build` does before the container starts

- It refuses to start while another process holds `build/iso-build/kdos.iso` open, because
  rewriting the image under a running virtual machine gives the guest I/O errors.
  `make build ALLOW_ISO_IN_USE=1` overrides this.
- It looks for the builder image, in docker or podman as `KDOS_ENGINE` says. That is the KDOS SDK
  which `ports/sdk.idx` pins, pulled by `make sdk-pull` when it is missing. With
  `KDOS_BUILDER=alpine`, or when no SDK is pinned, it is `os-dev`, built from the `Dockerfile`.
- It runs the image with `--privileged` and no network. Every source must already be there, which is
  the job of `make fetch`.

The repository appears in the container at `/workspace`. Only `build/` is writable, so a build
cannot change its own sources. `.git` is not mounted.

### CPU share

The container runs with `--cpu-shares=256`, so it gives way when other programs want the CPU. It
gets a hard `--cpus` cap only when you set `KDOS_JOBS`. A rootless engine gets neither unless the
cgroup `cpu` controller is delegated to you; `script/lib/engine.sh cpu` tests that.

## Phases

A phase is a directory under `script/phases/` whose name is a number, an underscore and a short
name. The phases run in name order. Wherever you name one, `41_system` and `system` both work.

| Phase | Runs in | Builds |
|---|---|---|
| `00_cross` | Container | The cross binutils and gcc for `x86_64-kdos-linux-musl` |
| `10_bootstrap` | Container | The files of `fs/`, the kernel headers, musl, a small GNU userland with gcc and make, then `kpkg` and `kinstall` |
| `20_selfhost` | Chroot | The toolchain and base tools again, as packages, with the tree's own compiler |
| `30_foundation` | Chroot | Build systems, perl, python3, base libraries, archive, TLS and documentation tools, ccache |
| `31_compilers` | Chroot | LLVM and clang, rust, go, ghc, zig, nodejs, ruby, pandoc |
| `40_lang` | Chroot | Language modules, developer tools, version control |
| `41_system` | Chroot | Everything with no graphics and no toolkit beneath it: services, networking, storage, command-line tools, codecs, firmware, fonts, most of KDOS's own programs, the two books |
| `42_graphics` | Chroot | The Wayland and X11 libraries, Xwayland, Mesa, the media frameworks |
| `43_toolkits` | Chroot | GTK, Qt 5 and 6, KDE Frameworks, and the libraries that applications link |
| `44_apps` | Chroot | The graphical applications, KDE Gear's among them |
| `50_desktop` | Chroot | The Plasma session, SDDM, the KDE portal, fcitx5, KDOS's desktop code and daemons, the meta ports |
| `60_kernel` | Chroot | `dwarves` and `linux` |
| `70_image` | Chroot | The ISO; see [The packaging steps](#the-packaging-steps) |

[The ports catalogue](../06-reference/ports-catalogue.md#the-phases) counts the ports of each phase.

The numbers have gaps on purpose: a new phase takes a free number, and nothing has to be renamed.
Steps inside a script phase are numbered the same way.

`10_bootstrap` compiles `kpkg` and `kinstall` straight from `src/`, because nothing can be a package
until `kpkg` exists. Their packages, built in `41_system`, take over those two files.

The desktop is its own phase because only there can a port link KWin, `libplasma` and `libdiscover`.
A port of `40_lang` to `44_apps` must never name a `50_desktop` port in `depends`, which would pull
the session into an earlier phase.

Everything else under `script/` helps the phases and is not one:

| Under `script/` | Holds |
|---|---|
| `env/`, `chroot/` | The [environment](#the-phase-environment) the phases share, and the [chroot wrappers](#the-chroot) |
| `bin/` | The `ninja` and `meson` wrappers that a chroot build uses |
| `lib/engine.sh`, `lib/sdk.sh` | Which container engine is used, and the pinned SDK image |
| `lib/imageset.py` | What the [base image](../03-architecture/packaging.md#the-base-image) holds, and why |
| `book/`, `site/` | The renderers of *KDOS from Scratch* and of kdos.dev |
| `hooks/` | The [pre-push hook](writing-ports.md#the-pre-push-hook) |
| `app-volumes.sh`, `release-image.sh`, `release-check.sh`, `kdos-get-full.sh` | The tools of a [release](developing.md#cutting-a-release) |
| `etc-pristine.sh` | The list of `/etc` files each release shipped, which an update compares against (see [Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc)) |
| `migrate-phase-names.sh` | Renames the state of a `build/` that has older phase names |

### Package lists

A phase that installs ports names them in `packages.txt`, or in `packages.d/`, a directory of
`*.txt` files read in byte order. One line is one port name. Blank lines and lines starting with
`#` are ignored.

`40_lang` to `44_apps` use `packages.d/`:

- `<shelf>.txt` holds that shelf's ports, such as `41_system/packages.d/network.txt`.
- `src-<area>.txt` holds KDOS's own ports from one `src/` area.
- `00-order.txt`, where there is one, comes first and holds ports whose order a comment fixes.

In `30_foundation`, `31_compilers` and `50_desktop`, a comment of the form
`# <shelf> — <description>` opens each shelf's ports. Names above the first such heading are that
list's fixed-order run.

Put a new port in the phase that fits its subject and in which everything it depends on is either
already installed or on the same list. [Which phase lists a
port](writing-ports.md#which-phase-lists-a-port) has the table, and `python3 testing/phaseclosure.py`
names the right phase when you chose wrong.

`kdosbuild` exits with status 2 when a phase has both kinds of list, an empty `packages.d/`, or
neither a list nor a script.

### Every phase installs exactly its list

From `30_foundation` on, a phase's list must name every port the phase installs. A dependency that
comes in without being named fails `testing/phaseclosure.py`, which preflight runs. The message gives
the chain of dependencies and, if there is one, the later phase that names the port.

This keeps a port from moving into an earlier phase unnoticed because something there started to
depend on it. The check also refuses:

- a name listed twice in one phase, or a name that is no port in that phase's repositories;
- a dependency that only a later phase can find;
- a name an earlier phase already installed, unless it stands in the fixed-order run;
- in `41_system` to `44_apps`, a port in the wrong phase for what it reaches: a toolkit, the
  graphics stack, or neither.

`30_foundation` repeats names of `20_selfhost` in its fixed-order run on purpose. A repeated port
costs nothing unless its recipe changed, and then it is rebuilt before anything in the phase uses it.

`ports/unbuilt` is the place for a recipe that no phase builds. Every other recipe must be installed
by some phase, or `testing/docscheck.sh` fails.

### Where kpkg looks for a port

`PORT_REPO` in a phase's `phase.env` lists the directories `kpkg` searches:

| Phase | Port repositories |
|---|---|
| `20_selfhost` to `31_compilers` | `/ports/core`, from `/etc/kpkg.conf` |
| `40_lang` to `44_apps`, `60_kernel` | `/ports/core /kdos/src/system /kdos/src/art` |
| `50_desktop` | The same, and `/kdos/src/desktop /kdos/src/daemons` |

`kpkg` looks for `<repo>/<name>/` and then `<repo>/<shelf>/<name>/`. A name found twice in one
repository is an error, and preflight refuses a name filed twice anywhere in the tree. Never list a
shelf in `PORT_REPO`: it holds at most eight entries, and a ninth is dropped with a warning.

## How a phase runs

**A script phase** runs one step for each `*.sh` file in its directory, in sorted order. Each script
must source its own phase's `phase.env` near the top.

**A package phase** first asks `kpkgdepends` for the install order of its list and everything the
list depends on. Each port in that order is then one step:

```sh
source script/phases/41_system/phase.env && kpkg install <port>
```

A port that is installed and whose [recipe hash](../06-reference/glossary.md#recipe-hash) still
matches is marked `installed` and is not run. The question is asked again when the run reaches the
port, so a recipe you edit while earlier ports build is still picked up. A changed recipe is
therefore rebuilt without being named; see
[Deciding what to rebuild](../03-architecture/packaging.md#deciding-what-to-rebuild). A
[build plan](#build-plans) can force a port with `--rebuild`.

Three things stop a phase besides a failed build:

- **`File conflict detected`**: the port installs a path that another package owns. See
  [Who owns a file](../03-architecture/packaging.md#who-owns-a-file).
- **The order cannot be resolved**, because `kpkgdepends` failed, printed something that is no
  package name, or returned more than 4096 packages. The reason is in
  `build/logs/<phase>/expansion.log`.
- **The step cannot be started** because the machine is out of memory or file descriptors. It is
  recorded with return code 999.

A step that exits non-zero ends the run. To stop a step, `kdosbuild` sends `SIGTERM` to the step and
everything it started, and `SIGKILL` five seconds later.

### Building a package phase by level

```sh
make build BUILD_ARGS="--port-jobs 3"
```

`--port-jobs N`, from 1 to 8, builds up to `N` ports of a package phase side by side. The default
is 1. Script phases always run one step at a time.

`kdosbuild` sorts the ports into levels, so that no port depends on another in its own level. The
ports of a level are built with `kpkg install --build-only`, which installs nothing. Then one step,
`install L<n>`, installs them all with `kpkg install --commit`. Every port builds against the earlier
levels only, so the result does not depend on which port finished first, provided every recipe
declares what it builds against.

- **The jobs are shared.** The ports of a level draw from one pool of `KDOS_JOBS` jobs, through GNU
  make's jobserver at `build/jobserver`. make, ninja and cargo take part in it. A recipe that passes
  a job count itself gets `KDOS_JOBS` divided by `N`.
- **Memory holds ports back.** A further port starts only while at least a quarter of the memory is
  available.
- **A failure drains the level.** The ports already running finish, and then the build stops. The
  level is not installed, but the packages it built are kept and the next run reuses them.
- **The fixed-order run stays serial**, and finishes before anything else of the phase starts.
- **A `kpkg` without `--build-only`**, from an old snapshot, makes the phase run serially, with a
  notice.

A notice that starts `<taker> took paths from <port>` means that the levels installed two ports in an
order the serial build would refuse. Put both in `00-order.txt`, `<port>` first.

### Guards in the early phases

Every script of `00_cross` and `10_bootstrap` except `000_file_system.sh` exits at once when its
marker exists in `build/mark/cross/` or `build/mark/bootstrap/`. Running these phases again costs
seconds.

- `000_file_system.sh` has no guard and syncs `fs/` every time.
- `120_kpkg.sh` keeps a hash of its sources in its marker, so a change to `kpkg` or its libraries
  rebuilds it.
- A script that a build plan names with `--steps` runs in spite of its marker.

### Step logs

Each step writes everything it prints to its own file. The number is the step's position in its
phase, counted from zero:

```text
build/logs/10_bootstrap/0000_file_system.sh.log
build/logs/42_graphics/0123_mesa.install.log
build/logs/42_graphics/0131_L7.commit.log
```

| Also in `build/logs/` | Holds |
|---|---|
| `snapshots.log` | Every notice the build showed, with its time |
| `chroot.log` | What the chroot wrapper mounted, and what it could not |
| `<phase>/expansion.log` | Why a package phase could not be resolved |

[Build troubleshooting](build-troubleshooting.md) covers reading a failed step's log.

### Step timings

`build/snapshots/timings.json` records how many seconds each step and each phase took, and on which
machine. `make book-data` copies it into *KDOS from Scratch* for the build times there.

Only a step that did its work is recorded, so a skipped step keeps its earlier figure. A phase's
time is recorded only when every step of it was measured in that run. Each figure is the last one
measured, and names the machine: its CPU model, CPU count, memory and `KDOS_JOBS`. Compare figures of
one machine only. `make cleanbuild` keeps the file, and `make clean` removes it.

## The phase environment

Each phase has a `phase.env`. It sources one of two shared files under `script/env/`, and both of
those source a third:

| File | For | Sets |
|---|---|---|
| `host.env` | `00_cross`, `10_bootstrap` | The target triplet, the sysroot, the cross toolchain first on `PATH`, the base flags. It empties `build/tmp` |
| `chroot.env` | `20_selfhost` onwards | `CC=gcc`, `CXX=g++`, the release flags, and the defaults for CMake, Cargo, Go and the Rust `-sys` crates ([The release flags](writing-ports.md#the-release-flags)) |
| `common.env` | Both | The settings that make packages [reproducible](../03-architecture/packaging.md#reproducible-packages), the job count, and `KPKG_STRICT_RECIPE=1` |

With no `KDOS_JOBS` given, the job count is the number of threads, held to one job for each 2 GiB of
memory.

**Set a base flag before `common.env` is sourced, never after.** `common.env` appends to `CFLAGS`,
`CXXFLAGS` and `LDFLAGS`. An assignment after it would drop the reproducibility flags, and nothing
would report it.

A `phase.env` itself holds what belongs to that phase alone:

```bash
export KDOS_PHASE_TITLE="Build Foundation"
export KDOS_PHASE_DESC="build systems, interpreters, base libraries"
export KDOS_SNAPSHOT_PATHS="fs"
export KDOS_SNAPSHOT_EXCLUDE="fs/tmp/* fs/var/cache/kpkg/work/* fs/dev/* …"

export CHROOT=1

source "${BASH_SOURCE[0]%/*}/../../env/chroot.env"
```

`kdosbuild` reads these five keys from the text of the file and never runs it. Write them in every
`phase.env` as `export NAME=VALUE`, with no variables in the value, and never in a shared file.
`CHROOT=1` in `chroot.env` alone would not be seen, and the phase would run in the container.

`20_selfhost` unsets `CC` and `CXX`, because it builds the compiler the later phases name.
`70_image` sets `KDOS_ACCENT`, the colour scheme the image ships in.

### `env -i` means every variable must be named

The chroot is entered with an empty environment. A variable reaches a step there only when
`script/chroot/exec.sh` names it. **A new build variable is therefore two edits:** the `Makefile`
passes it into the container with `-e`, and `exec.sh` names it on its `env -i` line. Forget the
second and a packaging flag silently produces an ordinary image.

You set these on the `make build` command line:

| Variable | Values | Does |
|---|---|---|
| `KDOS_JOBS` | A positive whole number | The job count, and the container's CPU cap |
| `KDOS_IMAGE` | `base` (default), `full` | Whether the ISO carries the [base](../03-architecture/packaging.md#the-base-image) or every package |
| `KDOS_MAKE_BINHOST` | `0`, `1` | Keeps the packages this build makes, as a signed [binhost](../06-reference/glossary.md#binhost) |
| `KDOS_ISO_SOURCES` | `0`, `1` | Puts the sources on the ISO |
| `KDOS_ISO_OFFLINE` | `0`, `1`, `iso`, `volumes` | Writes the [offline media](../03-architecture/packaging.md#the-offline-media) |
| `KDOS_PACK_KDOS` | `0`, `1` | Packs this root filesystem as the base [pack](../06-reference/glossary.md#pack) `kdos`, and puts it on the ISO |
| `KDOS_SDK_IMAGE` | `0`, `1` | Writes the [SDK image](#the-sdk-image) |
| `KDOS_ISO_COMP` | `zstd:1` to `zstd:22`, `xz`, `xz-bcj`; default `zstd:19` | The [codec](#the-codec) of `system.sfs` |
| `KDOS_ISO_BLOCK` | `4K` to `1M`; default `1M` | Its block size |
| `KDOS_ISO_MAX` | Bytes; default `2139095040` | The largest base ISO the [size gate](#the-image-ledger-and-the-size-gate) passes |
| `KDOS_ISO_GATE` | `1` (default), `0` | `0` turns the gate off |
| `KDOS_ISO_SOURCES_MAX` | Bytes; default `0`, no limit | The same limit for an image with sources |
| `KDOS_CCACHE` | `1` (default), `0` | The [compiler cache](how-kdos-is-built.md#the-compiler-cache) in `build/ccache` |
| `KDOS_PKG_STORE` | `0` (default), `1`, `check` | The [package store](../03-architecture/packaging.md#the-package-store) in `build/pkgstore` |
| `KDOS_PKG_STORE_MAX` | A size; default `60G` | The size the store is trimmed to |
| `KDOS_GIT_TAG` | A tag, `none` | The [release](#the-release-tag) the image names |

`make build` itself sets `KDOS_GIT_COMMIT`, `KDOS_GIT_DIRTY`, `KDOS_GIT_DATE` and `KDOS_GIT_TIME`
from your checkout, and `HOST_UID` and `HOST_GID` from your account.

`PATH` in the chroot is `/usr/bin:/usr/sbin:/bin:/sbin:/usr/local/bin`. Keep `/usr/local/bin` on it
and last: the image steps call KDOS's own tools there, and first in the list it would let them shadow
a system tool while a port is configured. `HOME` is `/var/tmp/kdos-home`, so no tool's private files
reach the image.

## The chroot

`script/chroot/exec.sh` runs a command inside `build/fs`. The build calls it once for every step
there. Each call gets its own private mounts, which disappear when it ends, so nothing has to be
unmounted and two calls do not disturb each other.

Inside, a step sees:

- `/dev`, `/proc` and `/sys`, and an empty `/tmp` and `/run` every time;
- the repository at `/kdos`, with `build/`, `ports/`, `script/`, `src/` and `fs/` under it, and
  `docs/`, `testing/`, the `Makefile` and the `Dockerfile` read-only;
- the ports at `/ports` too;
- `/kdos` as its working directory.

A directory or file of the repository that is not on this list has to be added to the wrapper before
a step can read it.

To look around in the tree by hand, run `script/chroot/enter.sh` as root. It starts a login shell
in `build/fs`, without the repository.

### The image stage

The ISO is not made from `build/fs`, which must keep every package for the next build. With
`KDOS_IMAGE=base`, every `70_image` step from `017_stage.sh` on works on a stage instead: an overlay
at `build/image-root`, whose lower layer is `build/fs` and whose changes go to `build/image-upper`.

`017_stage.sh` starts the stage afresh. A later step run without a finished stage is refused with
`run 70_image from 017_stage.sh, or build with KDOS_IMAGE=full`. With `KDOS_IMAGE=full` there is no
stage, the steps change `build/fs` itself, and the ISO carries every package.

## Syncing `fs/`

`fs/` holds the files KDOS adds to the root filesystem. `10_bootstrap/000_file_system.sh` copies them
into `build/fs` each time that phase runs:

- **A file you delete from `fs/` is deleted from the tree** on the next sync, which compares against
  the list in `/var/lib/kdos/fs-manifest`.
- **A file is 755 when it is executable in git and 644 otherwise.** Git cannot record other modes, so
  the step sets those itself: `/etc/shadow` is 600.
- **`/etc/passwd`, `/etc/group` and `/etc/shadow` are merged.** An entry in `fs/` wins, and an
  account that a package added is kept.

Run `41_system` after this step. Its port `kdos-base-files` is the same files as a package
([Files KDOS ships from `fs/`](../03-architecture/packaging.md#files-kdos-ships-from-fs)), and until
it is rebuilt `kpkg check` reports the difference.

`/usr/lib64` is a link to `lib`, and the compiler, meson and CMake are set up to agree. A tree where
it is still a real directory keeps it, with a report, and the sync can then leave other files
uncopied without stopping. Build such a tree from empty.

Home directories are made later, by `70_image/070_user.sh`. It deletes the home of every user with a
uid from 1000 to 65533 and makes it again from `/etc/skel`, with the standard folders in it. Put a
file that every new user should have in `fs/etc/skel`.

## Sweeping orphaned packages

When you delete a port, its package is still installed in `build/fs`. `70_image/040_orphans.sh`
removes from the image every installed package that has no recipe, or whose recipe `ports/unbuilt`
names. Under `KDOS_IMAGE=base` the package stays in `build/fs`.

The step refuses to run when it finds no recipe under `/ports/core`, or when more than half of the
packages would go: that is a broken mount, not a cleanup. A package that cannot be removed is reported
and stays. `testing/preflight.sh` lists the same packages without a build.

## The packaging steps

`70_image` runs these scripts in order. The place of a new step matters: the first two see every
package, `017_stage.sh` cuts the tree down to the base, and everything that changes the tree has to
come before `090_initramfs.sh` and `110_iso.sh`.

| Step | Does |
|---|---|
| `010_binhost.sh` | With `KDOS_MAKE_BINHOST=1`, moves this build's packages into `build/binhost/` and signs an index over them (below) |
| `015_pkgstore.sh` | Trims the package store to `KDOS_PKG_STORE_MAX` |
| `017_stage.sh` | Starts the [image stage](#the-image-stage): removes the packages outside the base and every development and documentation [facet](../06-reference/glossary.md#facet), and records the build's settings in `/etc/kdos/chroot.env` for `kdos update` |
| `018_accounts.sh` | Gives each account its [fixed number](#account-numbers) |
| `020_cleanup.sh` | Removes build caches, temporary files, and files no package owns that the [size and language policy](writing-ports.md#size-and-language-policy) leaves out. Resets `/root` to what `fs/root` holds |
| `030_launchers.sh` | Makes the launchers in `/etc/skel` match the packs the image carries |
| `040_orphans.sh` | [Removes orphaned packages](#sweeping-orphaned-packages) |
| `045_identity.sh` | Stamps the commit and its date into `/etc/os-release` and `/etc/kdos-release` |
| `050_theme.sh` | Seeds the accent into `/etc/skel` and the login screen, and fails when a colour scheme drops below its contrast floor |
| `060_udev_hwdb.sh` | Builds the [hardware database](#databases-stamped-into-the-image) |
| `070_user.sh` | Makes the [home directories](#syncing-fs), and removes the backups of the password files |
| `080_whatis.sh`, `085_fontcache.sh` | Build the manual index and the font cache |
| `086_swcatalog.sh` | Writes the catalogue that [Discover](../04-programs/discover.md) lists host software from |
| `087_gates.sh` | Checks the finished tree, and prints every finding before it fails (below) |
| `088_ledger.sh` | Writes [`build/image-ledger`](#the-image-ledger-and-the-size-gate) |
| `090_initramfs.sh` | Builds the [initramfs](../03-architecture/boot-and-init.md#the-initramfs) |
| `100_packs.sh` | Makes the pack store directories and, with `KDOS_PACK_KDOS=1`, the base pack |
| `105_ports.sh` | Stages `/ports`, the recipes without their sources, and puts the public keys in `/etc/kdos/keys` |
| `108_etc_pristine.sh` | Records the hash of every file the image ships in `/etc`, for [updates](../03-architecture/packaging.md#what-the-arm-carries-into-the-slot). Nothing may write `/etc` after it |
| `110_iso.sh` | Squashes the tree into `system.sfs`, writes `build/iso-build/kdos.iso`, and applies the size gate |
| `112_offline.sh` | With `KDOS_ISO_OFFLINE`, writes the [offline media](../03-architecture/packaging.md#the-offline-media) |
| `115_sdk.sh` | With `KDOS_SDK_IMAGE=1`, writes the [SDK image](#the-sdk-image) |

**The binhost step** makes the signing key in `build/binhost-key/` on first use. It moves superseded
packages to `build/binhost-superseded/`. It fails when a package is larger than 1,900 MiB, which no
release asset may pass, and when a port has no current package there: *missing* means it was built
without the flag, and *stale* means that `build/fs` holds another build of it. See
[The binary host](../03-architecture/packaging.md#the-binary-host).

**The gates** are scripts you can run yourself; [Testing](testing.md#the-other-harnesses) describes
them. They fail the image on a broken library, link, launcher or rule, an undeclared account or one
with a usable password, missing network firmware, a run-time need that the trim removed, and leftover
documentation that no package owns. With `KDOS_MAKE_BINHOST=1` they also fail on a package in the
binhost with no record of its build-only run-time needs.

**With `KDOS_ISO_SOURCES=1`** the ISO is `build/iso-build/kdos-sources.iso`. It carries `src/`,
`script/`, `fs/`, `ports/` with every fetched source, the `Makefile`, the `Dockerfile` and this
build's binhost under `/sources`. The image is many times the size of the live ISO.

### Account numbers

`ports/accounts` gives every account on the image a fixed uid or gid, and `018_accounts.sh` applies
it. Without the table, each build would number its accounts in the order their ports installed. An
[A/B update](../03-architecture/packaging.md#what-the-arm-carries-into-the-slot) keeps the machine's
own numbers, so a number that moved between releases would hand a file to another account.

The step fails on an account the table does not name. When a port adds an account, add a line with the
next free number from 70 up, below the 101 to 999 that `useradd -r` uses. Never change a number, and
never remove a line, even when its port goes.
`testing/preflight.sh` checks the table against `fs/etc/passwd` and `fs/etc/group`, and
[`testing/updatecompat.sh`](testing.md#updatecompatsh) checks a release candidate against an earlier
release.

### The image ledger and the size gate

A release ISO must fit one GitHub release asset. `110_iso.sh` therefore fails a base image larger
than `KDOS_ISO_MAX`, 2,040 MiB by default. It leaves the ISO in place, and prints the largest
packages.

`build/image-ledger` lists every package on the image, largest first, with the chain of dependencies
that brings it in. To ask about one port, with no build needed:

```sh
python3 script/lib/imageset.py --why <port>     # the chain, or "<port>: not in the base"
```

If your image is over the limit, take something out of `ports/base`, or set `KDOS_ISO_COMP=xz-bcj`.
For an image you will not publish, build with `KDOS_ISO_GATE=0`. The limit does not apply to a
`KDOS_IMAGE=full` image, to one with sources (`KDOS_ISO_SOURCES_MAX` is its limit), or to the full
offline ISO, which is published in parts.

### The codec

`system.sfs` is compressed with zstd at level 19 in 1 MiB blocks. `xz-bcj` makes it about 6% smaller,
but reading it takes about seven times the processor time, which slows every boot. A zstd level above
19 gains nothing at this block size.

### The SDK image

The KDOS SDK is a container image that can run the build:

```sh
make build KDOS_SDK_IMAGE=1
xz -dc build/sdk/kdos-sdk-<tag>.tar.xz | docker load      # or podman load
```

It loads as `localhost/kdos-sdk:<tag>`. The tag is the release on a clean checkout of a tagged
commit, and otherwise the commit, with `-dirty` when the tree had changes.

The image holds the ports that `ports/sdk` names and everything they need: the tools the first phases
run, and the toolchains `ports/fetch` makes vendor bundles with. Add a port to `ports/sdk` when a
build in the container needs it. The step stops when one of them is not installed in `build/fs`. The
same `build/fs` always gives the same bytes.

## Databases stamped into the image

Three files are built from what many packages install, so no package owns them. `70_image` writes each
from the finished tree, and fails when the result is empty or stale:

| File | Made by | Without it |
|---|---|---|
| `/etc/udev/hwdb.bin` | `060_udev_hwdb.sh` | Laptop key mappings, touchpad sizes and vendor names are missing, with no message |
| `mandoc.db` in each manual root | `080_whatis.sh` | `apropos` and `whatis` print nothing and exit 0 |
| `/usr/lib/fontconfig/cache` | `085_fontcache.sh` | Every user's first graphical program scans every font, and on the live medium it does so at every boot |

During the build `kpkg` keeps the first and the last current and skips the manual index
(`KPKG_SKIP_INDEX=man`). See [Shared indexes](writing-ports.md#shared-indexes).

**Python bytecode** ships inside the packages. `020_cleanup.sh` deletes any that no package owns, and
fails when a packaged module under `/usr` or `/opt` has none. Without it, Python would compile the
module again at every start, because `/usr` is read-only to a running program.

## Fetching sources in a container

`make fetch` needs a container for one job only: to make a missing
[vendor bundle](../06-reference/glossary.md#vendor-bundle), the tarball of a Rust, Go, Node.js,
Python or Haskell port's dependencies. When every bundle is in the
[source archive](developing.md#where-sources-come-from), no container starts.

The toolchains in the container must have the versions this tree's recipes name, or the bundle can
carry a lock file that the port's compiler refuses. `make fetch` therefore uses the pinned SDK when
its labels match the tree, and stops with the differences when they do not. With no SDK pinned, with
`KDOS_FETCH_BUILDER=debian`, or when `FETCH_DEBIAN_PINS` in `ports/fetch` names the pinned SDK's
release, it builds `kdos-fetch` from `ports/Containerfile.fetch` instead.

`KDOS_FETCH_HOST=1` uses your own machine's toolchains and no container. On a machine with no C
compiler the whole fetch runs in the container.

## Snapshots

A snapshot archives the tree at the end of a phase, so that a later build can start from there. Ask
for them, because none are written otherwise:

```sh
make build BUILD_ARGS=--snapshot                   # write one after each phase
make snapshots                                     # list them
make build BUILD_ARGS="--restore selfhost"         # go back to one, and continue after it
make build BUILD_ARGS="--continue-from foundation" # resume on the current tree, no restore
```

They are kept in `build/snapshots/<phase>/`, for `00_cross` to `50_desktop`. `60_kernel` and
`70_image` have none and simply run again. A snapshot is refused when the free space does not hold
its estimated size plus a fifth, so
[check the disk](developing.md#building-from-scratch) before a full build with snapshots on.

`KDOS_SNAPSHOT_PATHS` in a `phase.env` says what is archived, relative to `build/`, and
`KDOS_SNAPSHOT_EXCLUDE` what is left out. In an exclude pattern `*` also matches `/`, and the pattern
starts at `build/`. A phase with no paths takes no snapshot.

`make cleanbuild` keeps the snapshots, the compiler cache and the package store; `make clean` removes
all three. Both keep the signing keys in `build/keys` and `build/binhost-key`.

### Layers and full snapshots

The first snapshot holds the whole tree. Each later one is usually a layer: only what its phase
changed since the snapshot before. To restore a layer, `kdosbuild` extracts the whole chain below it.
`--full-snapshots` writes every one whole.

You can delete a snapshot that others build on. It is then held in `build/snapshots/.held/` until the
last of them goes, and frees no space before that.

The index in `build/.snap-lineage/` tells a snapshot what changed. When it is missing or damaged, the
next snapshot is a full one.

### What a snapshot directory holds

| File | Holds |
|---|---|
| `<path>.tar.zst` | One archive for each declared path (`.tar.gz` or `.tar` where there is no `zstd`) |
| `<path>.gone` | For a layer, the paths a restore deletes first |
| `manifest.json` | The phase, the commit, how many steps had finished, the sizes, and what each layer is based on |

A new snapshot replaces the old one only when it is complete, so an interrupted one loses nothing. A
snapshot is refused while something is mounted under `build/fs` that cannot be released.

### The startup picker

`make build` in a terminal opens a menu, unless a flag already decided what to run. Choose what to
start from:

- **Start fresh** runs every phase on the tree already in `build/fs`. It does not empty it, and what
  is done already is skipped. For a build from nothing see
  [Building from scratch](developing.md#building-from-scratch).
- **A snapshot** restores it and continues with the next phase. A commit marked `*` is not the one
  you have checked out, or had uncommitted changes. A step count like `12/40!` marks a partial
  snapshot.

| Key | Does |
|---|---|
| `↑` `↓` or `j` `k` | Select a row |
| `Enter` | Start |
| `S` | Turn snapshot writing on or off for this run |
| `P` | Open the [plan picker](#the-plan-picker) |
| `D` | Delete the selected snapshot |
| `Q`, `Esc` | Quit without building |

`--restore`, `--continue-from` and `--delete` take a phase by its short name, its directory name, its
position counted from 1, or `latest`.

**Do not run an early phase again on a tree that is already past it with snapshots on.** The later
tree would be filed under the earlier name. Use `--continue-from`, which skips the phases before it
and takes no snapshot of them.

### How a restore works

A restore deletes each archived path under `build/` and extracts the newest snapshot of it, at or
below the phase you chose. Everything is checked before anything is deleted, so a refused restore
changes nothing. It is refused when a snapshot, or one that it builds on, is missing or damaged.
`make snapshots` lists such a snapshot as `unusable`.

If a restore is interrupted, `build/.restore-in-progress` stays behind, and no build starts until you
restore a snapshot again or run `make cleanbuild`.

Press `S` during a build for a partial snapshot of the phase in progress. Restoring one runs its
phase again, and the ports already installed are skipped.

## Build plans

A plan runs part of the build on the tree you have:

```sh
make build BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"
make build BUILD_ARGS="--phases 41_system,70_image --rebuild openssh,networkmanager"
make build BUILD_ARGS=--plan     # choose in a menu
```

The first puts a change under `fs/` into a new image. The second builds two ports again, though they
are installed. [Rebuilding one thing](developing.md#rebuilding-one-thing) says which plan fits which
change.

- A list is separated by commas or spaces. Naming a step selects its phase.
- **Only the ports you name are forced.** What they depend on is skipped when it is current.
- A port is forced in every selected phase that installs it, so select only the phase whose list
  names it.
- **A plan with `--phases` or `--steps` writes no snapshots** unless you also give `--snapshot`. It
  cannot be combined with `--restore` or `--continue-from`.
- A forced port that no selected phase reached is reported at the end as `NOT rebuilt`.

The plan is kept in `build/.devplan.json`, and the menu opens on it the next time.

### The plan picker

| Key | Does |
|---|---|
| `↑` `↓` or `j` `k` | Move |
| `Space` | Select the phase or script, or clear it |
| `→` `←` or `l` `h` | Show or hide a phase's scripts |
| `A`, `N` | Select all, or none |
| `/` | Choose ports to rebuild: type to filter, `Space` to choose, `Enter` to go back |
| `Enter` | Run the plan |
| `Q`, `Esc` | Leave without running |

## kdosbuild

`kdosbuild` is the C program that runs the build. Its source is `src/devtools/kdosbuild/`, and
`script/kdosbuild.sh` compiles it to `build/.kdosbuild` (or `$KDOSBUILD_BIN`) when its sources, the
flags or the compiler changed.

The build runs as root in the container. When it ends, `script/kdosbuild.sh` gives the files under
`build/` back to you, except `build/fs` and the image stage. **Do not change the owner of `build/fs`
yourself:** `chown` clears the setuid bits and gives away `/etc/shadow`, and the next image would
refuse every password.

### Flags

Pass these in `BUILD_ARGS`:

| Flag | Effect |
|---|---|
| `--fresh` | Skip the startup picker and run every phase on the existing tree |
| `--restore PHASE` | Restore a snapshot and continue after it |
| `--continue-from PHASE` | Resume at `PHASE` on the existing tree |
| `--snapshot` | Write a snapshot after each phase |
| `--full-snapshots` | Write them whole, never as [layers](#layers-and-full-snapshots) |
| `--plan` | Open the plan picker. Needs a terminal, and does not go with `--json` |
| `--phases LIST` | Run only these phases |
| `--steps LIST` | Run only these scripts, as `PHASE:script.sh` |
| `--rebuild LIST` | Build these ports again |
| `--port-jobs N` | Build up to `N` ports [side by side](#building-a-package-phase-by-level), 1 to 8 |
| `--plain` | Print lines instead of the full screen |
| `--json` | Print one JSON object per event |
| `--list` | List the snapshots and exit. With `--json`, as one object |
| `--delete PHASE` | Delete a phase's snapshot and exit |
| `--build-dir DIR` | The build directory; default `$KDOS_BUILD_DIR`, then `build` |
| `--script-dir DIR` | The script directory; default `script` |
| `--selftest` | Run the built-in checks and exit. Must come first |
| `--preview SCREEN WxH TIER` | Print one screen as text and exit. Must come first |
| `-h`, `--help` | Print the usage |

| Exit | Means |
|---|---|
| 0 | The build finished |
| 1 | A step or a restore failed, or an unfinished restore blocks the build |
| 2 | Wrong usage, a phase that cannot run, or a `--restore` refused before the run |

### The release tag

An image built from a clean checkout of a tagged commit names its release in `/ports/TREE`, and a
machine finds that release's prebuilt packages by the name. Only a tag of the form `v<digit>…`
counts.

- With several such tags on the commit, `make build` stops. Choose one with `KDOS_GIT_TAG=<tag>`.
- `KDOS_GIT_TAG=none` builds a tagged commit as an unreleased one.
- **A checkout with any change, an untracked file included, names no release.** Its packages are not
  the release's, and a machine would install the release's over them.
- A release build stops when the tag without its `v` is not `VERSION_ID` in `/etc/os-release`.

An image that names no release installs prebuilt packages only from a `binhost =` you set in
`update.conf`. The build's own binhost carries the same name as the image, so each image accepts the
binhost it was built with.

### The build screen

The left side lists the steps and the right side shows the log of the selected one. Above them is the
progress of the phase with three times: the step's, the phase's and the run's. Selecting a phase
shows every phase's time.

Below, four panels graph the processors, the memory, the lines of output a second (on a logarithmic
scale) and the growth of `build/fs`. A smaller terminal shows fewer of them. Swap in the warning
colour is still growing, which is the sign that `KDOS_JOBS` is too high for the memory.

The build rings the terminal bell and sends a desktop notification when a step fails and when the run
ends. The terminal's title shows the phase and the step count.

### Keys

| Key | Does |
|---|---|
| `↑` `↓` or `j` `k`, `Home`, `End` | Select a step |
| `Space` | Fold or unfold a phase |
| `F` | Follow the running step, or stop following |
| `PgUp`, `PgDn` | Scroll the log |
| `/`, then `n` and `N` | Search the log, next and previous hit. `Esc` clears the search |
| `E` | Go to the first error in the log |
| `O` | Open the log in `$PAGER` |
| `S` | Take a partial snapshot of this phase |
| `T` | Change the colour scheme |
| `R` | [Retry](#retrying-a-failed-phase) the phase after a failure |
| `Q` | Stop the build. Press it again to kill it at once |

The panel that opens on a failure adds `C`, which copies the path of the log. `Esc` closes it.

### Retrying a failed phase

Fix the cause while the failure panel is open and press `R`. Your edit is picked up, and the build
then carries on to its end:

1. `kpkg` is compiled again if its sources changed. (Not for `00_cross` and `10_bootstrap`.)
2. A package phase reads its list and recipes again, and skips what is installed. A script phase
   continues at the script that failed.

With `--port-jobs`, `R` appears once the ports still running have finished. After you have quit,
`--continue-from` with the failed phase does the same without the `kpkg` step.

### Headless and structured output

```sh
make build BUILD_ARGS=--plain > build.log        # lines, from a terminal
make build </dev/null > build.log                # the same
make build BUILD_ARGS="--fresh --json"           # one JSON object per line
```

`make build > build.log` alone writes the full screen into the file, because the container still has
your terminal. With no terminal on standard input there is no startup picker either, and the build
runs every phase.

With `--json`, match a step's start and result by phase and step name, not by position: with
`--port-jobs` they interleave. The last event, `result`, carries each phase's status and time.
Errors go to standard error.

### Diagnostics with no build

```sh
make snapshots                                    # compiles build/.kdosbuild for your machine
build/.kdosbuild --selftest
build/.kdosbuild --preview failure 100x30 vt      # one screen, as text
```

The screens are `build`, `activity`, `failure`, `pinned`, `complete`, `startup`, `plan` and
`packages`. The [tiers](../03-architecture/design-language.md#the-glyph-tiers) are `rich`, `vt` (the
text console) and `ascii`. After you change a screen, look at all three.

`make build` replaces `build/.kdosbuild` with a musl binary, which a glibc machine cannot run: the
shell then says `No such file or directory`. Keep your own copy elsewhere:

```sh
KDOSBUILD_BIN=build/.kdosbuild-host script/kdosbuild.sh --list
```

## libkbuild

`src/libs/libkbuild/` is the part of the orchestrator that reads the tree and decides: phases and
lists (`kb_phase.c`, `kb_plan.c`), snapshots and restores (`kb_snap.c`), and the JSON they use
(`kb_json.c`). Archiving and running steps stay in `kdosbuild`. [The C libraries](c-libraries.md)
describes the library with the others.

Keep its readers strict. A file that does not parse to its end counts as absent, because a guess at a
damaged manifest or plan would restore the wrong tree or narrow the build without a word.

## See also

- [How KDOS is built](how-kdos-is-built.md) — one build, from clone to ISO
- [Developing](developing.md) — the everyday commands
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#self-hosting) — why the build makes its own toolchain
- [Packaging](../03-architecture/packaging.md) — what `kpkg` does inside a phase
- [Writing ports](writing-ports.md) — the recipes the phases install
- [Build troubleshooting](build-troubleshooting.md) — reading a failed step
- [Testing](testing.md) — checking the result

<!-- book-nav -->
---

*Part V — Building and developing, chapter 32.* Previous: [31. Developing](developing.md) · [Contents](../README.md) · Next: [33. Writing ports](writing-ports.md)
