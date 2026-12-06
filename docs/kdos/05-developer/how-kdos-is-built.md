# How KDOS is built

This chapter tells the story of a KDOS build once, from start to finish: from `git clone` on your
machine to a bootable `build/iso-build/kdos.iso`. It is written for a reader who has never built a
distribution and wants to understand what happens, in what order, and why each stage exists before
opening the chapters that document each part in detail. It assumes nothing beyond familiarity with
compiling a program from source. [Why KDOS](../01-philosophy/why-kdos.md) says what the system is,
and [How KDOS differs](../01-philosophy/how-kdos-differs.md#self-hosting) compares building from
source this way with how other distributions produce their systems; this chapter says how it comes
to exist.

The chapter is narrative. The commands and iteration loops are in [Developing](developing.md), the
orchestrator's flags, snapshots and build plans in [The build system](build-system.md), the recipe
format in [Writing ports](writing-ports.md), the package manager in
[Packaging](../03-architecture/packaging.md), and every port by shelf and phase in
[The ports catalogue](../06-reference/ports-catalogue.md).

## The whole journey

A KDOS build compiles every program on the system from upstream source, the C compiler and the
kernel included. Nothing is taken from another distribution's binary packages. The main
exceptions are the seeds of four self-hosting compilers: Rust, Go and GHC each start from a
prebuilt compiler from the same upstream project, and Zig from the WebAssembly build of itself
inside its source tarball, all fetched and verified by hash like any other source. Firmware and
CPU microcode, which run on devices and the processor rather than under the kernel, ship as the
binary files their vendors publish. The complete inventory, including prebuilt data inside
compiled ports and the vendored artwork, is in
[Why KDOS](../01-philosophy/why-kdos.md#what-is-not-built-from-source). The build starts from a
small container image with a C compiler, uses it to make a compiler for KDOS, uses that to make a
minimal KDOS, and then moves inside that minimal KDOS and builds the rest of the system with KDOS's
own tools.

```text
 your machine                       the build container (Alpine, --network none)
 ────────────                       ─────────────────────────────────────────────
 git clone
 make fetch ──► ports/core/<shelf>/<port>/  (every upstream source, verified by hash)
 (network)
 make build ──────────────────────► script/kdosbuild.sh compiles and runs kdosbuild
                                      │
                                      ├─ 00_cross       container  cross binutils + gcc  → build/cross
                                      ├─ 10_bootstrap   container  a minimal KDOS         → build/fs
                                      │                            (musl, GNU userland, bash, gcc, kpkg)
                                      │  ── from here on, every step runs chrooted in build/fs ──
                                      ├─ 20_selfhost    chroot     the toolchain rebuilt as packages
                                      ├─ 30_foundation  chroot     build systems, interpreters, base libraries
                                      ├─ 31_compilers   chroot     LLVM, Rust, Go, GHC, Zig, Node.js, Ruby
                                      ├─ 40_lang        chroot     language modules and developer tools
                                      ├─ 41_system      chroot     services, networking, storage, the command line
                                      ├─ 42_graphics    chroot     Wayland, X11 libraries, Mesa, media frameworks
                                      ├─ 43_toolkits    chroot     GTK, Qt, KDE Frameworks, Plasma libraries
                                      ├─ 44_apps        chroot     graphical applications, KDE Gear
                                      ├─ 50_desktop     chroot     KDE Plasma, SDDM, KDOS integration, daemons
                                      ├─ 60_kernel      chroot     the kernel
                                      └─ 70_image       chroot     binhost, the base stage, initramfs, ISO
                                                                   → build/iso-build/kdos.iso
```

Six terms recur throughout:

- A **port** is the recipe for one piece of software: a `kpkgbuild` file of metadata and a
  `build.sh` script beside it. Upstream software has its ports under `ports/core/`, about 2,400 of them;
  KDOS's own programs have theirs under four areas of `src/`: `src/system/`, `src/art/`,
  `src/desktop/` and `src/daemons/`.
- A **shelf** is the subject directory an upstream port is filed in, `ports/core/<shelf>/<port>/`:
  `network`, `fonts`, `kf6` and 99 others, listed in `ports/shelves`. A port is still known by its
  bare name; the shelf only says where to find it.
- A **package** is what building a port produces: a compressed archive that the package manager,
  `kpkg`, installs and records in its database.
- A **phase** is one stage of the build: a numbered directory under `script/phases/`. There are
  thirteen, numbered in bands of ten with gaps (`00`, `10`, `20`, `30` and `31`, `40` to `44`, `50`,
  `60`, `70`) so that a new one can go between two others. A phase is named by its directory,
  `41_system`, or by the word after the number, `system`.
- A **chroot** runs a command with `build/fs`, the tree the build fills, as its root directory, so
  the command sees only what the build has put there.
- A **snapshot** is an archive of the build tree taken when a phase completes, so that a later
  build can resume from it. After the first, each is a **layer**: only what changed since the
  snapshot before it.

Other terms, such as box and pack, are defined where they first appear, and every one
is in the [Glossary](../06-reference/glossary.md).

## What your machine needs, and why everything runs in a container

The host needs a container engine (Docker or Podman, rootful or rootless), `curl`, `sha256sum`
and `xz` for fetching, and disk space; the full list is in
[What a development machine needs](developing.md#what-a-development-machine-needs). It does not
need any compiler toolchain of its own for the build, and its own libraries never reach the result.

`make build` does two things. It makes sure the engine holds the *builder image*, and then runs
the build in it. The builder is chosen by `KDOS_BUILDER`:

- **`kdos`, the default: the KDOS SDK image.** `localhost/kdos-sdk:<tag>` is KDOS's own build
  tools, `kpkg` and the vendoring toolchains (Rust, Go, Node.js, GHC and cabal), taken from a
  released KDOS build tree and published as the release asset `kdos-sdk-<tag>.tar.xz`. The
  committed `ports/sdk.idx` pins one by its SHA-256 and size; the first `make build` that finds
  the engine without it runs `make sdk-pull`, which downloads the asset into `build/sdk/`,
  deletes it unless it hashes to the pin, and loads it. The release key is not in git, so the pin
  is the whole of a clone's trust in the download. A tree builds in the SDK of the release before
  it, since an image cannot carry the hash of the commit that pins it.
- **`alpine`: the `os-dev` image.** It is built from the repository's `Dockerfile`: Alpine Linux
  3.23 with, among others, `gcc`, `g++`, `musl-dev`, `make`, `bison`, `flex`, `texinfo`,
  `linux-headers`, `python3`, `bash`, GNU `coreutils`, `grep`, `sed`, `gawk`, `findutils`,
  `diffutils`, `patch` and `tar`, `xz`, `zstd` and `rsync`. The GNU tools are there so that
  `00_cross` and `10_bootstrap` configure and build under the same userland the tree itself runs,
  not under the image's BusyBox. It trusts no KDOS binary, which makes it the bootstrap from
  nothing and the other half of a reproducibility cross-check: a build's packages come out the
  same in either image, which the package store's check mode measures
  ([The package store](../03-architecture/packaging.md#the-package-store)). A tree whose
  `ports/sdk.idx` pins nothing builds in `os-dev` and says so.

`KDOS_ENGINE` names the engine; unset, `script/lib/engine.sh` takes a real Docker whose daemon
answers (not Podman's `docker` shim), else Podman. The build container is run with:

| Setting | Why |
|---|---|
| `--pull=never` | A missing image is an error, never a download from a public registry under the same short name. The SDK's name is under `localhost/`, which no registry serves |
| `--network none` | The build must be a function of the fetched sources alone. A port that tries to download something during its build fails at once instead of quietly depending on the network |
| `--privileged` | The later phases mount `/proc`, `/sys` and bind mounts inside the target tree and `chroot` into it, which needs those privileges |
| `--cpu-shares=256`, when the engine can apply it | A weight, not a cap: an idle host gives the build every thread; under contention it yields to other containers and services, and on a systemd cgroup-v2 host shares the CPU evenly with the user session. `KDOS_CPU_SHARES` changes the weight. The environment every phase shares sets one job count, `KDOS_JOBS`, for make, `cmake --build` and cargo: the host's thread count, clamped to one job per 2 GiB of memory. A rootless engine applies it only when the cgroup `cpu` controller is delegated to the user, and fails the container's start when it is not, so it is passed only then |
| `--cpus=N`, only with `KDOS_JOBS=N` and when the engine can apply it | Caps the container at the job count, and at the host's thread count, so cargo and go, which size themselves from the container's cgroup `cpu.max` (bind-mounted read-only into the chroot), follow a lowered `KDOS_JOBS` too; ninja is handed `-j$KDOS_JOBS` by `script/bin/ninja` |
| `HOST_UID` and `HOST_GID`, empty under a rootless engine | `script/kdosbuild.sh` hands `build/` back to that user when the build ends, except the target tree. Under a rootless engine the container's root already is the developer, and a chown to their uid from inside would give the files to one of their subordinate uids |
| `build/` mounted writable; `src/`, `fs/`, `script/`, `ports/`, `docs/`, `testing/`, the `Makefile`, the `Dockerfile` and `LICENSE` read-only | A build cannot modify its own sources. `testing/` is there for the tree gates `70_image` runs, and nothing in it is installed; the `Makefile` and the `Dockerfile` for the listings *KDOS from Scratch* shows of them; `LICENSE` for the MIT text `10_bootstrap`'s `000_file_system.sh` installs into the tree |

The container is a fixed, known starting point. Whatever distribution your machine runs, the
compilers that start the bootstrap are the same ones, which is why a build on one developer's
machine behaves like a build on another's. Both builders are built on musl, the C library KDOS
uses, which keeps the bootstrap's first steps simple. The repository's `.git` directory is not mounted,
so nothing inside the build can read version control; `make build` passes the commit and a
"dirty" flag in as environment variables instead, and the orchestrator records them in each
snapshot.

## Fetching: the only step that uses the network

A clone carries recipes, patches and KDOS's own code, but not the upstream source archives the
recipes name. Those are fetched once, before any build, by `make fetch`, which runs `ports/fetch`.

Every upstream file is named in its recipe by a `sha256 =` line. The hash is the file's identity:
any copy that hashes to it is the right file, wherever it came from. For each file,
`ports/fetch` stops at the first copy that verifies, looking in this order:

1. **The port directory**, if the file is already there.
2. **The local cache**, `ports/.srccache/sha256-XX/<hash>`, one file per hash, hard-linked into
   every port directory that names it.
3. **The KDOS source archive**: numbered GitHub pre-releases, the volumes `sources-<N>`, each
   holding the shelves `ports/shelves` maps to it, each asset named `<shelf>--<file>`. The committed
   file `ports/sources.idx` says which volume and which asset hold which hash, one line per file. A
   file too large for one GitHub asset, which must stay under 2 GiB, is held in parts, joined and
   checked as a whole.
4. **Upstream**, the URL on the recipe's `source =` line.
5. **Regeneration**, for a port's own vendor bundle only (below).

The archive is asked before upstream because it cannot disappear when an upstream host does. Nothing
in it is replaced. The maintainer's `ports/publish --rehome` only moves a file within the archive,
and `ports/publish --orphans --prune=yes-delete`, the one run that removes files, spares every file
a recipe at a `v*` tag names or a frozen release list holds.
So it can hold what older recipes named as well: `ports/publish --history` seeds it with the files
old commits' recipes point at, a file no current port names kept as `attic--<file>` in the highest
volume, so a checkout written against an older version can still be built. `ports/sources.idx` is
read only in its format 2, whose first line is `# kdos-sources-index 2`; a hash it does not name
comes from upstream. The current recipes name 2,877 distinct files; 46 of them are carried in
git, and 2,831 are fetched. A complete cache holds those 2,831 files; its size is in
[What a build costs](#what-a-build-costs).

**Vendor bundles.** Rust, Go, Python, Haskell and Node software usually downloads its own dependencies
while it builds, which a build with no network cannot allow. For those ports the dependencies are
collected in advance into a *vendor bundle*, `<name>-vendor-<version>.tar.xz`, made by the
language's own package manager and held to its own `sha256 =` line like any other source. 168
recipes in `ports/core` declare one with a `vendoring =` key: 80 Rust, 39 Go, 43 Python, 4 Haskell
and 2 Node. Five more name a vendor bundle with no `vendoring =` key (`python3-lsp-ruff` through its
`pypackages` line, and the hand-made bundles of `pdfium`, `libreoffice`, `librepcb` and `surfer`),
so 173 ports carry one in all. KDE's Rust is vendored the same way: `cxx-rust-cssparser`, `kdeplasma-addons`,
`akonadi-search` and `kdepim-addons` build their Rust parts with cargo, through CMake or
Corrosion, and cargo finds every crate in the bundle; `krohnkite`, the tiling script, is one of
the two Node ports. A bundle is normally fetched from the archive like everything else.
When none of the first four locations has it, `ports/fetch` generates it inside a container whose
toolchains are the versions this tree compiles with: the KDOS SDK when its toolchain labels match
the tree's recipes, else `kdos-fetch`, built on Debian from `ports/Containerfile.fetch` at those
versions. It builds the tarball reproducibly so the result matches its recipe hash. How to write such a recipe is
in [Vendoring](writing-ports.md#vendoring).

After `make fetch`, `make build` finds every upstream source in the port directories and uses no
network. A tree fetched once builds offline for as long as its recipes stay the same.
`make fetch-check` confirms, offline, that nothing is missing or corrupt.

The other side of fetching is publishing. A recipe whose `sha256 =` names a file the archive does
not hold builds on the machine that wrote it and nowhere else, so `ports/publish` uploads new files
and writes their lines into `ports/sources.idx`, and the `pre-push` hook in `script/hooks/` refuses
a push whose recipes name a hash the archive lacks. That hook is enabled once per clone:

```sh
git config core.hooksPath script/hooks
```

See [Publishing sources](writing-ports.md#publishing-sources).

## The orchestrator and snapshots

Inside the container, `make build` runs `script/kdosbuild.sh`. That script compiles the build
orchestrator, **kdosbuild**, from `src/devtools/kdosbuild/` and the libraries it links (`libkbase`,
`libkbuild`, `libkpkg`, `libktui` and `libkcolor`) whenever those sources, the flags or the compiler
changed since `build/.kdosbuild.sum` was written, and runs it. kdosbuild is the program that walks
the phases, runs each step, writes its log under `build/logs/<phase>/`, and draws the build screen
(or prints plain lines when there is no terminal).

kdosbuild discovers the phases by listing `script/phases/` for directories whose names start with
a number, and runs them in sorted order. Each phase has an environment file, `phase.env`, in its
own directory. kdosbuild parses five keys from it without running it: a title
(`KDOS_PHASE_TITLE`), a description (`KDOS_PHASE_DESC`), whether the phase runs inside the chroot
(`CHROOT=1`), and which paths to archive, and which to leave out, when the phase completes
(`KDOS_SNAPSHOT_PATHS` and `KDOS_SNAPSHOT_EXCLUDE`). The rest of the file is shell that the phase's
own steps source: the repositories `kpkg` may use, and one of the shared files under `script/env/`,
which carry the compiler flags and the settings that make packages reproducible.

A phase holds either numbered scripts, which run in sorted order, or a list of port names: one
`packages.txt`, or a `packages.d/` directory of lists, one per shelf, read in order as one. For a
list, kdosbuild asks `kpkgdepends` for the install order of every named port and its whole
dependency closure, then turns each port into its own step, `kpkg install <port>`, run one at a
time. From `30_foundation` on, every list names exactly the ports its phase installs, apart from
ports of earlier phases named again in its pinned run so that a changed recipe is rebuilt there,
and preflight checks it: a port cannot drift into another phase because a dependency changed
without a failed check saying so. The check is in
[Every phase installs exactly its list](build-system.md#every-phase-installs-exactly-its-list).

With `BUILD_ARGS="--port-jobs N"`, a package phase runs by dependency level instead: the ports
whose same-phase dependencies sit on lower levels build side by side with `kpkg install
--build-only`, up to `N` at once, and a commit step installs the whole level with `kpkg install
--commit` in the serial order before the next level starts. The list's pinned run still builds one
port at a time, first. Since nothing is installed while a level builds, each port sees exactly what
it would see in a serial build, provided its recipe declares everything it builds against. See
[Building a package phase by level](build-system.md#building-a-package-phase-by-level).

When a phase completes in a run that writes snapshots (`--snapshot`, or the picker's `S`; a run
writes none unless asked), kdosbuild archives the paths it declared into
`build/snapshots/<phase>/`.
The first two phases declare `cross`, `fs` and `mark` (the cross toolchain, the target tree and the
"already done" markers); the package phases up to `50_desktop` declare `fs`; `60_kernel` and
`70_image` declare nothing and are re-run on the tree they find. The first snapshot of a path holds
the whole tree; each later one is a layer holding only the entries that changed since the snapshot
before it, found by comparing a walk of the tree with an index kept in `build/.snap-lineage/`, and
a list of what was removed. A later build can restore any snapshot, by extracting the full archive
at the bottom of its chain and each layer above it, and continue from the phase after it,
so a failure hours in does not mean starting again. Before a build begins, a picker on the terminal
asks which snapshot to start from and whether to write new ones. Snapshots, their disk cost and the
rules that keep a restore safe are in [Snapshots](build-system.md#snapshots). A step that fails does
not need either: with the fix made, `R` in the failure panel runs that phase again in the same run,
`kpkg` first; see [Retrying a failed phase](build-system.md#retrying-a-failed-phase).

## The cross toolchain: `00_cross`

The first problem is that there is no compiler that produces KDOS programs. The container's
compiler produces programs for Alpine: it looks for headers in the container's `/usr/include` and
links against the container's libraries. A program built that way and copied into KDOS would carry
the container's assumptions with it.

So the first phase, `00_cross`, builds a **cross toolchain**: a compiler that runs in the
container but targets a system that does not exist yet, named by the target triple
`x86_64-kdos-linux-musl`. Both of its two scripts extract their sources from the fetched port
directories with the helper in `script/lib/port.sh`, which finds a port by name on whichever shelf
it sits, and install into `build/cross`:

| Step | Builds |
|---|---|
| `00_binutils.sh` | The assembler and linker (binutils 2.47) for the target, with `build/fs` as their system root |
| `01_gcc.sh` | GCC 16.2.0, with GMP, MPFR and MPC compiled into it, for C and C++; its info manuals are installed as the release tarball ships them, not regenerated (`BUILD_INFO=no-info`) |

The cross GCC is deliberately incomplete. There is no C library for the target yet, so it is
configured `--without-headers`, with no shared libraries, no threads and no C++ standard library.
It is enough to compile a C library, and once `10_bootstrap` has installed musl into `build/fs` it
compiles the rest of that phase as well, the C++ standard library, the native GCC and `kpkg`
among it. Because its system root is `build/fs`, it
never looks in the container's own directories: every header and library it finds is one the
build put there. A complete `build/cross` is about 291 MB (277 MiB).

Each script ends by touching a marker under `build/mark/cross/` and exits at once when the
marker exists, so re-running the phase does no work twice.

## A minimal KDOS: `10_bootstrap`

`10_bootstrap` builds, in `build/fs`, the smallest system that can build the rest of itself: a C
library, a shell, the core command-line tools, a native compiler, `make`, and the package manager.
It still runs in the container, and most of it is cross-compiled with the tools from `00_cross`.
None of it goes through the package manager, because the package manager is the second-to-last
thing it builds. Its twenty-two scripts run in this order:

| Script | Builds or does | Why here |
|---|---|---|
| `000_file_system.sh` | The directory skeleton, the merged-`/usr` links (`/bin`, `/sbin`, `/lib` and `/lib64` point into `/usr`), `/var/run` as a link to `/run`, and a copy of the repository's `fs/` overlay, which makes `/usr/lib64` a link to `lib` | Everything later installs into these directories; the overlay carries KDOS's own configuration |
| `010_linux_headers.sh` | The kernel's user-space headers (Linux 7.3.7) into `/usr/include` | The C library is compiled against them |
| `020_musl_libc.sh` | musl 1.2.6, the C library | With it, the cross compiler can link a complete program |
| `030_libstdc++.sh` | The C++ standard library, from the GCC sources | C++ programs, the native GCC among them, need it |
| `040_ncurses.sh` | ncurses 6.6, after first building a `tic` for the container to compile terminal descriptions | readline and bash link it |
| `050_xz.sh`, `060_gzip.sh`, `061_tar.sh` | The tools that unpack source archives | Inside the chroot, every build begins by extracting a `.tar.xz` or `.tar.gz` |
| `062_coreutils.sh` to `068_sed.sh` | GNU coreutils, diffutils, findutils, gawk, grep, patch and sed, each with NLS off and no optional library: coreutils without ACLs, xattrs, libcap, GMP or OpenSSL, grep without `-P`, gawk without readline or MPFR. findutils' `locate` and `updatedb` are deleted again, since they are `plocate`'s | Every `build.sh` in `20_selfhost` runs under them, and `30_foundation` replaces each with its full port, which installs the same names |
| `070_readline.sh`, `080_bash.sh` | readline and bash 5.3, with `sh` linked to `bash` | Every recipe's `build.sh` is a bash script |
| `090_binutils.sh`, `100_gcc.sh` | A native binutils and GCC: built by the cross compiler, but running on KDOS and producing programs for KDOS. The GCC installs the info manuals its release tarball ships rather than regenerating them, builds libgcc at `-g0`, applies the `gcc` port's `t-linux64-lib.patch`, and installs to the package's own paths (`--libexecdir=/usr/lib`), so `20_selfhost`'s `gcc` package replaces the files it installed under the shared names. What both install under their target name, `x86_64-kdos-linux-musl`, the native compiler never writes: the `gcc` package's install hook removes it. Both delete the libtool archives (`.la`) they install, as `050_xz.sh` does liblzma's: no package owns them, and libtool would copy their build-directory `-L` and runtime RPATH into every library linked through them | Inside the chroot there is no container compiler to fall back on |
| `110_make.sh` | GNU make | Almost every upstream build runs it |
| `120_kpkg.sh` | `kpkg`, compiled from `src/system/kdos-kpkg` with `libkbase`, `libkpkg` and `libksig`, installed as `/usr/bin/kpkg` with four more names linked to it | Nothing can read a recipe before `kpkg` exists |
| `130_kinstall.sh` | The installer, `kinstall`, from `src/system/kdos-installer` | It links nothing beyond musl, so it exists on every tree from this phase onwards |

`kpkg` is never rebuilt by a later phase, and `kinstall` is every tree's installer until the
`kdos-installer` package of `41_system` adopts its file, so these two compile lines carry the
tree's hardening themselves (stack protector, stack-clash probes, `-z now`, packed relative
relocations and a build ID); every other step keeps the plain flags of `script/env/host.env`.

Every autotools step from `030_libstdc++.sh` on is configured with
`--host=x86_64-kdos-linux-musl`, so the cross compiler builds it. `030_libstdc++.sh`,
`040_ncurses.sh` and `060_gzip.sh` to `068_sed.sh` also pass `--build` from the source's own
`config.guess`, which tells configure it is cross-compiling, so it never runs a test program it
compiled. `050_xz.sh`, `070_readline.sh`, `080_bash.sh` and `110_make.sh` give `--host` alone
and leave configure to decide: the loader their test programs name, `/lib/ld-musl-x86_64.so.1`,
also exists in the builder image, Alpine's and the KDOS SDK's alike, so a test program runs there
and configure concludes it is not cross-compiling. A builder on another C library would turn those
four into cross builds, which is one reason both builders are musl. `090_binutils.sh` and `100_gcc.sh` give `--host` alone too, and their
configure scripts conclude they are cross-compiling. `20_selfhost` rebuilds `tar`, `diffutils` and
`gawk` with KDOS's own compiler, and `30_foundation` the rest.

The copy of `fs/` in `000_file_system.sh` is more careful than a plain copy, because the build tree
is incremental: it deletes files that `fs/` has stopped providing, merges `/etc/passwd`,
`/etc/group` and `/etc/shadow` so that service accounts added by packages survive a re-sync, and
sets the modes and owners git cannot carry, such as `/etc/shadow` at `600`. Those rules are in
[Syncing `fs/`](build-system.md#syncing-fs).

Every script but `000_file_system.sh` leaves a marker in `build/mark/bootstrap/` and, like the
`00_cross` scripts, exits at once when it finds it; `000_file_system.sh` has none and re-syncs `fs/`
on every run. The `kpkg` step's marker holds a hash of every source file it compiles, and the step
exits only when that hash still matches, so a change to the package manager or its libraries
rebuilds it even though no port covers it.

At the end of `10_bootstrap`, `build/fs` is a tiny but complete Linux userland: something you could
`chroot` into and compile a program with.

## Entering the chroot

Every later phase sets `CHROOT=1`, so kdosbuild runs each of its steps through
`script/chroot/exec.sh` instead of directly in the container. For each command, that script:

1. takes a private mount namespace of its own (`unshare --mount`);
2. mounts `/dev`, `/proc`, `/sys`, and fresh temporary filesystems on `/tmp` and `/run`;
3. bind-mounts the repository at `/kdos`, `build/` at `/kdos/build` and `ports/` at `/ports`;
4. runs the command with `chroot build/fs`, an empty environment (`env -i`) apart from `HOME`,
   `TERM`, `PATH` and a handful of named build switches, and `/kdos` as the working directory.

Every one of those mounts exists only inside the command's namespace. Nothing is unmounted
afterwards: the mounts vanish with the command's last process, even when it is killed, and two
commands running at the same time never see each other's `/tmp` or `/proc`.

A `chroot` makes `build/fs` the root directory for the command it runs. From that moment the
compiler, the shell, the libraries and the tools a build uses are the ones `10_bootstrap` made, and
the container's own are out of reach. The empty environment means no variable from the container
leaks into a build; a phase's settings reach a step only because the step sources that phase's
`phase.env` inside the chroot. The details, including why an opt-in flag has to be named in
`script/chroot/exec.sh` as well as in the `Makefile`, are in [The
chroot](build-system.md#the-chroot).

### The compiler cache

Once `30_foundation` has installed ccache, every CMake project a chroot step configures compiles
through it. `script/env/chroot.env` sets `CMAKE_C_COMPILER_LAUNCHER` and
`CMAKE_CXX_COMPILER_LAUNCHER` to `ccache`, and CMake still records `/usr/bin/gcc` and
`/usr/bin/g++` as the compilers. Meson and autotools ports are not cached. The cache is
`build/ccache`, outside the target tree, capped at 20 GB; `make cleanbuild` keeps it, `make clean`
removes it, and `make build KDOS_CCACHE=0` turns it off. `zig` compiles with `CCACHE_DISABLE=1`: ccache
preprocesses a file before compiling it and holds the result in memory to hash it, and the
preprocessed form of zig's generated 222 MB `zig2.c` runs past 300 GB, so ccache fails on
`std::bad_alloc` where gcc alone compiles the file in under 7 GB.

A cached object is byte-identical to the one a compile would write, and three settings hold that:

- **No `base_dir`.** It rewrites absolute paths in the command line to relative ones, so
  `-ffile-prefix-map` stops matching them and the paths recorded in the objects change.
- **The compiler check is a string, never the compiler's modification time.** kpkg pins every
  installed file's time to `SOURCE_DATE_EPOCH`, so a rebuilt gcc of the same size would look
  unchanged. The string is the recipe hashes of gcc, binutils and the LLVM ports, gcc's version and
  the epoch: any of them changing misses the whole cache.
- **No masquerade directory on `PATH`.** CMake would record `/usr/lib/ccache/gcc` as the compiler,
  and that path is written into CMake and pkg-config files the packages ship.

With the cache off, `CCACHE_DISABLE=1` is set instead, because meson and several projects use
ccache whenever they find it and would fill `.cache/ccache` under the build's `HOME` inside
`build/fs`. `testing/preflight.sh` fails when one of the three settings above changes, and when the
`Makefile` passes `KDOS_CCACHE` but `script/chroot/exec.sh` does not name it.

### The package store

`make build KDOS_PKG_STORE=1` also keeps every package the chroot phases build in `build/pkgstore`,
keyed on the port's recipe hash, the build environment less its job counts, a hash of the bootstrap
phases, and the exact package-file hash of every dependency the port declares plus the toolchain and
base userland. A later build that reaches a port with the same key installs the stored package and
prints `Reusing <pkg> from the store (<key12>)` instead of building it; a dependency rebuilt into
different bytes changes the key of everything above it. It is off by default. `KDOS_PKG_STORE=check`
builds every hit anyway and logs a difference, which is the setting for a release. `make cleanbuild`
keeps the store, `make clean` removes it, and `70_image` evicts it down to `KDOS_PKG_STORE_MAX`
(default `60G`). What the key covers and what it cannot see is in
[The package store](../03-architecture/packaging.md#the-package-store).

## What a port build is

From `20_selfhost` onwards, everything is built the same way: `kpkg install <port>`, run inside
the chroot. This is the one mechanism the rest of the build repeats about two thousand times, so it
is worth following once with a real port: `pv`, a small tool that shows the progress of data
through a pipe. It sits on the `cli` shelf, and `41_system` installs it: it is named in
`script/phases/41_system/packages.d/cli.txt`, the file of that shelf's ports in that phase's list,
described under [The userland](#the-userland-40_lang-to-44_apps).

The port is a directory, `ports/core/cli/pv/`, holding two files git tracks and the source archive
`make fetch` put there. Its `kpkgbuild`, less the banner every file in the tree opens with, is:

```ini
name        = pv
version     = 1.12.7
release     = 2
source      = https://codeberg.org/ivarch/pv/releases/download/v$version/$name-$version.tar.gz
sha256      = 5326ed7ee95ef18039390c0b17891ac28985ac7c7a4235070fab767c1fe37bd8  pv-1.12.7.tar.gz
description = Pipe viewer — progress, throughput and ETA for any stream
homepage    = https://www.ivarch.com/programs/pv.shtml
license     = GPL-3.0-or-later
depends     = ncurses
```

and its `build.sh`, less the banner, is four lines: configure, compile, install into the staging
directory, and install the licence text beside it:

```sh
./configure --prefix=/usr --disable-static --with-ncurses --disable-nls
make
make DESTDIR=$PKG install
install -Dm644 docs/COPYING "$PKG/usr/share/licenses/$name/COPYING"
```

The `kpkgbuild` is parsed, never executed: `kpkg` reads it as keys and values, expanding `$name`
and `$version` itself. Only `build.sh` is bash. This is what installing it involves:

1. **Ordering.** When `41_system` starts, kdosbuild hands the whole list to `kpkgdepends`, with the
   package database hidden (`PKGDB_DIR=/dev/null`) so the order covers every port whether or not
   it is installed. `pv`'s `depends = ncurses` puts `ncurses` ahead of it. Each port in the order
   becomes a step, and the step for `pv` runs `kpkg install pv` in the chroot, with
   `script/phases/41_system/phase.env` sourced first.
2. **Deciding.** `kpkg` resolves `pv`'s dependencies against the real database. `ncurses` was
   installed earlier from an unchanged recipe (`20_selfhost` installs it for `gawk`, and
   `30_foundation`'s list names it again near its top), so it is dropped. `pv` is either not installed,
   or installed from a recipe whose hash differs from the one recorded, so it is built. A `pv`
   installed from this exact recipe would be skipped, which is what makes re-running a phase cheap.
3. **Verifying.** `kpkg` hashes `pv-1.12.7.tar.gz` in the port directory and refuses to go on if
   it does not match the `sha256 =` line.
4. **Building.** It extracts the archive into `/var/cache/kpkg/work/pv/pv-1.12.7`, changes into it,
   and runs `build.sh` under bash with `set -e` and a handful of variables set: `$PKG` is an empty
   staging directory, `/var/cache/kpkg/work/pv/pkg`. `make DESTDIR=$PKG install` installs into the
   staging directory, not into the live tree. Everything the build prints is the step's log,
   `build/logs/41_system/<N>_pv.install.log`.
5. **Packaging.** `kpkg` rolls the staging directory into `pv-1.12.7-2.tar.xz`, with sorted names,
   owner 0, a pinned timestamp and a pinned multi-threaded `xz`, so that the same recipe on the same
   tree produces the same bytes. A package the step deletes after installing it is compressed with
   `xz -0`; with `KDOS_MAKE_BINHOST=1` every package is kept and gets `xz -9`.
6. **Installing.** `kpkgadd` checks the package's paths against every other package's and refuses
   one another package owns unless the recipe names that package in `replaces =`, places the
   files, writes the package's manifest to `/var/lib/kpkg/db/pv`, the SHA-256 and mode of each
   placed file to `/var/lib/kpkg/db/.files/pv`, the package file's hash to
   `/var/lib/kpkg/db/.pkgsha/pv` and the recipe hash to `/var/lib/kpkg/db/.recipe/pv`. With the
   package store on, the archive is copied into `build/pkgstore` under the key taken before the
   build. The built archive is then deleted; the tree keeps only the installed files and the
   database entry.

The database under `/var/lib/kpkg/db` is how the build knows what is installed, what each package
owns, and which recipe each came from. It ships in the image, and the running system's `kpkg` uses
the same one. The recipe hash covers `kpkgbuild`, `build.sh`, any `postinstall.sh`, every
patch and every other file beside them that no `sha256 =` line names, except the book note
[`kfs.md`](../03-architecture/packaging.md#e--the-recipe-hash), so editing any of them is
enough for the next build to rebuild the port. For KDOS's own
programs, which have no upstream archive, it also covers the port's whole directory and all of
`src/libs`. The rules are in
[Deciding what to rebuild](../03-architecture/packaging.md#deciding-what-to-rebuild), file
ownership in [Who owns a file](../03-architecture/packaging.md#who-owns-a-file), and the
recipe format in [Writing ports](writing-ports.md).

## The toolchain rebuilt as packages: `20_selfhost`

`20_selfhost` is the first phase inside the chroot. Its list names nine ports: `fortify-headers`,
`tar`, `musl`, `zlib`, `binutils`, `diffutils`, `m4`, `gawk` and `gcc`. With their dependencies
(`xxhash` for binutils; GMP, MPFR and MPC for GCC; readline and ncurses for gawk) the resolved order
is 15 ports. `fortify-headers` comes first because every port from here on is compiled with
`-D_FORTIFY_SOURCE=2` against its headers (see
[Writing ports](writing-ports.md#the-release-flags)).

The phase exists for two reasons. First, `10_bootstrap` installed its programs without the package
manager, so nothing records who owns their files. When `kpkg` installs a package over a path that no
package claims, it adopts the path, so rebuilding these ports turns the hand-installed C library,
assembler, linker and compiler into packages with manifests. Second, it makes KDOS
**self-hosting**: after this phase, the C library and the compiler are themselves compiled by a
compiler running on KDOS, inside KDOS, and depend on nothing the container produced. `m4`, `gawk`
and `diffutils` are tools the GMP and GCC builds run. `tar` is rebuilt for the same two reasons as
the toolchain, and early, because kpkg unpacks every later source with it. The native compiler's
target is `x86_64-pc-linux-musl`, not `10_bootstrap`'s `x86_64-kdos-linux-musl`, so the bootstrap compiler's target-named trees (about
195 MB) are files no package replaces; the `gcc` package's install hook deletes them once the native
compiler is in place.

## The foundation and the compilers: `30_foundation` and `31_compilers`

These two phases install everything needed to rebuild KDOS from KDOS. They are split by one
question: does a port need one of the big compilers?

`30_foundation` names 138 ports and installs 127; the other 11 were installed by `20_selfhost` and
are named again so that a changed recipe is rebuilt here. The list opens with a pinned run:
`fortify-headers`, then the 18 build tools recipes use without naming them in `depends` (`musl`,
`gcc`, `binutils`, `make`, `file`, `muon`, `pkgconf`, the autotools, `m4`, `bison`, `flex`,
`cmake`, `meson`, `ninja`, `python3` and `perl`),
then `bash` and the GNU userland every `build.sh` runs in (`coreutils`, `grep`, `which` and
`musl-utils`, which carries `getconf`, `getent` and `iconv`), then `tar`, `diffutils`, `gawk`,
`ncurses`, `readline` and `zlib`, the
rest of `20_selfhost`'s list and the libraries `gawk` links, so each is current before anything in
the phase uses it. The other names sit under a heading for each shelf. Here the build gains
CMake, Meson and Ninja; Python, Perl and Lua; GNU `sed`, `findutils` and `patch` as packages;
`curl`, `git` and OpenSSL; `sysvinit`, with `utmps` and `skalibs`, which it, `util-linux`,
`shadow` and `coreutils` build against; `util-linux`, `eudev` and `shadow`; and ccache, the
compiler cache every later CMake build uses. `bash`, which only `10_bootstrap` built, is built here
as a package for the first time and adopts the files that phase left.

`31_compilers` names 22 ports and installs all 22: LLVM, clang, lld, compiler-rt, libunwind and
openmp, with the pinned 21 series some ports build against; Rust, cargo-c, bindgen and cbindgen; Go; GHC and
cabal-install; Zig; Node.js; Ruby; pandoc and asciidoctor; and `ccache-manual`, ccache's manual page, which needs
asciidoctor. Measured on one machine, these 22 take about 7.6 of the 8.7 hours the two phases
spend, which is why they are a phase of their own: in a run that writes snapshots, a failure among them restores `30_foundation` and loses
minutes, not the hour of foundation work before them.

The environment every chroot phase shares, `script/env/chroot.env`, names the compiler outright
(`CC=gcc`, `CXX=g++`), so from `30_foundation` onwards it is never discovered; `20_selfhost`'s own
environment unsets it, since that phase is building the compiler. Once clang is
installed, some configure scripts would otherwise prefer it, and the toolchain would change
depending on which ports happened to be installed.

## The userland: `40_lang` to `44_apps`

The bulk of the system is five phases, 2,188 ports between them, split by what each port's
dependencies reach. Every port's dependencies are in its own phase or an earlier one:

| Phase | Installs | Holds | Largest shelves |
|---|---|---|---|
| `40_lang` | 186 | Language modules and developer tools whose dependencies need nothing past the compilers: the `python3-*` and `perl-*` modules, build, documentation and debugging tools, version control | `python-libs`, `python-net`, `devtools`, `python` |
| `41_system` | 1,047 | Everything with no graphics and no toolkit among its dependencies: services, networking, storage, the command line, codecs, firmware, fonts, science and hardware libraries, and the two KDE build pieces with no toolkit below them | `image-libs`, `devlibs`, `formats`, `net-libs`, `embedded` |
| `42_graphics` | 189 | What reaches Wayland, the X11 libraries, Mesa, cairo, pango, GStreamer, FFmpeg or PipeWire but no toolkit: the graphics and media stacks, Xwayland | `x11`, `gpu`, `game-libs`, `graphics-libs`, `3d` |
| `43_toolkits` | 344 | GTK, Qt 5 and 6, KDE Frameworks, wxWidgets, FLTK and WebKitGTK, the Plasma libraries KDE Gear applications link, the Gear libraries, KDE's data ports, and the services built on them | `kf6`, `qt6`, `qt-extra`, `kde`, `pim` |
| `44_apps` | 422 | The natively ported graphical applications, KDE Gear's among them on their subject shelves | `games-board`, `graphics`, `education`, `pim`, `emulators` |

Their environment adds `src/system` and `src/art` to the repositories `kpkg` searches, so KDOS's
own tools, identity generators, icon marks, wallpapers, sounds, splash, pack tools, box launcher
and `kdos-bb` are built here as ordinary ports alongside upstream software, each in the phase its
dependencies put it in: `kdos-tools` in `42_graphics`, because two of its dependencies, `kbd`
and `wl-clipboard`, are `42_graphics` ports; `kdos-sounds` in `43_toolkits`, because it inherits Plasma's Ocean sound theme,
whose ECM configure needs Qt's `qtpaths`; and `kdos-appbox` in `43_toolkits`, because it depends
on `podman`. The
dependency graph also puts `podman`, `distrobox` and `qemu` in `43_toolkits`: `podman` and
`distrobox` because GnuPG's passphrase prompt, which they reach through `gpgme`, builds against Qt;
`qemu` because its display backend depends on GTK 3 (`gtk3`, `vte3`) directly.

KDE arrives in three releases, each built as one set: KDE Frameworks 6.32 on the `kf6` shelf, the
Plasma 6.8.4 modules, and KDE Gear 26.08.3. Preflight refuses a tree holding two releases of one
of them, so a bump moves a whole family at once. The Frameworks and every library a Gear
application links are `43_toolkits`, and so are KDE's data ports (`kdeedu-data`, Plasma's sound
themes and wallpapers), whose ECM configure needs Qt; the two KDE ports with no toolkit below
them, `extra-cmake-modules` and `cxx-rust-cssparser`, are `41_system`; a Gear application nothing else depends on is `44_apps`, on
the shelf of its subject (`games-board`, `education`, `pim`), not on a KDE shelf. A Plasma module
that is part of the session is `50_desktop`, below.

The toolkits serve applications only, each built with its Wayland backend as the default and its
X11 backend compiled in for Xwayland. KDOS's own desktop code links only Qt 6, KDE Frameworks 6
and the Plasma libraries, and preflight refuses any other toolkit in it. A **box** is a rootless
podman container that one application, or one working environment, runs in, which is how the
catalogue's applications run without being ported; the box launcher, `kdos-appbox`, starts and
manages them.

Each of the five phases keeps its list as a directory, `packages.d/`, with one file per shelf:
`41_system/packages.d/network.txt` holds the `network` shelf's ports that phase installs. A file
named `src-system.txt` or `src-art.txt` holds KDOS's own ports from that `src/` area. The files are
read in sorted order as one list, and `kpkgdepends` installs a name written earlier before one
written later unless a dependency says otherwise, so where order matters it is written down:
`00-order.txt` sorts first and holds any run whose order a comment pins; only `41_system` has one,
and it names no port. Every file, with its ports, is in
[The ports catalogue](../06-reference/ports-catalogue.md). A new port is named in its shelf's file
of the phase its subject and its dependencies place it in; the rule is in
[Package lists](build-system.md#package-lists).

Shelves are distinct from the `group =` key a recipe may carry, which the upstream version
checker reads to offer related version bumps together, and which places a KDE port in its release
family when its source is not on KDE's own release directories; see
[The group key](../03-architecture/packaging.md#the-group-key).

## The desktop: `50_desktop`

`50_desktop` names and installs 92 ports. Its environment adds `src/desktop` and `src/daemons` to
the repositories, because that is where KDOS's Plasma code and its root daemons live: the code
links `libplasma`, KWin and `libdiscover`, which this phase installs, so no earlier phase can
build it. The list holds:

- **The Plasma session**: KWin with Xwayland for X11 clients, `plasma-workspace` (plasmashell,
  KRunner, the notification server, the session start), `plasma-desktop`, System Settings, the
  screen locker, PowerDevil, the network, audio and Bluetooth applets, Discover, Welcome Center,
  Spectacle, System Monitor, the KDE portal and the rest of Plasma's session modules.
- **The login**: SDDM with its settings page and `kwallet-pam`, which opens the wallet with the
  password typed at login.
- **The input method**: `fcitx5` with three language engines, its Qt 6 module and its settings
  page, and the on-screen keyboard.
- **KDOS's own Plasma code** from `src/desktop` and its login theme and add-ons from `src/art`: the
  KDOS Modern look and its desks, the System Settings pages for boxes, slots, the firewall, the
  look and Health, the tray widgets, the KWin effects and scripts, the Discover backend, the KRunner
  plugin, the notices, the `library:/` folder, the Transcribe action in Dolphin's menu and the
  graphical installer, `kdos-installer-gui`.
- **The root daemons**: `kdos-powerd`, `kdos-energyd`, `kdos-oomd`, `kdos-packd`,
  `kdos-settingsd` (the hostname, time and locale services System Settings and the greeter ask)
  and `kdos-sysupdated` (the system-update service Discover drives), and `kdos-mdnsd`, which
  answers `.local` host names from Avahi as `nobody`.
- **The meta ports**, last: `kde-plasma`, the eight `kde-gear-*` sets, `kde-gear` and `kde-all`,
  which build nothing and name what `kpkg install` gives a machine.

A port of an earlier phase never names a `50_desktop` port in its `depends`, so the session stays
out of every application phase; a Gear application that talks to a session daemon finds it at run
time. Each Plasma module drops the systemd user units upstream installs, which the package lint
refuses, and starts through its XDG autostart entry instead.

A **pack** is one application, runtime or base as a single signed file, an EROFS filesystem image
with its metadata appended; packs are how a set of applications exported on one machine is
imported on another, and `kdos-packd` installs and mounts them.

The desktop is its own phase because the libraries below it are useful without a session, and
because keeping it separate gives the userland a snapshot, `44_apps`, that holds none of the
desktop: resuming from it re-runs the desktop's list, the kernel phase and the image, and nothing
below them. A change to one desktop component is cheaper still as a build plan on the current
tree. The session and KDOS's part in it are described in
[The session](../03-architecture/session.md) and [The programs](../04-programs/README.md).

## The kernel: `60_kernel`

`60_kernel` names two ports, `dwarves` and `linux` (Linux 7.3.7), and is the last port phase before
the image. The kernel's recipe depends on `bc`, `bison`, `flex`, `perl`, `openssl`, `elfutils`,
`zstd`, `kmod`, `dwarves`, `rust`, `bindgen`, `clang` and `cpio`. All of them except `dwarves` are installed
by this point, so the phase builds `dwarves` (the `pahole` tool that generates BTF, the kernel's
compact description of its own types, which the kernel configuration enables) and then the kernel.
The kernel lands in `/boot/vmlinuz-kdos` with its modules under `/lib/modules`, which the
merged-`/usr` link makes `/usr/lib/modules`.

### The kernel configuration

The whole configuration is one file, `kdos.config` in the `linux` port, in the minimal form
`make savedefconfig` writes: every symbol whose value differs from the kernel's default, and
nothing else. `build.sh` copies it to `.config` and runs `make olddefconfig`, which fills in every
other symbol from its default. Nothing else in the recipe sets a symbol, except the module-signing
key's path (below). Three checks stop the build rather than let it produce a different kernel from
the one the file describes:

| Check | Fails on |
|---|---|
| `KCONFIG_WERROR=1 KCONFIG_WARN_UNKNOWN_SYMBOLS=1` on `olddefconfig` | A value the symbol cannot take (`=m` on a `bool`), a symbol this kernel does not have, or a selected symbol whose dependencies are not met |
| Every `CONFIG_…=` and `# CONFIG_… is not set` line of `kdos.config` must appear unchanged in the resolved `.config` | A setting `olddefconfig` silently changed: a `=y` whose dependency is a module lands as `=m`, and a symbol whose dependency is off disappears |
| `CONFIG_RUST`, `CONFIG_DRM_PANIC_SCREEN_QR_CODE`, `CONFIG_DEBUG_INFO_BTF`, `CONFIG_DEBUG_INFO_BTF_MODULES`, `CONFIG_SQUASHFS_ZSTD` and `CONFIG_SQUASHFS_XZ` must be `=y` | A missing toolchain. `olddefconfig` drops an option whose compiler or tool is absent without a word, and everything depending on it with it: `CONFIG_RUST` (the QR-code panic screen, the Rust binder) needs `rustc`, `bindgen`, `libclang` and the `rust` port's `rust-src` library sources, and BTF (`bpftrace`, `sched_ext`, CO-RE BPF programs) needs `pahole` |

`savedefconfig` leaves out a value equal to its default, so a setting that must not change when a
later kernel changes its default is written into `kdos.config` explicitly even so. Of the six hardening
settings in [The security model](../03-architecture/security-model.md#the-kernel), four equal the
kernel's default and are such lines: `CONFIG_X86_X32_ABI`, `CONFIG_UEVENT_HELPER` and
`CONFIG_PM_AUTOSLEEP` off, and `CONFIG_PROC_MEM_FORCE_PTRACE` on. Regenerating the file with
`savedefconfig` drops those four, and they have to be put back; `CONFIG_LDISC_AUTOLOAD` off and
`CONFIG_BUG_ON_DATA_CORRUPTION` on differ from the default and stay.

To change the configuration, configure a kernel tree from the file, change it, and write the file
back:

```sh
cp ports/core/boot/linux/kdos.config .config && make olddefconfig
make menuconfig                         # or scripts/config --enable … && make olddefconfig
make savedefconfig && cp defconfig ports/core/boot/linux/kdos.config
```

After that, put the banner header and the explicit default-valued lines back. Run it inside the chroot
(`script/chroot/exec.sh`) or anywhere with the same `rustc`, `clang` and `pahole`: on a host
without them, `olddefconfig` drops `CONFIG_RUST` and BTF and `savedefconfig` writes a file without
them.

*KDOS from Scratch* tables the options the rest of the system relies on, each with the value
`kdos.config` gives it, in [Configuring the kernel](../../kfs/14-kernel/configuring.md).
`python3 testing/kfscheck.py --only kernel` fails when the file and a row of those tables disagree,
so a change to an option listed there changes its row too.

The rest of `build.sh` holds four constraints:

- **The panic-screen logo is copied in before anything reads the configuration.** `drm_panic`
  falls back to a hard-coded ASCII Tux unless `CONFIG_LOGO` is set, so `kdos.config` sets it and
  points `CONFIG_LOGO_LINUX_MONO_FILE` at `drivers/video/logo/kdos-logo-mono.pbm`. The `.pbm` is a
  committed file; `genlogo-mono.py` beside the recipe regenerates it on a host.
- **Host programs are compiled with `__attribute_const__` and `__always_inline` defined.** Tools
  the build runs on the build machine (`insn_sanity` and others) include the kernel's own
  `swab.h`, which expects glibc's `sys/cdefs.h` to define both; musl's does not, and without the
  `HOSTCFLAGS` those tools do not compile.
- **Modules are installed with `INSTALL_MOD_STRIP=1`**, which is `--strip-debug`. BTF needs
  `CONFIG_DEBUG_INFO=y`, which would otherwise leave full DWARF in every module. The `.BTF`
  section is not a debug section and survives, and kbuild signs each module after stripping it.
- **The build is pinned and the signing key persists.** `KBUILD_BUILD_TIMESTAMP`, `_USER`,
  `_HOST` and `_VERSION` are exported before the first `make`, and inside the KDOS build (where
  `/kdos/build` exists) `build.sh` points `CONFIG_MODULE_SIG_KEY` at
  `build/keys/linux-module-signing.pem`, writing that key first if it is missing. Why both, and
  what is still not reproducible, are in
  [Reproducible packages](../03-architecture/packaging.md#reproducible-packages) and
  [Module signing](../03-architecture/security-model.md#module-signing).

## Packaging: `70_image`

At this point `build/fs` holds every package the build made. `70_image` turns it into a bootable
medium that carries the [base](../03-architecture/packaging.md#the-base-image), the closure of
`ports/base`, and leaves every other package to the binhost. Its twenty scripts run inside the
chroot in the order their numbers give; from `017_stage.sh` on, the chroot is the image stage, an
overlay over `build/fs` (below):

| Step | Does |
|---|---|
| `010_binhost.sh` | With `KDOS_MAKE_BINHOST=1`, copies the packages this build made into a signed binhost under `build/binhost/`, every name flat, with its AppStream catalogue and its signed release index `kdos-update.idx`, and fails when a port of the tree has no current package there or one other than the build installed; otherwise does nothing |
| `015_pkgstore.sh` | With the package store on, evicts `build/pkgstore` down to `KDOS_PKG_STORE_MAX`, least recently used first; otherwise does nothing |
| `017_stage.sh` | Trims the image stage to the base: `kpkg remove`s every installed package outside the closure of `ports/base` (`script/lib/imageset.py`), refusing to run unless `/` is the stage's overlay; records the build's compilers and flags in `/etc/kdos/chroot.env` (with the autoconf site file and build wrappers under `/usr/share/kdos/build`), so `kdos update` on an installed machine builds and matches prebuilt packages as the binhost did; strips every package's development and documentation facets with `kpkg facets --strip` and sets `FACETS=run` in `/etc/kpkg.conf`; then writes `build/image-stage.ok`. Under `KDOS_IMAGE=full` it records the environment and does nothing else |
| `020_cleanup.sh` | Removes build-only files: the build user's caches, the kpkg work and package caches, podman's stores, and Python bytecode no package owns, then fails if a packaged Python module has no bytecode (each package carries its own, compiled by `kpkg` as hash-checked bytecode); removes the translations and HTML manuals no package owns, which the packages themselves never carry; resets `/root` to what `fs/root` holds, mode 0700 |
| `030_launchers.sh` | Reconciles the generated application launchers in `/etc/skel` with the packs the image carries; with none, it removes every one |
| `040_orphans.sh` | Removes every installed package that has no recipe in the tree, or whose port `ports/unbuilt` lists |
| `045_identity.sh` | Stamps `/etc/os-release` with the commit the image was built from (`BUILD_ID`) and that commit's date (`KDOS_BUILD_DATE`), which About this System shows |
| `050_theme.sh` | Seeds the default accent into `/etc/skel` (the global theme the first login applies, and the palettes of the programs that read only a home) and the login screen's look into `/var/lib/sddm`, after checking that the accent the phase names is the one compiled into `libkcolor`, and stops the image when a KDOS colour scheme falls below a contrast floor |
| `060_udev_hwdb.sh` | Compiles the udev hardware database, `/etc/udev/hwdb.bin` |
| `070_user.sh` | Removes each ordinary user's home directory and makes it again from `/etc/skel`, so a home carries nothing an earlier build left, and removes the account files' backups (`/etc/passwd-` and its kin), which carry the live accounts' password hashes |
| `080_whatis.sh` | Builds the manual-page index `apropos` and `whatis` search |
| `085_fontcache.sh` | Writes the fontconfig cache into `/usr/lib/fontconfig/cache` and checks that fontconfig accepts it |
| `086_swcatalog.sh` | Writes `/usr/share/swcatalog/xml/kdos-ports.xml`, the AppStream catalogue of the installed ports that Discover lists, with `kdos-discover-catalog`, and stops the image when it lists no application; then `kdos-debian-exclude.xml`, which takes the Debian applications `debian-exclude` names out of the AppStream pool |
| `087_gates.sh` | Checks the finished tree: reports the files no package owns (`testing/unowned.py`) and stops the build on one under `/usr/share/locale`, `man`, `doc` or `info`, and on an undeclared library owner, an interpreter that does not resolve or OpenSSL 3 and 4 in one process (`testing/linkcheck.py`), or on a dangling link, a dead `Exec=`, a missing icon or udev program (`testing/entrycheck.py`), or, on the base image, on a kept package whose recorded [run-time needs](../03-architecture/packaging.md#run-time-needs), a QML or Python import among them, only a dropped package provides (`script/lib/imageset.py --verify`) |
| `088_ledger.sh` | Writes the image ledger, `build/image-ledger`: every package the finished tree holds, largest first, with its bytes and the dependency path from a `ports/base` seed that put it there (`script/lib/imageset.py --ledger`), and prints its top twenty and total |
| `090_initramfs.sh` | Builds the initramfs, `build/initramfs.cpio.gz` |
| `100_packs.sh` | Creates the pack store's directories; with `KDOS_PACK_KDOS=1`, also packs the system as the base pack `kdos` |
| `105_ports.sh` | Stages the recipe-only ports tree for `/ports` in `build/image-ports` with its `TREE` stamp (which names the release on a clean checkout of a tagged commit) and the release notes `RELEASE`, puts the release key's public half in `/etc/kdos/keys/tree` and the binhost and release keys in `/etc/kdos/keys`, and writes the source offer `/usr/share/kdos/SOURCES` |
| `110_iso.sh` | Assembles the ISO tree; on a release build records `build/release/<tag>/image`'s signed manifest as the root's `/var/lib/kdos/image/MANIFEST` (`script/lib/imagerecord.sh`); appends the staged ports tree to `system.sfs`, writes `build/iso-build/kdos.iso` (`kdos-full.iso` with `KDOS_ISO_SOURCES=1`), and fails a base ISO larger than 2,040 MiB (`KDOS_ISO_MAX`), printing the ledger's top twenty, unless `KDOS_ISO_GATE=0` |
| `115_sdk.sh` | With `KDOS_SDK_IMAGE=1`, writes the KDOS SDK container image, `build/sdk/kdos-sdk-<tag>.tar.xz` and its `.sha256`: the closure of `ports/sdk`, the build's own tools and the vendoring toolchains, read from `build/fs` and written byte for byte the same by `script/lib/ociimage.py` (see [The SDK image](build-system.md#the-sdk-image)); otherwise does nothing |

The order carries dependencies: the binhost and the package store run on `build/fs` before the
stage exists, so the binhost holds every package; the binhost is written before the cleanup empties
the package cache, the launchers and theme are written into `/etc/skel` before `070_user.sh` copies it into
homes, and the orphan sweep runs before the indexes are built so a removed package's rules,
manual pages, fonts and applications are not indexed. `087_gates.sh` runs after the trim, the sweep and every index, so it
checks what the image carries, and its linkcheck and entrycheck are the proof that the base is
whole: a `DT_NEEDED` or a `#!` that resolves to a package the trim removed fails the image; the files later steps write (the initramfs and its module list, the
source offer) are generated ones the unowned report subtracts. It runs every check before it
decides, so one failed build prints every finding; re-running `70_image` alone is enough once the
recipes are fixed.

**The image stage.** Under `KDOS_IMAGE=base`, the default, `script/chroot/exec.sh` roots every
`70_image` step from `017_stage.sh` on in an overlay: `build/fs` the lower layer, read and never
written, `build/image-upper` the upper layer that receives every change, and `build/image-root`
the merged view the step is chrooted in and `110_iso.sh` squashes. `017_stage.sh` starts from an
empty upper layer, and a later step run when `build/image-stage.ok` is absent is refused, since it
would squash a tree nobody trimmed. `build/fs` keeps every package, so the next build continues
from it and the binhost is made from it. `make build KDOS_IMAGE=full` runs every step on
`build/fs` itself and the ISO carries every package; the mechanics are in
[The image stage](build-system.md#the-image-stage).

**The font cache.** `085_fontcache.sh` sets the modification time of every directory under
`/usr/share/fonts` to `SOURCE_DATE_EPOCH`, runs `fc-cache -sf`, and fails unless a cache file was
written and a second `fc-cache -sv` finds every directory's cache valid. The clamp is what makes the
cache usable: under `SOURCE_DATE_EPOCH` fontconfig stores the epoch as each directory's time, and a
directory whose real time differs makes its cache stale, so fc-cache deletes it and every user's
first fontconfig program scans every face again, on the live medium at every boot. The image
stamps every inode with the epoch, so the clamp is also what the medium shows.

**The recipe tree and the source offer.** Every image carries the ports tree at `/ports`, recipes
only, so a shipped machine can update by building from source. `105_ports.sh` stages it: every
file in each port directory except the sources its recipe hashes (`sha256 =`) and any archive,
`ports/shelves`, `ports/sources.idx`, `ports/groups` (the native groups), `ports/RELEASE` (the
release notes `kdos update notes` and What's New show; the step stops when it is missing or over
16 KiB), `ports/buildonly` (the build-only ports `kdos update`
keeps out of a prebuilt plan), `ports/buildheaders` (the build-only ports it installs prebuilt
anyway, because installed packages' headers include them), `src/` at `/ports/src`
for the programs of our own, whose
sources no archive holds, `docs/kdos`, `docs/screenshots` and `docs/kfs` under `/ports/docs`, and
`script/book` at `/ports/script/book`. Those last are the sources of `kdos-doc` and `kdos-kfs`,
which reach them through links in their port directories; a link left dangling would drop out of
the port's recipe hash, and the machine would take the installed book for stale. `kdos-kfs` still
builds only in a checkout, because its renderer reads `ports/core` and `script/phases`, and `/ports`
has neither. The tree is about 100 MB unsquashed; the fetched sources it leaves out are
about 43 GB. `/etc/kpkg.conf`'s default `PORT_REPO` names `/ports/core` and the four areas of
`/ports/src` that hold ports. `/ports/TREE` names the commit and its time (`kdos-tree 1`, then
`commit` and `time` lines), which is how `kdos update fetch` tells a newer published tree from an
older one. An image built from a clean checkout of a tagged commit also names its release there,
`version <tag>`, which is how a machine finds that release's binhost with no `update.conf`; the log
says `/ports/TREE names release <tag>`, and any other build says why it names none. The tag comes
from `make build` (`KDOS_GIT_TAG`, the one release tag, `v<digit>…`, on `HEAD`), and `ports/publish --release` refuses an
ISO whose tree names no release, another release or another commit, or that carries no
`/ports/RELEASE`. `build/keys/kdos-release.pub`, when it exists, goes into `/etc/kdos/keys/tree` as the
key such a tree must be signed with. Without it the image trusts no tree, and `kdos update fetch`
there stops before downloading anything, recording `no-key`. The same step writes `/usr/share/kdos/SOURCES`, the written source
offer: the repository, the commit the image was built from (`-dirty` when the tree had unrecorded
changes), its date, and each `sources-<N>` release of the archive that holds a source of an
installed package, found through `sources.idx`; a source the index lacks is warned about in the
build log.

**The initramfs** is the small filesystem the kernel unpacks into memory at boot, whose only job is
to find and mount the real root. `090_initramfs.sh` builds it from the finished tree: GNU coreutils,
grep and sed, bash, util-linux's `switch_root`, `mount`, `losetup` and `blkid`, eudev, the tools for an encrypted,
RAID or LVM root, `e2fsck`, the boot splash, `kdos-bootctl` for
[A/B slot selection](../03-architecture/boot-and-init.md#ab-slot-selection) (choosing which of two
installed copies of the system to boot), the kernel
modules the early boot needs, and the `init` script itself. It copies each program with every
library it links and refuses to finish if any program names a library the initramfs lacks. CPU
microcode goes in an uncompressed archive in front of the compressed one, where the kernel looks
for it. What the initramfs does at boot is in
[The initramfs](../03-architecture/boot-and-init.md#the-initramfs).

**The ISO** is assembled by `110_iso.sh` in `build/iso_root`:

1. The kernel and initramfs are copied to `boot/`, outside the EFI system partition, because the
   bootloader reads the ISO filesystem directly. On a release build the release's signed slot
   image manifest, `build/release/<tag>/image/kdos-image.manifest` with its signature, becomes the
   root's image record, `/var/lib/kdos/image/MANIFEST`, so a machine installed from the ISO takes
   the next release's delta; with no image of the tag yet the ISO has none, and
   [Cutting a release](developing.md#cutting-a-release) runs the step again after
   `make release-image`.
2. The image root, the stage or under `KDOS_IMAGE=full` `build/fs`, is compressed into `system.sfs` with `mksquashfs`, in zstd at level
   19 by default (`KDOS_ISO_COMP` picks another; see
   [The codec](build-system.md#the-codec)), in 1 MiB blocks (`KDOS_ISO_BLOCK`), leaving
   out the pseudo-filesystems, caches, logs, the build's `HOME` and the repository bind mounts,
   and recreating their mount points as empty directories. The recipe tree `105_ports.sh` staged
   is then appended as `/ports`, and the script checks that it landed there. The block size cuts
   both ways: 1 MiB blocks make the base 7 % smaller than 128 KiB blocks (about 225 MB with
   zstd:19), and make a cold random read slower, because reading one small file decompresses up to a
   whole MiB, which a USB stick delivers more slowly than a disk.
3. The Limine bootloader is copied in for both BIOS and UEFI, with a `limine.conf` that offers
   four live entries (normal, one with the screen reader on, a clean session that ignores the
   persistence store, and verbose),
   plus memtest86+ on UEFI when it is present, drawn in the default accent with the KDOS artwork
   and console font.
4. `xorriso` writes a hybrid image that boots from optical media and from a USB stick, and
   `limine bios-install` adds the BIOS boot code.
5. The script checks the result: an EFI system partition is present, the MBR carries its boot
   signature, and its boot code area is not empty. Any failure fails the build.

The medium carries the base: Plasma, the applications every desk pins (Konsole, Dolphin, Kate,
Okular, Gwenview, Ark, Spectacle, KCalc, Elisa, KDE Connect, Partition Manager and Yakuake), the
everyday programs beside them (Haruna, KolourPaint, Skanpage, Filelight, KFind, KCharSelect, KClock
and KWalletManager), each named one by one in `ports/base`, and Firefox ESR, no compiler, and none
of the other native applications, which a machine installs from its
release's binhost one by one or as groups (see
[Installing more software](../03-architecture/packaging.md#installing-more-software)). It carries
no boxed application either: podman builds each catalogue application on the machine that
wants it, and a set exported elsewhere can be imported as packs; see
[Two lanes, one box](../03-architecture/packs-and-boxes.md#two-lanes-one-box). Two opt-in
switches change what it carries, `KDOS_ISO_SOURCES=1` (the tree's sources under `/sources`) and
`KDOS_PACK_KDOS=1` (the base pack); see [The first build](developing.md#the-first-build). How the
medium boots is in [Boot and init](../03-architecture/boot-and-init.md).

**What the medium needs.** Measured on a full build tree, the base is 906 of the 2,446
packages a full build installs and 4,360 MiB of their 47,214 MiB of files, by the image ledger,
and the base ISO measures about 1,700 MiB (1,698 MiB measured), about 340 MiB under the 2,040 MiB
gate, with the 13 MB of noto-fonts-extra that `ports/base` also names. An image built with `KDOS_IMAGE=full` carries every package and its
ISO is 20.4 GB. The full image sets four requirements, stated wherever a reader meets them ([Getting started](../02-user-guide/getting-started.md#what-you-need),
[Installation](../02-user-guide/installation.md), [kinstall](../04-programs/kinstall.md) and the
release notes `ports/publish --release` writes): a USB stick of 32 GB or more; a Blu-ray disc for
optical boot, since the image does not fit a DVD; a disk larger than the install, because
`kinstall` refuses one smaller than the install size plus 768 MiB plus 2 GiB; and a release published in
several parts, because GitHub holds no asset of 2 GiB or more. `make run` gives its virtual machine
a sparse 192 GB disk, large enough for the install's two A/B slots.

### The security pass before an image

Before `70_image` of every release build, read the security advisories of the components that ship
fixes faster than one build cycle, and bump whatever is behind; a browser can fall two security
releases behind within one cycle. The sources:

| Component | Ports | Advisories |
|---|---|---|
| Chromium | `chromium` | The Chrome Releases blog, stable channel updates |
| Firefox ESR, Thunderbird | `firefox-esr`, `thunderbird` | Mozilla Foundation Security Advisories |
| LibreWolf | `librewolf` | LibreWolf's releases, which follow Firefox |
| WebKitGTK | `webkitgtk`, `webkitgtk6` | WebKitGTK Security Advisories (WSA) |
| OpenSSL | `openssl`, `openssl3` | The OpenSSL vulnerabilities page |
| curl | `curl` | curl's security page |
| Qt | `qt6-*`, `qt5-*` | Qt's security announcements and the patches under `download.qt.io/official_releases/qt/*/CVE-*` |
| Linux | `linux` | The kernel.org stable releases and their announcements |

A bump made by the pass is an ordinary recipe change: it is fetched, published and rebuilt like any
other (see [Writing ports](writing-ports.md)), and the image is built only once every row is
current.

## Rebuilding a small part

A full build runs every phase, but a change rarely needs one. Two mechanisms make a narrow rebuild
safe.

The first is that re-running is cheap by construction. The `00_cross` scripts and every
`10_bootstrap` script but `000_file_system.sh` exit at once when their markers are current, and
kdosbuild runs no step for a port whose recipe hash matches what is installed. Running a package
phase again lists its whole order, but enters the chroot only for what changed.

The second is the **build plan**: flags that tell kdosbuild which phases, which scripts and which
ports to run on the tree already in `build/`, without restoring anything. After changing `pv`'s
recipe, for example:

```sh
make build BUILD_ARGS="--phases 41_system,70_image --rebuild pv"
```

kdosbuild runs `41_system` and `70_image` only. `41_system` resolves its order as always; every
other port in the order is installed and current, so kdosbuild marks it `installed` and runs no
step for it; `pv` is forced with `kpkg install -f` and rebuilt; its dependencies are not forced. `70_image` then produces a new ISO
from the updated tree. A plan that narrows the build writes no snapshots unless `--snapshot` is
given, because a snapshot of a partly re-run tree would be filed under a phase whose contents it
does not match. The recipe for each kind of change (a file under `fs/`, a port, a desktop component, a
library) is the table in
[Rebuilding one thing](developing.md#rebuilding-one-thing), and the rules of a plan are in
[Build plans](build-system.md#build-plans).

For a desktop component (a System Settings page, a widget, a KWin effect or KWin itself) there is
a faster loop still, `testing/quick.sh`, which builds the port, patches its files into an already
booted ISO without repacking the medium, and restarts what reads them; see
[The fast loop](testing.md#the-fast-loop).

## What a build costs

These figures come from the chapters that measure them:

| Cost | Figure | Source |
|---|---|---|
| Upstream sources, fetched once | About 43.1 GB (40.2 GiB), each file held once in `ports/.srccache` | [Developing](developing.md#what-a-development-machine-needs) |
| A build from nothing | More than a day; not measured with the KDE set | [Building from scratch](developing.md#building-from-scratch) |
| A complete set of phase snapshots | Not yet measured for the eleven phases that take one. On a synthetic ten-phase tree of about 4.4 GB, layers took 1.86 GB against 7.99 GB for full snapshots, 23% | [Snapshots](build-system.md#layers-and-full-snapshots), [Developing](developing.md#what-a-development-machine-needs) |
| One program rebuilt, with packaging | Not yet measured with the zstd image; most of it is writing the ISO, and `KDOS_ISO_COMP=zstd:3` shortens that part | [The fast loop](testing.md#the-fast-loop) |
| One desktop component rebuilt without packaging, patched into a booted ISO | A few minutes: the port's own build, one boot to the Plasma session, and the restart of what reads it | [The fast loop](testing.md#the-fast-loop) |

Snapshots are written only when a run asks for them, with `--snapshot` or the startup picker's `S`. A build from scratch also needs
the progress markers emptied first: `--fresh` runs every phase on the tree already in `build/`, and
does not start from nothing; see [Building from scratch](developing.md#building-from-scratch).

## See also

- [Developing](developing.md) — the commands: fetching, the first build, narrow rebuilds, releases
- [The build system](build-system.md) — kdosbuild's flags, snapshots, build plans and the chroot
- [Writing ports](writing-ports.md) — the recipe format, key by key, and adding a port end to end
- [Packaging](../03-architecture/packaging.md) — `kpkg`, the ports tree and its shelves, phases, and
  reproducible packages
- [The ports catalogue](../06-reference/ports-catalogue.md) — every port, by shelf and phase
- [Build troubleshooting](build-troubleshooting.md) — recurring build failures, by symptom
- [Boot and init](../03-architecture/boot-and-init.md) — what the medium this build produces does
  when it boots
- [How KDOS differs](../01-philosophy/how-kdos-differs.md) — how this source-built, self-hosting
  approach compares with other distributions

<!-- book-nav -->
---

*Part V — Building and developing, chapter 30.* Previous: [29. kdos-bb](../04-programs/kdos-bb.md) · [Contents](../README.md) · Next: [31. Developing](developing.md)
