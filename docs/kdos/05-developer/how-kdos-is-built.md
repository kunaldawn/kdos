# How KDOS is built

This chapter follows one KDOS build from start to finish. It begins with `git clone` on your
machine and ends with a bootable `build/iso-build/kdos.iso`, the disc image you start a computer
from.

Read it if you have never built a distribution and want to know what happens, in what order, and
why each stage exists. It is the page to read before the chapters that document each part in
detail. It assumes nothing beyond familiarity with compiling a program from source.

Two other pages answer the questions next to this one. [Why KDOS](../01-philosophy/why-kdos.md)
says what the system is. [How KDOS differs](../01-philosophy/how-kdos-differs.md#self-hosting)
compares building from source this way with how other distributions produce their systems. This
chapter says how KDOS comes to exist.

The chapter tells a story and leaves the reference detail to other pages:

- The commands and iteration loops are in [Developing](developing.md).
- The orchestrator's flags, snapshots and build plans are in [The build system](build-system.md).
- The recipe format is in [Writing ports](writing-ports.md).
- The package manager is in [Packaging](../03-architecture/packaging.md).
- Every port, by shelf and phase, is in [The ports catalogue](../06-reference/ports-catalogue.md).

## The whole journey

A KDOS build compiles every program on the system from upstream source, the C compiler and the
kernel included. "Upstream" means the project that writes a piece of software, and its source is
the code that project publishes. Nothing is taken from another distribution's binary packages,
which are programs somebody else has already compiled.

The build works in four moves:

1. It starts from a small container image that holds a C compiler. A container is an isolated
   environment with its own set of files, and an image is the set of files it starts from.
2. It uses that compiler to make a compiler for KDOS.
3. It uses the KDOS compiler to make a minimal KDOS.
4. It moves inside that minimal KDOS and builds the rest of the system with KDOS's own tools.

A few things are not compiled from source:

- **The seeds of four self-hosting compilers.** These are the main exceptions. A self-hosting
  compiler is written in its own language, so building it needs an earlier copy of itself. Rust,
  Go and GHC each start from a prebuilt compiler from the same upstream project. Zig starts from
  the WebAssembly build of itself inside its source tarball. All of them are fetched and verified
  by hash like any other source.
- **Firmware and CPU microcode.** These run on devices and the processor rather than under the
  kernel, and ship as the binary files their vendors publish.

The complete inventory, including prebuilt data inside compiled ports and the vendored artwork, is
in [Why KDOS](../01-philosophy/why-kdos.md#what-is-not-built-from-source).

The diagram shows the whole build. The left column is your machine, and the right column is what
runs inside the build container:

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

Six terms come up throughout the chapter:

- A **port** is the recipe for one piece of software. It is two files: a `kpkgbuild` file of
  metadata and a `build.sh` script beside it. Upstream software has its ports under `ports/core/`,
  about 2,400 of them. KDOS's own programs have theirs under four areas of `src/`: `src/system/`,
  `src/art/`, `src/desktop/` and `src/daemons/`.
- A **shelf** is the subject directory an upstream port is filed in,
  `ports/core/<shelf>/<port>/`. The shelves are `network`, `fonts`, `kf6` and 99 others, listed in
  `ports/shelves`. A port is still known by its bare name. The shelf only says where to find it.
- A **package** is what building a port produces: a compressed archive that the package manager,
  `kpkg`, installs and records in its database.
- A **phase** is one stage of the build, kept as a numbered directory under `script/phases/`.
  There are thirteen, numbered in bands of ten with gaps (`00`, `10`, `20`, `30` and `31`, `40` to
  `44`, `50`, `60`, `70`) so that a new one can go between two others. You name a phase by its
  directory, `41_system`, or by the word after the number, `system`.
- A **chroot** runs a command with `build/fs`, the tree the build fills, as its root directory.
  The command then sees only what the build has put there.
- A **snapshot** is an archive of the build tree taken when a phase completes, so that a later
  build can resume from it. After the first, each is a **layer**, which holds only what changed
  since the snapshot before it.

Other terms, such as box and pack, are defined where they first appear, and every one
is in the [Glossary](../06-reference/glossary.md).

## What your machine needs, and why everything runs in a container

This section says what to install before a build, and how the build keeps your machine's own
software out of the result.

Your machine, called the host, needs three things:

- A container engine, the program that runs containers: Docker or Podman. It can be rootful
  (running as the administrator, root) or rootless (running as your own user).
- `curl`, `sha256sum` and `xz`, for fetching the sources.
- Disk space.

The full list is in
[What a development machine needs](developing.md#what-a-development-machine-needs). The host does
not need any compiler toolchain of its own for the build, and its own libraries never reach the
result.

`make build` does two things. It makes sure the engine holds the *builder image*, the image the
build container starts from, and then runs the build in it. The variable `KDOS_BUILDER` chooses
between two builders.

**`kdos`, the default: the KDOS SDK image.** `localhost/kdos-sdk:<tag>` is KDOS's own build
tools, `kpkg` and the vendoring toolchains (Rust, Go, Node.js, GHC and cabal). They are taken from
a released KDOS build tree and published as the release asset `kdos-sdk-<tag>.tar.xz`.

- The committed file `ports/sdk.idx` pins one image by its SHA-256 and size. A SHA-256 is a
  checksum: a short string computed from a file's contents, which changes if the file does.
- The first `make build` that finds the engine without the image runs `make sdk-pull`. That
  downloads the asset into `build/sdk/`, deletes it unless it hashes to the pin, and loads it.
- The release key is not in git, so the pin is the whole of a clone's trust in the download.
- A tree builds in the SDK of the release before it, since an image cannot carry the hash of the
  commit that pins it.

**`alpine`: the `os-dev` image.** It is built from the repository's `Dockerfile`: Alpine Linux
3.23 with, among others, `gcc`, `g++`, `musl-dev`, `make`, `bison`, `flex`, `texinfo`,
`linux-headers`, `python3`, `bash`, GNU `coreutils`, `grep`, `sed`, `gawk`, `findutils`,
`diffutils`, `patch` and `tar`, `xz`, `zstd` and `rsync`.

- The GNU tools are there so that `00_cross` and `10_bootstrap` configure and build under the
  same userland the tree itself runs, not under the image's BusyBox. A userland is the set of
  basic programs a system runs outside its kernel.
- This image trusts no KDOS binary. That makes it the bootstrap from nothing.
- It is also the other half of a reproducibility cross-check. A build's packages come out the
  same in either image, which the package store's check mode measures
  ([The package store](../03-architecture/packaging.md#the-package-store)). `linux`, `python3`
  and `libcamera` are the exceptions: they differ between any two builds
  ([Reproducible packages](../03-architecture/packaging.md#reproducible-packages)). Every port
  above `python3` is then keyed anew, so check mode builds those without a stored package to
  compare.
- A tree whose `ports/sdk.idx` pins nothing builds in `os-dev` and says so.

`KDOS_ENGINE` names the engine. When it is unset, `script/lib/engine.sh` takes a real Docker whose
daemon answers (not Podman's `docker` shim), else Podman. The build container is run with these
settings:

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
compilers that start the bootstrap are the same ones. That is why a build on one developer's
machine behaves like a build on another's.

Both builders are built on [musl](../06-reference/glossary.md#musl), the C library KDOS uses. A C
library is the code almost every program calls to reach the kernel. Sharing one keeps the
bootstrap's first steps simple.

The repository's `.git` directory is not mounted, so nothing inside the build can read version
control. `make build` passes the commit and a "dirty" flag in as environment variables instead,
and the orchestrator records them in each snapshot.

## Fetching: the only step that uses the network

A clone carries recipes, patches and KDOS's own code. It does not carry the upstream source
archives the recipes name. You fetch those once, before any build, with `make fetch`, which runs
`ports/fetch`.

After `make fetch`, `make build` finds every upstream source in the port directories and uses no
network. A tree fetched once builds offline for as long as its recipes stay the same.
`make fetch-check` confirms, offline, that nothing is missing or corrupt.

### Where each file comes from

Every upstream file is named in its recipe by a `sha256 =` line, which gives the file's SHA-256
hash. The hash is the file's identity: any copy that hashes to it is the right file, wherever it
came from. For each file, `ports/fetch` looks in the places below, in this order, and stops at the
first copy that verifies:

1. **The port directory**, if the file is already there.
2. **The local cache**, `ports/.srccache/sha256-XX/<hash>`, one file per hash, hard-linked into
   every port directory that names it. A hard link is a second name for the same file on disk, so
   the file takes up space once.
3. **The KDOS source archive.** It is a set of numbered GitHub pre-releases, the volumes
   `sources-<N>`. Each volume holds the shelves `ports/shelves` maps to it, and each asset is
   named `<shelf>--<file>`. The committed file `ports/sources.idx` says which volume and which
   asset hold which hash, one line per file. A file too large for one GitHub asset, which must
   stay under 2 GiB, is held in parts, joined and checked as a whole.
4. **Upstream**, the URL on the recipe's `source =` line.
5. **Regeneration**, for a port's own vendor bundle only (below).

`ports/sources.idx` is read only in its format 2, whose first line is `# kdos-sources-index 2`. A
hash it does not name comes from upstream.

The current recipes name 2,903 distinct files. 45 of them are carried in git, and 2,858 are
fetched. A complete cache holds those 2,858 files, and its size is in
[What a build costs](#what-a-build-costs).

### Why the archive comes before upstream

The archive is asked before upstream because it cannot disappear when an upstream host does.
Nothing in it is replaced:

- The maintainer's `ports/publish --rehome` only moves a file within the archive.
- `ports/publish --orphans --prune=yes-delete` is the one run that removes files, and it spares
  every file a recipe at a `v*` tag names or a frozen release list holds.

So the archive can hold what older recipes named as well. `ports/publish --history` seeds it with
the files old commits' recipes point at. A file no current port names is kept as `attic--<file>`
in the highest volume. A checkout written against an older version can therefore still be built.

### Vendor bundles

Rust, Go, Python, Haskell and Node software usually downloads its own dependencies while it
builds, which a build with no network cannot allow. For those ports the dependencies are collected
in advance into a *vendor bundle*, `<name>-vendor-<version>.tar.xz`. The language's own package
manager makes it, and it is held to its own `sha256 =` line like any other source.

These ports carry one:

- 174 recipes in `ports/core` declare one with a `vendoring =` key: 86 Rust, 39 Go, 43 Python,
  4 Haskell and 2 Node.
- Five more name a vendor bundle with no `vendoring =` key: `python3-lsp-ruff` through its
  `pypackages` line, and the hand-made bundles of `pdfium`, `libreoffice`, `librepcb` and
  `surfer`.
- That makes 179 ports that carry one in all.

KDE's Rust is vendored the same way. `cxx-rust-cssparser`, `kdeplasma-addons`, `akonadi-search`
and `kdepim-addons` build their Rust parts with cargo, through CMake or Corrosion, and cargo finds
every crate in the bundle. `krohnkite`, the tiling script, is one of the two Node ports.

A bundle is normally fetched from the archive like everything else. When none of the first four
locations has it, `ports/fetch` generates it inside a container whose toolchains are the versions
this tree compiles with. That container is the KDOS SDK when its toolchain labels match the tree's
recipes, else `kdos-fetch`, built on Debian from `ports/Containerfile.fetch` at those versions.
`ports/fetch` builds the tarball reproducibly so the result matches its recipe hash. How to write
such a recipe is in [Vendoring](writing-ports.md#vendoring).

### Publishing a new source

The other side of fetching is publishing. A recipe whose `sha256 =` names a file the archive does
not hold builds on the machine that wrote it and nowhere else. Two things guard against that:

- `ports/publish` uploads new files and writes their lines into `ports/sources.idx`.
- The `pre-push` hook in `script/hooks/` refuses a push whose recipes name a hash the archive
  lacks. A hook is a script git runs at a set moment, here before a push.

This command enables the hook, and you run it once per clone:

```sh
git config core.hooksPath script/hooks
```

See [Publishing sources](writing-ports.md#publishing-sources).

## The orchestrator and snapshots

A build is thirteen phases, each made of steps, so one program runs them all in order and keeps
the logs. That program is the orchestrator, **kdosbuild**. This section says how it finds its
work, and how snapshots let a build resume part-way.

Inside the container, `make build` runs `script/kdosbuild.sh`. That script compiles kdosbuild
from `src/devtools/kdosbuild/` and the libraries it links (`libkbase`, `libkbuild`, `libkpkg`,
`libktui` and `libkcolor`), and then runs it. It compiles again whenever those sources, the flags
or the compiler changed since `build/.kdosbuild.sum` was written.

kdosbuild walks the phases, runs each step, and writes its log under `build/logs/<phase>/`. It
also draws the build screen, or prints plain lines when there is no terminal.

### How kdosbuild reads a phase

kdosbuild discovers the phases by listing `script/phases/` for directories whose names start with
a number, and runs them in sorted order. Each phase has an environment file, `phase.env`, in its
own directory. kdosbuild parses five keys from it without running it:

- a title (`KDOS_PHASE_TITLE`);
- a description (`KDOS_PHASE_DESC`);
- whether the phase runs inside the chroot (`CHROOT=1`);
- which paths to archive, and which to leave out, when the phase completes
  (`KDOS_SNAPSHOT_PATHS` and `KDOS_SNAPSHOT_EXCLUDE`).

The rest of the file is shell that the phase's own steps source, which means they read it in as
part of themselves. It sets the repositories `kpkg` may use, which are the directories it looks
for ports in, and sources one of the shared files under `script/env/`. Those files carry the
compiler flags and the settings that make packages reproducible, which means the same recipe
builds into the same bytes every time.

A phase holds one of two things:

- **Numbered scripts**, which run in sorted order.
- **A list of port names**: one `packages.txt`, or a `packages.d/` directory of lists, one per
  shelf, read in order as one.

For a list, kdosbuild asks `kpkgdepends` for the install order of every named port and its whole
dependency closure, which is the port's dependencies, their dependencies, and so on. It then turns
each port into its own step, `kpkg install <port>`, run one at a time.

From `30_foundation` on, every list names exactly the ports its phase installs. The one exception
is ports of earlier phases named again in its pinned run so that a changed recipe is rebuilt
there. The pinned run is the names at the head of a list, ahead of the first shelf's.
[Preflight](../06-reference/glossary.md#preflight), the tree's own check script, checks this, so a
port cannot drift into another phase because a dependency changed without a failed check saying
so. The check is in
[Every phase installs exactly its list](build-system.md#every-phase-installs-exactly-its-list).

### Building several ports at once

With `BUILD_ARGS="--port-jobs N"`, a package phase runs by dependency level instead:

- The ports whose same-phase dependencies sit on lower levels build side by side with
  `kpkg install --build-only`, up to `N` at once.
- A commit step then installs the whole level with `kpkg install --commit` in the serial order,
  before the next level starts.
- The list's pinned run still builds one port at a time, first.

Nothing is installed while a level builds. Each port therefore sees exactly what it would see in a
serial build, provided its recipe declares everything it builds against. See
[Building a package phase by level](build-system.md#building-a-package-phase-by-level).

### Resuming from a snapshot

A run writes no snapshots unless asked, with `--snapshot` or the picker's `S`. When a phase
completes in a run that writes them, kdosbuild archives the paths it declared into
`build/snapshots/<phase>/`:

- The first two phases declare `cross`, `fs` and `mark`: the cross toolchain, the target tree and
  the "already done" markers.
- The package phases up to `50_desktop` declare `fs`.
- `60_kernel` and `70_image` declare nothing and are re-run on the tree they find.

The first snapshot of a path holds the whole tree. Each later one is a layer holding only the
entries that changed since the snapshot before it, and a list of what was removed. kdosbuild finds
the changes by comparing a walk of the tree with an index kept in `build/.snap-lineage/`.

A later build can restore any snapshot and continue from the phase after it, so a failure hours in
does not mean starting again. To restore one, it extracts the full archive at the bottom of the
snapshot's chain and each layer above it. Before a build begins, a picker on the terminal asks
which snapshot to start from and whether to write new ones. Snapshots, their disk cost and the
rules that keep a restore safe are in [Snapshots](build-system.md#snapshots).

A step that fails does not need either. With the fix made, `R` in the failure panel runs that
phase again in the same run, `kpkg` first; see
[Retrying a failed phase](build-system.md#retrying-a-failed-phase).

## The cross toolchain: `00_cross`

The first problem is that there is no compiler that produces programs for the tree being built.
The container's compiler, the previous release's in the KDOS SDK or Alpine's in `os-dev`, produces
programs for the container. It looks for headers in the container's `/usr/include` and links
against the container's libraries. A program built that way and copied into KDOS would carry
the container's assumptions with it.

So the first phase, `00_cross`, builds a **cross toolchain**: a compiler that runs in the
container but targets a system that does not exist yet. A toolchain is a compiler together with
the assembler and linker it needs. The target is named by the target triple
`x86_64-kdos-linux-musl`, a name that gives the processor, the vendor, the kernel and the C
library a compiler builds for.

The phase has two scripts. Both extract their sources from the fetched port directories with the
helper in `script/lib/port.sh`, which finds a port by name on whichever shelf it sits. Both
install into `build/cross`:

| Step | Builds |
|---|---|
| `00_binutils.sh` | The assembler and linker (binutils 2.47) for the target, with `build/fs` as their system root |
| `01_gcc.sh` | GCC 16.2.0, with GMP, MPFR and MPC compiled into it, for C and C++; its info manuals are installed as the release tarball ships them, not regenerated (`BUILD_INFO=no-info`) |

The cross GCC is deliberately incomplete. There is no C library for the target yet, so it is
configured `--without-headers`, with no shared libraries, no threads and no C++ standard library.
That is enough to compile a C library. Once `10_bootstrap` has installed musl into `build/fs`, the
cross GCC compiles the rest of that phase as well, the C++ standard library, the native GCC and
`kpkg` among it.

Its system root, the directory it treats as the target's `/`, is `build/fs`. So it never looks in
the container's own directories: every header and library it finds is one the build put there. A
complete `build/cross` is about 291 MB (277 MiB).

Each script ends by touching a marker under `build/mark/cross/`, an empty file that records the
script has finished. A script exits at once when its marker exists, so re-running the phase does
no work twice.

## A minimal KDOS: `10_bootstrap`

`10_bootstrap` builds, in `build/fs`, the smallest system that can build the rest of itself: a C
library, a shell, the core command-line tools, a native compiler, `make`, and the package manager.
A native compiler is one that runs on the system it builds programs for.

The phase still runs in the container, and most of it is cross-compiled with the tools from
`00_cross`. None of it goes through the package manager, because the package manager is the
second-to-last thing it builds. Its twenty-two scripts run in this order:

| Script | Builds or does | Why here |
|---|---|---|
| `000_file_system.sh` | The directory skeleton, the merged-`/usr` links (`/bin`, `/sbin`, `/lib` and `/lib64` point into `/usr`), `/var/run` as a link to `/run`, and a copy of the repository's `fs/` overlay, which makes `/usr/lib64` a link to `lib` | Everything later installs into these directories; the overlay carries KDOS's own configuration |
| `010_linux_headers.sh` | The kernel's user-space headers (Linux 7.3.9) into `/usr/include` | The C library is compiled against them |
| `020_musl_libc.sh` | musl 1.2.6, the C library | With it, the cross compiler can link a complete program |
| `030_libstdc++.sh` | The C++ standard library, from the GCC sources | C++ programs, the native GCC among them, need it |
| `040_ncurses.sh` | ncurses 6.6, after first building a `tic` for the container to compile terminal descriptions | readline and bash link it |
| `050_xz.sh`, `060_gzip.sh`, `061_tar.sh` | The tools that unpack source archives | Inside the chroot, every build begins by extracting a `.tar.xz` or `.tar.gz` |
| `062_coreutils.sh` to `068_sed.sh` | GNU coreutils, diffutils, findutils, gawk, grep, patch and sed, each with NLS off and no optional library: coreutils without ACLs, xattrs, libcap, GMP or OpenSSL, grep without `-P`, gawk without readline or MPFR. findutils' `locate` and `updatedb` are deleted again, since they are `plocate`'s | Every `build.sh` in `20_selfhost` runs under them, and `30_foundation` replaces each with its full port, which installs the same names |
| `070_readline.sh`, `080_bash.sh` | readline and bash 5.3, with `sh` linked to `bash` | Every recipe's `build.sh` is a bash script |
| `090_binutils.sh`, `100_gcc.sh` | A native binutils and GCC: built by the cross compiler, but running on KDOS and producing programs for KDOS. The GCC installs the info manuals its release tarball ships rather than regenerating them, strips the debugging information from libgcc, applies the `gcc` port's `t-linux64-lib.patch`, and installs to the package's own paths (`--libexecdir=/usr/lib`), so `20_selfhost`'s `gcc` package replaces the files it installed under the shared names. What both install under their target name, `x86_64-kdos-linux-musl`, the native compiler never writes: the `gcc` package's install hook removes it. Both delete the libtool archives (`.la`) they install, as `050_xz.sh` does liblzma's: no package owns them, and libtool would copy their build-directory `-L` and runtime RPATH into every library linked through them | Inside the chroot there is no container compiler to fall back on |
| `110_make.sh` | GNU make | Almost every upstream build runs it |
| `120_kpkg.sh` | `kpkg`, compiled from `src/system/kdos-kpkg` with `libkbase`, `libkpkg` and `libksig`, installed as `/usr/bin/kpkg` with four more names linked to it | Nothing can read a recipe before `kpkg` exists |
| `130_kinstall.sh` | The installer, `kinstall`, from `src/system/kdos-installer` | It links nothing beyond musl, so it exists on every tree from this phase onwards |

At the end of `10_bootstrap`, `build/fs` is a tiny but complete Linux userland: something you could
`chroot` into and compile a program with.

The rest of this section is detail about how those scripts behave.

### Hardening on `kpkg` and `kinstall`

`kpkg` installs every package up to `41_system`, and `kinstall` is every tree's installer until
then. There the `kdos-kpkg` and `kdos-installer` packages adopt their files. So these two compile lines carry the
tree's hardening themselves: stack protector, stack-clash probes, `-z now`, packed relative
relocations and a build ID. Hardening means compiler and linker options that make a program harder
to attack. Every other step keeps the plain flags of `script/env/host.env`.

### How each step is told it is cross-compiling

Autotools is the build system whose `configure` script inspects the machine before compiling.
Every autotools step from `030_libstdc++.sh` on is configured with
`--host=x86_64-kdos-linux-musl`, so the cross compiler builds it. The steps then fall into three
groups:

- `030_libstdc++.sh`, `040_ncurses.sh` and `060_gzip.sh` to `068_sed.sh` also pass `--build` from
  the source's own `config.guess`. That tells configure it is cross-compiling, so it never runs a
  test program it compiled.
- `050_xz.sh`, `070_readline.sh`, `080_bash.sh` and `110_make.sh` give `--host` alone and leave
  configure to decide. A loader is the program that starts a dynamically linked program and finds
  its libraries. The loader their test programs name, `/lib/ld-musl-x86_64.so.1`, also exists in
  the builder image, Alpine's and the KDOS SDK's alike. So a test program runs there and configure
  concludes it is not cross-compiling. A builder on another C library would turn those
  four into cross builds, which is one reason both builders are musl.
- `090_binutils.sh` and `100_gcc.sh` give `--host` alone too, and their configure scripts
  conclude they are cross-compiling.

`20_selfhost` rebuilds `tar`, `diffutils` and `gawk` with KDOS's own compiler, and `30_foundation`
the rest.

### Copying `fs/` into the tree

The copy of `fs/` in `000_file_system.sh` is more careful than a plain copy, because the build tree
is incremental. It does three things a plain copy would not:

- It deletes files that `fs/` has stopped providing.
- It merges `/etc/passwd`, `/etc/group` and `/etc/shadow`, so that service accounts added by
  packages survive a re-sync.
- It sets the modes and owners git cannot carry, such as `/etc/shadow` at `600`.

Those rules are in [Syncing `fs/`](build-system.md#syncing-fs).

### Markers

Every script but `000_file_system.sh` leaves a marker in `build/mark/bootstrap/` and, like the
`00_cross` scripts, exits at once when it finds it. `000_file_system.sh` has none and re-syncs
`fs/` on every run.

The `kpkg` step's marker is different. It holds a hash of every source file the step compiles, and
the step exits only when that hash still matches. A change to the package manager or its libraries
therefore rebuilds it even though no port covers it.

## Entering the chroot

From here on the build stops using the container's tools and uses KDOS's own. A `chroot` is what
makes that happen: it makes `build/fs` the root directory for the command it runs. From that
moment the compiler, the shell, the libraries and the tools a build uses are the ones
`10_bootstrap` made, and the container's own are out of reach.

Every later phase sets `CHROOT=1`, so kdosbuild runs each of its steps through
`script/chroot/exec.sh` instead of directly in the container. For each command, that script:

1. takes a private mount namespace of its own (`unshare --mount`), which gives the command its
   own list of mounted filesystems;
2. mounts `/dev`, `/proc`, `/sys`, and fresh temporary filesystems on `/tmp` and `/run`;
3. bind-mounts the repository at `/kdos`, `build/` at `/kdos/build` and `ports/` at `/ports`, a
   bind mount being a directory made visible at a second path;
4. runs the command with `chroot build/fs`, an empty environment (`env -i`) apart from `HOME`,
   `TERM`, `PATH` and a handful of named build switches, and `/kdos` as the working directory.

Every one of those mounts exists only inside the command's namespace. Nothing is unmounted
afterwards: the mounts vanish with the command's last process, even when it is killed. Two
commands running at the same time never see each other's `/tmp` or `/proc`.

The empty environment means no variable from the container leaks into a build. A phase's settings
reach a step only because the step sources that phase's `phase.env` inside the chroot. The
details, including why an opt-in flag has to be named in `script/chroot/exec.sh` as well as in the
`Makefile`, are in [The chroot](build-system.md#the-chroot).

### The compiler cache

ccache is a compiler cache: it keeps the result of each compile and hands it back when the same
file is compiled the same way again.

Once `30_foundation` has installed ccache, every CMake project a chroot step configures compiles
through it. `script/env/chroot.env` sets `CMAKE_C_COMPILER_LAUNCHER` and
`CMAKE_CXX_COMPILER_LAUNCHER` to `ccache`, and CMake still records `/usr/bin/gcc` and
`/usr/bin/g++` as the compilers. Meson and autotools ports are not cached.

The cache is `build/ccache`, outside the target tree, capped at 20 GB. Three commands affect it:

- `make cleanbuild` keeps it.
- `make clean` removes it.
- `make build KDOS_CCACHE=0` turns it off.

`zig` compiles with `CCACHE_DISABLE=1`. ccache preprocesses a file before compiling it and holds
the result in memory to hash it. The preprocessed form of zig's generated 222 MB `zig2.c` runs
past 300 GB, so ccache fails on `std::bad_alloc` where gcc alone compiles the file in under 7 GB.

A cached object is byte-identical to the one a compile would write, and three settings hold that:

- **No `base_dir`.** It rewrites absolute paths in the command line to relative ones, so
  `-ffile-prefix-map` stops matching them and the paths recorded in the objects change.
- **The compiler check is a string, never the compiler's modification time.** kpkg pins every
  installed file's time to `SOURCE_DATE_EPOCH`, so a rebuilt gcc of the same size would look
  unchanged. The string is the recipe hashes of gcc, binutils and the LLVM ports, gcc's version and
  the epoch. If any of them changes, the whole cache misses.
- **No masquerade directory on `PATH`.** CMake would record `/usr/lib/ccache/gcc` as the compiler,
  and that path is written into CMake and pkg-config files the packages ship.

With the cache off, `CCACHE_DISABLE=1` is set instead. Meson and several projects use ccache
whenever they find it, and would otherwise fill `.cache/ccache` under the build's `HOME` inside
`build/fs`.

`testing/preflight.sh` fails when one of the three settings above changes. It also fails when the
`Makefile` passes `KDOS_CCACHE` but `script/chroot/exec.sh` does not name it.

### The package store

The package store keeps built packages so that a later build can install one instead of building
it again. It is off by default.

`make build KDOS_PKG_STORE=1` also keeps every package the chroot phases build in `build/pkgstore`.
Each package is stored under a key made from four things:

- the port's recipe hash;
- the build environment less its job counts;
- a hash of the bootstrap phases;
- the exact package-file hash of every dependency the port declares plus the toolchain and base
  userland.

A later build that reaches a port with the same key installs the stored package and prints
`Reusing <pkg> from the store (<key12>)` instead of building it. A dependency rebuilt into
different bytes changes the key of everything above it.

`KDOS_PKG_STORE=check` builds every hit anyway and logs a difference, which is the setting for a
release. `make cleanbuild` keeps the store, `make clean` removes it, and `70_image` evicts it down
to `KDOS_PKG_STORE_MAX` (default `60G`). What the key covers and what it cannot see is in
[The package store](../03-architecture/packaging.md#the-package-store).

## What a port build is

From `20_selfhost` onwards, everything is built the same way: `kpkg install <port>`, run inside
the chroot. The rest of the build repeats this one mechanism about two thousand times, so this
section follows it once with a real port.

The port is `pv`, a small tool that shows the progress of data through a pipe. It sits on the
`cli` shelf, and `41_system` installs it. It is named in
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

Its `build.sh`, less the banner, is four lines. They configure the source, compile it, install it
into the staging directory, and install the licence text beside it:

```sh
./configure --prefix=/usr --disable-static --with-ncurses --disable-nls
make
make DESTDIR=$PKG install
install -Dm644 docs/COPYING "$PKG/usr/share/licenses/$name/COPYING"
```

The `kpkgbuild` is parsed, never executed: `kpkg` reads it as keys and values, expanding `$name`
and `$version` itself. Only `build.sh` is bash. The staging directory is an empty directory the
build installs into in place of the live tree, and `kpkg` makes the package from what lands there.

Installing `pv` takes six stages:

1. **Ordering.** When `41_system` starts, kdosbuild hands the whole list to `kpkgdepends`. The
   package database is hidden (`PKGDB_DIR=/dev/null`) so the order covers every port whether or
   not it is installed. `pv`'s `depends = ncurses` puts `ncurses` ahead of it. Each port in the
   order becomes a step. The step for `pv` runs `kpkg install pv` in the chroot, with
   `script/phases/41_system/phase.env` sourced first.
2. **Deciding.** `kpkg` resolves `pv`'s dependencies against the real database. `ncurses` was
   installed earlier from an unchanged recipe (`20_selfhost` installs it for `gawk`, and
   `30_foundation`'s list names it again near its top), so it is dropped. `pv` is either not
   installed, or installed from a recipe whose hash differs from the one recorded, so it is built.
   A `pv` installed from this exact recipe would be skipped, which is what makes re-running a
   phase cheap.
3. **Verifying.** `kpkg` hashes `pv-1.12.7.tar.gz` in the port directory and refuses to go on if
   it does not match the `sha256 =` line.
4. **Building.** `kpkg` extracts the archive into `/var/cache/kpkg/work/pv/pv-1.12.7` and changes
   into it. It runs `build.sh` under bash with `set -e`, which stops the script at the first
   command that fails, and with a handful of variables set. `$PKG` is an empty staging directory,
   `/var/cache/kpkg/work/pv/pkg`. `make DESTDIR=$PKG install` installs into the staging directory,
   not into the live tree. Everything the build prints is the step's log,
   `build/logs/41_system/<N>_pv.install.log`.
5. **Packaging.** `kpkg` rolls the staging directory into `pv-1.12.7-2.tar.xz`, with sorted names,
   owner 0, a pinned timestamp and a pinned multi-threaded `xz`. Those settings make the same
   recipe on the same tree produce the same bytes. A package the step deletes after installing it
   is compressed with `xz -0`; with `KDOS_MAKE_BINHOST=1` every package is kept and gets `xz -9`.
6. **Installing.** `kpkgadd` checks the package's paths against every other package's. It refuses
   a path another package owns unless the recipe names that package in `replaces =`. It then
   places the files and writes four records:
   - the package's manifest, to `/var/lib/kpkg/db/pv`;
   - the SHA-256 and mode of each placed file, to `/var/lib/kpkg/db/.files/pv`;
   - the package file's hash, to `/var/lib/kpkg/db/.pkgsha/pv`;
   - the recipe hash, to `/var/lib/kpkg/db/.recipe/pv`.

   With the package store on, the archive is copied into `build/pkgstore` under the key taken
   before the build. The built archive is then deleted. The tree keeps only the installed files
   and the database entry.

The database under `/var/lib/kpkg/db` is how the build knows what is installed, what each package
owns, and which recipe each came from. It ships in the image, and the running system's `kpkg` uses
the same one.

The recipe hash decides when a port is rebuilt. It covers `kpkgbuild`, `build.sh`, any
`postinstall.sh`, every patch and every other file beside them that no `sha256 =` line names,
except the book note [`kfs.md`](../03-architecture/packaging.md#e--the-recipe-hash). Editing any
of the files it covers is enough for the next build to rebuild the port. For KDOS's own programs,
which have no upstream archive, it also covers the port's whole directory and all of `src/libs`.

Three pages carry the rest:

- The rules are in
  [Deciding what to rebuild](../03-architecture/packaging.md#deciding-what-to-rebuild).
- File ownership is in [Who owns a file](../03-architecture/packaging.md#who-owns-a-file).
- The recipe format is in [Writing ports](writing-ports.md).

## The toolchain rebuilt as packages: `20_selfhost`

`20_selfhost` is the first phase inside the chroot. It builds the C library and the compiler
again, this time as packages and with KDOS's own compiler.

The phase exists for two reasons:

- **Ownership.** `10_bootstrap` installed its programs without the package manager, so nothing
  records who owns their files. When `kpkg` installs a package over a path that no package claims,
  it adopts the path. Rebuilding these ports therefore turns the hand-installed C library,
  assembler, linker and compiler into packages with manifests. A manifest is the list of files a
  package owns.
- **Self-hosting.** The phase makes KDOS **self-hosting**: after it, the C library and the
  compiler are themselves compiled by a compiler running on KDOS, inside KDOS, and depend on
  nothing the container produced.

Its list names nine ports: `fortify-headers`, `tar`, `musl`, `zlib`, `binutils`, `diffutils`,
`m4`, `gawk` and `gcc`. With their dependencies (`xxhash` for binutils; GMP, MPFR and MPC for GCC;
readline and ncurses for gawk) the resolved order is 15 ports. Some of the nine are there for a
particular reason:

- `fortify-headers` comes first because every port from here on is compiled with
  `-D_FORTIFY_SOURCE=2` against its headers (see
  [Writing ports](writing-ports.md#the-release-flags)).
- `m4`, `gawk` and `diffutils` are tools the GMP and GCC builds run.
- `tar` is rebuilt for the same two reasons as the toolchain, and early, because kpkg unpacks
  every later source with it.

The native compiler's target is `x86_64-pc-linux-musl`, not `10_bootstrap`'s
`x86_64-kdos-linux-musl`. The bootstrap compiler's target-named trees (about 195 MB) are therefore
files no package replaces. The `gcc` package's install hook deletes them once the native compiler
is in place.

## The foundation and the compilers: `30_foundation` and `31_compilers`

These two phases install everything needed to rebuild KDOS from KDOS. They are split by one
question: does a port need one of the big compilers?

**`30_foundation`** names 138 ports and installs 127. The other 11 were installed by `20_selfhost`
and are named again so that a changed recipe is rebuilt here.

The list opens with a pinned run, a stretch of names whose order is fixed, so that each port is
current before anything in the phase uses it:

1. `fortify-headers`.
2. The 18 build tools recipes use without naming them in `depends`: `musl`, `gcc`, `binutils`,
   `make`, `file`, `muon`, `pkgconf`, the autotools, `m4`, `bison`, `flex`, `cmake`, `meson`,
   `ninja`, `python3` and `perl`.
3. `bash` and the GNU userland every `build.sh` runs in: `coreutils`, `grep`, `which` and
   `musl-utils`, which carries `getconf`, `getent` and `iconv`.
4. `tar`, `diffutils`, `gawk`, `ncurses`, `readline` and `zlib`. These are the rest of
   `20_selfhost`'s list and the libraries `gawk` links.

The other names sit under a heading for each shelf. Here the build gains:

- CMake, Meson and Ninja;
- Python, Perl and Lua;
- GNU `sed`, `findutils` and `patch` as packages;
- `curl`, `git` and OpenSSL;
- `sysvinit`, with `utmps` and `skalibs`, which `sysvinit`, `util-linux`, `shadow` and `coreutils`
  build against;
- `util-linux`, `eudev` and `shadow`;
- ccache, the compiler cache every later CMake build uses.

`bash`, which only `10_bootstrap` built, is built here as a package for the first time. The
package adopts the files that phase left.

**`31_compilers`** names 22 ports and installs all 22:

- LLVM, clang, lld, compiler-rt, libunwind and openmp, with the pinned 21 series some ports build
  against;
- Rust, cargo-c, bindgen and cbindgen;
- Go;
- GHC and cabal-install;
- Zig;
- Node.js;
- Ruby;
- pandoc and asciidoctor;
- `ccache-manual`, ccache's manual page, which needs asciidoctor.

Measured on one machine, these 22 take about 7.6 of the 8.7 hours the two phases spend. That is
why they are a phase of their own. In a run that writes snapshots, a failure among them restores
`30_foundation` and loses minutes, not the hour of foundation work before them.

**The compiler is named, not found.** The environment every chroot phase shares,
`script/env/chroot.env`, names the compiler outright (`CC=gcc`, `CXX=g++`). From `30_foundation`
onwards a build is told which compiler to use and never discovers one for itself. Once clang is
installed, some configure scripts would otherwise prefer it, and the toolchain would change
depending on which ports happened to be installed. `20_selfhost`'s own environment unsets the
setting, since that phase is building the compiler.

## The userland: `40_lang` to `44_apps`

The userland is the programs and libraries that run on top of the kernel. The bulk of the system
is five phases, with 2,209 ports between them. The phases are split by what each port's
dependencies reach. Every port's dependencies are in its own phase or an earlier one:

| Phase | Installs | Holds | Largest shelves |
|---|---|---|---|
| `40_lang` | 189 | Language modules and developer tools whose dependencies need nothing past the compilers: the `python3-*` and `perl-*` modules, build, documentation and debugging tools, version control | `python-libs`, `python-net`, `devtools`, `python` |
| `41_system` | 1,057 | Everything with no graphics and no toolkit among its dependencies: services, networking, storage, the command line, codecs, firmware, fonts, science and hardware libraries, and the two KDE build pieces with no toolkit below them | `image-libs`, `devlibs`, `network`, `formats`, `net-libs`, `embedded` |
| `42_graphics` | 194 | What reaches Wayland, the X11 libraries, Mesa, cairo, pango, GStreamer, FFmpeg or PipeWire but no toolkit: the graphics and media stacks, Xwayland | `x11`, `gpu`, `game-libs`, `graphics-libs`, `3d`, `wl` |
| `43_toolkits` | 345 | GTK, Qt 5 and 6, KDE Frameworks, wxWidgets, FLTK and WebKitGTK, the Plasma libraries KDE Gear applications link, the Gear libraries, KDE's data ports, and the services built on them | `kf6`, `qt6`, `qt-extra`, `kde`, `pim` |
| `44_apps` | 424 | The natively ported graphical applications, KDE Gear's among them on their subject shelves | `games-board`, `graphics`, `education`, `pim`, `emulators` |

**KDOS's own programs are built here too.** The environment of these phases adds `src/system` and
`src/art` to the repositories `kpkg` searches. KDOS's own tools, identity generators, icon marks,
wallpapers, sounds, splash, pack tools, box launcher and `kdos-bb` are therefore built here as
ordinary ports alongside upstream software. Each is in the phase its dependencies put it in:

- `kdos-tools` is in `42_graphics`, because two of its dependencies, `kbd` and `wl-clipboard`, are
  `42_graphics` ports.
- `kdos-sounds` is in `43_toolkits`, because it inherits Plasma's Ocean sound theme, whose ECM
  configure needs Qt's `qtpaths`. ECM is `extra-cmake-modules`, the CMake support files KDE
  software configures itself with.
- `kdos-appbox` is in `43_toolkits`, because it depends on `podman`.

The dependency graph also puts `podman`, `distrobox` and `qemu` in `43_toolkits`:

- `podman` and `distrobox` are there because GnuPG's passphrase prompt, which they reach through
  `gpgme`, builds against Qt.
- `qemu` is there because its display backend depends on GTK 3 (`gtk3`, `vte3`) directly.

**KDE arrives in three releases**, each built as one set: KDE Frameworks 6.32 on the `kf6` shelf,
the Plasma 6.8.4 modules, and KDE Gear 26.12.0. Preflight, the tree's own check script
(`testing/preflight.sh`), refuses a tree holding two releases of one of them, so a version bump
moves a whole family at once. The KDE ports fall into phases like this:

- The Frameworks and every library a Gear application links are `43_toolkits`.
- KDE's data ports (`kdeedu-data`, Plasma's sound themes and wallpapers) are `43_toolkits` as
  well, because their ECM configure needs Qt.
- The two KDE ports with no toolkit below them, `extra-cmake-modules` and `cxx-rust-cssparser`,
  are `41_system`.
- A Gear application nothing else depends on is `44_apps`. It sits on the shelf of its subject
  (`games-board`, `education`, `pim`), not on a KDE shelf.
- A Plasma module that is part of the session is `50_desktop`, below.

**The toolkits serve applications only.** A toolkit is a library that draws an application's
windows and controls. Each is built with its Wayland backend as the default and its X11 backend
compiled in for Xwayland. Wayland is the protocol the desktop's applications use to put their
windows on the screen. Xwayland is an X server that runs as a Wayland client, so that programs
written for X11, the older Linux display system, run on a Wayland desktop. KDOS's own desktop code
links only Qt 6, KDE Frameworks 6 and the Plasma libraries, and preflight refuses any other toolkit
in it.

A **box** is a rootless podman container that one application, or one working environment, runs
in. Boxes are how the catalogue's applications run without being ported. The box launcher,
`kdos-appbox`, starts and manages them.

**How the lists are kept.** Each of the five phases keeps its list as a directory, `packages.d/`,
with one file per shelf. `41_system/packages.d/network.txt`, for example, holds the `network`
shelf's ports that phase installs. A file named `src-system.txt` or `src-art.txt` holds KDOS's own
ports from that `src/` area.

The files are read in sorted order as one list. `kpkgdepends` installs a name written earlier
before one written later unless a dependency says otherwise, so where order matters it is written
down. `00-order.txt` sorts first and holds any run whose order a comment pins. Only `41_system`
has one, and it names no port.

Every file, with its ports, is in [The ports catalogue](../06-reference/ports-catalogue.md). A new
port is named in its shelf's file of the phase its subject and its dependencies place it in. The
rule is in [Package lists](build-system.md#package-lists).

Shelves are distinct from the `group =` key a recipe may carry. The upstream version checker reads
that key to offer related version bumps together. The key also places a KDE port in its release
family when its source is not on KDE's own release directories. See
[The group key](../03-architecture/packaging.md#the-group-key).

## The desktop: `50_desktop`

This phase builds the graphical desktop: the KDE Plasma session, the login screen, and KDOS's own
additions to them.

`50_desktop` names and installs 97 ports. Its environment adds `src/desktop` and `src/daemons` to
the repositories, because that is where KDOS's Plasma code and its root daemons live. A daemon is
a program that runs in the background, and a root daemon runs as the administrator. KDOS's Plasma
code links `libplasma`, KWin and `libdiscover`, which this phase installs, so no earlier phase can
build it. The list holds:

- **The Plasma session**: KWin with Xwayland for X11 clients, `plasma-workspace` (plasmashell,
  KRunner, the notification server, the session start), `plasma-desktop`, System Settings, the
  screen locker, PowerDevil, the network, audio and Bluetooth applets, Discover, Welcome Center,
  Spectacle, System Monitor, the KDE portal and the rest of Plasma's session modules.
- **The login**: SDDM, the program that shows the login screen, with its settings page and
  `kwallet-pam`, which opens the wallet with the password typed at login.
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
out of every application phase. A Gear application that talks to a session daemon finds it at run
time.

Each Plasma module drops the systemd user units upstream installs, because the package lint
refuses them. The module starts through its XDG autostart entry instead, a file that tells the
session to run a program at login.

A **pack** is one application, runtime or base as a single signed file: an image in
[EROFS](../06-reference/glossary.md#erofs), a compressed read-only filesystem, with its metadata
appended. Packs are how a set of applications exported on one machine is
imported on another, and `kdos-packd` installs and mounts them.

The desktop is its own phase for two reasons:

- The libraries below it are useful without a session.
- Keeping it separate gives the userland a snapshot, `44_apps`, that holds none of the desktop.
  Resuming from that snapshot re-runs the desktop's list, the kernel phase and the image, and
  nothing below them.

A change to one desktop component is cheaper still as a build plan on the current tree. The
session and KDOS's part in it are described in
[The session](../03-architecture/session.md) and [The programs](../04-programs/README.md).

## The kernel: `60_kernel`

The kernel is the program that runs the hardware and every other program on the machine.
`60_kernel` builds it. The phase names two ports, `dwarves` and `linux` (Linux 7.3.9), and is the
last port phase before the image.

The kernel's recipe depends on `bc`, `bison`, `flex`, `perl`, `openssl`, `elfutils`, `zstd`,
`kmod`, `dwarves`, `rust`, `bindgen`, `clang` and `cpio`. All of them except `dwarves` are
installed by this point, so the phase builds `dwarves` and then the kernel. `dwarves` is the
`pahole` tool that generates BTF, the kernel's compact description of its own types, which the
kernel configuration enables.

The kernel lands in `/boot/vmlinuz-kdos` with its modules under `/lib/modules`, which the
merged-`/usr` link makes `/usr/lib/modules`. A module is a part of the kernel, such as a device
driver, kept in its own file and loaded when it is needed.

### The kernel configuration

The kernel is configured by named options, called symbols, that say which drivers and features
are built. This section says where KDOS keeps its choices and how the build makes sure the kernel
it produces matches them.

The whole configuration is one file, `kdos.config` in the `linux` port. It is in the minimal form
`make savedefconfig` writes: every symbol whose value differs from the kernel's default, and
nothing else. `build.sh` copies it to `.config` and runs `make olddefconfig`, which fills in every
other symbol from its default. Nothing else in the recipe sets a symbol, except the module-signing
key's path (below).

Three checks stop the build if the kernel would differ from the one the file describes:

| Check | Fails on |
|---|---|
| `KCONFIG_WERROR=1 KCONFIG_WARN_UNKNOWN_SYMBOLS=1` on `olddefconfig` | A value the symbol cannot take (`=m` on a `bool`), a symbol this kernel does not have, or a selected symbol whose dependencies are not met |
| Every `CONFIG_…=` and `# CONFIG_… is not set` line of `kdos.config` must appear unchanged in the resolved `.config` | A setting `olddefconfig` silently changed: a `=y` whose dependency is a module lands as `=m`, and a symbol whose dependency is off disappears |
| `CONFIG_RUST`, `CONFIG_DRM_PANIC_SCREEN_QR_CODE`, `CONFIG_DEBUG_INFO_BTF`, `CONFIG_DEBUG_INFO_BTF_MODULES`, `CONFIG_SQUASHFS_ZSTD` and `CONFIG_SQUASHFS_XZ` must be `=y` | A missing toolchain. `olddefconfig` drops an option whose compiler or tool is absent without a word, and everything depending on it with it: `CONFIG_RUST` (the QR-code panic screen, the Rust binder) needs `rustc`, `bindgen`, `libclang` and the `rust` port's `rust-src` library sources, and BTF (`bpftrace`, `sched_ext`, CO-RE BPF programs) needs `pahole` |

**Settings that equal the default.** `savedefconfig` leaves out a value equal to its default. A
setting that must not change when a later kernel changes its default is therefore written into
`kdos.config` explicitly, even though it equals the default.

Of the six hardening settings in
[The security model](../03-architecture/security-model.md#the-kernel), four equal the kernel's
default and are such lines: `CONFIG_X86_X32_ABI`, `CONFIG_UEVENT_HELPER` and `CONFIG_PM_AUTOSLEEP`
off, and `CONFIG_PROC_MEM_FORCE_PTRACE` on. Regenerating the file with `savedefconfig` drops those
four, and they have to be put back. The other two, `CONFIG_LDISC_AUTOLOAD` off and
`CONFIG_BUG_ON_DATA_CORRUPTION` on, differ from the default and stay.

**Changing the configuration.** Configure a kernel tree from the file, change it, and write the
file back. The first line loads `kdos.config` and fills in the defaults. The second opens the
kernel's menu for changing options. The third writes the minimal form and copies it over
`kdos.config`:

```sh
cp ports/core/boot/linux/kdos.config .config && make olddefconfig
make menuconfig                         # or scripts/config --enable … && make olddefconfig
make savedefconfig && cp defconfig ports/core/boot/linux/kdos.config
```

After that, put the banner header and the explicit default-valued lines back.

Run the commands inside the chroot (`script/chroot/exec.sh`) or anywhere with the same `rustc`,
`clang` and `pahole`. On a host without them, `olddefconfig` drops `CONFIG_RUST` and BTF, and
`savedefconfig` writes a file without them.

**The book's tables follow the file.** *KDOS from Scratch* tables the options the rest of the
system relies on, each with the value `kdos.config` gives it, in
[Configuring the kernel](../../kfs/14-kernel/configuring.md).
`python3 testing/kfscheck.py --only kernel` fails when the file and a row of those tables disagree,
so a change to an option listed there changes its row too.

The rest of `build.sh` holds four constraints:

- **The panic-screen logo is copied in before anything reads the configuration.** `drm_panic`,
  which draws the screen shown when the kernel crashes, falls back to a hard-coded ASCII Tux
  unless `CONFIG_LOGO` is set. `kdos.config` therefore sets it and points
  `CONFIG_LOGO_LINUX_MONO_FILE` at `drivers/video/logo/kdos-logo-mono.pbm`. The `.pbm` is a
  committed file; `genlogo-mono.py` beside the recipe regenerates it on a host.
- **Host programs are compiled with `__attribute_const__` and `__always_inline` defined.** Tools
  the build runs on the build machine (`insn_sanity` and others) include the kernel's own
  `swab.h`. That header expects glibc's `sys/cdefs.h` to define both names, and musl's does not.
  Without the `HOSTCFLAGS` that define them, those tools do not compile.
- **Modules are installed with `INSTALL_MOD_STRIP=1`**, which is `--strip-debug`. BTF needs
  `CONFIG_DEBUG_INFO=y`, which would otherwise leave full DWARF, the detailed debugging data a
  compiler writes, in every module. The `.BTF` section is not a debug section and survives.
  kbuild, the kernel's build system, signs each module after stripping it.
- **The build is pinned and the signing key persists.** `KBUILD_BUILD_TIMESTAMP`, `_USER`,
  `_HOST` and `_VERSION` are exported before the first `make`, so the kernel records fixed values
  for them. Inside the KDOS build (where `/kdos/build` exists) `build.sh` also points
  `CONFIG_MODULE_SIG_KEY` at `build/keys/linux-module-signing.pem`, writing that key first if it
  is missing. Why both, and what is still not reproducible, are in
  [Reproducible packages](../03-architecture/packaging.md#reproducible-packages) and
  [Module signing](../03-architecture/security-model.md#module-signing).

## Packaging: `70_image`

This last phase turns the built tree into the file you write to a USB stick and boot.

At this point `build/fs` holds every package the build made. `70_image` turns it into a bootable
medium that carries the [base](../03-architecture/packaging.md#the-base-image): the closure of
`ports/base`, which is the ports that file names plus everything they depend on. Every other
package is left to the [binhost](../06-reference/glossary.md#binhost), a directory of prebuilt
packages that a machine installs from.

The phase has twenty-two scripts. They run inside the chroot in the order their numbers give. From
`017_stage.sh` on, the chroot is the image stage, an overlay over `build/fs` (below):

| Step | Does |
|---|---|
| `010_binhost.sh` | With `KDOS_MAKE_BINHOST=1`, copies the packages this build made into a signed binhost under `build/binhost/`, every name flat, with its AppStream catalogue and its signed release index `kdos-update.idx`, and fails when a port of the tree has no current package there or one other than the build installed; otherwise does nothing |
| `015_pkgstore.sh` | With the package store on, evicts `build/pkgstore` down to `KDOS_PKG_STORE_MAX`, least recently used first; otherwise does nothing |
| `017_stage.sh` | Trims the image stage to the base: `kpkg remove`s every installed package outside the closure of `ports/base` (`script/lib/imageset.py`), refusing to run unless `/` is the stage's overlay; records the build's compilers and flags in `/etc/kdos/chroot.env` (with the autoconf site file and build wrappers under `/usr/share/kdos/build`), so `kdos update` on an installed machine builds and matches prebuilt packages as the binhost did; strips every package's development and documentation facets with `kpkg facets --strip` and sets `FACETS=run` in `/etc/kpkg.conf`; then writes `build/image-stage.ok`. Under `KDOS_IMAGE=full` it records the environment and does nothing else |
| `018_accounts.sh` | Gives every account the uid and gid `ports/accounts` fixes for it, and re-owns every file of the stage whose owner moved (`script/lib/accounts.py`), so an account has the same number in every release and an A/B update, which keeps the machine's numbers, leaves each file to the account the image gave it to. Writes the image's account list, `/usr/share/kdos/accounts-pristine/image`, by which a later update tells an account the machine removed (see [Account lists](../03-architecture/packaging.md#account-lists)). See [Account numbers](build-system.md#account-numbers) |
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
| `087_gates.sh` | Checks the finished tree: reports the files no package owns (`testing/unowned.py`) and stops the build on one under `/usr/share/locale`, `man`, `doc` or `info`, and on an undeclared library owner, an interpreter that does not resolve or OpenSSL 3 and 4 in one process (`testing/linkcheck.py`), or on a dangling link, a dead `Exec=`, a missing icon or udev program (`testing/entrycheck.py`), or on an account or group no file of `fs/` and no port hook records, a system account with a login shell or an unlocked password (`testing/accountcheck.py`), or on a network driver whose firmware a port ships and the image lacks (`testing/firmwarecheck.py`), or, on the base image, on a kept package whose recorded [run-time needs](../03-architecture/packaging.md#run-time-needs), a QML or Python import among them, only a dropped package provides (`script/lib/imageset.py --verify`) |
| `088_ledger.sh` | Writes the image ledger, `build/image-ledger`: every package the finished tree holds, largest first, with its bytes and the dependency path from a `ports/base` seed that put it there (`script/lib/imageset.py --ledger`), and prints its top twenty and total |
| `090_initramfs.sh` | Builds the initramfs, `build/initramfs.cpio.gz` |
| `100_packs.sh` | Creates the pack store's directories; with `KDOS_PACK_KDOS=1`, also packs the system as the base pack `kdos` |
| `105_ports.sh` | Stages the recipe-only ports tree for `/ports` in `build/image-ports` with its `TREE` stamp (which names the release on a clean checkout of a tagged commit) and the release notes `RELEASE`, puts the release key's public half in `/etc/kdos/keys/tree` and the binhost and release keys in `/etc/kdos/keys`, and writes the source offer `/usr/share/kdos/SOURCES` |
| `108_etc_pristine.sh` | Writes the image's own `/etc` release list, `/usr/share/kdos/etc-pristine/image`: every regular file under `/etc` with its SHA-256, less the account files, `fstab` and the files an update never carries. An update reads it to tell a default nobody edited from an edited file (see [Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc)) |
| `110_iso.sh` | Assembles the ISO tree; on a release build records `build/release/<tag>/image`'s signed manifest as the root's `/var/lib/kdos/image/MANIFEST` (`script/lib/imagerecord.sh`); appends the staged ports tree to `system.sfs`, writes `build/iso-build/kdos.iso` (`kdos-sources.iso` with `KDOS_ISO_SOURCES=1`), and fails a base ISO larger than 2,040 MiB (`KDOS_ISO_MAX`), printing the ledger's top twenty, unless `KDOS_ISO_GATE=0` |
| `112_offline.sh` | With `KDOS_ISO_OFFLINE=1`, writes the [offline media](../03-architecture/packaging.md#the-offline-media) from the finished `kdos.iso` and `build/binhost`: `build/iso-build/kdos-full.iso` and `build/iso-build/volumes/`. It stops when the two are not one build; otherwise does nothing |
| `115_sdk.sh` | With `KDOS_SDK_IMAGE=1`, writes the KDOS SDK container image, `build/sdk/kdos-sdk-<tag>.tar.xz` and its `.sha256`: the closure of `ports/sdk`, the build's own tools and the vendoring toolchains, read from `build/fs` and written byte for byte the same by `script/lib/ociimage.py` (see [The SDK image](build-system.md#the-sdk-image)); otherwise does nothing |

**Why the steps run in this order.** The order carries dependencies:

- The binhost and the package store run on `build/fs` before the stage exists, so the binhost
  holds every package.
- The binhost is written before the cleanup empties the package cache.
- The accounts are renumbered before the theme, the homes and the initramfs read or copy
  `/etc/passwd`.
- The launchers and theme are written into `/etc/skel` before `070_user.sh` copies it into homes.
- The orphan sweep runs before the indexes are built, so a removed package's rules, manual pages,
  fonts and applications are not indexed.
- `087_gates.sh` runs after the trim, the sweep and every index, so it checks what the image
  carries.
- `108_etc_pristine.sh` runs after `105_ports.sh`, the last step that writes `/etc`, so its
  list holds the bytes the image ships.

The linkcheck and entrycheck in `087_gates.sh` are the proof that the base is whole. A program
names the libraries it needs in `DT_NEEDED` entries, and a script names its interpreter on its
first line, after `#!`. A `DT_NEEDED` or a `#!` that resolves to a package the trim removed fails
the image. The files later steps write (the initramfs and its module list, the source offer) are
generated ones the unowned report subtracts.

`087_gates.sh` runs every check before it decides, so one failed build prints every finding.
Re-running `70_image` alone is enough once the recipes are fixed.

**The image stage.** The image must hold only the base, but `build/fs` must keep every package.
The stage lets both be true. Under `KDOS_IMAGE=base`, the default, `script/chroot/exec.sh` roots
every `70_image` step from `017_stage.sh` on in an
[overlay](../06-reference/glossary.md#overlay), a filesystem that shows a writable layer over a
read-only one as a single tree:

- `build/fs` is the lower layer, read and never written.
- `build/image-upper` is the upper layer that receives every change.
- `build/image-root` is the merged view. The step is chrooted in it, and `110_iso.sh` squashes
  it, which means compressing it into one read-only image file.

`017_stage.sh` starts from an empty upper layer. A later step run when `build/image-stage.ok` is
absent is refused, since it would squash a tree nobody trimmed. `build/fs` keeps every package, so
the next build continues from it and the binhost is made from it.

`make build KDOS_IMAGE=full` runs every step on `build/fs` itself, and the ISO carries every
package. The mechanics are in [The image stage](build-system.md#the-image-stage).

**The font cache.** Fontconfig, the library programs find fonts through, keeps a cache of each
font directory. `085_fontcache.sh` writes that cache into the image in three moves:

1. It sets the modification time of every directory under `/usr/share/fonts` to
   `SOURCE_DATE_EPOCH`, the timestamp the build pins for every package.
2. It runs `fc-cache -sf`.
3. It fails unless a cache file was written and a second `fc-cache -sv` finds every directory's
   cache valid.

Setting the time, the clamp, is what makes the cache usable. Under `SOURCE_DATE_EPOCH` fontconfig
stores the epoch as each directory's time. A directory whose real time differs makes its cache
stale. fc-cache then deletes the cache, and every user's first fontconfig program scans every face
again, on the live medium at every boot. The image stamps every inode with the epoch, so the clamp
is also what the medium shows.

**The recipe tree and the source offer.** Every image carries the ports tree at `/ports`, recipes
only, so a shipped machine can update by building from source. `105_ports.sh` stages it. The
staged tree holds:

- every file in each port directory except the sources its recipe hashes (`sha256 =`) and any
  archive;
- `ports/shelves` and `ports/sources.idx`;
- `ports/groups` (the native groups);
- `ports/RELEASE` (the release notes `kdos update notes` and What's New show; the step stops when
  it is missing or over 16 KiB);
- `ports/buildonly` (the build-only ports `kdos update` keeps out of a prebuilt plan);
- `ports/buildheaders` (the build-only ports it installs prebuilt anyway, because installed
  packages' headers include them);
- `ports/accounts` (every account a port makes, which the installer refuses as a user name);
- `src/` at `/ports/src` for the programs of our own, whose sources no archive holds;
- `docs/kdos`, `docs/screenshots` and `docs/kfs` under `/ports/docs`, and `script/book` at
  `/ports/script/book`;
- `fs/` at `/ports/fs`.

Those last two are the sources of `kdos-doc`, `kdos-kfs` and `kdos-base-files`, which reach them through links in their
port directories. A link left dangling would drop out of the port's recipe hash, and the machine
would take the installed book for stale. `kdos-kfs` still builds only in a checkout, because its
renderer reads `ports/core` and `script/phases`, and `/ports` has neither.

The tree is about 100 MB unsquashed; the fetched sources it leaves out are about 43 GB.
`/etc/kpkg.conf`'s default `PORT_REPO` names `/ports/core` and the four areas of `/ports/src` that
hold ports.

The step also stamps the tree, so that a machine can tell which tree it has:

- `/ports/TREE` names the commit and its time (`kdos-tree 1`, then `commit` and `time` lines).
  That is how `kdos update fetch` tells a newer published tree from an older one.
- An image built from a clean checkout of a tagged commit also names its release there,
  `version <tag>`. That is how a machine finds that release's binhost with no `update.conf`. The
  log says `/ports/TREE names release <tag>`, and any other build says why it names none.
- The tag comes from `make build` (`KDOS_GIT_TAG`, the one release tag, `v<digit>…`, on `HEAD`).
  `ports/publish --release` refuses an ISO whose tree names no release, another release or
  another commit, or that carries no `/ports/RELEASE`.
- `build/keys/kdos-release.pub`, when it exists, goes into `/etc/kdos/keys/tree` as the key such a
  tree must be signed with. Without it the image trusts no tree, and `kdos update fetch` there
  stops before downloading anything, recording `no-key`.

The same step writes `/usr/share/kdos/SOURCES`, the written source offer, which tells the owner
of a machine where the source of its software is. It names:

- the repository;
- the commit the image was built from (`-dirty` when the tree had unrecorded changes) and its
  date;
- each `sources-<N>` release of the archive that holds a source of an installed package, found
  through `sources.idx`.

A source the index lacks is warned about in the build log.

**The initramfs** is the small filesystem the kernel unpacks into memory at boot, whose only job is
to find and mount the real root. `090_initramfs.sh` builds it from the finished tree. It holds:

- GNU coreutils, grep and sed, and bash;
- util-linux's `switch_root`, `mount`, `losetup` and `blkid`;
- eudev;
- the tools for an encrypted, RAID or LVM root, and `e2fsck`;
- the boot splash;
- `kdos-bootctl` for
  [A/B slot selection](../03-architecture/boot-and-init.md#ab-slot-selection) (choosing which of
  two installed copies of the system to boot);
- the kernel modules the early boot needs;
- the `init` script itself.

The script copies each program with every library it links, and refuses to finish if any program
names a library the initramfs lacks. CPU microcode goes in an uncompressed archive in front of the
compressed one, where the kernel looks for it. What the initramfs does at boot is in
[The initramfs](../03-architecture/boot-and-init.md#the-initramfs).

**The ISO** is assembled by `110_iso.sh` in `build/iso_root`:

1. **The kernel and initramfs** are copied to `boot/`, outside the EFI system partition (the
   small partition UEFI firmware starts a bootloader from), because the bootloader reads the ISO
   filesystem directly.

   On a release build the release's signed slot image manifest,
   `build/release/<tag>/image/kdos-image.manifest` with its signature, becomes the root's image
   record, `/var/lib/kdos/image/MANIFEST`. A machine installed from the ISO can then take the next
   release's delta. With no image of the tag yet the ISO has none, and
   [Cutting a release](developing.md#cutting-a-release) runs the step again after
   `make release-image`.
2. **The image root** is compressed into `system.sfs` with `mksquashfs`. The image root is the
   stage, or under `KDOS_IMAGE=full` `build/fs`. The compression is zstd at level 19 by default
   (`KDOS_ISO_COMP` picks another; see [The codec](build-system.md#the-codec)), in 1 MiB blocks
   (`KDOS_ISO_BLOCK`). The step leaves out the pseudo-filesystems, caches, logs, the build's
   `HOME` and the repository bind mounts, and recreates their mount points as empty directories.
   The recipe tree `105_ports.sh` staged is then appended as `/ports`, and the script checks that
   it landed there.

   The block size cuts both ways. 1 MiB blocks make the base 7 % smaller than 128 KiB blocks
   (about 225 MB with zstd:19). They also make a cold random read slower, because reading one
   small file decompresses up to a whole MiB, which a USB stick delivers more slowly than a disk.
3. **The Limine bootloader** is copied in for both BIOS and UEFI. Its `limine.conf` offers four
   live entries (normal, one with the screen reader on, a clean session that ignores the
   persistence store, and verbose), plus memtest86+ on UEFI when it is present. The menu is drawn
   in the default accent with the KDOS artwork and console font.
4. **The image file** is written by `xorriso` as a hybrid image that boots from optical media and
   from a USB stick, and `limine bios-install` adds the BIOS boot code.
5. **The result is checked**: an EFI system partition is present, the MBR (the first sector of
   the image, which a BIOS reads to start booting) carries its boot signature, and its boot code
   area is not empty. Any failure fails the build.

**What the medium carries.** The medium carries the base:

- Plasma.
- The applications every desk pins: Konsole, Dolphin, Kate, Okular, Gwenview, Ark, Spectacle,
  KCalc, Elisa, KDE Connect, Partition Manager and Yakuake. A
  [desk](../06-reference/glossary.md#desk) is one of the panel layouts KDOS offers.
- The everyday programs beside them: Haruna, KolourPaint, Skanpage, Filelight, KFind, KCharSelect,
  KClock and KWalletManager.
- Firefox ESR.

Each of those applications and programs is named one by one in `ports/base`.

It carries no compiler, and none of the other native applications. A machine installs those from
its release's binhost one by one or as groups (see
[Installing more software](../03-architecture/packaging.md#installing-more-software)).

It carries no boxed application either. podman builds each catalogue application on the machine
that wants it, and a set exported elsewhere can be imported as packs; see
[Two lanes, one box](../03-architecture/packs-and-boxes.md#two-lanes-one-box).

Two opt-in switches change what the medium carries: `KDOS_ISO_SOURCES=1` (the tree's sources under
`/sources`) and `KDOS_PACK_KDOS=1` (the base pack). A third, `KDOS_ISO_OFFLINE=1`, leaves the live
ISO as it is and writes a second one, and volumes for a stick, with every package. See
[The first build](developing.md#the-first-build). How the medium boots is in
[Boot and init](../03-architecture/boot-and-init.md).

**What the medium needs.** These figures were measured on a full build tree:

- The base is 906 of the 2,446 packages a full build installs, and 4,360 MiB of their 47,214 MiB
  of files, by the image ledger.
- The base ISO measures about 1,700 MiB (1,698 MiB measured), about 340 MiB under the 2,040 MiB
  gate, with the 13 MB of noto-fonts-extra that `ports/base` also names.
- An image built with `KDOS_IMAGE=full` carries every package and its ISO is 20.4 GB.

The full image sets four requirements:

- a USB stick of 32 GB or more;
- a Blu-ray disc for optical boot, since the image does not fit a DVD;
- a disk larger than the install, because `kinstall` refuses one smaller than the install size
  plus 768 MiB plus 2 GiB;
- a release published in several parts, because GitHub holds no asset of 2 GiB or more.

They are stated wherever a reader meets them:
[Getting started](../02-user-guide/getting-started.md#what-you-need),
[Installation](../02-user-guide/installation.md), [kinstall](../04-programs/kinstall.md) and the
release notes `ports/publish --release` writes.

`make run` gives its virtual machine a sparse 192 GB disk, large enough for the install's two A/B
slots.

### The security pass before an image

Some components ship security fixes faster than one build cycle. A browser can fall two security
releases behind within one cycle.

Before `70_image` of every release build, read the security advisories of those components and
bump whatever is behind, which means raising the port's version to the fixed release. The sources:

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

A bump made by the pass is an ordinary recipe change. It is fetched, published and rebuilt like
any other (see [Writing ports](writing-ports.md)). The image is built only once every row is
current.

## Rebuilding a small part

A full build runs every phase, but a change rarely needs one. This section shows how to rebuild
only what you changed. Two mechanisms make a narrow rebuild safe.

**Re-running is cheap by construction.** The `00_cross` scripts and every `10_bootstrap` script
but `000_file_system.sh` exit at once when their markers are current. kdosbuild runs no step for a
port whose recipe hash matches what is installed. Running a package phase again lists its whole
order, but enters the chroot only for what changed.

**The build plan.** A build plan is a set of flags that tell kdosbuild which phases, which scripts
and which ports to run on the tree already in `build/`, without restoring anything. After changing
`pv`'s recipe, for example, this command rebuilds `pv` and writes a new ISO:

```sh
make build BUILD_ARGS="--phases 41_system,70_image --rebuild pv"
```

kdosbuild runs `41_system` and `70_image` only:

1. `41_system` resolves its order as always.
2. Every other port in the order is installed and current, so kdosbuild marks it `installed` and
   runs no step for it.
3. `pv` is forced with `kpkg install -f` and rebuilt. Its dependencies are not forced.
4. `70_image` then produces a new ISO from the updated tree.

A plan that narrows the build writes no snapshots unless `--snapshot` is given. A snapshot of a
partly re-run tree would be filed under a phase whose contents it does not match.

The recipe for each kind of change (a file under `fs/`, a port, a desktop component, a library) is
the table in [Rebuilding one thing](developing.md#rebuilding-one-thing). The rules of a plan are
in [Build plans](build-system.md#build-plans).

**The fast loop.** For a desktop component (a System Settings page, a widget, a KWin effect or
KWin itself) there is a faster loop still, `testing/quick.sh`. It builds the port, patches its
files into an already booted ISO without repacking the medium, and restarts what reads them. See
[The fast loop](testing.md#the-fast-loop).

## What a build costs

This table gathers what a build costs in disk space and time, so you can plan for it. The figures
come from the chapters that measure them:

| Cost | Figure | Source |
|---|---|---|
| Upstream sources, fetched once | About 42.7 GB (39.7 GiB), each file held once in `ports/.srccache` | [Developing](developing.md#what-a-development-machine-needs) |
| A build from nothing | More than a day; not measured with the KDE set | [Building from scratch](developing.md#building-from-scratch) |
| A complete set of phase snapshots | Not yet measured for the eleven phases that take one. On a synthetic ten-phase tree of about 4.4 GB, layers took 1.86 GB against 7.99 GB for full snapshots, 23% | [Snapshots](build-system.md#layers-and-full-snapshots), [Developing](developing.md#what-a-development-machine-needs) |
| One program rebuilt, with packaging | Not yet measured with the zstd image; most of it is writing the ISO, and `KDOS_ISO_COMP=zstd:3` shortens that part | [The fast loop](testing.md#the-fast-loop) |
| One desktop component rebuilt without packaging, patched into a booted ISO | A few minutes: the port's own build, one boot to the Plasma session, and the restart of what reads it | [The fast loop](testing.md#the-fast-loop) |

Snapshots are written only when a run asks for them, with `--snapshot` or the startup picker's
`S`.

A build from scratch also needs the progress markers emptied first. `--fresh` runs every phase on
the tree already in `build/`, and does not start from nothing. See
[Building from scratch](developing.md#building-from-scratch).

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
