# The build system

This chapter describes the machinery underneath `make build`, the command that builds KDOS from
this repository. It is written for contributors who need to resume, narrow or debug a build, or
change the build machinery itself.

Read [How KDOS is built](how-kdos-is-built.md) first for the story of a build from `git clone` to a
bootable ISO, and [Developing](developing.md) for the everyday commands. This chapter explains why
those commands behave as they do. It covers:

- the container the build runs in. A container is a way to run programs apart from the rest of
  the machine, with their own view of the filesystem;
- the phases, which are the stages of the build, and how each one runs;
- the chroot the later phases execute inside. A
  [chroot](../06-reference/glossary.md#chroot) is a directory that a program is made to treat as
  the root of the filesystem;
- what the first and last phases do to the root filesystem: the `fs/` sync, the orphan sweep and
  the packaging steps;
- how sources are fetched beforehand;
- [snapshots](../06-reference/glossary.md#snapshot) and build plans, the two mechanisms that let
  you test a change without a full rebuild;
- `kdosbuild`, the program that orchestrates the build, down to its flags, keys, log files and
  machine-readable output.

## The shape of a build

A build turns the repository into two things:

- a root filesystem at `build/fs`, holding every package the build made;
- a bootable image at `build/iso-build/kdos.iso`, which carries the
  [base](../03-architecture/packaging.md#the-base-image) cut from that filesystem.

This section follows a build from the command you type down to the scripts that do the work, and
then defines the four terms the rest of the chapter uses.

Four layers take part, each started by the one before it:

1. **`make build`** checks that it is safe to start, makes sure the builder image is present, and
   runs the build container from it. The details are under
   [What `make build` does before the container starts](#what-make-build-does-before-the-container-starts).
2. **`script/kdosbuild.sh`**, inside that container, compiles the orchestrator from source when
   its sources, flags or compiler changed, and runs it.
3. **`kdosbuild`**, the orchestrator, discovers the phases under `script/phases/` and runs them in
   order. It writes logs as it goes, and a snapshot of each phase when asked to.
4. **The phases** do the work: the first two in the container itself, the rest inside the target
   root filesystem through `script/chroot/exec.sh`.

Four terms are used throughout:

- A **port** is a recipe for building one package: a `kpkgbuild` metadata file with a `build.sh`
  beside it. See [Writing ports](writing-ports.md).
- A **shelf** is the subject directory an upstream port is filed in. Upstream software has its
  recipes at `ports/core/<shelf>/<name>/`, on 102 shelves listed in `ports/shelves`. KDOS's own
  programs have theirs directly under a `src/` area: `src/system/`, `src/art/`, `src/desktop/` or
  `src/daemons/`. A port is known by its bare name wherever it is filed, so the shelf never appears
  in a package list or on a command line. See
  [Repositories and shelves](../03-architecture/packaging.md#repositories-and-shelves).
- A **phase** is one stage of the build: a directory under `script/phases/` whose name starts with
  a number and an underscore.
- The **target tree** is `build/fs`, the root filesystem the build assembles and every phase from
  `20_selfhost` on runs inside.

Other terms, such as chroot, cross toolchain, pack and glyph tier, are defined in the
[Glossary](../06-reference/glossary.md).

### What `make build` does before the container starts

`make build` refuses to start while `build/iso-build/kdos.iso` is held open by another process.
Rewriting an image that a virtual machine is reading gives that guest I/O errors.
`make build ALLOW_ISO_IN_USE=1` overrides the check.

It then makes sure the container engine holds the builder image. The engine is the program that
runs containers, docker or podman, named by `KDOS_ENGINE`. The builder image is one of two:

- the KDOS SDK that `ports/sdk.idx` pins, `localhost/kdos-sdk:<tag>`, pulled by `make sdk-pull`
  when it is missing;
- with `KDOS_BUILDER=alpine`, or when no SDK is pinned, `os-dev`, built from the repository's
  `Dockerfile` (Alpine 3.23 with GCC, GNU make, the GNU userland, bison, flex, zstd and Python).

It runs that image with `--pull=never`, no network, `--privileged` and a CPU weight rather than a
cap (see [CPU share](#cpu-share) below).

`make build` asks the engine for a terminal only when its own standard input is one, so a build
started with no terminal (from CI, or with `</dev/null`) still starts. Redirecting only the output
is not enough: the container still gets a terminal and draws the full-screen interface into the
file. A logged build from an interactive shell therefore takes `BUILD_ARGS=--plain` (see
[Headless and structured output](#headless-and-structured-output)).

`make build` downloads no source, and nothing at all once the builder image is in place. Every
source has to be in place beforehand, which is what `make fetch` does (see
[Fetching sources in a container](#fetching-sources-in-a-container)).

### What the container sees

The container sees the repository at `/workspace`. `src/`, `fs/`, `script/`, `ports/`, `docs/`
and `testing/`, the `Makefile`, the `Dockerfile` and `LICENSE` are mounted read-only and only
`build/` is writable, so a build cannot modify its own sources. Nothing else of the checkout,
`.git` included, is mounted.

The `Makefile` passes twenty-one variables in:

- `HOST_UID` and `HOST_GID`, the owner the build's files are given back to (see
  [kdosbuild](#kdosbuild)). Both are empty under a rootless engine, one that an ordinary user runs
  without root's rights, whose container root already is that owner.
- The commit:
  - `KDOS_GIT_COMMIT` and `KDOS_GIT_DIRTY`, recorded in each snapshot and stamped into
    `/etc/os-release` and `/etc/kdos-release`;
  - `KDOS_GIT_DATE`, the commit's date, stamped beside them;
  - `KDOS_GIT_TIME`, the commit's time in Unix seconds, stamped into `/ports/TREE` and into
    `/etc/kdos-release` as `TREE_TIME`;
  - `KDOS_GIT_TAG`, the release tag (`v<digit>…`) on `HEAD` (see
    [The release tag](#the-release-tag)).
- The job count `KDOS_JOBS`. It is empty unless you set it, and `make build` stops when it is set
  to anything but a positive whole number.
- The image:
  - the `system.sfs` codec `KDOS_ISO_COMP`, which is its compression method, and block size
    `KDOS_ISO_BLOCK`;
  - the [size gate](#the-image-ledger-and-the-size-gate)'s limit `KDOS_ISO_MAX`, a positive number
    of bytes, and its switch `KDOS_ISO_GATE`, `0` or `1`;
  - the limit of a `KDOS_ISO_SOURCES=1` image, `KDOS_ISO_SOURCES_MAX`, `0` or a positive number of
    bytes;
  - what the ISO carries, `KDOS_IMAGE`, `base` (the default) or `full`.

  `make build` stops on any other value of the last four.
- The caches: the compiler-cache switch `KDOS_CCACHE`, and the package-store switch
  `KDOS_PKG_STORE` with its cap `KDOS_PKG_STORE_MAX`.
- The five opt-in packaging flags `KDOS_ISO_SOURCES`, `KDOS_ISO_OFFLINE`, `KDOS_PACK_KDOS`,
  `KDOS_MAKE_BINHOST` and `KDOS_SDK_IMAGE`.

Each one's values and the step that reads it are in the table under
[`env -i` means every variable must be named](#env--i-means-every-variable-must-be-named).

### CPU share

`make build` runs the container with `--cpu-shares=256`, a weight rather than a cap, and adds a
`--cpus` cap only when `KDOS_JOBS` is set. A weight sets the container's share of the CPUs while
other programs compete for them, and a cap limits what it may use at any time.

A rootless engine gets neither unless the cgroup `cpu` controller is delegated to the user, because
it refuses to start a container with a CPU setting it cannot apply. Cgroups are the kernel's
mechanism for limiting what a group of processes may use. `script/lib/engine.sh cpu` is the test.

## Phases

A phase is one stage of the build, and the phases run in a fixed order. This section lists them,
says what each one builds, and explains the package lists that decide which ports a phase installs.
You need it when you add a port, move one between phases, or want to know which phase to re-run.

The orchestrator lists `script/phases/`, keeps the directories whose names are a number followed
by an underscore, and runs them in sorted name order. The part of the name after the number is the
phase's short name: `41_system` is the phase `system`, and either form is accepted wherever a
phase is named. Each phase either holds numbered shell scripts or a package list naming the ports
it installs.

Nothing else under `script/` is a phase:

| Under `script/` | Holds |
|---|---|
| `env/` | The environment the phases share |
| `chroot/` | The chroot wrappers |
| `lib/port.sh` | The port reader the first two phases source |
| `lib/imageset.py` | The closure of the [base image](../03-architecture/packaging.md#the-base-image). A closure is a set of ports together with everything they depend on |
| `lib/engine.sh` | The one answer to which container engine runs KDOS's containers, docker or podman, and how it runs |
| `lib/sdk.sh` | The reader of the pin in `ports/sdk.idx`, which pulls, checks and loads the pinned [SDK image](#the-sdk-image) |
| `lib/ociimage.py` | The writer of a container image from a list of files, with no container engine; `115_sdk.sh` runs it |
| `lib/imagerecord.sh` | The step that puts a release's signed slot image manifest into the root `110_iso.sh` packs |
| `kdosbuild.sh` | The host wrapper the `Makefile` runs |
| `bin/` | The `ninja` and `meson` wrappers the chroot phases put first on the search path (see [The phase environment](#the-phase-environment)) |
| `book/` | The renderer of *KDOS from Scratch* |
| `site/` | The generator of the kdos.dev homepage and `README.md` |
| `lib/offline.sh` | What the [offline media](../03-architecture/packaging.md#the-offline-media) share: the checks of a binhost and a finished image, the licence notice, and the writer of the full offline ISO |
| `app-volumes.sh` | The writer of a binhost as volumes a FAT stick holds |
| `release-image.sh` | The writer of a release's signed whole-slot image and its deltas |
| `release-check.sh` | The check, run by `make release-check`, that a checkout and its build are a release `make release` may upload |
| `etc-pristine.sh` | The writer of an earlier release's `/etc` list, `fs/usr/share/kdos/etc-pristine/<tag>`, from its tag and from `etc-measured/<tag>`; `--measure <tag> <root>` writes that measured part from the release's published image; `--check`, which preflight runs, compares every committed list with what it writes (see [Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc)) |
| `etc-measured/` | One file per release whose image has no `/etc` list of its own: the `/etc` files its image build wrote, by hash, as `etc-pristine.sh --measure` read them from its published image |
| `kdos-get-full.sh` | The script that downloads, checks and joins the full offline ISO of a release |
| `migrate-phase-names.sh` | The tool that renames the state under a `build/` keyed by an older set of phase names |
| `hooks/` | The git [pre-push hook](writing-ports.md#the-pre-push-hook) |

The phases themselves are these:

| Directory | Title | Runs in | Contents | Snapshots |
|---|---|---|---|---|
| `00_cross` | Cross Toolchain | Container | 2 scripts: cross binutils and gcc for `x86_64-kdos-linux-musl` (musl is the C library KDOS is built on) | `cross fs mark` |
| `10_bootstrap` | Base Userland | Container | 22 scripts, `000_file_system.sh` to `130_kinstall.sh`: the `fs/` overlay, kernel headers, musl, libstdc++, ncurses, xz, gzip, tar, the GNU userland (coreutils, diffutils, findutils, gawk, grep, patch, sed), readline, bash, binutils, gcc, make, kpkg, kinstall | `cross fs mark` |
| `20_selfhost` | Self-Hosting Bootstrap | Chroot | `packages.txt`: fortify-headers first, then tar, musl, zlib, binutils, diffutils, m4, gawk and gcc rebuilt inside the chroot, with what they depend on; gcc's install hook removes the `x86_64-kdos-linux-musl` trees `10_bootstrap`'s compiler left | `fs` |
| `30_foundation` | Build Foundation | Chroot | `packages.txt`: build systems, perl and python3, base libraries, archive, TLS and documentation tooling, ccache | `fs` |
| `31_compilers` | Compilers | Chroot | `packages.txt`: LLVM, clang, lld and their pinned 21 series, compiler-rt, libunwind, openmp, rust, cargo-c, bindgen, cbindgen, go, ghc, cabal-install, pandoc, zig, nodejs, ruby, asciidoctor, the ccache manual page | `fs` |
| `40_lang` | Languages | Chroot | `packages.d/`: language modules, language implementations, build, documentation and developer tools, version control | `fs` |
| `41_system` | System | Chroot | `packages.d/`: everything with no graphics and no toolkit in its dependency closure, among it services, networking, storage, command-line tools, codecs, firmware, fonts, science and hardware libraries, the KDE ports with no toolkit in their closure (`extra-cmake-modules` and `cxx-rust-cssparser`), and KDOS's identity generators, icon marks, wallpapers, boot splash, `kdos-bb`, the two books and the pack tools | `fs` |
| `42_graphics` | Graphics Stack | Chroot | `packages.d/`: the Wayland and X11 libraries, Xwayland, Mesa, the media frameworks, and `kdos-tools` and `kdos-boxsock` | `fs` |
| `43_toolkits` | Toolkits | Chroot | `packages.d/`: GTK, Qt 5 and 6, KDE Frameworks, the Plasma libraries Gear applications link (`libplasma`, `kpipewire`, `plasma-activities`, `union` and the rest), the KDE Gear libraries, `kdeedu-data`, Plasma's sound themes and wallpapers, `kdos-appbox` and the sound theme `kdos-sounds` | `fs` |
| `44_apps` | Applications | Chroot | `packages.d/`: the natively ported graphical applications, KDE Gear's among them, on their subject shelves | `fs` |
| `50_desktop` | Desktop | Chroot | `packages.txt`: the KDE Plasma session (KWin, `plasma-workspace`, `plasma-desktop`, System Settings, Discover and the other session modules), SDDM, the KDE portal, fcitx5 and its engines, KDOS's own Plasma integration from `src/art` and `src/desktop`, the seven daemons of `src/daemons` (six run as root; `kdos-mdnsd` runs as `nobody`), and the eleven meta ports | `fs` |
| `60_kernel` | Kernel | Chroot | `packages.txt`: `dwarves` and `linux` | none |
| `70_image` | Image | Chroot | 22 scripts: see [The packaging steps](#the-packaging-steps) | none |

How many ports each list names and installs is counted in
[The ports catalogue](../06-reference/ports-catalogue.md#the-phases).

In the "Runs in" column, "Container" means the build container itself, running as root. "Chroot"
means inside `build/fs`, described in [The chroot](#the-chroot). A phase runs in the chroot when
its `phase.env` sets `CHROOT=1`.

The catalogue counts two things for a package phase. The names are the non-comment lines of the
phase's list. The ports installed are what the phase installs after the phases before it, since a
name an earlier phase already installed from the same recipe is skipped.

**The numbering has gaps.** Phases are numbered in bands of ten, and the phases that divide one
stage are numbered inside its band: `30` and `31`, `40` to `44`. A new phase takes a free number
between two others, and no existing phase, snapshot, log directory or page has to be renamed for
it. Steps inside a script phase are numbered the same way (`060_gzip.sh`, `061_tar.sh`,
`062_coreutils.sh`), so the order they run in is the order their numbers say.

**The first two phases bootstrap the tree.** They build a
[cross toolchain](../06-reference/glossary.md#cross-toolchain), a compiler that runs on one system
and produces programs for another, and use it to cross-compile a minimal userland into `build/fs`.
The userland is the set of programs that run outside the kernel. This one includes `kpkg`, the
package manager, and `kinstall`, the installer. Both are compiled directly from
`src/system/kdos-kpkg` and `src/system/kdos-installer` rather than installed as ports, because
nothing can be installed as a port until `kpkg` exists:

- `kdos-kpkg` and `kdos-installer` have recipes, named in `41_system`'s list. The packages it builds
  there adopt the `/usr/bin/kpkg` and `/usr/bin/kinstall` the bootstrap left unowned.

The other ports of `src/system` and `src/art` are built in `41_system`, `42_graphics`,
`43_toolkits` and `50_desktop`, each where its dependencies first exist.

**From `20_selfhost` on, the build is self-hosting**, which means the tree builds itself with its
own tools. The package phases are lists of ports that `kpkg` builds inside `build/fs` with the
compilers `20_selfhost` rebuilt there, and `70_image` runs its scripts in the same chroot.

**The desktop is a phase of its own** for two reasons:

- It is the only phase whose package search path includes `src/desktop` and `src/daemons`. Those
  hold KDOS's Plasma code (its System Settings pages, widgets, KWin effects and scripts, the
  Discover backend and the graphical installer) and the root daemons. That code links `libplasma`,
  KWin and `libdiscover`, which this phase installs.
- It gives the userland phases a snapshot of their own below the desktop. Restoring `44_apps`
  re-runs every port the desktop's list installs, then `60_kernel`'s `dwarves` and `linux`, which
  that tree does not yet hold, then `70_image`.

A change to one desktop component needs none of that. A build plan,
`--phases 50_desktop,70_image --rebuild <port>`, rebuilds that port on the current tree. The
kernel is the last port phase before the image.

The desktop's list is the session and nothing an application needs at build time. A port of
`40_lang` to `44_apps` never names a `50_desktop` port in its `depends`, which would pull the
session into an application phase. A Gear application that talks to a session daemon at run time,
such as the alarm clock waking the machine through PowerDevil, finds it because the session is
installed, not because its recipe names it.

The list ends in a `meta` section of eleven source-less ports: `kde-plasma`, `kde-gear`, the eight
`kde-gear-*` sets and `kde-all`. They name other ports and build nothing. They are what
`kpkg install kde-gear-games` gives a machine; the image is the whole built tree, whatever the
metas name. See [Packaging](../03-architecture/packaging.md).

### Package lists

A package list is the text file, or set of files, that names the ports a package phase installs.
You edit one whenever you add a port to the build.

A package phase's list is either one `packages.txt` or a directory, `packages.d/`, of `*.txt`
files. In each file a line is one port name, and blank lines and lines starting with `#` are
ignored. The files of a `packages.d/` are read in byte order, the order `LC_ALL=C` sorts in, as if
they were one file. A file whose name does not end in `.txt`, or starts with a dot, is not part of
the list.

The five userland phases, `40_lang` to `44_apps`, use `packages.d/`, one file per shelf:

- `<shelf>.txt` holds that shelf's ports, for example `41_system/packages.d/network.txt`.
- `src-<area>.txt` holds KDOS's own ports from one `src/` area, for example
  `42_graphics/packages.d/src-system.txt` with `kdos-tools`.
- `00-order.txt`, in a phase that has one, sorts before every other file and holds the runs whose
  order a comment pins, whatever shelves their ports are on.

The other package phases keep a single `packages.txt`:

- In `30_foundation`, `31_compilers` and `50_desktop` a shelf heading, a comment line of the form
  `# <shelf> — <description>`, opens the ports of each shelf. Names written ahead of the first
  heading are that list's pinned run, the counterpart of `00-order.txt`.
- The two shortest lists, `20_selfhost`'s and `60_kernel`'s, have no headings.

The orchestrator ignores comments; the headings are read only by `testing/phaseclosure.py`.
[Preflight](../06-reference/glossary.md#preflight), the check of the tree's wiring that builds
nothing, checks that every `packages.d/` file is named after a shelf `ports/shelves` lists or a
`src/` area that holds ports, and holds only ports filed there.

**Where a new port is listed.** A port goes in the list of a phase whose subject it fits and in
which every port it depends on is either installed by an earlier phase or named in the same list.
Within that phase it goes in the file for its shelf: `41_system/packages.d/network.txt` for a port
filed at `ports/core/network/<name>/`, or `src-<area>.txt` for one of KDOS's own. In a phase with a
single `packages.txt` it goes under its shelf's heading, and a shelf the list has no heading for
yet gets one. Which phase fits depends on what the port is:

- a port whose dependencies reach Wayland but no toolkit belongs in `42_graphics`;
- a graphical application built on a toolkit belongs in `44_apps`;
- a library such an application links belongs in `43_toolkits`;
- a part of the Plasma session belongs in `50_desktop`;
- a port an earlier phase's port depends on belongs in that earlier phase.

`testing/phaseclosure.py` names the phases involved when the choice is wrong. See
[Writing ports](writing-ports.md) for the rest of adding a port.

**Lists the orchestrator refuses.** `kdosbuild` refuses to start a build, and exits with status 2,
in three cases:

- a phase has both a `packages.txt` and a `packages.d/` (which list is meant would be a guess);
- a `packages.d/` holds no `.txt` file;
- a phase has no list and no script.

Each would install nothing and report success. `kdosbuild` names the phase on every run, `--list`
included. It also refuses when `script/phases/` holds no phase at all.

### Every phase installs exactly its list

A list names every port its phase installs, and nothing else. The rule matters because a port
can pull in others through the `depends =` line of its recipe, and those would otherwise be
installed by a phase that never names them. This section describes the check that enforces the
rule and the one list that repeats names on purpose.

**The check.** From `30_foundation` on, the ports a phase's list pulls in through `depends =`,
less everything the phases before it installed, must be exactly the ports the list names, less the
same. `testing/phaseclosure.py` computes it the way `kpkgdepends` resolves, and preflight runs it.
A port a phase installs without naming it fails the check. The failure gives the phase, the chain
of dependencies that pulled the port in, and the later phase that names it if one does. The check
also refuses:

- a name that is not a port on the phase's `PORT_REPO`;
- a name listed twice in one phase;
- a phase with both kinds of list;
- a dependency that resolves only on a later phase's `PORT_REPO`, since that port cannot be built
  where the phase needs it.

`20_selfhost` is not held to the check: its nine names install fifteen ports.

**Re-lists.** A name an earlier phase already installed, a **re-list**, is accepted only in a
list's pinned run: `00-order.txt` in a `packages.d/`, or the names ahead of the first shelf heading
in a `packages.txt`. In a shelf's file or under a shelf's heading it is refused, naming the phase
that installs the port, so a shelf's list cannot claim a port another phase builds.

**What a port's closure reaches.** The four phases from `41_system` to `44_apps` are also held to
what a port's closure reaches, by the table in
[Which phase lists a port](writing-ports.md#which-phase-lists-a-port):

- a `41_system` port reaches neither the graphics stack nor a toolkit;
- a `42_graphics` port reaches the graphics stack and no toolkit and is not an application (a port
  nothing depends on, filed on an application shelf);
- a `43_toolkits` port reaches a toolkit;
- a `44_apps` port is one nothing depends on whose closure reaches a toolkit, or the graphics
  stack from an application shelf.

"Nothing depends on" counts the `depends` of the ports `44_apps` and the phases before it install.
A later phase's port builds after all four and orders nothing in them, so the `50_desktop` meta
ports, which name every Gear application, leave each one in `44_apps`. A port listed against its
row fails with the phase the table gives it. `50_desktop` is not held to the table, since every
port of the session reaches a toolkit, but its list is held to its closure like every other.

The rule is what makes a phase mean something. A port cannot quietly move into an earlier phase
because something there started depending on it, and a list cannot reach forward into a later one.
A new `depends =` entry that breaks the layering fails preflight, naming the port and both phases,
instead of changing what a snapshot holds.

**Repeated names.** Between them the lists hold about 2,450 names. A port already installed from
the same recipe is skipped when a later list names it again. A repeated name therefore costs
nothing unless its recipe changed, and then it rebuilds that port at the point the list names it.
`30_foundation` uses this on purpose, and is the only list that does. Its pinned run holds, in
order:

1. `fortify-headers`.
2. The 18 build tools recipes use without naming them in `depends`: `musl`, `gcc`, `binutils`,
   `make`, `file`, `muon`, `pkgconf`, the autotools, `m4`, `bison`, `flex`, `cmake`, `meson`,
   `ninja`, `python3` and `perl`.
3. `bash` and the GNU userland every `build.sh` runs in: `coreutils`, `grep`, `which` and
   `musl-utils`.
4. The rest of what `20_selfhost` installs: `tar`, `diffutils`, `gawk` and `zlib` from its list,
   and `ncurses` and `readline`, which its dependencies pull in.

The reason is the same for every name in the run: a changed one is rebuilt before anything in the
phase uses it.
Nine of the run's names repeat `20_selfhost`'s list: `fortify-headers`, `musl`, `gcc`, `binutils`,
`m4`, `tar`, `diffutils`, `gawk` and `zlib`.

`41_system/packages.d/00-order.txt` holds only its header comment and names no port, so
`41_system` has no pinned run. A run goes there when a comment has to pin its order. No other
userland phase has an order file.

**Recipes no list names.** The lists install every recipe in the tree. `ports/unbuilt` is the
place for a recipe kept for a `kpkg install` on a machine that wants it and built by no phase, and
it names none. `040_orphans.sh` removes a package `ports/unbuilt` names from the image if an
earlier build left it installed. The four ports no list names, `gmp`, `mpfr`, `mpc` and `xxhash`,
are `20_selfhost`'s dependencies. `testing/bookcounts.py`, which `testing/docscheck.sh` runs, fails
on a recipe no phase installs unless `ports/unbuilt` names it, and on a name there that a phase
does install.

[The ports
catalogue](../06-reference/ports-catalogue.md) lists every port by shelf with the phase that
installs it. Shelves, and the recipe's own `group =` key, which is a different thing, are explained
in [Packaging](../03-architecture/packaging.md#the-group-key).

### Where kpkg looks for a port

A port repository is a directory `kpkg` searches for recipes. The list of repositories differs
from phase to phase, so a port can only be built by a phase whose repositories hold its recipe. A
phase sets the list with `PORT_REPO` in its `phase.env`:

| Phase | Port repositories |
|---|---|
| `20_selfhost`, `30_foundation`, `31_compilers` | None set, so `kpkg` takes the list in the tree's `/etc/kpkg.conf`: `/ports/core` and four `/ports/src/` directories that do not exist in the build chroot, leaving `/ports/core` |
| `40_lang` to `44_apps`, `60_kernel` | `/ports/core /kdos/src/system /kdos/src/art` |
| `50_desktop` | `/ports/core /kdos/src/system /kdos/src/art /kdos/src/desktop /kdos/src/daemons` |

Inside a repository, `kpkg` looks for `<repo>/<name>/` and then for `<repo>/<shelf>/<name>/`:
`ports/core` holds its ports one shelf down, and each `src/` area holds its own directly. The
lookup follows these rules:

- A name found at two places inside one repository is an error that names both paths, and `kpkg`
  stops rather than pick one.
- A recipe nested below its shelf is refused by the walk that lists every port and is not found by
  a lookup.
- A name held by two repositories is taken from the first. Preflight refuses a name filed twice
  anywhere in the tree, across every shelf and `src/` area, so in this repository that never
  decides anything.
- Shelves are never listed on `PORT_REPO` itself, which holds at most eight repositories. An entry
  past the eighth is dropped with a warning.

## How a phase runs

This section explains what the orchestrator does with one phase: how it turns the phase into
steps, how it decides which steps have work to do, and what it records about each. It is the
section to read when a build skips something you expected it to build, or builds something you
expected it to skip.

When the orchestrator reaches a phase, it expands the phase into steps and runs them one at a
time. With `--port-jobs` a package phase runs several of its ports at once, level by level (see
[Building a package phase by level](#building-a-package-phase-by-level)). How the steps are made
depends on what the phase holds.

**A script phase** has one step per `*.sh` file in its directory, in sorted order (a name starting
with a dot is ignored). The step runs `bash <script>` in the container, or
`script/chroot/exec.sh bash <script>` for a chroot phase. The script sources its own phase
environment, which means it reads the settings in that file into its own shell, with a
`source script/phases/<phase>/phase.env` line near its top. The one exception is
`70_image/100_packs.sh`, which needs nothing from it. Preflight checks that every file a build
script sources exists, and that a step sources its own phase's `phase.env` and not another's.

**A package phase** is resolved first. The orchestrator runs `kpkgdepends`, the `kpkg` tool that
prints an install order, through the same wrapper:

```sh
source script/phases/41_system/phase.env && export PKGDB_DIR=/dev/null && kpkgdepends <every name in the list>
```

Pointing `PKGDB_DIR` at `/dev/null` makes the package database look empty, so `kpkgdepends` prints
the full install order for the list and its whole dependency closure, not only what is missing.
Each name in that order becomes a row of the phase, and each row that has work to do is a step:

```sh
source script/phases/41_system/phase.env && kpkg install <port>
```

A port the [build plan](#build-plans) forces with `--rebuild` gets `kpkg install -f <port>`.

A phase whose list names no ports, or whose plan selects none of its scripts, finishes at once.

### Which rows have work to do

Before the first step runs, the orchestrator asks of every row the question `kpkg install` would
ask: is this port installed, and does its
[recipe hash](../06-reference/glossary.md#recipe-hash) still match the port as it stands? The
recipe hash is a checksum over the port's recipe files, so it changes when the recipe does. The
orchestrator asks on the host, without entering the chroot:

- It reads the database the chroot reads, `build/fs/var/lib/kpkg/db`.
- It finds each port in the phase's `PORT_REPO` mapped onto the repository (`/ports/...` is
  `ports/...`, `/kdos/...` is the repository root).
- It applies the check that `KPKG_STRICT_RECIPE=1` turns on.

A port that is installed and current is marked done with the note `installed`. It stays in the
list, dimmed, so the phase still shows its whole closure. In a phase re-run on a built tree that
is most of the order, and each of those rows would otherwise cost an entry into the chroot only to
print `Skipping`.

That first answer is provisional. When the run reaches the row, the orchestrator asks again. A
recipe or a library edited while earlier ports built therefore still reaches a later port in the
same run, as it would have if `kpkg` had asked when the step started:

- A row still current is passed over and never runs, and is never announced as a running step.
- A row that is not current by then loses its mark and its step runs.

The phase finishes, and its snapshot counts it complete, only once every marked row has been asked
again.

Three kinds of row always run:

- a port the build plan forces with `--rebuild`;
- a port the host cannot find in exactly one place under those repositories;
- every row of a phase whose `phase.env` names `PKGDB_DIR`, `KPKG_ROOT`, `KPKG_CONF` or `--root`,
  whose database the host cannot follow.

The decision is the function `kp_installed_current()` of `libkpkg`, the library `kpkg` is built
on, so the host and `kpkg` have one rule between them. `kpkg` asks it again for every step that
does run: a port whose `kpkgbuild`, `build.sh`, `postinstall.sh` or patches changed is rebuilt
without being named. See
[Deciding what to rebuild](../03-architecture/packaging.md#deciding-what-to-rebuild). The
completion panel and the `--json` result count these rows as `installed`, apart from the steps that
ran.

### File conflicts and clean resolver output

Every install goes through `kpkgadd`'s conflict scan, forced rows included. A port that installs
a path another package owns fails its step with `File conflict detected`, naming each path and its
owner, unless its recipe names that owner in `replaces =`; the declared path then changes hands. See
[Who owns a file](../03-architecture/packaging.md#who-owns-a-file).

The orchestrator reads what `kpkgdepends` prints, so that output has to be clean. Three things keep
it clean:

- `kpkgdepends` writes the install order to standard output and nothing else.
- The orchestrator reads its standard error separately.
- `script/chroot/exec.sh` sends its own diagnostics to `build/logs/chroot.log`.

Every token read back must look like a package name (it starts with a letter or digit and holds
only letters, digits, `.`, `_`, `+` and `-`), so stray output fails the phase instead of being
installed as a package. Resolution also fails when `kpkgdepends` exits non-zero, prints nothing, or
resolves more than 4096 packages. That is the most one package phase may hold and the most `kpkg`'s
resolver returns; a phase that silently built only the first 4096 would report success. A
resolution failure is written to `build/logs/<phase>/expansion.log`.

### Building a package phase by level

A package phase can build several of its ports at the same time. This section describes how the
orchestrator decides which ports may build side by side, how they share the CPUs, and what happens
when one fails.

`kdosbuild --port-jobs N`, given through `BUILD_ARGS` (`make build BUILD_ARGS="--port-jobs 3"`),
builds up to `N` ports of a package phase at once, `N` from 1 to 8. The default, 1, is the serial
run described above, with the same steps and the same commands. Script phases always run one step
at a time.

With `N` above 1, the orchestrator first runs `kpkg help` through the phase's wrapper. A `kpkg`
without `--build-only`, as a tree restored from an old snapshot can carry, runs the phase serially
and says so in a notice. Otherwise the orchestrator gives every port of the resolved order a
**level**, on the host, from the recipes the phase's `PORT_REPO` finds:

- A port's edges are the names on its `depends =` line that are ports of the same phase and come
  earlier in the order. A port the host cannot find in exactly one place depends on every port
  before it.
- The list's **order run**, `00-order.txt` in a `packages.d/` or the names ahead of the first shelf
  heading in a `packages.txt`, is a serial prefix: every port up to the last of its names in the
  resolved order depends on the port before it, and every later port depends on that last one. A
  run a comment pinned stays one at a time, and finishes before anything else of the phase starts.
- A port's level is one more than the highest level among its edges.

The rows of the phase are then its ports level by level. Each level is in the resolved order and
is followed by one commit step titled `install L<n> (<count>)`. The ports of a level build side by
side, each with:

```sh
export KDOS_JOBS=<k> KDOS_JOBSERVER=/kdos/build/jobserver && source script/phases/41_system/phase.env && kpkg install --build-only <port>
```

`--build-only` builds the port into the package cache and installs nothing. Once every port of the
level has built, the commit step runs `kpkg install --commit <ports>`, which installs them one at a
time in the resolved order.

Nothing is installed while a build runs, so every port builds against the earlier phases and the
lower levels and nothing else. What a port sees is decided by the tree, not by which port finished
first. `--port-jobs 2` and `--port-jobs 3` therefore build the same thing as the serial run,
provided every recipe declares what it builds against (see [Writing ports](writing-ports.md)).

**Sharing the jobs.** The ports of a level share the jobs through a **jobserver**, GNU make's
job-slot protocol. A job here is one compiler or other build process running at a time, and the
jobserver hands out a fixed number of slots so that the ports together do not start more.

`J` is `KDOS_JOBS` as the build was given it, or else every CPU the orchestrator may use. The
orchestrator makes a FIFO at `build/jobserver`, which every chroot entry sees at
`/kdos/build/jobserver`, and puts `J − 1` tokens in it. A FIFO is a special file that one process
writes to and another reads from. Each client holds one job without a token and takes a token for
every job beyond it. The build tools reach the FIFO in these ways:

- `common.env` hands the FIFO to GNU make through `GNUMAKEFLAGS` and to cargo through
  `CARGO_MAKEFLAGS`.
- `common.env` leaves `CMAKE_BUILD_PARALLEL_LEVEL` and `CARGO_BUILD_JOBS` unset, so
  `cmake --build` and cargo reach the FIFO rather than a fixed count.
- `script/bin/ninja` gives ninja the FIFO in place of `-j`.

A port building alone therefore runs `J` jobs, and ports side by side share `J` as each needs it:
one that is configuring, linking or packaging leaves its slots to the others. The FIFO is refilled
to `J − 1` whenever a level opens, when no port holds a token, so a client killed while holding one
costs that level a slot and no more. The FIFO is removed when the orchestrator exits.

Each port's own `KDOS_JOBS` is still `k = J / N` (at least 1), and `MAKEFLAGS` stays `-jk`. That is
the count a recipe gets when it passes one itself, to rust's `x.py`, a GHC or a waf build, which
take no part in the jobserver. A ninja call whose `-j` is exactly `k`, as `ninja $MAKEFLAGS`
passes, is taken for the build's own count and joins the jobserver; any other `-j` is the
recipe's. Go sizes itself from the CPUs it may use, and with a jobserver no port is pinned to a
subset of them.

When the FIFO cannot be made, the level runs without a jobserver. Each port gets the fixed count
`k`, and each running port is held to a window of `2k` of the orchestrator's CPUs (all of them if
that is fewer). The windows are spread across the CPUs and overlap, so that cargo, rustc and go
size themselves to their window rather than to the whole machine.

**Starting a port.** A free slot takes the level's next pending port in the resolved order, and
only while `MemAvailable` is at least a quarter of `MemTotal`; with nothing running a port always
starts. Those are the kernel's figures, in `/proc/meminfo`, for the memory a new program could use
and the memory the machine has.

A port the host found installed and current is asked again when its level opens, as the serial run
asks when it reaches the row. A port `--build-only` reports as current builds nothing and is left
out of the commit, and a commit with nothing to install is marked done without running.

**A failure drains the level.** The first port to fail is the build's failed step. No port starts
after it, the ports already running finish, and the build then stops. The level is not committed:
the packages its ports built stay in the package cache, each recorded in a `<name>.pending` file
beside it. A resumed build's `--build-only` reuses one whose recipe hash still matches rather than
building it again. `Q` sends `SIGTERM`, the signal that asks a process to stop, to every running
port's process group, and a second `Q` sends `SIGKILL`, which stops it at once.

**Ownership.** A recipe takes paths through `replaces =` only from a package installed before it:
the replaced package installing after its taker is refused like any other conflict. Within a commit
the order is the resolved order, as in the serial run. The levels can still differ from the serial
run. A port that takes paths from a port of the same phase that the resolved order puts after
it succeeds here when that port was committed at a lower level, where the serial run would refuse
the later port. The commit step watches for kpkgadd's `Taking <n> path(s) from <port>` and names
such a pair in a notice:
`<taker> took paths from <port>; the serial order had <port> last — pin <port> before <taker> in 00-order.txt`.
Pinning the pair in that order makes the serial run install them the way the levels did.

**On the build screen.** The header shows how many steps are running in place of the running
step's time. A phase's duration is the wall-clock span of its steps.

### Running a step

This section says how the orchestrator starts one step, how it stops one, and what counts as a
failure.

Each step runs in a child process with standard input from `/dev/null` and standard output and
standard error merged into one pipe. The child is placed in its own session, so that stopping a
step reaches the whole process tree under it (`make` and every compiler it started), not only the
`bash` at its top. Starting a session also starts a process group, a set of processes that one
signal can reach.

A stop goes in three stages, both delays counted from the first:

1. It sends `SIGTERM` to the group.
2. After five seconds it sends `SIGKILL`.
3. After ten seconds the orchestrator stops waiting for the step, records it as failed with status
   143, and ends the run.

A step that exits non-zero stops the build: the step and its phase are marked failed and nothing
after it runs. A port that fails inside a level first lets the ports running beside it finish. A
step that cannot be started at all, because the pipe or the fork is refused on a machine out of
file descriptors or memory, fails the same way with return code 999 and a named notice.

The orchestrator exports `KDOS_REPLAY` to every step: `1` for a step a build plan named explicitly,
`0` otherwise (see [Build plans](#build-plans)).

### Guards in the early phases

A guard is a check at the top of a script that lets it skip work already done. The first two
phases use guards so that their expensive work is done once per tree.

Every script in `00_cross` and `10_bootstrap` except `000_file_system.sh` starts with a guard: if
its marker file under `build/mark/cross/` or `build/mark/bootstrap/` exists, it exits 0 at once.
A re-run of these phases therefore costs seconds. Three details go with the rule:

- `120_kpkg.sh` stores a hash of every source file `kpkg` is compiled from in its marker instead
  of an empty file, so a change to `kpkg` or its libraries rebuilds it on the next run.
- Every guard stands down when `KDOS_REPLAY=1`.
- `000_file_system.sh` has no guard and syncs `fs/` on every run.

These scripts find a port's recipe and sources through `script/lib/port.sh`, since `kpkg` does not
exist yet. It finds a port only one shelf down, at `ports/core/<shelf>/<name>/`; a recipe loose at
`ports/core/<name>/` is not found. Exactly one shelf may hold the name. A second is an error naming
both, rather than a toolchain built from whichever recipe a glob happened to list first.

### Step logs

A step log is where you read everything a step printed, for example after it failed. Every step
writes its complete output to its own file:

```text
build/logs/<phase directory>/<NNNN>_<name>.log
```

`NNNN` is the step's position within its phase, counted from zero. `<name>` depends on the kind of
step:

- for a script step, it is the script's file name with its numeric prefix removed;
- for a package step, it is the port name followed by `.install`;
- for the commit step of level `n`, it is `L<n>.commit`.

For example:

```text
build/logs/10_bootstrap/0000_file_system.sh.log
build/logs/42_graphics/0123_mesa.install.log
build/logs/42_graphics/0131_L7.commit.log
```

Under `--port-jobs` the positions follow the rows, level by level, and each running port writes its
own file.

The file is verbatim, escape sequences included (the control codes a program prints to colour or
move text on a terminal). The full-screen interface keeps only the last 2000 lines of each step in
memory; the file keeps everything.

Three further files sit under `build/logs/`:

| File | Holds |
|---|---|
| `snapshots.log` | Every notice the build shows (snapshots taken, skipped or failed, restores, plans, stop requests), with a time stamp, so a notice survives the interface that displayed it |
| `chroot.log` | Lines from `script/chroot/exec.sh`: each image-stage overlay it mounts, and warnings for a cgroup tree, or a `docs/`, `testing/`, `Makefile` or `Dockerfile` it could not bind read-only, or an open-files limit it could not raise |
| `<phase>/expansion.log` | Why a package phase could not be resolved |

Reading a failed step's log is covered in [Build troubleshooting](build-troubleshooting.md).

### Step timings

The orchestrator records how long each step took. The *KDOS from Scratch* book takes its build
times from this record. The record is `build/snapshots/timings.json`, which sits beside the
snapshots and is never part of one. It is a JSON object with four members:

- `steps` maps `<phase directory>/<step>` to seconds, where a script step is named by its title
  and a port by its name;
- `phases` maps a phase directory to the wall-clock seconds of the whole phase;
- `machine` maps each key of the two to the machine that measured its figure;
- `machines` describes each machine by what the run was given to build with.

For example:

```json
{
 "steps": {
  "00_cross/binutils": 43.41,
  "10_bootstrap/linux headers": 7.48,
  "41_system/zlib": 1.44
 },
 "phases": {
  "00_cross": 381.09
 },
 "machine": {
  "00_cross/binutils": 1,
  "10_bootstrap/linux headers": 1,
  "41_system/zlib": 2,
  "00_cross": 1
 },
 "machines": {
  "1": {"cpu": "AMD Ryzen 9 7950X 16-Core Processor", "cpus": 32, "memory": 66000000000, "jobs": 0},
  "2": {"cpu": "AMD Ryzen 9 7950X 16-Core Processor", "cpus": 32, "memory": 66000000000, "jobs": 6}
 }
}
```

**What a machine is.** A machine is described by four values:

- `cpu`, the first `model name` of `/proc/cpuinfo` (`unknown` on a processor that has none);
- `cpus`, the number of CPUs the orchestrator may run on;
- `memory`, `MemTotal` in bytes;
- `jobs`, `KDOS_JOBS` as the build was given it, `0` when it was unset and each step worked it out
  from the CPUs and the memory ([the phase environment](#the-phase-environment)).

They are read inside the container. `cpus` is the orchestrator's CPU affinity, which the `--cpus`
cap `make build` sets from `KDOS_JOBS` does not narrow, so `jobs` is what records that cap, and
`memory` is the host's. Two runs that differ in any of the four are two machines, so a run with
`KDOS_JOBS=6` files its figures apart from one without.

An [SBU](../../kfs/17-appendices/glossary.md#sbu) is the standard build unit in which the
*KDOS from Scratch* book gives build times. It is a ratio of two figures and holds only between
figures of one machine, which is what the `machine` map lets a reader tell. A machine no figure
names any more is dropped when the file is written.

**When a figure is written.** Every phase is recorded, `70_image` included. Each figure is the
last measured time, not an average, rounded to two decimals. A step's figure is written when the
step succeeds, and every write is a merge: the file is read, the step's key and its machine are
set, and the whole file is written back atomically, which means a reader never sees it half
written.

A `--continue-from`, `--phases` or `--steps` run therefore changes the keys it measured and keeps
every other one, each still naming the machine of the run that measured it. The figures of one
file may come from several runs and machines. A file that does not parse is started again from the
run's own figures.

Only a step that did its work is recorded, so a step that did nothing never replaces the figure of
one that did:

| Step | Recorded when |
|---|---|
| A script | It wrote any output. The guard of a `00_cross` or `10_bootstrap` script exits in silence, so a guarded script keeps the figure of the run that built it |
| A port | `kpkg` printed `Building <port>...` or `Rebuilding <port> (forced)...` for that port and for no other. A port skipped as installed and current, reused from the package store or already built under `--build-only` keeps its earlier figure. A serial `kpkg install` that also built a dependency it found missing is not recorded, because its time covers both ports |
| A commit step | Never; it installs and builds nothing |

A phase's wall clock is recorded only when every row of it was measured in that run. A phase that
skipped installed ports, ran a guard, was retried, or ran only the steps a plan named therefore
keeps its earlier figure. The `kpkg` step a [retry](#retrying-a-failed-phase) runs ahead of a phase
is filed as `10_bootstrap/kpkg`, the script's own phase, whichever phase it runs ahead of.

**Where the figures go.** `make book-data` copies `steps` into the KDOS from Scratch book under
`docs/kfs`, with the machine each figure names. The book's build-time column counts in units of
`00_cross/binutils`. Its stamp describes the machine that measured the unit, and its build-times
appendix marks a figure from another one. `make cleanbuild` keeps the file with the snapshots;
`make clean` removes it.

## The phase environment

A build step takes its settings from environment variables. These are named values, such as the
compiler to use or the number of parallel jobs, that a program inherits from whatever started it.
This section says where those variables are set for each phase. Read it when you want to know
which flags a port is built with, or why a variable you set does not reach a step.

Each phase's environment is `phase.env` in its own directory: `41_system` reads
`script/phases/41_system/phase.env`. The name does not end in `.sh`, so the step discovery of a
script phase never takes it for a step.

The settings every phase shares are written once, in three `.env` files under `script/env/`. Each
`phase.env` sources one of them, which means it runs that file's lines as if they were its own:

| File | Sourced by | Holds |
|---|---|---|
| `common.env` | Every phase, through one of the two below | The settings that make packages reproducible (`SOURCE_DATE_EPOCH`, `TZ`, `LC_ALL`, `-ffile-prefix-map`, `--build-id=sha1`), described in [Reproducible packages](../03-architecture/packaging.md#reproducible-packages); the job count `KDOS_JOBS` (when not given, the thread count clamped to one job per 2 GiB of memory) exported as `MAKEFLAGS=-j$KDOS_JOBS`, `CMAKE_BUILD_PARALLEL_LEVEL` and `CARGO_BUILD_JOBS`, or, given a jobserver in `KDOS_JOBSERVER`, `GNUMAKEFLAGS` and `CARGO_MAKEFLAGS` naming it in place of the last two; `KPKG_STRICT_RECIPE=1` |
| `host.env` | `00_cross` and `10_bootstrap` | The target triplet, the paths of the workspace, `build/`, the sysroot and the cross toolchain, `pkg-config` pointed at the sysroot, the cross toolchain first on `PATH`, and the base compiler flags. It empties `build/tmp` |
| `chroot.env` | `20_selfhost` onwards | `PKG_CONFIG_PATH`, the compiler named outright (`CC=gcc`, `CXX=g++`), the release compiler and linker flags with fortification (`CFLAGS`, `CXXFLAGS`, `FFLAGS`, `FCFLAGS`, `LDFLAGS`), and after `common.env` the defaults for the build systems that do not read `CFLAGS` (`CMAKE_BUILD_TYPE=Release`, `CARGO_PROFILE_RELEASE_DEBUG=0`, `GOFLAGS`, `CGO_CFLAGS`, `CGO_CXXFLAGS`, `CGO_LDFLAGS`), all set out in [Writing ports](writing-ports.md#the-release-flags); `script/bin` first on `PATH` once `/usr/bin/ninja` exists, whose `ninja` adds `-j$KDOS_JOBS` to a ninja call that names no job count and whose `meson` adds `--wrap-mode=nodownload` to a setup that names no wrap mode; the CMake compiler cache; `ac_cv_prog_cxx_cxx11` set empty; `LANG` and `LC_ALL` set to `C.UTF-8` over `common.env`'s `C`; `PIP_ROOT_USER_ACTION=ignore`; `CONFIG_SITE`, naming `script/env/config.site`, which puts an Autoconf build's `sysconfdir`, `localstatedir` and `sharedstatedir` at `/etc`, `/var` and `/var/lib` under `--prefix=/usr`; from `40_lang` on, the Rust `-sys` switches that link the system library (`LIBGIT2_NO_VENDOR`, `RUSTONIG_SYSTEM_LIBONIG`, `LIBSQLITE3_SYS_USE_PKG_CONFIG`, `ZSTD_SYS_USE_PKG_CONFIG`); `TERM=dumb`; `KPKG_SKIP_INDEX=man`, which leaves the manual index to `70_image`; and `KPKG_STORE_BASE`, the toolchain and base-userland ports every [package store](../03-architecture/packaging.md#the-package-store) key depends on. It removes nothing: `kpkg` empties each port's own work directory before building it and again after a successful build |

The order of the lines in these files matters. `common.env` appends its flags to `CFLAGS`,
`CXXFLAGS` and `LDFLAGS`, so `host.env` and `chroot.env` set their base flags first and source
`common.env` after them. A base assignment made after it would replace the variable and drop the
reproducibility flags, and nothing would report it. `chroot.env` copies its `CGO_*FLAGS` after
sourcing `common.env` for that reason.

A `phase.env` carries what belongs to the phase alone:

- a metadata block for the orchestrator, at the top;
- `CHROOT=1` for a chroot phase;
- `PORT_REPO` where the phase needs more than the default;
- after sourcing the shared file, whatever differs from it.

The `30_foundation` file is typical:

```bash
# --- build-system metadata ---
# The orchestrator parses these from this file's own text and follows no
# `source`, so they stay here rather than in a shared file.
export KDOS_PHASE_TITLE="Build Foundation"
export KDOS_PHASE_DESC="build systems, interpreters, base libraries"
export KDOS_SNAPSHOT_PATHS="fs"
export KDOS_SNAPSHOT_EXCLUDE="fs/tmp/* fs/var/cache/kpkg/work/* fs/dev/* fs/proc/* fs/sys/* fs/run/* fs/kdos/* fs/ports/* fs/root/.cache/* fs/root/.cargo/* fs/root/.npm/* fs/var/tmp/*"

export CHROOT=1

export LD_LIBRARY_PATH="/usr/lib:/usr/local/lib:/usr/lib64:/usr/local/lib64"${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}

source "${BASH_SOURCE[0]%/*}/../../env/chroot.env"
```

What the phases set beyond the shared files:

| Phase | Sets |
|---|---|
| `00_cross`, `10_bootstrap` | `MARK`, the marker directory `build/mark/cross` or `build/mark/bootstrap` (see [Guards in the early phases](#guards-in-the-early-phases)) |
| `20_selfhost` | Unsets `CC`, `CXX` and `ac_cv_prog_cxx_cxx11`: it builds the native compiler every later phase names, with only the bootstrap gcc installed, so its configure scripts find their own compiler and C++ mode |
| `30_foundation`, `31_compilers` | `LD_LIBRARY_PATH` over `/usr/lib`, `/usr/local/lib` and the `lib64` pair |
| `40_lang` to `44_apps`, `50_desktop`, `60_kernel` | `PORT_REPO` (see [Where kpkg looks for a port](#where-kpkg-looks-for-a-port)) |
| `70_image` | `KDOS_ACCENT`, the colour scheme the image ships in, which `050_theme.sh` checks against `libkcolor`'s compiled default; unsets `PKG_CONFIG_PATH` and `ac_cv_prog_cxx_cxx11`, since the phase builds no port and a tool it runs should see the chroot's own defaults |

Two of the settings in `chroot.env` deserve a reason:

- **The compiler is named, not discovered.** A `configure` script is the script many source
  packages run before building, to find out what the system offers. Some `configure` scripts prefer
  clang once it is installed, and a distribution that builds itself cannot let its toolchain depend
  on which ports are present.
- **`ac_cv_prog_cxx_cxx11` is set empty.** That stops an Autoconf `configure` lowering the C++
  standard to C++11 (see
  [Build troubleshooting](build-troubleshooting.md#autoconf-lowering-the-c-standard)).

The orchestrator needs a few facts from each `phase.env` too, such as the phase's title and
whether it runs in the chroot. It **parses** the file as text to get them and never sources it.
`host.env` removes a work directory (`rm -rf $BUILD_DIR/tmp`), and sourcing a `phase.env` in the
orchestrator's own process would run that removal, and every other line, in the orchestrator's
process instead of the step's. The parser therefore:

- reads only the `phase.env` file's own text, and follows no `source` line;
- reads only lines of the form `export NAME=VALUE`;
- honours only five keys: `CHROOT`, `KDOS_PHASE_TITLE`, `KDOS_PHASE_DESC`, `KDOS_SNAPSHOT_PATHS` and
  `KDOS_SNAPSHOT_EXCLUDE`;
- takes the value as a literal with no expansion. A quoted value ends at its closing quote, and an
  unterminated quote reads as empty. An unquoted value ends at whitespace or a `#`.

Because the parser follows no `source`, those five keys are written in every `phase.env` and never
in a shared file. `CHROOT=1` written only in `chroot.env` would not be seen, and every chroot phase
would run in the container. `testing/phaseclosure.py` reads `PORT_REPO` from the same text for the
same reason.

What the parser makes of the keys:

- `CHROOT=1` selects the chroot wrapper. Any other value, or no line, runs the phase in the
  container.
- A phase with no `phase.env`, or no title in it, is titled after its short name with underscores
  and hyphens turned into spaces.
- The snapshot keys are described in [Snapshots](#snapshots).

### `env -i` means every variable must be named

`env -i` starts a program with an empty environment, and the chroot is entered that way. A step
inside the chroot therefore sees none of the container's variables unless the wrapper passes them
on by name. Only these variables reach a step inside it:

| Variable | Value | Read by |
|---|---|---|
| `HOME` | `/var/tmp/kdos-home`, which `exec.sh` creates (mode 0700) before each entry; snapshots leave `var/tmp` out and `110_iso.sh` excludes the directory, so no tool's dotfiles, caches or registries reach the image | Everything |
| `TERM` | The caller's | Everything |
| `PATH` | `/usr/bin:/usr/sbin:/bin:/sbin:/usr/local/bin`, with `/kdos/script/bin` put in front by `chroot.env` once ninja is installed; the directory holds the `ninja` and `meson` wrappers and is not in the image | Everything |
| `KDOS_REPLAY` | `0` or `1` | A step whose "already done" guard must stand down because a plan named it (see [Build plans](#build-plans)) |
| `KDOS_JOBS` | A number, or empty | `script/env/common.env`, which computes the job count inside the chroot when it is empty |
| `KDOS_ISO_SOURCES` | `0` or `1` | `70_image/110_iso.sh`, to copy the sources onto the ISO (see [The packaging steps](#the-packaging-steps)) |
| `KDOS_ISO_OFFLINE` | `0`, `1`, `iso` or `volumes` | `70_image/112_offline.sh`, to write the [offline media](../03-architecture/packaging.md#the-offline-media) from the finished live ISO and the binhost |
| `KDOS_PACK_KDOS` | `0` or `1` | `70_image/100_packs.sh`, to pack this root filesystem as the base pack `kdos`, and `110_iso.sh`, to put that pack on the ISO |
| `KDOS_MAKE_BINHOST` | `0` or `1` | `70_image/010_binhost.sh`, to write the packages this build made into a signed binhost |
| `KDOS_SDK_IMAGE` | `0` or `1` | `70_image/115_sdk.sh`, to write the [SDK image](#the-sdk-image) into `build/sdk/` |
| `KDOS_ISO_COMP` | `xz`, `xz-bcj`, `zstd:1` to `zstd:22`, or empty for `zstd:19` | `70_image/110_iso.sh`, as the codec of `system.sfs`; any other value stops the step |
| `KDOS_ISO_BLOCK` | `4K` to `1M` in powers of two, or empty for `1M` | `70_image/110_iso.sh`, as the block size of `system.sfs`; any other value stops the step |
| `KDOS_ISO_MAX` | Bytes, or empty for `2139095040` (2,040 MiB) | `70_image/110_iso.sh`, as the largest base ISO the [size gate](#the-image-ledger-and-the-size-gate) passes |
| `KDOS_ISO_SOURCES_MAX` | Bytes, or `0` (the default) for no limit | `70_image/110_iso.sh`, as the largest `KDOS_ISO_SOURCES=1` image, which `KDOS_ISO_MAX` does not gate |
| `KDOS_ISO_GATE` | `1` (the default) or `0` | `70_image/110_iso.sh`: `1` fails a base ISO over `KDOS_ISO_MAX`, `0` makes a developer image that passes |
| `KDOS_IMAGE` | `base` (the default) or `full` | `script/chroot/exec.sh` itself, which roots the `70_image` steps from `017_stage.sh` on in the [image stage](#the-image-stage) under `base`, and `70_image/017_stage.sh`, which does nothing under `full`; any other value stops the entry |
| `KDOS_CCACHE` | `1` (the default) or `0` | `script/env/chroot.env`, which sends CMake compiles through ccache into `build/ccache` once the `ccache` port is installed, and sets `CCACHE_DISABLE=1` otherwise (see [The compiler cache](how-kdos-is-built.md#the-compiler-cache)) |
| `KPKG_KEEP_CACHE` | The value of `KDOS_MAKE_BINHOST` | Every chroot `kpkg install`, which then keeps the package it built, compressed with `xz -9` instead of the `xz -0` a deleted package gets, for `010_binhost.sh` to index |
| `KDOS_PKG_STORE` | `0` (the default), `1` or `check` | `script/chroot/exec.sh` itself, which sets the next two from it |
| `KPKG_STORE` | `/kdos/build/pkgstore` when `KDOS_PKG_STORE` is `1` or `check`, else empty | Every chroot `kpkg install`, which installs a port from the [package store](../03-architecture/packaging.md#the-package-store) when its key is there and stores what it builds |
| `KPKG_STORE_CHECK` | `1` for `check`, else `0` | `kpkg install`, which then builds every store hit and logs a difference to `build/logs/pkgstore-check.log` |
| `KPKG_STORE_SALT` | Set by kdosbuild on the host when the store is on | `kpkg install`, as the store key's hash of the bootstrap phases |
| `KDOS_PKG_STORE_MAX` | A size, default `60G` | `70_image/015_pkgstore.sh`, the cap the store is evicted down to |
| `KDOS_GIT_COMMIT`, `KDOS_GIT_DIRTY`, `KDOS_GIT_DATE` | The commit cut to 12 characters, `1` when the tree had unrecorded changes, and the commit's date as `YYYY-MM-DD` | `70_image/045_identity.sh`, which stamps them into `/etc/os-release` and `/etc/kdos-release` |
| `KDOS_GIT_TIME` | The commit's time in Unix seconds | `70_image/105_ports.sh`, which stamps it with the commit into `/ports/TREE`, and `70_image/045_identity.sh`, which writes it as `TREE_TIME` into `/etc/kdos-release` |
| `KDOS_GIT_TAG` | The release tag (`v<digit>…`) on `HEAD`, or empty when it has none or `KDOS_GIT_TAG=none` was given | `70_image/105_ports.sh`, which stops the step with `FATAL: tag '<t>' cannot name a release: letters, digits and . _ + ~ - only, not first . or -, at most 40` for a tag outside `ports/publish --release`'s alphabet, and otherwise only reports why `/ports/TREE` names no release |
| `KDOS_GIT_RELEASE` | Set by `script/chroot/exec.sh` itself: `KDOS_GIT_TAG` when `KDOS_GIT_DIRTY` is `0`, else empty | `70_image/045_identity.sh`, which stops the build when it is not `/etc/os-release`'s `VERSION_ID` with a `v` before it, and `70_image/105_ports.sh`, which writes it into `/ports/TREE` as `version <tag>` |

A variable the `Makefile` passes into the build container but `script/chroot/exec.sh` does not
name reaches the container phases and none of the chroot ones. Nothing reports the difference:

- `70_image` is a chroot phase, so an opt-in packaging flag that is not forwarded silently produces
  an ordinary image.
- A `KDOS_JOBS` that is not forwarded is recomputed in the chroot from the host.

Adding any build variable is therefore two edits. The `Makefile` passes it into the container with
`-e`, and `script/chroot/exec.sh` names it on the `env -i` line.

The order of `PATH`, the list of directories a command is looked up in, has two reasons behind it:

- **`/usr/local/bin` comes last.** KDOS's own tools, such as `kdos` and `kdos-appbox`, install
  there. The image steps call those tools by name, so the directory has to be on the path. Without
  it, `030_launchers.sh` finds no `kdos-appbox`, skips itself as not installed, and the image ships
  launchers for packs it does not carry. Putting the directory first would let a binary there
  shadow a system one while a port is being configured, which is a much harder failure to spot.
- **`/usr/bin` comes before `/bin`**, which links to it. CMake turns each entry into a search
  prefix, and a package configuration found under `/lib/cmake` computes its prefix as `/`.

## The chroot

The phases from `20_selfhost` on run inside the target root filesystem, `build/fs`.
`script/chroot/exec.sh` is the wrapper that takes a command into that tree. It enters once for
every command the orchestrator runs there (every `kpkgdepends`, every `kpkg install`, every image
step). This section matters when a step needs a directory or a variable that the wrapper does not
give it.

Two terms first. A mount makes a filesystem appear at a directory, and a bind mount makes a
directory that already exists appear at a second path. A mount namespace is a process's own list of
mounts, which other processes do not see.

On every entry the wrapper does five things:

1. It requires root, then runs itself again under `unshare --mount --propagation private`, so
   every entry has a private mount namespace of its own. It requires `build/fs` to exist.
2. It bind-mounts `/dev`, and mounts a fresh `proc` at `/proc`, `sysfs` at `/sys` and a `tmpfs` at
   each of `/tmp` and `/run`. `proc` and `sysfs` are filesystems the kernel generates to describe
   processes and devices, and a `tmpfs` is a filesystem held in memory. The wrapper also
   bind-mounts the container's cgroup tree read-only over the fresh sysfs's empty
   `/sys/fs/cgroup`. The cgroup tree is where the kernel publishes the resource limits of a group
   of processes. cargo and go size themselves from its `cpu.max`, and without it they see every
   host thread whatever `--cpus` cap the container has.
3. It mounts the repository, piece by piece:
   - the repository at `/kdos`, `build/` at `/kdos/build`, `ports/` at `/ports`, and `script/`,
     `src/` and `fs/` under `/kdos`;
   - `docs/` read-only at `/kdos/docs` for the `kdos-doc` and `kdos-kfs` ports, which render the
     two books from it;
   - `testing/` read-only at `/kdos/testing` and `ports/` again at `/kdos/ports` for `70_image`'s
     `087_gates.sh`, whose checks run from `/kdos` and read the recipes under it;
   - the `Makefile` and the `Dockerfile` read-only over their own paths under `/kdos`, for the
     listings `kdos-kfs` renders of them and for the sources `110_iso.sh` copies onto a developer
     medium.

   The repository bind mount does not carry the container's own mounts beneath it, so each
   directory and file a step needs is mounted explicitly. For a `70_image` step from `017_stage.sh`
   on under `KDOS_IMAGE=base`, all of this is mounted in the image stage instead of `build/fs` (see
   [The image stage](#the-image-stage)).
4. It raises the open-files limit, soft and hard, to at least 4096. QtWebEngine's link runs
   `ulimit -n 4096` itself and fails when the hard limit is lower. A limit the wrapper cannot raise
   is logged to `build/logs/chroot.log`.
5. It enters with `env -i` and the variables above, and changes to `/kdos`, so a relative path such
   as `script/phases/30_foundation/phase.env` means the same inside as outside.

Nothing is unmounted, because nothing needs to be. Every mount the wrapper makes lives in its own
namespace. No other entry sees it, the container does not see it, and it disappears when the
entry's last process exits, killed or not. This has three consequences:

- Two entries running at once each have their own `/proc`, `/dev`, `/sys`, `/tmp`, `/run` and
  repository binds.
- `/tmp` and `/run` are fresh for every command, so nothing a step leaves there survives into the
  next one.
- A mount the orchestrator finds under `build/fs` before a snapshot was made by something other
  than the wrapper.

`script/chroot/enter.sh` is the interactive counterpart, for inspecting a tree by hand as root. It
takes a private mount namespace the same way and mounts only `/dev`, `/proc`, `/sys`, `/tmp` and
`/run` there. It copies the host's `/etc/resolv.conf` into the tree, and starts a login shell there
(or runs the command it is given). It does not mount the repository, and it is not used by the
build.

### The image stage

The image stage is the view of the tree that the ISO is made from. The ISO is never made from
`build/fs` itself, because `build/fs` must keep every package: the next build continues from it
and the binhost is made from it. The image steps trim and change the stage instead.

The stage is an overlay, a filesystem that shows one directory tree on top of another. Reads fall
through to the lower tree, and every change is written to the upper one. Under `KDOS_IMAGE=base`,
the default, `exec.sh` roots every `70_image` step from `017_stage.sh` on in this overlay:

| Layer | Path | Holds |
|---|---|---|
| Lower | `build/fs` | The build tree, read and never written |
| Upper | `build/image-upper` | Every change the image steps make, the whiteouts of the packages `017_stage.sh` removes among them (a whiteout is the marker an overlay records a deletion with) |
| Work | `build/image-work` | The overlay's own work directory |
| Merged | `build/image-root` | The view each step is chrooted in, and the tree `110_iso.sh` squashes |

The overlay is mounted in the entry's own namespace like every other mount the wrapper makes. Each
step therefore mounts it again over the same upper layer and sees what the steps before it left.

`017_stage.sh` starts from an empty upper layer: the wrapper deletes `build/image-upper`,
`build/image-work` and `build/image-stage.ok` before it runs. `build/image-stage.ok` is the mark
that `017_stage.sh` finished. A later step run while the mark is absent, because `017_stage.sh` has
not finished since its last start, is refused with
`run 70_image from 017_stage.sh, or build with KDOS_IMAGE=full`. Without the refusal the step would
squash a tree nobody trimmed.

`010_binhost.sh` and `015_pkgstore.sh` sort before `017_stage.sh` and run on `build/fs`.

What the base is, and why `ports/buildonly` exists, is in
[Packaging](../03-architecture/packaging.md#the-base-image). Under `KDOS_IMAGE=full` every step runs
on `build/fs` and the ISO carries every installed package, the medium for an offline install or the
rig.

## Syncing `fs/`

`fs/` holds the files KDOS adds to the root filesystem directly: configuration, scripts, skeleton
home directories. This section describes how those files get into the target tree, which matters
when you add, change or delete a file under `fs/` and want to know what the next build does with
it.

`10_bootstrap/000_file_system.sh` copies `fs/` into `build/fs` whenever `10_bootstrap` runs. Before
the copy it lays out the directory skeleton, the merged-`/usr` links (`/bin`, `/sbin`, `/lib`,
`/lib64`) and `/var/run` and `/var/lock` as links into `/run`. The merged-`/usr` links make each
of those four top-level names a link to the directory of the same name under `/usr`.

**One library directory.** `fs/usr/lib64` is a link to `lib`, so there is one library directory.
The build tools are made to agree with that:

- gcc is patched to put its runtime in `/usr/lib` (`t-linux64-lib.patch`,
  `MULTILIB_OSDIRNAMES m64=../lib`), so nothing it links records a `/usr/lib/../lib64` RPATH. An
  RPATH is a library search path stored inside a program.
- meson picks `lib` when `/usr/lib64` is a link.
- CMake's `GNUInstallDirs` is patched to default to `lib`.

The `gcc` recipe also moves libstdc++'s pretty-printer hook, `libstdc++.so.6.*-gdb.py`, to
`/usr/share/gdb/auto-load/usr/lib`. An objfile is a program or library the debugger has loaded.
gdb runs an objfile's script only from its safe path (`$debugdir:$datadir/auto-load`), so beside
the library it is declined and every STL container prints as its internals.

`cp` cannot replace a real directory with a link, so a tree whose `usr/lib64` is still a directory
keeps it. The step reports that, and then tolerates any failure of the whole copy, not only that
path's. A sync into such a tree can therefore leave other files of `fs/` uncopied without stopping
the build. The link reaches the tree when it is built from empty.

**The package of the same files.** `kdos-base-files`, in `41_system`, carries `fs/` to machines that
are updated by packages, and owns what `fs/usr` puts in the root (see
[Files KDOS ships from `fs/`](../03-architecture/packaging.md#files-kdos-ships-from-fs)). Its recipe
hash follows `fs/`, so a run of `41_system` after this step rebuilds it. Without that run, the
root holds a file the package database records with other bytes, and `kpkg check` reports it.

**Deleted files.** A plain recursive copy overwrites but never deletes, so a file removed from
`fs/` would linger in an incremental build tree. The step therefore records every path `fs/`
provided in `/var/lib/kdos/fs-manifest`. On the next sync it deletes any path in the old manifest
that `fs/` has stopped providing. Two details keep that safe:

- The manifest lists only files and symbolic links, and it is written after the copy, so a path a
  package later installs over is not the manifest's to remove.
- The manifest is built without `find -printf`, a GNU extension. The step runs on the build
  container's userland, not the tree's, and a `find` without the extension would write an empty
  manifest, which protects nothing.

**Modes and owners.** A file's mode is its set of permissions, written as a number such as 755. A
copy keeps the destination's mode, so the step then replays the execute bit of every regular file
from `fs/`: 755 when it is executable in the repository, 644 otherwise. A few paths need modes and
owners that git cannot record, and the step sets them explicitly:

| Path | Mode | Owner |
|---|---|---|
| `/etc/shadow` | 600 | root |
| `/etc/polkit-1/rules.d` and `50-kdos.rules` in it | 755, 644 | root |
| `/etc/udev/rules.d/` and everything under it | 755 for directories, 644 for files | root |

**The account files.** `/etc/passwd`, `/etc/group` and `/etc/shadow` are merged, not overwritten.
Package install hooks add service accounts long after this step runs, and a plain copy on a later
sync would delete them. Entries from `fs/` win, and accounts that exist only in the tree are
appended back.

**The licence.** The step also installs the repository's `LICENSE` as
`/usr/share/licenses/kdos/LICENSE`.

**Home directories.** These are created later, by `70_image/070_user.sh`, for each ordinary user
(UID 1000 to 65533) with a home directory in `/etc/passwd`. That home must be one directory
directly under `/home`, or the step fails. `/etc/skel` is the skeleton, the template whose contents
each home starts with.

Each home is deleted and made again from `/etc/skel`, then handed to its user with mode 0700. A
copy over a kept home would never delete anything. A file skel has since dropped, such as a box
launcher whose file name changed, would stay, and the application menu would list it twice.

Before copying, the step prepares skel:

- It removes the empty directories under `/etc/skel/.config`, which the `fs/` manifest leaves
  behind when it removes their last file.
- It sets skel's `.msmtprc` and `.mbsyncrc` to mode 600, since both may hold a password and msmtp
  refuses a readable one.

In each home it then creates:

- the XDG user directories, the folders `/etc/xdg/user-dirs.defaults` lists (`Desktop`,
  `Documents`, `Downloads`, `Music`, `Pictures`, `Projects`, `Public`, `Templates` and `Videos`),
  so that Dolphin's Places shows them before the first login's `xdg-user-dirs-update` records them;
- `Pictures/Screenshots`, where Spectacle saves;
- `~/.local/bin` and `~/.local/share/applications`;
- the `Mail`, calendar and contact stores.

## Sweeping orphaned packages

An orphan is an installed package whose port is gone. A port deleted from `ports/` leaves its
package installed in `build/fs` unless something removes it, and the package would then ship in the
image. `fs/` has a manifest for this; packages have `70_image/040_orphans.sh`.

The step removes two kinds of package:

- Every installed package that has no recipe in any repository a phase's `PORT_REPO` names or in
  `src/libs`. Those are `ports/core`, `src/system`, `src/art`, `src/desktop`, `src/daemons` and
  `src/libs`, each searched the way `kpkg` searches, directly and one shelf down.
- Every installed package whose port `ports/unbuilt` names. No phase builds those, so one that is
  installed is left from an earlier build and would otherwise ship.

`testing/preflight.sh` reports the same packages in a few minutes, before a build. It also fails
when the step's list of repositories leaves out a `src/` area that holds a recipe, since every
package of that area would then be swept from the image.

The sweep protects itself against a wrong answer. It refuses to run, and fails the build, when it
finds no recipe under `/ports/core` at all, or when more than half the installed packages would go.
Either is a broken mount or a lookup that does not match the tree, not a set of removed ports, and
sweeping would ship an image with nothing in it. A package that fails to uninstall is reported and
left in place rather than stopping the build, so one damaged package cannot prevent the ISO from
being produced.

Under `KDOS_IMAGE=base` the sweep runs in the [image stage](#the-image-stage), after the trim: it
removes an orphan from the image and leaves it installed in `build/fs`. A `KDOS_IMAGE=full` build
sweeps `build/fs` itself.

## The packaging steps

`70_image` is the phase that packages the finished tree. It always writes the ISO, and when asked
it also writes a [binhost](../06-reference/glossary.md#binhost) (a directory of prebuilt packages
with a signed index), the base [pack](../06-reference/glossary.md#pack) and an SDK image. Read
this section when an image step fails, or when you add a step and need to know where it belongs.

`70_image` runs these scripts in sorted order inside the chroot, so the number at the front of
each name fixes when it runs. The order has these reasons:

- the binhost and the package store run on `build/fs` before the image stage is made, so they see
  every package, and the binhost moves the kept packages out of `build/fs`'s cache;
- `017_stage.sh` trims the stage to the base before anything indexes it;
- `018_accounts.sh` gives the accounts their fixed numbers before any step reads an owner from
  `/etc/passwd` or copies the file;
- the sweeps and the theme run before the homes are made from `/etc/skel`;
- `/etc/os-release` is stamped before the base pack is made;
- the indexes, the software catalogue and the gates run over the finished tree before the
  initramfs and the ISO carry it into the image;
- the `/etc` release list is taken after the last step that writes `/etc` and before the squash.

| Step | Does |
|---|---|
| `010_binhost.sh` | With `KDOS_MAKE_BINHOST=1`, moves the packages this build made into `build/binhost/` and signs an index over them with `kpkg index --sign`, under a `PORT_REPO` of `/ports/core` and the four `src/` areas so a package of KDOS's own gets its recipe hash, making the key in `build/binhost-key/` on first use, then writes the AppStream catalogue and the directory's signed release index, `kdos-update.idx`, every name flat; without it, does nothing. The directory accumulates across runs. The index gives the `E:` recipe hash only to the file whose version and release are the recipe's; a superseded file, or one of a port the tree has no recipe for, gets an empty one, and the step moves each such file and its `.sig` to `build/binhost-superseded/` and indexes again, so `PACKAGES`, the catalogue and `kdos-update.idx` name one set of files. A package file larger than one release asset (1,900 MiB, `SRC_PART_SIZE` in `ports/srclib.sh`) fails the step. It then runs `ports/binhostcheck` and fails when a port of the tree has no current package there (*missing*: installed without the flag) or its current package is not the one `build/fs` installed (*stale*: another version, other bytes than `.pkgsha`, another recipe than `.recipe`); see [The binary host](../03-architecture/packaging.md#the-binary-host). A binhost of nothing but this tree's builds needs `build/binhost/` emptied by hand and then a build from nothing with the flag set: `--fresh` alone builds no port already installed in `build/fs`, so it makes no package for one (see [Building from scratch](developing.md#building-from-scratch)) |
| `015_pkgstore.sh` | With the package store on, runs `kpkg store gc` over `build/pkgstore` down to `KDOS_PKG_STORE_MAX`, least recently used entries first; with it off, does nothing |
| `017_stage.sh` | The first step in the [image stage](#the-image-stage), in four parts: it refuses to run unless `/` is an overlay; it trims the stage to the base (below the table); it records the build's environment in `/etc/kdos/chroot.env`; and it strips every package's `:dev` and `:doc` facets, rewrites `/etc/kpkg.conf` to `FACETS=run` and writes `build/image-stage.ok`. `build/fs` keeps every file. Under `KDOS_IMAGE=full` it records the environment and does nothing else |
| `018_accounts.sh` | Gives every account of the root the number [`ports/accounts`](#account-numbers) gives it, with `script/lib/accounts.py apply`: rewrites `/etc/passwd` and `/etc/group`, and re-owns every file whose owner or group moved, keeping its setuid and setgid bits and its capabilities. Fails on an account the table does not name, a file with a POSIX ACL, and a file owned by a number no account names that the table gives to an account. Then writes the image's [account list](../03-architecture/packaging.md#account-lists), `/usr/share/kdos/accounts-pristine/image`, a `user <name>` or `group <name>` line for each entry of the two files (`accounts.py names`) |
| `020_cleanup.sh` | Removes build caches, `/tmp` and `/var/tmp` contents, the `kpkg` work directory, and the built-package cache with its `.pending` records, and any podman container store left in `/home/kdos/.local/share/containers` or `/var/lib/containers/storage` (applications are built on the machine that wants them). Resets `/root` to exactly what `fs/root` holds, mode 0700, so no CMake package registry, git setting or log a build wrote there ships. Removes Python bytecode no package owns and checks that every packaged module has its own (see below). Removes every file no package owns that the [size and language policy](writing-ports.md#size-and-language-policy) prunes from a package (a non-English message catalog, a translated manual page, an HTML or PDF manual under `/usr/share/doc`) and the gawk and binutils manuals those ports leave out, so a copy `10_bootstrap` installed and its port does not adopt never ships |
| `030_launchers.sh` | Reconciles the generated application launchers in `/etc/skel` with the packs the image carries, through `kdos-appbox genlaunchers` |
| `040_orphans.sh` | Removes installed packages that have no recipe in the tree, or whose recipe `ports/unbuilt` lists |
| `045_identity.sh` | Writes `BUILD_ID` (the commit, `-dirty` when the tree had unrecorded changes) and `KDOS_BUILD_DATE` (that commit's date) into `/etc/os-release`, replacing any earlier pair; with no `KDOS_GIT_COMMIT` it writes neither. The commit's date and not the clock's, so two builds of one commit stamp the same file. It also writes the release record `/etc/kdos-release` (`VERSION`, `BUILD_ID`, `BUILD_DATE`, `TREE`, `TREE_TIME` and `INSTALLED_BY="medium"`), which `kdos update` compares slot images by; with no commit it removes any earlier record and writes none. A release build stops when the tag without its `v` is not `/etc/os-release`'s `VERSION_ID`. It runs before `100_packs.sh` so the base pack carries the stamp |
| `050_theme.sh` | Checks that `KDOS_ACCENT` is libkcolor's compiled default, then seeds that accent into `/etc/skel` with `kdos theme`: the accent file and the files of the programs that read only a home (qt5ct's palette, btop and the other terminal programs). It checks that a new home reads the global theme `org.kdos.<accent>.desktop` through the configuration cascade and that qt5ct's configuration names a palette the image carries, fails the image when an installed KDOS colour scheme drops a role below its contrast floor (`kdos-theme contrast`), copies the accent's login-screen set (`/usr/share/kdos/greeter/<accent>/`) into the `sddm` account's home, owned by that account, and compiles the GLib schemas and the desktop-file database where their tools are installed |
| `060_udev_hwdb.sh` | Compiles `/etc/udev/hwdb.bin` |
| `070_user.sh` | Removes empty directories under `/etc/skel/.config`, then deletes and remakes the home directory of each ordinary user (UID 1000–65533) from `/etc/skel` (see [Syncing `fs/`](#syncing-fs)). Removes `/etc/passwd-`, `group-`, `shadow-` and `gshadow-`, the backups shadow's tools write, which carry the live accounts' password hashes |
| `080_whatis.sh` | Builds the manual-page index for `apropos` and `whatis` |
| `085_fontcache.sh` | Clamps the font directories' times to `SOURCE_DATE_EPOCH` and writes the fontconfig cache, failing unless fontconfig accepts it (see below) |
| `086_swcatalog.sh` | Writes the AppStream catalogue of the installed ports, `/usr/share/swcatalog/xml/kdos-ports.xml`, with `kdos-discover-catalog`, and fails when it lists no application; Discover lists host software from it. Writes `kdos-debian-exclude.xml` beside it, which takes the Debian applications `/usr/share/kdos/discover/debian-exclude` names out of the AppStream pool. Skips itself when `kdos-discover-catalog` is not installed (see [Discover](../04-programs/discover.md)) |
| `087_gates.sh` | Runs `testing/unowned.py`, then `testing/linkcheck.py`, `testing/entrycheck.py`, `testing/accountcheck.py` and `testing/firmwarecheck.py` over the finished tree, then, under `KDOS_IMAGE=base`, `script/lib/imageset.py --verify --full /kdos/build/fs`, and fails the phase when linkcheck or entrycheck reports, an account or group is in no `fs/` account file and no `useradd` or `groupadd` of a package hook or boot script, a system account has a login shell or an unlocked hash, a package hook's `useradd` passes no `-s /sbin/nologin`, a network driver on the image requests a firmware file a port ships and the image lacks, a kept package's recorded [run-time needs](../03-architecture/packaging.md#run-time-needs) are met only by a package the stage dropped (a QML module, a Python package, a library, an interpreter or a `runtime =` port), a file no package owns is left under `/usr/share/locale`, `/usr/share/man`, `/usr/share/doc` or `/usr/share/info`, or, under `KDOS_MAKE_BINHOST=1`, a current package in `build/binhost/PACKAGES` has no `N:` line naming its build-only run-time needs; any other unowned file, a package with no needs record, an edge nothing provides, a package with no licence text under `/usr/share/licenses` and the DWARF `testing/debuginfo.py` measures are reports. Every check runs before the step decides, so one build prints every finding. See [Testing](testing.md#files-nothing-owns), [Testing](testing.md#run-time-references), [Testing](testing.md#accountcheckpy) and [Testing](testing.md#firmwarecheckpy) |
| `088_ledger.sh` | Writes `build/image-ledger` with `script/lib/imageset.py --ledger`: every package the finished tree holds, largest first, with its bytes and its dependency path from a `ports/base` seed, and a total; prints its top twenty and the total (see [The image ledger and the size gate](#the-image-ledger-and-the-size-gate)) |
| `090_initramfs.sh` | Builds the initramfs (the small RAM filesystem the kernel boots into first) in `build/initramfs` and `build/initramfs.cpio.gz` |
| `100_packs.sh` | Creates the pack store directories, and with `KDOS_PACK_KDOS=1` the base pack `kdos` in `build/kdos-base` |
| `105_ports.sh` | Stages the recipe-only ports tree in `build/image-ports`: every port's recipe files without the sources it hashes (a hashed non-archive a bare `source =` entry names stays, as no URL or archive serves it) or any archive, `ports/shelves`, `ports/sources.idx`, `ports/groups`, `ports/RELEASE` (the release notes, refused over 16 KiB), `ports/buildonly`, `ports/buildheaders`, `ports/accounts`, `src/`, `docs/kdos`, `docs/screenshots`, `docs/kfs`, `script/book` and a `TREE` stamp; puts `build/keys/kdos-release.pub` in `/etc/kdos/keys/tree`, and it and `build/binhost-key/kdos-binhost.pub`, where they exist, in `/etc/kdos/keys`; writes the source offer `/usr/share/kdos/SOURCES` (see [How KDOS is built](how-kdos-is-built.md#packaging-70_image)) |
| `108_etc_pristine.sh` | Writes the image's own [release list](../03-architecture/packaging.md#what-the-arm-carries-into-the-slot), `/usr/share/kdos/etc-pristine/image`: every regular file under `/etc` with its SHA-256, as `<sha256>  etc/<path>` lines in path order, less the account files, `fstab`, `kdos-release`, `mtab`, `ld.so.cache` and `udev/hwdb.bin`. It runs after the last step that writes `/etc` (`105_ports.sh` puts the signing keys there), so each line holds the bytes the image ships. The lists of earlier releases are committed in `fs/` beside it |
| `110_iso.sh` | Squashes the image root (the stage, or `build/fs` under `KDOS_IMAGE=full`) into `system.sfs`, a read-only squashfs image in 1 MiB blocks (`KDOS_ISO_BLOCK`, `4K` to `1M`) compressed with zstd at level 19, or with the codec `KDOS_ISO_COMP` names (`xz`, `xz-bcj` or `zstd:<1-22>`; anything else is fatal), appends the staged ports tree as `/ports`, assembles `iso_root` with the kernel, the initramfs and Limine (the bootloader), and writes `build/iso-build/kdos.iso`, then fails a base ISO larger than `KDOS_ISO_MAX` unless `KDOS_ISO_GATE=0` (see [The image ledger and the size gate](#the-image-ledger-and-the-size-gate)). With `KDOS_PACK_KDOS=1` it also copies the base pack onto the ISO9660 filesystem at `/packs/kdos.kpack`. It draws the boot menu in the console's own font, converted by `psf2limine.py`, which sits beside it in `70_image/` |
| `115_sdk.sh` | With `KDOS_SDK_IMAGE=1`, writes the [SDK image](#the-sdk-image), `build/sdk/kdos-sdk-<tag>.tar.xz` and its `.sha256`, from `/kdos/build/fs`; without it, does nothing |

**What `017_stage.sh` does.** Three of the step's four parts need more room than the table has.

It trims the stage. It checks `ports/base`, `ports/buildonly` and `ports/groups` with
`script/lib/imageset.py --check`, then removes every installed package `imageset.py --drop` names
in one `kpkg remove`, so the index triggers rebuild the caches once for the trimmed tree. It fails
if any of those packages is still installed, and prints the kept and dropped counts and sizes.

It records the build's environment in `/etc/kdos/chroot.env`: the compilers, the flags, the Rust,
CMake, Cargo and Go settings and `KPKG_CC_ID` (the compiler and its version). The Autoconf site
file and the `ninja` and `meson` wrappers go beside it under `/usr/share/kdos/build`. `kdos update`
loads them, so that a machine computes the binhost's build-configuration hash and builds a port the
way the binhost did (see `chroot.env` in
[Filesystem and IPC](../06-reference/filesystem-and-ipc.md)).

It strips the facets. A [facet](../06-reference/glossary.md#facet) is a class of a package's
files: run time, development or documentation. `kpkg facets --strip` removes every package's
development and documentation files from the stage, and `FACETS=run` in `/etc/kpkg.conf` makes
later installs leave them out too.

**What the ISO carries.** The ISO carries no boxed applications, and of the natively built ones
only those the base holds. Every other package is in the binhost. Boxed applications are built by
podman on the machine that wants them.

`100_packs.sh` always creates `/var/lib/kdos/packs/staging` (mode 01777) and
`/var/lib/kdos/packs/mnt`. The only pack a medium can carry is the opt-in base pack `kdos`, beside
`system.sfs` rather than inside it. See [Packs and boxes](../03-architecture/packs-and-boxes.md).
The boot path the initramfs and Limine set up is described in
[Boot and init](../03-architecture/boot-and-init.md).

**The sources on the ISO.** With `KDOS_ISO_SOURCES=1`, `110_iso.sh` copies the tree onto the
ISO9660 filesystem under `/sources`, beside `system.sfs` rather than inside it, so it costs the
installed system nothing. It copies:

- `src/`, `script/` and `fs/` from `/kdos`, where the chroot binds each of them;
- every entry of `/ports` except its dot-directories. Those are the source cache, whose bytes every
  port directory already holds by hard link (a second name for the same file), and the compiled
  host helpers;
- a binhost this build wrote, beside the tree as `/sources/binhost`;
- the `Makefile` and the `Dockerfile`, from where the chroot binds them under `/kdos`;
- `CLAUDE.md`, only when it exists there. `make build` does not mount it into the container, so an
  image from `make build` carries the `Makefile` and the `Dockerfile` and not `CLAUDE.md`.

A `SOURCES` stamp records the tree's size, the build time and a port count, the number of recipes
under `/ports/core`. The copy roughly doubles the image, because the fetched upstream sources are
already compressed and are not squashed again.

### Account numbers

`ports/accounts` gives every account the image holds one uid or gid, and `018_accounts.sh` gives
the stage those numbers. The build cannot: a port's `postinstall.sh` makes its account with
`useradd -r`, which takes the next free number, so `build/fs` numbers its accounts in the order the
build installed their ports, and that order differs between releases. An
[A/B update](../03-architecture/packaging.md#what-the-arm-carries-into-the-slot) merges the
running machine's `/etc/passwd` and `/etc/group` into the slot by name and keeps the machine's
numbers, while each file of the slot keeps the number the image gave it. A number that moved
between two releases therefore hands the file to another account, and an account only the new
release has can take a number the machine already gives to another.

The table keeps every number a release shipped. 0.2's accounts have the numbers its image shipped,
an account added since takes the next free number from 70 up, below the 101 to 999 that
`useradd -r` hands out, and a line stays after its port is removed. `testing/preflight.sh` fails
on a table that names a name or a number twice or disagrees with `fs/etc/passwd` and
`fs/etc/group`; [`testing/updatecompat.sh`](testing.md#updatecompatsh) fails on a release candidate
whose numbers differ from the published 0.3 image's.

The slot image leaves the live account `kdos` and its group out of its account files (see
[Account lists](../03-architecture/packaging.md#account-lists)), so a file of the image they own
has a number the image's account files do not name. Its account is the table's, which the image
carries at `/ports/accounts`; `accounts.py compare` and `carried` take it with `--table`.

### The image ledger and the size gate

Two things keep the ISO small enough to publish. The ledger is a list that shows which packages
take the space. The gate is a check that fails the build when the ISO is over the limit. The limit
comes from how a release is published: a release ISO is one GitHub release asset, at most
2,040 MiB, so nobody who downloads it joins parts.

**The ledger.** `088_ledger.sh` runs after `087_gates.sh` and writes `build/image-ledger` with
`script/lib/imageset.py --ledger`. It has one row per package the finished tree holds, largest
first, then a `total` line. Each row gives:

- the package's bytes (each inode counted once, a shared hard link for the first package in name
  order);
- its MiB;
- its name;
- the shortest dependency path from a `ports/base` seed to it over the edges the
  [base image](../03-architecture/packaging.md#the-base-image)'s closure follows. A seed is a port
  that `ports/base` names itself.

A package outside the base, which only a `KDOS_IMAGE=full` image carries, has `-` for a path.
Files no package owns are not counted.

`imageset.py --why <port>` prints the same path for one port, or `<port>: not in the base` with
exit status 1. It reads no package database, so it answers on a checkout with no build.

**The gate.** `110_iso.sh` prints the ISO's size and the limit on every run. It fails the phase
when all three of these hold:

- the image is a base image;
- `KDOS_ISO_GATE` is `1` (the default);
- the ISO is larger than `KDOS_ISO_MAX` bytes (default `2139095040`, 2,040 MiB: GitHub stores an
  asset under 2 GiB, and the gate keeps 8 MiB under that).

The failure prints the size, the limit and the ledger's first twenty rows and total, and leaves
the ISO in place for the rig.

The other kinds of image are treated differently:

- `KDOS_ISO_GATE=0` builds a developer base image that may pass the limit.
- A `KDOS_IMAGE=full` image is never a release and never held to `KDOS_ISO_MAX`.
- A `KDOS_ISO_SOURCES=1` image, written as `build/iso-build/kdos-sources.iso` and never published,
  is held to `KDOS_ISO_SOURCES_MAX` instead, which is `0`, no limit, by default. A limit other
  than `0` applies to a base image and a full image alike, while `KDOS_ISO_GATE` is `1`.
- The full offline ISO that `112_offline.sh` writes, `build/iso-build/kdos-full.iso`, has no limit:
  it is published in parts.

The `Makefile` and the step both refuse a `KDOS_ISO_MAX` that is not a positive number, a
`KDOS_ISO_SOURCES_MAX` that is neither `0` nor a positive number, and a `KDOS_ISO_GATE` that is not
`0` or `1`.

### The codec

The codec is the compression method `system.sfs` is written with. It decides both how large the ISO
is and how fast the system reads its files at boot, and you would change it when the image lands
over the size gate.

The default, zstd at level 19 in 1 MiB blocks, is chosen by one rule: the smallest ISO whose boot to
Plasma stays within 10% of the fastest codec's. The figures below are what the choice rests on, and
how to judge another codec if the base changes size.

The first table was measured on the package files of a base of 1,004 packages (9.54 GB, hard links
counted once), with squashfs-tools 4.7.5 on 16 threads. *Read* is `unsquashfs -p 1 -pf /dev/null`:
every block decompressed on one core from the page cache. It stands in for the kernel's reads at
boot:

| Codec | Block | `system.sfs` | Write | Read (one core) | Read rate |
|---|---|---|---|---|---|
| `zstd:15` | 1M | 3,282 MiB | 80 s | 7.2 s | 1.32 GB/s |
| `zstd:19` | 1M | 3,106 MiB | 229 s | 8.7 s | 1.10 GB/s |
| `zstd:22` | 1M | 3,106 MiB | 286 s | 8.7 s | 1.10 GB/s |
| `xz` | 1M | 2,977 MiB | 237 s | 58.1 s | 164 MB/s |
| `xz-bcj` | 1M | 2,911 MiB | 484 s | 61.6 s | 155 MB/s |
| `zstd:19` | 128K | 3,321 MiB | 357 s | 11.0 s | 867 MB/s |
| `xz-bcj` | 128K | 3,121 MiB | 418 s | 69.1 s | 138 MB/s |

The second table leaves out the development and documentation payload. Those are the files a
package's `:dev` and `:doc` facets take (`usr/include`, `*.a`, CMake and pkg-config files,
`aclocal`, `doc`, `info`, `gtk-doc`, section 3 manual pages; 1.86 GB of the 9.54). Without them
the base is 7.68 GB:

| Codec | Block | `system.sfs` | Write | Read (one core) |
|---|---|---|---|---|
| `zstd:19` | 1M | 2,828 MiB | 205 s | 7.3 s |
| `xz-bcj` | 1M | 2,646 MiB | 425 s | 52.0 s |

What the tables show:

- zstd:22 buys nothing over 19, because a 1 MiB block caps zstd's window.
- xz-bcj is 6% smaller than zstd:19 and reads seven times slower. Reading the whole image costs one
  core 53 s more, against 1.5 s more for zstd:19 over zstd:15, so zstd:19 is within the 10% on any
  boot.
- xz-bcj can be within the 10% only on a boot that reads little of the image, which only a boot
  timed under QEMU can show. No such boot has been timed, so the default is zstd:19.
- The write times are of a shared machine and vary by a fifth.
- The headers and static libraries compress far better than what stays: the facet cut takes
  1.86 GB of files and only 278 MiB of `system.sfs`.

The third table is a base of 853 packages with the run-time facets alone (the rules above and gcc's
`facet_dev` line), 4.51 GB of files, measured the same way:

| Codec | Block | `system.sfs` | Write | Read (one core) |
|---|---|---|---|---|
| `zstd:19` | 1M | 1,781 MiB | 99 s | 4.2 s |
| `xz-bcj` | 1M | 1,680 MiB | 212 s | 29.1 s |

The bases measured above are not the one `ports/base` names now, so the tables compare the codecs
and do not predict the shipped image. Built from `ports/base` with the run-time facets alone, the
image measures as follows:

- It holds 906 packages and 4,360 MiB of files (the total `build/image-ledger` gives).
- At zstd:19 its `system.sfs` is 1,641 MiB, the appended `/ports` recipe tree included.
- The ISO is 1,698 MiB, about 340 MiB under the 2,040 MiB gate. The kernel, the initramfs and the
  boot loader take the other 57 MiB.

A build that lands over the gate either cuts the base further, which the ledger guides, or sets
`KDOS_ISO_COMP=xz-bcj`, about 6% smaller.

### The SDK image

The KDOS SDK is a container image that runs the build itself. `make build KDOS_SDK_IMAGE=1` ends
the phase with `115_sdk.sh`, which writes it as `build/sdk/kdos-sdk-<tag>.tar.xz` and its
`.sha256`. `docker load` and `podman load` take it as `localhost/kdos-sdk:<tag>`. The command
below decompresses the archive and hands it to the container engine:

```sh
xz -dc build/sdk/kdos-sdk-<tag>.tar.xz | docker load      # or podman load
```

**What it carries.** The image holds the closure of `ports/sdk`
(`script/lib/imageset.py --seeds ports/sdk`): the ports that file names and the ports those need.
`ports/sdk` is a seed file in `ports/base`'s syntax that preflight checks the same way. The closure
is 100 packages:

- the tools `00_cross`, `10_bootstrap`, `script/chroot/exec.sh` and kdosbuild run;
- the toolchains `ports/fetch` vendors with (rust, go, nodejs, ghc and cabal-install).

The step reads every file from `/kdos/build/fs`, never from `/`, so under `KDOS_IMAGE=base`, whose
stage has no compiler, the image still carries every package whole. Beside the packages' own files
it takes:

- each package's `kpkg` database entries;
- `/usr/bin/kpkg` with its four links and `/etc/kpkg.conf` (which `10_bootstrap` installs and no
  package owns);
- the `fs/` files a shell reads (`passwd`, `group`, `os-release`, `profile`, `hosts`,
  `nsswitch.conf`, `shells` and the loader's path);
- the root's top-level links and empty directories;
- an empty `/workspace`, the directory the `Makefile` mounts the checkout at.

It leaves out `linux`'s `/boot` and modules, which the build does not read. The step stops when a
package of the closure is not installed in `build/fs`.

**How it is tagged and configured.** The tag is the release, `KDOS_GIT_RELEASE`, on a clean
checkout of a tagged commit. Otherwise it is the commit, with `-dirty` after it when the tree had
unrecorded changes. The image's labels are:

- `org.opencontainers.image.version` (the tag);
- `org.opencontainers.image.revision` (the commit);
- `org.opencontainers.image.source`;
- `io.kdos.toolchain.rust`, `.go`, `.node`, `.ghc` and `.cabal`, the versions of those packages
  inside.

Its `PATH` is `/usr/bin:/usr/sbin`, `LANG` is `C.UTF-8`, the working directory is `/workspace` and
the command is `/workspace/script/kdosbuild.sh`.

**How it is written.** `script/lib/ociimage.py`, standard-library Python with no container engine,
writes it. One tar is both a docker archive (`manifest.json` with its `RepoTags`) and an OCI image
layout (`index.json`, `oci-layout` and `blobs/sha256/` holding the one uncompressed layer, the
config and the OCI manifest), the shape `docker save` writes. The whole is compressed with
`xz -9 -T0 --block-size=32MiB`.

The same `build/fs` gives the same bytes:

- names are sorted;
- every time is `SOURCE_DATE_EPOCH`;
- every owner is uid and gid 0 with no name;
- the tar is GNU format with no pax time headers;
- the JSON has sorted keys.

A path a manifest spells through one of the root's links (`./lib/…`, where `lib` is a link to
`usr/lib`) is written where the file is, so no entry sits under a link of the same layer. The
archive carries no extended attributes, ACLs or file capabilities. `testing/selftest.sh` writes a
small image twice and requires the same bytes.

Measured on a `build/fs` of 2,446 packages: the layer is 3,492 MB of 63,399 entries, the archive
648 MB, and the step takes about two and a half minutes on 16 threads.

## Databases stamped into the image

This section is about three databases: the hardware database, the manual index and the font cache.
No single package installs any of them. Each is built from every package's files (they are
[shared indexes](writing-ports.md#shared-indexes)). The section says how the image gets a complete
copy of each, and then covers two related clean-ups, Python bytecode and unowned documentation.

During the build, `kpkg` keeps the hardware database and the font cache current on every install
and removal. It skips the manual index throughout the build, because `chroot.env` sets
`KPKG_SKIP_INDEX=man`: merging each port's pages would be thrown away here.

At the end, three steps write each index from scratch over the finished tree:

- `060_udev_hwdb.sh` rebuilds the hardware database;
- `080_whatis.sh` writes the manual index;
- `085_fontcache.sh` writes the font cache.

Each step checks its result, so the image never carries an index left half-built by an interrupted
build.

**The hardware database.** `udevadm hwdb --update` compiles `/etc/udev/hwdb.bin` from the `hwdb.d`
text files eudev ships. eudev is the device manager, the program that sets each device up as the
kernel reports it. Many of its rules import properties from the database. Without the file those
imports return nothing and log nothing above debug level, and the machine silently behaves as
hardware with no quirks: laptop key mappings, the `EVDEV_ABS_*` touchpad sizes libinput relies on,
and `ID_VENDOR_FROM_DATABASE` / `ID_MODEL_FROM_DATABASE` are all missing.

The file goes in `/etc/udev`, which libudev reads first, rather than `/usr/lib/udev`. The initramfs
copies `/usr/lib/udev` whole, and about 10 MB of database would sit in RAM on every boot for a
stage that uses none of it.

**The manual index.** `makewhatis` writes a `mandoc.db` into each manual root that exists,
`/usr/share/man` and `/usr/local/share/man`. `man` works without one, but `apropos` and `whatis`
print nothing and exit 0 without it, which looks the same as "nothing matches".

**The font cache.** `fc-cache -sf` writes `/usr/lib/fontconfig/cache` after every directory under
`/usr/share/fonts` has had its time set to `SOURCE_DATE_EPOCH`. Under that variable fontconfig
stores the epoch as each directory's time, and a cache whose stored time differs from the
directory's is stale. fc-cache deletes a stale cache as an invalid cache file, and every user's
first fontconfig program then scans every face, on the live medium at every boot. The step fails
unless a cache file exists and a second `fc-cache -sv` reports no directory to cache again and no
invalid file.

**When the three steps run, and what they check.** They run after the orphan sweep, so a removed
package's rules, pages and faces are not indexed, and before the initramfs and ISO steps. The
hardware and manual steps do not trust an exit status, the number a command returns to say whether
it succeeded:

- `udevadm hwdb --update` exits 0 having compiled nothing when it finds no sources. The hardware
  step therefore counts its source files and checks that the file it wrote is not empty.
- `makewhatis` exits non-zero for one unreadable page while still writing a complete database. The
  manual step therefore fails unless at least one `mandoc.db` was written.

**Python bytecode.** Bytecode is the compiled form of a Python source file, kept in a `.pyc` file
so the interpreter does not compile the source again on every start. In KDOS it ships in the
packages. `kpkg` compiles every `.py` a package ships, outside the bin directories, `etc` and
`var`, into checked-hash bytecode in the package itself (see
[Packaging](../03-architecture/packaging.md#what-a-build-verifies)). The database therefore owns
every `.pyc`, and an upgrade or removal replaces or removes it.

`020_cleanup.sh` does two things about bytecode:

- It deletes every `.pyc`, `.pyo` and empty `__pycache__` that no package owns. That is what the
  build's own tools wrote by importing modules in the chroot, with a build-time timestamp.
- It then fails the image when a `.py` a package owns under `/usr` or `/opt`, outside `/usr/bin`
  and `/usr/sbin`, has no `.pyc` for the image's interpreter, and prints each such path.

The second check has exceptions:

- gcc's libstdc++ pretty printers (`/usr/share/gcc-*/python`) and gdb's auto-load scripts are
  exempt. gcc is built in `20_selfhost` and `30_foundation`, before `python3` is installed, so
  `kpkg` has no interpreter to compile them, and gdb reads them only in a debugging session.
- A `*.tmpl.py` template passes.
- A file the interpreter cannot compile (Python 2 scripts in documentation, templates under another
  name) is listed and passes.

Ownership is read with the merged-`/usr` aliases folded.

Hash-checked bytecode carries no timestamp, and the interpreter checks the hash on import, so a
source file a later upgrade replaces is recompiled rather than served stale. A module with no
bytecode would be compiled on every import of every start, because `/usr` is read-only to a
running program.

**Unowned documentation.** `kpkg` applies the
[size and language policy](writing-ports.md#size-and-language-policy) to each package it makes.
`10_bootstrap`, however, installs its tools with no package, and a port installed over them later
adopts only the paths it ships itself. A bootstrap copy of something the policy prunes from that
port, or of a file the port's `build.sh` deletes, is adopted by nothing and stays in the tree.

Three measures deal with those copies:

1. The bootstrap steps build with `--disable-nls` and delete those files after their install.
2. `020_cleanup.sh` removes the following, where no package owns them and `fs/` does not provide
   them:
   - every non-English message catalog under `/usr/share/locale`;
   - everything under a `/usr/share/man` directory that is not a `man<section>` one;
   - every `.html`, `.htm` and `.pdf` under `/usr/share/doc`;
   - gawk's `gawknotes.info` and binutils' `dlltool`, `windres` and `windmc` pages.
3. `087_gates.sh` then fails the image on any file no package owns left under `/usr/share/locale`,
   `/usr/share/man`, `/usr/share/doc` or `/usr/share/info`.

## Fetching sources in a container

`make build` never downloads a source. `make fetch`, which runs `ports/fetch`, downloads them all
beforehand. This section explains the one part of that fetch that needs a container, and which
container it uses.

Most of the fetch happens on your machine with two ordinary tools: `curl`, which downloads a file,
and `sha256sum`, which computes a file's checksum so that it can be compared with the one the
recipe names. Each source is resolved from the port directory, the source cache, the KDOS source
archive or upstream (see [Where sources come from](developing.md#where-sources-come-from)).

The exception is a [*vendor bundle*](../06-reference/glossary.md#vendor-bundle): a tarball of a
Rust, Go, Node.js, Python or Haskell port's dependencies, generated by that language's own package
manager. When a port's vendor bundle is still missing after the first pass, the port is handed to a
container, which generates the bundle. The container is run with the engine `KDOS_ENGINE` names
(docker or podman). A clone whose archive is complete starts no container.

**Which image the container uses.** The container's toolchains must be Rust, Go, Node.js, GHC and
cabal at the versions this tree's `rust`, `go`, `nodejs`, `ghc` and `cabal-install` recipes name.
That pinning is what makes a bundle usable: a package manager newer than the compiler that will
build the port can write a lock file the older one refuses. Two images can provide them:

- **The KDOS SDK** that `ports/sdk.idx` pins, when each of its labels
  `io.kdos.toolchain.rust`, `.go`, `.node`, `.ghc` and `.cabal` equals the tree's version. Its
  toolchains are then the very builds the tree compiles with. `ports/fetch` pulls it first if the
  engine does not hold it.
- **`kdos-fetch`**, built on Debian from `ports/Containerfile.fetch`, with those versions passed in
  as build arguments. It is used in three cases:
  - when no SDK is pinned;
  - when `KDOS_FETCH_BUILDER=debian` is set;
  - when the pin is one of `FETCH_DEBIAN_PINS` in `ports/fetch` (`sdk-v0.2`). A release tag's tree
    pins the SDK of the release before it, whose toolchains are older than its own.

  Under any other pin a label that differs stops the fetch and names each difference.

**Who the container runs as.** The container runs as your user, because every file it writes lands
in your tree and your source cache. How that is arranged depends on the engine
(`script/lib/engine.sh user` decides):

- under a rootful engine, with `--user`;
- under rootless Podman, with `--userns=keep-id`, because there a `--user` uid is one of your
  subordinate uids on the host.

That user has no account inside the image, so its home directory and each toolchain's cache are
pointed at `build/fetch-home`; cargo and go refuse to run without a writable home.

**The recipe reader.** Each image compiles its own recipe reader. The two are kept apart, in
`build/fetch-home/sdk/` and `build/fetch-home/debian/`, since one is a
[musl](../06-reference/glossary.md#musl) binary and the other a glibc one, and a binary built
against one C library cannot run under the other. A cache outside the repository (`KDOS_SRCCACHE`)
is mounted into the container beside it.

`ports/fetch` also compiles a recipe reader on your machine. With no C compiler there, the whole
fetch runs in the container instead.

**Skipping the container.** `KDOS_FETCH_HOST=1` skips the container and generates bundles with your
machine's own toolchains.

## Snapshots

A snapshot is an archive of the build's result at the end of one phase. A full build takes many
hours, so a snapshot lets a later build start from that point instead of from the beginning. You
would use one to test a change without repeating the phases before it.

**When snapshots are written.** Writing is off unless you ask for it. A run writes snapshots when
it is given `--snapshot`, or when it is started with snapshot writing turned on in the
[startup picker](#the-startup-picker). Such a run archives every phase from `00_cross` to
`50_desktop` as it completes, to `build/snapshots/<phase directory>/`. Restoring from the snapshots
that exist works whether writing is on or off.

`60_kernel` and `70_image` take no snapshot. They are re-run on the tree they find, which costs
minutes, where archiving the image phase's tree would cost more than running it.

**What a snapshot holds.** Each phase declares what its snapshot holds, with two variables:

- `KDOS_SNAPSHOT_PATHS` lists paths relative to `build/`;
- `KDOS_SNAPSHOT_EXCLUDE` lists patterns that keep out work directories, the pseudo-filesystems
  (directories such as `proc` and `sys`, whose contents the kernel provides and no disk stores) and
  the chroot's bind mounts (directories from elsewhere made visible inside the chroot).

The first two phases archive `cross`, `fs` and `mark`, since the cross toolchain and the markers
are part of their result. The package phases archive `fs`. A declared path that does not exist yet
is left out.

**How exclude patterns match.** Each pattern is matched with `fnmatch(3)`, the C library's
shell-style wildcard matcher, with no flags, against an entry's whole path relative to `build/`.
Three things follow:

- `*` crosses `/` and matches a leading dot;
- a pattern is anchored at `build/`: `fs/tmp/*` leaves out everything below `fs/tmp` but keeps the
  directory itself, and does not touch `fs/var/tmp`;
- an excluded directory is left out whole.

**What a snapshot of `fs` leaves out:**

- the contents of `tmp`, `dev`, `proc`, `sys` and `run`;
- the bind-mounted `kdos` and `ports`;
- from `20_selfhost` on, `kpkg`'s work directory and the build caches `root/.cache`, `root/.cargo`,
  `root/.npm` and `var/tmp`.

No recipe reads another port's output out of those caches (each cargo build keeps its own
`CARGO_HOME` in its source tree), so a restored tree builds the same without them.

**Opting a phase out.** A phase that declares no paths is never snapshotted. That is how a phase
opts out of its snapshot for good: set `KDOS_SNAPSHOT_PATHS=""` in its `phase.env`, or remove the
line, and nothing else has to change. A restore past such a phase takes `fs` from the newest
snapshot below it, and a build resumed from there re-runs the phase, which `kpkg` makes cheap for
every port already installed.

A snapshot directory still under such a phase's name is a leftover:

- it is never restored or layered into a restore;
- the picker does not offer it;
- `--list` marks it `leftover (phase declares no paths)` so that `--delete` can remove it.

### Layers and full snapshots

Archiving the whole tree after every phase would store most files many times over. A snapshot
therefore usually stores only what its phase changed. This section says how that works and when a
snapshot falls back to storing everything.

Each path of a snapshot is archived one of two ways:

- **Full**: every entry of the path, the whole tree.
- **Layer**: only what changed since another snapshot, its *base*, named by the base's id. Beside
  the archive, `<path>.gone` lists, NUL-separated, the paths a restore deletes before extracting
  it: the top of every removed subtree, and every path whose type changed.

A layer's base can itself be a layer. A snapshot's *chain* for a path is that snapshot followed
down its bases to a full archive.

**What a layer holds.** A layer holds each entry that is new, changed type, or has a different
inode or ctime from the base. The inode is the number the filesystem identifies a file by, and the
ctime is the time the filesystem last recorded a change to the file or its attributes. Any change
to an entry, whether its content, mode, owner, an extended attribute, its link count or a
replacement by a new file, moves its ctime or its inode, so nothing that changed is missed.

A layer also holds two things that did not change themselves:

- the directory of every changed or removed entry, because extracting or deleting inside a
  directory resets that directory's times and the layer puts them back;
- always the root of the path, so a layer is never an empty archive.

**When a path is a layer.** A snapshot path is a layer when all of these hold, and full otherwise:

- the `tar` in use accepts `--no-recursion`, `--null`, `--files-from` and `--verbatim-files-from`;
- `--full-snapshots` was not given;
- the path's index file (below) is readable, and the root it records is the same directory, by
  device and inode, as the path now;
- the snapshot the index names as its head exists, in a phase directory or held, and its whole
  chain resolves;
- the head's phase comes before this phase, or is this phase and the head is its own partial
  snapshot;
- the new chain would be at most 64 archives long.

In practice:

- the first snapshot of a path is full;
- each later phase's is a layer on the one before;
- `--fresh` or `--continue-from K` on a tree already past `K` takes `K` full and layers the phases
  after it on that;
- after a restore, the next phase's snapshot is a layer on what was restored;
- after a snapshot that failed, the next one is a layer on the last one that succeeded, and still
  carries everything since.

The phase snapshots of one synthetic ten-phase tree, about 4.4 GB at the end, took 1.86 GB as
layers against 7.99 GB as full snapshots; a set from a real build has not been measured.

**The index.** To know what changed, a snapshot needs a record of how the path looked last time.
That record is the index file, `build/.snap-lineage/<path, with / as _>.idx`. It describes the path
as the snapshot named `head` archived it, or as a restore of `head` left it. It starts with a
header:

```
kdos-snap-index 1
head <snapshot id>
phase <index> <phase directory>
partial 0|1
root <st_dev> <st_ino>
```

After the header comes one record per entry,
`<type, octal> <inode> <ctime in ns> <allocated bytes>\t<path>\0`, in walk order. Walk order means
each directory's names sorted by byte, with a directory before its contents, which is byte order
with `/` below every other byte. The next snapshot compares a fresh walk with the index in a single
merge.

The index is kept in step with the tree:

- It is rewritten, as a `.tmp` file and a rename, after every snapshot that commits, and after
  every restore.
- A restore deletes it before deleting anything else.
- An index that is missing, malformed or out of order reads as no index, and the path's next
  snapshot is full.
- `make cleanbuild` removes `build/.snap-lineage/` along with the tree, so the first snapshot after
  it is full.

**The walk is the archive.** A snapshot walks each path itself, with the phase's exclude patterns,
and hands `tar` the list with `--no-recursion`: the whole list for a full archive, the layer's list
for a layer. The archive and the index describe the same entries by construction. The walk has four
limits:

- it does not enter another filesystem;
- it skips a live mount point;
- it walks a directory it reaches twice only once;
- it fails the snapshot for a tree deeper than 1024 levels rather than archive it with a hole.

With a `tar` that cannot take such a list, every snapshot is full and archived by `tar`'s own
recursion with `--exclude`.

### What a snapshot directory holds

This section describes the files of one snapshot on disk, how they are written safely, and what
happens to a snapshot that others depend on.

A snapshot directory holds one archive per path, a `<path>.gone` for a layer that removes
anything, and a `manifest.json`. The archive's form depends on the compressor available:

| Codec | Archive | Used when |
|---|---|---|
| `zstd` | `<path>.tar.zst`, compressed with `zstd -1` on all cores; an archive written at another level restores the same | `zstd` is installed, as it is in the build image |
| `gzip` | `<path>.tar.gz`, compressed with `gzip -1` | No `zstd` |
| `none` | `<path>.tar` | Neither |

`tar` is run with `--numeric-owner`, `--one-file-system`, `--sparse`, `--xattrs` and `--acls`, each
only when the `tar` in use supports it.

**The manifest.** `manifest.json` describes the snapshot. A manifest of schema 4 records:

- the snapshot's `id` (`<phase directory>-<unix time>-<8 hex digits>`);
- the phase;
- the commit and whether the checkout was dirty, meaning it had changes not yet committed (from
  `KDOS_GIT_COMMIT` and `KDOS_GIT_DIRTY`);
- the phase's duration and the snapshot's own;
- how many of the phase's steps had finished;
- whether the snapshot is complete;
- the codec;
- under `paths`, for each path:
  - its archive;
  - `kind` (`full` or `layer`);
  - `base` (the base's id, or `null`);
  - `removed` (the `.gone` file, or `null`) and `removed_count`;
  - the archive's raw size (allocated bytes of its files), compressed size and member count;
  - `tree_bytes` and `tree_files`, the whole path as it stood.

A manifest of schema 3 or older names its array `entries`, is always full, and is given the id
`legacy-<phase directory>-<created × 10>`. It is restored as a full archive, and can be a base once
it has been restored. A `kdosbuild` that knows only `entries` finds no array in a schema-4 manifest
and treats that snapshot as absent rather than restore a layer as a whole tree.

**Writing.** A snapshot is first written into a staging directory,
`build/snapshots/.new-<phase directory>/`: its archives, its `.gone` lists and its manifest. Then
it commits, in five steps:

1. The snapshot it replaces is moved aside: into `.held/` (below) when any other snapshot's chain
   runs through it, else to `.trash-<phase directory>`.
2. The staging directory is renamed to the phase directory.
3. The trash is deleted.
4. The index files are written with the new id as head.
5. Every held snapshot no phase snapshot's chain reaches any more is deleted.

A snapshot interrupted or failed before step 2 deletes its staging directory and leaves the
previous snapshot and the index files as they were. A `.new-*` or `.trash-*` left behind by a
killed build is deleted when the next snapshot starts. `tar` exiting 1, its status for warnings
such as a file changing while it was read, is not treated as a failure.

**Held snapshots.** A snapshot that another snapshot's chain still runs through is never deleted
outright. When its phase is taken again, or `--delete` or the picker's `D` removes it, it moves to
`build/snapshots/.held/<phase directory>@<id>/` and is a
[held snapshot](../06-reference/glossary.md#held-snapshot), so every snapshot that layers on it
still restores exactly as before. It is deleted as soon as no phase snapshot's chain reaches it.

A rebuild from phase `K` on therefore holds the old chain from `K` up while the new one is written,
and frees each old snapshot as the one replacing it is taken. The peak is the old chain from `K`
plus the new one.

**Disk space.** A snapshot is refused unless the free space on `build/snapshots` holds its estimate
plus a fifth. The estimate is the allocated bytes of the regular files it lists, from the walk,
times the base's compressed-to-raw ratio for that path, or half when there is no base, since
`zstd -1` on a root filesystem lands near 2x.

Each of the eleven phases that snapshots archives `fs`; the first as the whole tree, the rest as
layers. A complete set is therefore the tree compressed once plus what each phase added, changed or
rewrote. Check the free space before a full build with snapshot writing on; see
[Building from scratch](developing.md#building-from-scratch).

**What the clean targets keep.** `make cleanbuild` empties `build/` but keeps `build/snapshots`,
the compiler cache `build/ccache` and the package store `build/pkgstore`; `make clean` removes all
three. Both keep `build/keys` and `build/binhost-key`, so a signing key kept in either survives a
clean. The two directories hold different keys:

- `build/binhost-key` holds `kdos-binhost.key`, which signs the index of the
  [binhost](../06-reference/glossary.md#binhost), the directory of prebuilt packages a build can
  write. A `KDOS_MAKE_BINHOST=1` build makes the key only when it is missing, so a machine holding
  the matching `kdos-binhost.pub` goes on accepting the indexes signed after a clean.
- `build/keys` holds the key every build uses, the kernel's module-signing key,
  `build/keys/linux-module-signing.pem`. The `linux` port writes it there when it is missing and
  signs every module with it (see
  [Module signing](../03-architecture/security-model.md#module-signing)).

**Safety rules.** Snapshot and restore delete and re-extract the declared paths as root. A
declared path is therefore either accepted as written or rejected, never adjusted:

- An absolute path, a path starting with `~`, an empty one, a bare `.`, or any path with a `..`
  component is refused and reported as a notice.
- A name that merely begins with dots is allowed, and a trailing `/` is removed.
- Every name in a `.gone` list must be the path itself or lie under it, with no `..`, `.` or empty
  component, or the restore is refused before it touches anything.
- A name with a symlink (a file that points at another path) anywhere above it is refused at the
  moment of deletion, since deleting through the link would delete outside `build/`.

A snapshot is also refused while anything is still mounted under `build/fs`. The chroot wrapper
leaves no mounts there, so any the orchestrator finds belong to something else. It releases them
first, lazily if it has to, and reports any it cannot.

### The startup picker

The startup picker is the menu a build opens before it runs anything. It is where you choose
whether to start from a snapshot and whether this run writes new ones. The same choices can be
made on the command line:

```sh
make build                                       # opens the picker
make build BUILD_ARGS=--fresh                    # skip it; run every phase on the existing tree
make build BUILD_ARGS="--restore selfhost"       # restore, continue at the next phase
make build BUILD_ARGS="--continue-from foundation" # resume on the CURRENT tree, no restore
make snapshots                                   # list them
```

The picker opens when two things are true: the build has a terminal on both standard input and
standard output, and none of `--fresh`, `--restore`, `--continue-from`, `--plan` or a command-line
plan has already decided. Standard input is where a program reads from, and standard output is
where it writes its normal output. The picker answers two questions:

- **What to restore.** Row 0 is *start fresh*. Below it is one row per phase that has a usable
  snapshot, showing when it was taken, the size of its own archives, its commit, its step count and
  the phase's duration. Two marks can appear in a row:
  - a commit marked `*` differs from the current one or was dirty;
  - a step count such as `12/40!` marks a partial snapshot.

  The selection opens on the last phase, in build order, that has a snapshot. The line beneath the
  list names each path the selected row restores, with its size and kind, and what restoring it
  reads, as in `restores: fs 61M layer · restore reads 1.8G from 10 archives`. The next line names
  the phase the build continues from.
- **Whether to write snapshots during this build.** It opens off, or on when `--snapshot` was
  given. `S` toggles it, and the footer shows `writing: on|off`. While it is off, a line under the
  list says the run leaves no restore points.

The picker's keys:

| Key | Does |
|---|---|
| `↑` `↓` or `j` `k` | Select a row |
| `Enter`, or a second click on the selected row | Start: fresh, or from the selected snapshot |
| `S` | Toggle snapshot writing |
| `P` | Open the [plan picker](#the-plan-picker) instead |
| `D` | Delete the selected snapshot. One that later snapshots layer on is held until they go, and the status line says which |
| `Q`, `Esc` | Quit without building |

The picker opens even when no snapshot exists. That is the from-scratch run, where writing
snapshots costs gigabytes and a part of the time, and the choice matters most.

**Naming a phase.** `--restore`, `--continue-from` and `--delete` accept a phase in four forms:

- its short name (`selfhost`);
- its directory name (`20_selfhost`);
- its 1-based position;
- `latest`, the last phase in build order that declares snapshot paths and has a snapshot.

`--continue-from 60_kernel` or `70_image` runs those phases on the existing tree.

**What "fresh" means.** *Start fresh* and `--fresh` run every phase on the target tree already in
`build/fs`; they do not empty it. A `00_cross` or `10_bootstrap` script whose marker exists exits
at once, and a package phase runs no step for a port already installed from the same recipe. A
build from nothing needs `build/fs`, `build/mark` and `build/cross` emptied first; see
[Building from scratch](developing.md#building-from-scratch).

**What `--continue-from` does.** It marks every phase before the one named as skipped and runs the
rest on the current tree. The skipped phases are neither re-run nor re-snapshotted, so a later tree
is never filed under an earlier phase's name. The first phase it runs on a tree that was already
past it is snapshotted full, and the snapshots it replaces are held while anything layers on them.

### How a restore works

A restore puts the build tree back to the state a snapshot recorded, so that the build can carry
on from there. It replaces the declared paths under `build/` with the contents of the snapshots and
marks the phases they cover as done. These rules govern it:

- **Newest wins, per path.** Each path comes from the newest snapshot at or below the target phase,
  so a phase that declares only part of the tree does not lose the rest. Restoring `30_foundation`
  takes `fs` from `30_foundation` and `cross` and `mark` from `10_bootstrap`.
- **Each path is its chain.** The snapshot chosen for a path is followed down its bases to a full
  archive. The path is deleted and the full archive extracted; then each layer in turn has the
  entries its `.gone` lists deleted and is extracted over the result. Restoring a middle phase
  stops at that phase's own layer.
- **Only phases that declare paths.** The plan is built from the phases whose `phase.env` declares
  snapshot paths; a leftover snapshot under any other phase is never layered in, and restoring such
  a phase is refused with `<phase> declares no snapshot paths; its snapshot is a leftover`.
- **Nothing may be missing.** A restore is refused when the target phase has no snapshot, or when a
  path that the target or any earlier phase declares has no snapshot at or below the target to come
  from (for example `cross`, once both the `00_cross` and `10_bootstrap` snapshots are deleted). A
  result missing a component would be a tree that never had it.
- **Damaged means absent.** A manifest that does not parse, has neither a `paths` nor an `entries`
  array, or names an archive or a `.gone` list that is not on disk is treated as no snapshot at
  all, never as a partial one. So is a snapshot whose chain does not resolve: a base that is gone,
  a loop of bases, or a chain longer than 64. Restoring its layers alone would produce a tree that
  never existed; `--list` shows it under `unusable` so that `--delete` can remove it.
- **Everything is checked first.** Every path, archive and `.gone` list is validated before
  anything is deleted, so a rejected restore leaves `build/` untouched.
- **Interrupted restores block.** A restore writes `build/.restore-in-progress`, naming its target,
  before it deletes anything, and removes it when the last archive is extracted and the paths are
  indexed. While the marker exists, snapshotting and the next build both refuse to run, and the
  picker shows the interrupted restore; restore a snapshot again or run `make cleanbuild`.

**What extraction keeps.** Extraction keeps:

- numeric owners;
- every extended attribute, a named piece of data a filesystem stores beside a file
  (`--xattrs-include=*`, so file capabilities in `security.capability` come back as well as
  `user.*` attributes);
- ACLs, the access control lists that grant permissions beyond a file's owner, group and mode;
- when run as root, the recorded owners and the setuid and setgid bits.

After the last archive, each restored path is walked with the exclude patterns of the phase its top
snapshot came from, and its index is written with that snapshot as head. The next snapshot is
therefore a layer on what was restored.

**Partial snapshots.** A partial snapshot is one taken in the middle of a phase. Pressing `S`
during a build queues a snapshot of the phase in progress, even when snapshot writing is off. It
is taken once a step finishes with no other step running, and is recorded as partial, with the
number of steps finished.

Restoring a partial snapshot re-runs its phase rather than continuing after it, which is safe
because a port already installed and current runs no step. The phase's snapshot when it completes
is a layer on its own partial one, which is held while it does.

## Build plans

A snapshot answers "go back to this point". A build plan answers "re-run only this". It restores
nothing, and narrows what the next run executes on the tree already in place. You would use one
after changing a single file or port, to run only the phases, scripts or ports that the change
touches.

The first command below re-runs one script of `10_bootstrap`, then `41_system`, which rebuilds the
package of `fs/`, and then the image phase. The second
runs `41_system` and the image phase, and rebuilds two ports even though they are installed. The
third opens the plan editor:

```sh
make build BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"
make build BUILD_ARGS="--phases 41_system,70_image --rebuild openssh,networkmanager"
make build BUILD_ARGS=--plan     # interactive
```

| Flag | Selects |
|---|---|
| `--phases LIST` | Only these phases |
| `--steps LIST` | Only these scripts, each as `PHASE:script.sh` |
| `--rebuild LIST` | Rebuild these ports even though they are installed |
| `--plan` | Open the interactive plan picker. Needs a terminal, and cannot be combined with `--json` |

**How the lists are written.**

- A list is separated by commas or spaces.
- A phase is named by its short or directory name.
- A step must name a script that exists in that phase, and naming a step adds its phase to the
  selection.
- A `--rebuild` name may hold only letters, digits, `.`, `_`, `+` and `-`. Anything else is refused
  before the build starts, since the name is written into the plan file verbatim.
- Repeated names count once.

**Combining with other flags.** `--phases` and `--steps` cannot be combined with `--restore` or
`--continue-from`; `--rebuild` on its own can.

**The plan file.** The plan in force is written to `build/.devplan.json`, replacing the previous
file atomically, and the plan picker opens on the plan stored there. A plan file that does not
parse completely reads as no plan.

Three rules make a plan safe:

1. **A plan that narrows execution writes no snapshots unless `--snapshot` is given.** Re-running an
   early phase on a later tree would otherwise file that tree under the earlier phase's name. A
   narrowing plan therefore turns off writing that the picker's `S` turned on, and says so in a
   notice. `--snapshot` on the command line is the one way to write them anyway. A rebuild list on
   its own does not narrow, so it keeps whatever writing was chosen.
2. **Only named ports are forced.** `kpkg install -f` is passed for the ports the plan names and no
   others; their dependencies keep the usual skip-if-installed behaviour. Forcing everything would
   rebuild the whole tree. A named port is forced in every selected phase whose resolved install
   order holds it, so `--phases 20_selfhost,30_foundation --rebuild zlib` builds `zlib` twice.
   Select only the phase that lists the port to build it once.
3. **"Already done" guards stand down only for named steps.** `KDOS_REPLAY=1` is exported for the
   steps a plan names and forwarded into the chroot, and the marker guards described in
   [Guards in the early phases](#guards-in-the-early-phases) let those steps run again. Every other
   step sees `KDOS_REPLAY=0`.

A `--rebuild` name that no selected phase reached is reported at the end of the run
(`NOT rebuilt (not reached by the selected phases)`), rather than silently doing nothing.

### The plan picker

The plan picker is a full-screen editor for a build plan, for when you would rather tick phases
and ports than type their names. `--plan`, or `P` in the startup picker, opens it. It lists every
phase with a mark for whether it runs (`[x]`, `[ ]`, or `[~]` when only some of its scripts are
selected) and, for a script phase, how many of its steps are selected.

| Key | Does |
|---|---|
| `↑` `↓` or `j` `k` | Move |
| `Space` | Toggle the phase or script under the cursor |
| `→` `←` or `l` `h` | Show or hide a script phase's steps |
| `A`, `N` | Select all, or none |
| `/` | Open the port list to choose ports to force-rebuild |
| `Enter` | Run the plan; refused while no phase is selected |
| `Q`, `Esc` | Leave without running |

**The port list.** `/` opens a list of ports to force-rebuild. Its keys:

- typing filters the list;
- `Space` toggles a port;
- `Backspace` deletes one character of the filter;
- `Enter` or `Esc` returns to the plan.

The list is gathered from two sources:

- every port in `ports/core`, `src/system` and `src/art`, found by the same walker `kpkg` resolves
  names with;
- every name in any phase's list. This source is what puts the `src/desktop` and `src/daemons`
  recipes on it, since each is named in `50_desktop`'s list, and it keeps a listed name that has no
  recipe visible.

A name is listed once, and a list entry records its phase beside it. The list holds up to 4096
names; this repository gives it about 2,450. A tree the walker refuses, because a name is filed
twice or a recipe sits below its shelf, leaves the list empty and says why on the status line.

## kdosbuild

`kdosbuild` is the orchestrator: the program that runs the phases in order, draws the build screen,
writes the logs and takes the snapshots. This section is its reference. It covers how the program
is compiled, its flags, its screen and keys, how to retry a failure, and its output for scripts.

**What it is made of.** Its source is `src/devtools/kdosbuild/`. It is a C program that links the
KDOS libraries `libkbase`, `libkbuild`, `libkpkg`, `libktui` and `libkcolor` and nothing but the C
library besides. `libkpkg` is there for two reasons:

- the picker's port list is walked by `kpkg`'s own code;
- the host-side question of which ports are installed and current, and the dependency edges of the
  [level graph](#building-a-package-phase-by-level), are `kpkg`'s own functions.

**How it is compiled.** `script/kdosbuild.sh` compiles it with `$CC` (default `cc`) to
`build/.kdosbuild` (or `$KDOSBUILD_BIN`), then runs it with `--script-dir script` and your
arguments. It compiles only when the binary is missing or `build/.kdosbuild.sum`
(`$KDOSBUILD_BIN.sum`) does not match a SHA-256 checksum over:

- the compiler's name;
- the flags;
- the compiler's target triplet and version line;
- every `.c` and `.h` file under `src/devtools/kdosbuild/` and the five libraries.

The sum is written only after a compile succeeds, so a failed compile is retried on the next run.
A binary another compiler built (the host's glibc one or the image's musl one) is replaced rather
than run. An unchanged orchestrator starts in a few hundredths of a second instead of about ten.

**Who owns the build's files.** The build runs as the container's root, so everything it writes is
root's. When the run ends, whether it succeeded or not, `script/kdosbuild.sh` hands every top-level
entry of `build/` back to `HOST_UID:HOST_GID`, with these exceptions:

- `build/fs`;
- the [image stage](#the-image-stage)'s `build/image-upper`, `build/image-work` and
  `build/image-root`;
- a `build/podman`, if one exists. A `build/podman` would be a podman container store, and podman
  refuses a store whose owner is not the user running it; no build step creates one.

`build/fs` and the stage's layers stay root's because they are root filesystems. `chown`, the
command that changes a file's owner, clears setuid bits and rewrites owners. A setuid bit is the
permission that makes a program run as the user who owns its file. If the tree were handed back,
the next build's squashfs would ship a system with no working setuid programs and `/etc/shadow`
owned by the desktop user. See
[Where the build puts things](developing.md#where-the-build-puts-things).

**Where it runs.** `make snapshots` runs `script/kdosbuild.sh --list` directly on your machine, so
it needs a C compiler there; `make build` runs the script inside the container.

### Flags

Every flag `kdosbuild` accepts is in the table below. Through `make build` you pass them in
`BUILD_ARGS`, as in `make build BUILD_ARGS=--fresh`.

| Flag | Effect |
|---|---|
| `--fresh` | Skip the startup picker and run every phase on the existing tree. Steps and ports already done are skipped; see [The startup picker](#the-startup-picker) |
| `--restore PHASE` | Restore a snapshot and continue after it. `PHASE` is a short name, directory name, 1-based index, or `latest` |
| `--continue-from PHASE` | Resume at `PHASE` on the existing tree, with no restore. `PHASE` takes the same forms as `--restore` |
| `--full-snapshots` | Archive every snapshot path whole in this build, never as a layer; see [Layers and full snapshots](#layers-and-full-snapshots) |
| `--snapshot` | Write a snapshot of each phase as it completes, a narrowing plan's included. Without it no snapshot is written. With the full-screen interface, this is what the picker opens on |
| `--plan` | Open the plan picker and run the plan on this tree |
| `--phases LIST` | Run only these phases |
| `--steps LIST` | Run only these scripts, `PHASE:script.sh` |
| `--rebuild LIST` | Force-rebuild these ports |
| `--port-jobs N` | Build up to `N` ports of a package phase at once, by dependency level, `N` from 1 to 8. The default, 1, runs one port at a time; see [Building a package phase by level](#building-a-package-phase-by-level) |
| `--plain` | No full-screen interface: plain lines |
| `--json` | No full-screen interface: one JSON object per event. With `--list`, the snapshot inventory as one object |
| `--list` | List snapshots and exit |
| `--delete PHASE` | Delete one phase's snapshot and exit. `PHASE` takes the same forms as `--restore`. A snapshot that others layer on is held until the last of them goes, and the message names them: `deleted 41_system; kept as the base of 42_graphics…50_desktop` |
| `--build-dir DIR` | The build directory. Defaults to `$KDOS_BUILD_DIR`, then `build` |
| `--script-dir DIR` | The script directory, whose `phases/` holds the phases. Defaults to `script`. The repository root is taken as its parent, which is where the chroot wrapper and every path handed into the chroot are resolved from, so it is never `script/phases` |
| `--selftest` | Run the view-geometry, log-classifier, retry, jobserver and timings assertions and exit. Must be the first argument |
| `--preview SCREEN WxH TIER` | Draw one screen offscreen and print it. Must be the first argument; see [Diagnostics with no build](#diagnostics-with-no-build) |
| `-h`, `--help` | Print usage |

**What `--list` prints.** `--list` prints one row per usable snapshot, with:

- the phase;
- the time;
- the size of its own archives;
- the commit, with `*` when it differs from the checkout or was dirty;
- the step count;
- the kind: `full`, or `on 40_lang` for a layer.

Under each row it prints each archive's compressed and raw size and member count, and for a layer
how many paths it removes and what restoring it reads
(`restore reads 1.8G from 10 archives`). Below the table come three more parts:

- an `unusable` section naming each snapshot whose chain does not resolve and the base it misses;
- a `held` section with each held snapshot's id, size and the snapshots that need it;
- `on disk: X (held Y)`.

With `--json`, the inventory is one object,
`{"commit": ..., "snapshots": [...], "held": [...], "bytes_on_disk": ..., "count": ...}`:

- each snapshot carries its `id` and `usable`;
- each of a snapshot's `entries` carries its `kind`, `base`, `removed`, `chain` (the phase
  directories its restore reads, base first, a held one as `<phase>@<id>`) and `restore_bytes`;
- each held snapshot carries its `id`, `phase`, `needed_by` and `entries`.

An empty inventory is that object with empty arrays rather than a message.

**Exit status:** the number `kdosbuild` returns to say how it ended.

- 0 when the build finished.
- 1 when a step failed, a restore failed during the run, or an unfinished restore blocks the build.
- 2 in three cases:
  - a usage error (an unknown argument or phase, `--restore` with `--continue-from`, `--phases` or
    `--steps` with either of them, an invalid step or rebuild name, `--plan` without a terminal or
    with `--json`);
  - a phase that cannot run (see [Package lists](#package-lists)) or no phase at all;
  - a `--restore` refused before the run starts (the target has no snapshot, its snapshot's chain
    does not resolve, it declares no snapshot paths, a declared path has no source, or `latest`
    with no snapshot at all).

**Where the commit comes from.** `make build` sets `KDOS_GIT_COMMIT` and `KDOS_GIT_DIRTY` from your
checkout, because `.git` is not mounted into the container. They are recorded in each snapshot so
the picker can show which commit it came from. Run outside the container, `kdosbuild` asks `git`
instead. The same two, with `KDOS_GIT_DATE`, are what `70_image/045_identity.sh` stamps into the
image's `/etc/os-release`. That step does not ask `git`, so an image built without `make build` is
unstamped.

### The release tag

An image records which KDOS release it belongs to, and a machine uses that name to find the
release's prebuilt packages. This section says where the name comes from and when a build leaves
it out.

An image names the release it is in `/ports/TREE`, as `version <tag>`, and a machine finds that
release's binhost by the name alone. `make build` takes the tag from `git tag --points-at HEAD
--list 'v[0-9]*'`, a command that lists the tags on the current commit whose names start with `v`
and a digit. Only a release tag, one named `v<digit>…`, therefore names a release: the archive tags
`ports/publish` makes (`sources-N`, `src-*`, `packs-*`) never do. Three details:

- a lightweight tag counts as well as an annotated one;
- `KDOS_GIT_TAG=<tag>` picks one when there are several;
- `KDOS_GIT_TAG=none` builds a tagged commit as an unreleased one.

Before `make build` starts the container it stops on any of three faults:

| Fault | Message |
|---|---|
| Several release tags on `HEAD` and no `KDOS_GIT_TAG` | `HEAD carries several release tags (<tags>): name the release with KDOS_GIT_TAG=<tag>, or KDOS_GIT_TAG=none for none` |
| `KDOS_GIT_TAG` names a tag that is not a release tag on `HEAD` | `KDOS_GIT_TAG=<t> is not a release tag (v<digit>…) on HEAD` |
| The tag is outside `^[A-Za-z0-9_+~][A-Za-z0-9._+~-]{0,39}$`, the names `ports/publish --release` accepts | `tag '<t>' cannot name a release: letters, digits and . _ + ~ - only, not first . or -, at most 40` |

**A checkout with changes names no release.** `script/chroot/exec.sh` turns the tag into
`KDOS_GIT_RELEASE` only when `KDOS_GIT_DIRTY` is `0`, and `git status --porcelain` counts an
untracked file as a change. The reason is that an image built from a checkout with changes carries
packages that are not the release's, and naming the release would have machines install the
release's packages over them. `70_image/105_ports.sh` prints which case it met:

| Case | Line |
|---|---|
| A clean checkout of a tagged commit | `/ports/TREE names release <tag>` |
| A tag, and changes in the checkout | `the checkout has changes: /ports/TREE does not name release <tag>` |
| No tag on `HEAD` | `HEAD carries no tag: /ports/TREE names no release, and prebuilt installs need binhost = in update.conf` |

**The binhost carries the same name.** The binhost the same build writes is named the same way.
`70_image/010_binhost.sh` stamps its index `version`:

- with the tag on a clean tagged checkout (`KDOS_GIT_RELEASE`, the value `/ports/TREE` gets);
- with the commit cut to 12 characters otherwise.

`kdos update` refuses an index whose version is not the release a tagged tree names, and an
untagged tree names none to compare. The image a build writes therefore takes that build's
`build/binhost`, or a sources stick's copy of it, as its `binhost =`, tagged or not. The release's
own index is written by `ports/publish --release`, under the tag; see
[Cutting a release](developing.md#cutting-a-release).

### How the program is organised

This section is for anyone changing `kdosbuild` itself. It says which source file owns what, and
how the program stays responsive while steps run.

| File | Owns |
|---|---|
| `main.c` | The command line, restore validation and the headless run loop |
| `manager.c` | The execution order, phase expansion, the level graph and the jobserver of `--port-jobs`, the step runner, the retry of a failed phase, which steps' times are measurements, and the `--selftest` assertions over the retry, run over a three-phase tree in a temporary directory, and over the jobserver |
| `timings.c` | `build/snapshots/timings.json`: the merge every recorded step goes through, and its `--selftest` assertions over fixture files |
| `snapshot.c` | Writing and extracting archives |
| `stats.c` | The sampler behind the build screen's graphs and figures: CPU busy time, load average, memory and swap in use, free space on `build/`, lines of output a second, and the size and file count of `build/fs`; and the size, time and count formatting the screens share |
| `tui.c` | The full-screen interface: the startup picker, the plan and port pickers, the build screen |
| `view.c` | The layout and log-classification decisions, the HUD's panel geometry, the `--selftest` assertions, and the preview fixture |
| `report.c` | The plain and structured output, from one traversal |

**One loop, no threads.** The build is a single loop with no threads: check each running step,
take those samples, draw, wait for a key with a deadline. The steps of a level run as separate
processes, one slot each, and the loop drains them all in turn. Nothing in the program itself runs
concurrently, so nothing has to guard against drawing while something else changes state.

Two things keep that loop from stalling:

- The one expensive sample, the size and file count of `build/fs`, is taken by a forked child (a
  copy of the program started as a separate process) that writes one line back through a pipe. A
  slow walk therefore cannot stall the screen.
- A step's output is read once per turn of the loop from a pipe of 1 MiB (where the kernel allows
  it; 64 KiB otherwise), one pipe per running step. That capacity is what a step may write per turn
  before it waits, so a step that prints fast is not held to the loop's pace.

**Writes to the screen time out.** The screen's writes time out after two seconds. A snapshot
drains `tar`'s output in the same loop that redraws the screen, so a terminal that stops reading (a
paused pager, a stalled `ssh`) would otherwise stall the snapshot. With the timeout it costs a
dropped frame instead. The snapshot screen is redrawn at most ten times a second, however often the
snapshot reports progress, and reads keys on every report, so `Q` cancels at once.

### The build screen

The build screen is what you watch while a build runs. From top to bottom it is a header, the step
tree on the left with the selected step's log on the right, a row of boxed measurement panels above
the key row, and the keys.

**The header** names the current phase. Under it are a bar for the phase's steps, the steps done of
the phase's total, and three elapsed times:

- the running step's (`step`; under `--port-jobs`, how many steps are running);
- the phase's (`phase`, the wall-clock span of its steps);
- the run's (`total`, from the start of the build until it stops; a retry starts it counting
  again).

There is no estimate of the time left. A narrow terminal gives up the step's time first, then the
phase's, then the run's, before the bar goes below ten columns.

Each step's own duration is beside it in the tree. Selecting a phase shows, below its details, a
table of every phase's time:

- a finished phase shows its duration;
- the running one shows its time so far, marked `running`;
- a skipped one shows `skipped`;
- one that has not started shows `-`.

**The measurement panels** graph the machine's load and the build's progress. Their form depends
on the terminal's height:

- From 26 rows of terminal they are boxes six rows tall, each titled in its top border — `CPU`,
  `Memory`, `Output` and `Build` — with the graph four rows high inside, giving it sixteen levels,
  and its captions to the graph's right.
- From 16 rows the panels become one unboxed row.
- Below that they are gone.

Each graph is on a fixed scale whose ends are its box's top and bottom borders, so a height means
the same quantity on every frame. A graph has no gridlines, because a dotted rule across it reads
as data. It moves one sample a second, the newest at its right edge, two samples to a character
cell:

| Graph | Scale | Beside it |
|---|---|---|
| CPU | 0–100% of every CPU busy (user, nice, system, interrupt and steal time, from `/proc/stat`) | Busy now, the peak over the graph's width, the CPU count and the one-minute load average |
| Memory | 0 to all of `MemTotal`, in use being `MemTotal − MemAvailable` | In use, the total, swap in use and free space on `build/` |
| Output | Lines a second from the running steps, logarithmic from 1 to 100,000, about three levels to each power of ten | Lines a second now, the peak, `scale log` and the lines written so far |

**Colours.** A graph is drawn in the accent colour, in the warning colour above 85%, and memory in
the error colour above 95%. Swap in use is in the warning colour while it is still growing.

**Glyphs.** How a graph is drawn depends on what the terminal's font can show:

- a rich terminal draws the graphs in braille, eight dots a cell;
- the Linux console's font has no braille, so there a cell is a full block, a medium shade or a
  light shade by how much of it is filled;
- the ascii tier uses `#`, `:` and `.`.

**The `Build` panel**, to the right when there is room, holds:

- the size and file count of `build/fs` (taken every 20 seconds by a walk that gives up after 15,
  and marked `partial` when it did);
- a strip with one cell per finished step, coloured and sized by its duration in fixed bands (under
  10 seconds, a minute, 10 minutes and an hour, and longer), with a legend for the bands;
- the latest notice.

As the terminal narrows the `Build` panel goes first, then the output graph, then memory.

**The terminal outside the frame.** The build also reports through the terminal itself, outside its
own screen:

- When a step fails, and when the run ends, completed or stopped, the build rings the terminal bell
  and sends a desktop notification, once per event, in both forms terminals take, `OSC 777;notify`
  and `OSC 9`.
- The terminal's title follows the build, at most once a second:
  `kdosbuild 41_system 312/750 2h13m`, `kdosbuild FAILED rust 31_compilers`, or
  `kdosbuild done 19h42m`.
- The title the terminal had is saved on xterm's title stack at the start and put back at the end;
  a terminal without that stack is left titled `kdosbuild`.
- The Linux console gets the bell and nothing else.

### Keys

These keys work on the build screen:

| Key | Does |
|---|---|
| `↑` `↓` or `j` `k` | Select a step |
| `Space` | Fold or unfold a phase |
| `F` | Toggle following the running step |
| `PgUp`, `PgDn` | Scroll the log ten lines |
| `Home`, `End` | Select the first or last step |
| `S` | Queue a partial snapshot of the current phase |
| `/` | Search the selected step's log. Hits are marked, not filtered, because a build log is read for the lines around a hit. `Enter` keeps the search, `Esc` clears it |
| `n`, `N` | Next or previous search hit |
| `E` | Jump to the first line classified as an error |
| `O` | Open the step's log in `$PAGER` (default `less`), started directly and never through a shell |
| `T` | Cycle through the colour schemes |
| `R` | After a step has failed and the run has stopped: [retry its phase](#retrying-a-failed-phase) |
| `Q` | Stop: every running step's process group gets `SIGTERM` at once, then `SIGKILL` after five seconds, and nothing after it runs. Press again to kill them at once and quit |

A click selects a step, and a second click on a selected phase's fold marker folds it.

When a step fails, a failure panel opens. While it is up it takes every key except `Q`:

| Key | Does |
|---|---|
| `R` | Retry the failed step's phase. Offered once nothing is running: a failed level first lets its running ports finish |
| `O` | Open the failing step's log in the pager |
| `C` | Copy the log's path to the clipboard. On the Linux console the copy is not possible, and the notice says so |
| `Esc`, `Enter` | Close the panel, leaving the failed step selected |

After a successful build a completion panel appears; `Esc` or `Enter` closes it and leaves the tree
and logs browsable.

### Retrying a failed phase

When a step fails you can fix the cause and try again in the same run. `R` runs the failed step's
phase again without leaving the orchestrator, so a fix made while the failure panel is up is picked
up by the same run. A retry does three things, in this order:

1. **`kpkg` first.** For a phase after `10_bootstrap`, `10_bootstrap/120_kpkg.sh` runs as an
   ordinary step at the head of the phase, writing the log of `10_bootstrap`'s own run of it. Its
   mark holds a hash of every source `kpkg` is compiled from, so it does nothing unless one changed.
   When one did, it compiles `kpkg` into the tree again, so a fix to `kpkg` or its libraries reaches
   the rest of the run. `00_cross` and `10_bootstrap` are retried without it, since the compiler
   `kpkg` is built with may not exist yet and `10_bootstrap` runs the script in its own place. A
   tree with no such script says so in a notice and goes straight on.
2. **The phase from its list as it reads now.** The phase's rows are dropped, and what happens next
   depends on the kind of phase:
   - A package phase is resolved again with `kpkgdepends`, so an edited recipe, phase list or
     `depends =` line is used. Its ports installed and current are skipped as on any pass, and
     under `--port-jobs` the packages a drained level built are taken from the cache.
   - A script phase reads its scripts again and runs from the one that failed: a script that
     finished keeps its result, and one added since runs.
3. **To the end of the run.** The phases before it keep what they did, the phases after it are still
   pending, and the build carries on through every phase it was started with.

`R` is offered in the failure panel and the key row once the run has stopped: under `--port-jobs`
the ports still running beside a failed one finish first.

The headless reporters, described in the next section, have no retry. There, and after quitting,
`--continue-from` with the failed phase does the same from the command line, without the `kpkg`
step.

### Headless and structured output

A headless build is one with no full-screen interface. It prints lines instead, which is what you
want when the output goes to a file or to another program.

**When the build prints plain lines.** The build prints plain lines instead of the full-screen
interface when standard output is not a terminal, or `TERM` is `dumb`, or `--plain` or `--json` is
given.

The test is made inside the container, and `make build` gives the container a terminal whenever the
shell it runs from has one on standard input. Redirecting the output alone therefore does not give
plain lines:

- `make build > log` from an interactive shell still writes the full-screen interface into `log`;
- `make build BUILD_ARGS=--plain > log` or `make build </dev/null > log` writes plain lines.

A build started with no terminal at all works too. With no terminal on standard input there is no
startup picker either, so a headless `make build` with no flags runs every phase on the existing
tree.

**Output for programs.** `--json` prints the build as a stream that another program can read:

```sh
kdosbuild --json          # one object per event: build, phase, step, snapshot, notice, restore, result
kdosbuild --list --json   # the snapshot inventory
```

The plain and structured reporters are two implementations of one interface, driven by the same
traversal, so they cannot disagree about what ran. What they print:

- Each step is opened when it starts and closed when it ends, once each. Under `--port-jobs` the
  opens and closes of a level interleave, so a consumer pairs a `running` event with its result by
  phase and step name, never by position.
- The plain reporter prints a step's title again on its result line when another line came between.
- At the end the plain reporter lists every phase's time (`skipped`, or `-` for one that never
  started) before `BUILD COMPLETE in <time>` or `BUILD FAILED at <step> after <time>`.
- The `result` event carries the same as `phases`, one `{"phase", "status", "seconds"}` per phase
  in build order, `seconds` being `null` for a phase skipped or never started.
- Errors go to standard error, the separate stream a program writes its error messages to, and
  stay out of the structured stream.

Structured output is one JSON object per line rather than one document, because a build can be
killed at any moment and the point of a machine-readable log is being able to read the end of one
that died. The opening event carries no total step count: a package phase only knows its steps
once it starts. `testing/selftest.sh` drives a synthetic two-phase build through this output to
check the engine itself; see [Testing](testing.md).

### Diagnostics with no build

Two flags exercise `kdosbuild` without building anything. The first runs its built-in checks. The
second prints one of its screens as text, so that you can check a layout:

```sh
kdosbuild --selftest                        # the view-geometry, log-classifier, retry, jobserver and timings assertions
kdosbuild --preview <screen> <WxH> <tier>   # one screen, as text
```

`--preview` draws one screen offscreen and prints its cells as plain text. It takes three
arguments:

| Argument | Values |
|---|---|
| Screen | `build`, `activity`, `failure`, `pinned`, `complete`, `startup`, `plan`, `packages` |
| Size | Columns and rows, for example `132x43` |
| Tier | The [glyph tier](../03-architecture/design-language.md#the-glyph-tiers): `rich` (braille and eighth-block glyphs), `vt` (the 512-glyph console font), `ascii` |

It is the way to check a layout without running a build or sitting at a terminal of that size.
What to know about it:

- The preview data is chosen to break layouts rather than to look plausible: a multi-terabyte
  total, a nine-digit file count, hour-scale elapsed times, graphs crossing their warning levels, a
  notice too long for one row, a port name longer than any pane.
- It writes nothing to disk.
- Only the spinner varies between runs, because it is picked from the clock.
- The phases are fixed data too, not the ones under `script/phases/`: the `startup` screen lists
  the thirteen phases, and the `build` screen stands up three.
- Each screen's drawing is a single function that both the live loop and the preview call, so the
  preview shows exactly what the build draws.

Check the `vt` and `ascii` tiers in particular for glyphs the console font lacks.

**Running it on your machine.** Run it from a binary your own machine's compiler built.
`make snapshots` (or `script/kdosbuild.sh --list`) compiles `build/.kdosbuild` with the host
compiler. The second command below then prints the `failure` screen at 100 columns by 30 rows in
the `vt` tier:

```sh
make snapshots
build/.kdosbuild --preview failure 100x30 vt
```

The next `make build` finds the image's compiler in place of yours and replaces `build/.kdosbuild`
with one compiled in the builder image, against musl. A glibc machine cannot run that binary,
and the shell's error (`No such file or directory`, or `required file not found`) does not mention
the missing musl loader. To keep a host copy beside the build's, compile it to another path:

```sh
KDOSBUILD_BIN=build/.kdosbuild-host script/kdosbuild.sh --list
```

## libkbuild

`libkbuild` is the library half of the orchestrator: the half that reads the build tree and
decides. Creating archives and running phases stay in `kdosbuild`. Its source is
`src/libs/libkbuild/`, and it is described with the other libraries in
[The C libraries](c-libraries.md).

| File | Owns |
|---|---|
| `kb_phase.c` | Phase discovery under `script/phases/`, the checks that refuse a phase that cannot run, the metadata block, and the snapshot path rules |
| `kb_plan.c` | A phase's list, from `packages.txt` or `packages.d/`, and its order run (`kbuild_packages_order_run`); a phase's `PORT_REPO` mapped onto the host by the rule `testing/phaseclosure.py` uses (`kbuild_phase_repos`); plan narrowing; the port list behind the picker, walked through `libkpkg`; and `build/.devplan.json` with its own strict reader |
| `kb_snap.c` | The snapshot inventory, held snapshots included; the chains that decide which archives restore each path, and which held snapshots nothing needs; the index file and the diff that decides what a layer holds; restore selection; the interrupted-restore marker; and mount detection |
| `kb_json.c` | A read-only JSON parser for snapshot manifests and the restore marker |

**Parsing is strict.** The JSON parser refuses anything that does not parse completely, including
truncation, trailing junk or a trailing comma, and the plan reader holds the plan file to the same
standard. Every caller treats a parse failure as "absent". A lenient parser would therefore turn a
corrupt manifest into a confident wrong answer, or a truncated plan into a narrowed build.

Two further rules, each preventing a silent wrong answer:

- **Files are read to their real end, never to their reported size.** Files under `/proc` report a
  size of zero, so a size-bounded read of `/proc/mounts` would find no mounts, and a snapshot would
  run over a live bind mount.
- **An empty structure means absent.** The interrupted-restore marker is tested for content: `{}`
  names no target and is not a marker. A caller that tested for the file alone would see an
  interrupted restore forever.

## See also

- [How KDOS is built](how-kdos-is-built.md) — the build told end to end, from clone to ISO
- [Developing](developing.md) — the commands, the first build and the iteration loops
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#self-hosting) — why the build bootstraps its own toolchain rather than using a host's
- [Packaging](../03-architecture/packaging.md) — what `kpkg` does inside a phase, and how ports are shelved
- [Writing ports](writing-ports.md) — the recipes the package phases install
- [The ports catalogue](../06-reference/ports-catalogue.md) — every port by shelf, with the phase that installs it
- [Build troubleshooting](build-troubleshooting.md) — reading a failed step
- [Testing](testing.md) — what the orchestrator's own tests prove
- [The C libraries](c-libraries.md) — `libkbuild` among the rest

<!-- book-nav -->
---

*Part V — Building and developing, chapter 32.* Previous: [31. Developing](developing.md) · [Contents](../README.md) · Next: [33. Writing ports](writing-ports.md)
