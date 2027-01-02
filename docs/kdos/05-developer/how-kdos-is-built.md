# How KDOS is built

This chapter follows one build from `git clone` to a bootable `build/iso-build/kdos.iso`. It says
what happens, in what order, and why each stage exists. To build now and read later:

```sh
git clone https://github.com/kunaldawn/kdos && cd kdos
make fetch       # every upstream source; uses the network
make build       # the whole system, in a container
make run         # boot the result in a virtual machine
```

On a `release/*` branch or a release tag, type `make build KDOS_MAKE_BINHOST=1`. A release build
keeps its packages, and `make build` refuses to start without it. The disk space and time to allow
are under [What a build costs](#what-a-build-costs).

The commands and the quick ways to rebuild one thing are in [Developing](developing.md). The
orchestrator's flags are in [The build system](build-system.md), and the recipe format is in
[Writing ports](writing-ports.md). [KDOS from Scratch](../../kfs/README.md) covers the same build
package by package.

## The whole journey

A KDOS build compiles the system from upstream source, the C compiler and the kernel included. It
works in four moves:

1. Start from a small container image that holds a C compiler.
2. Use that compiler to make a compiler for KDOS.
3. Use the KDOS compiler to make a minimal KDOS.
4. Move inside that minimal KDOS, and build the rest with KDOS's own tools.

A few things are not compiled from source: the earlier compilers that Rust, Go, GHC and Zig need to
build themselves, device firmware, and CPU microcode. The full list is in [Why KDOS](../01-philosophy/why-kdos.md#what-is-not-built-from-source).

```text
 your machine                       the build container (--network none)
 ────────────                       ────────────────────────────────────
 git clone
 make fetch ──► ports/core/<shelf>/<port>/   every upstream source, verified by hash
 make build ──► kdosbuild
                  ├─ 00_cross       container  cross binutils and gcc  → build/cross
                  ├─ 10_bootstrap   container  a minimal KDOS          → build/fs
                  │  ── from here on, every step runs chrooted in build/fs ──
                  ├─ 20_selfhost    chroot     the toolchain rebuilt as packages
                  ├─ 30_foundation  chroot     build systems, interpreters, base libraries
                  ├─ 31_compilers   chroot     LLVM, Rust, Go, GHC, Zig, Node.js, Ruby
                  ├─ 40_lang        chroot     language modules and developer tools
                  ├─ 41_system      chroot     services, networking, storage, the command line
                  ├─ 42_graphics    chroot     Wayland, X11 libraries, Mesa, media frameworks
                  ├─ 43_toolkits    chroot     GTK, Qt, KDE Frameworks, Plasma libraries
                  ├─ 44_apps        chroot     graphical applications, KDE Gear
                  ├─ 50_desktop     chroot     KDE Plasma, SDDM, KDOS's desktop code, daemons
                  ├─ 60_kernel      chroot     the kernel
                  └─ 70_image       chroot     binhost, initramfs, ISO
                                               → build/iso-build/kdos.iso
```

The words this chapter uses most:

- A [port](../06-reference/glossary.md#port) is the recipe for one piece of software: a `kpkgbuild`
  file of metadata, and a `build.sh` script.
- A [shelf](../06-reference/glossary.md#shelf) is the subject directory a port is filed in, such as
  `network` or `fonts`.
- A package is what building a port produces. `kpkg` installs it.
- A [phase](../06-reference/glossary.md#phase) is one stage of the build, a numbered directory under
  `script/phases/`. You can name one as `41_system` or as `system`.
- A [snapshot](../06-reference/glossary.md#snapshot) is an archive of the build tree after a phase,
  from which a later build can resume.

## What your machine needs, and why everything runs in a container

Your machine needs a container engine (Docker or Podman), `curl`, `sha256sum`, `xz`, and disk space.
It needs no compiler for the build. The full list is in [What a development machine needs](developing.md#what-a-development-machine-needs).

The container gives every build the same starting point, whatever distribution you run.
`KDOS_BUILDER` chooses its image:

- **`kdos`**, the default, is the KDOS SDK: the build tools of an earlier KDOS release.
  `ports/sdk.idx` pins it by size and SHA-256, and the first `make build` downloads it. The pin is
  what you trust, and a download that does not match is deleted.
- **`alpine`** is built from the repository's `Dockerfile`. It trusts no KDOS binary, so it is the
  bootstrap from nothing. It is also a check, because the packages should come out the same in
  either image.

The engine runs the build with these settings:

| Setting | Why |
|---|---|
| `--network none` | A port that tries to download something during its build fails at once |
| `--pull=never` | A missing image is an error, and never a download of the same name from a public registry |
| `--privileged` | The later phases mount filesystems and `chroot` |
| `--cpu-shares=256` | The build gives way to other programs when the machine is busy. `KDOS_CPU_SHARES` changes it |
| `--cpus=N` | Only with `KDOS_JOBS=N`, to hold the build to that many threads |
| The repository read-only, `build/` writable | A build cannot change its own sources |

A rootless engine can apply the two CPU settings only when the `cpu` cgroup controller is delegated
to you. Otherwise the build leaves them out.

## Fetching: the only step that uses the network

```sh
make fetch           # download what is missing, and check it
make fetch-check     # offline: what is missing or damaged
```

A clone holds recipes, patches and KDOS's own code. The upstream archives come from `make fetch`. A
tree fetched once builds offline for as long as its recipes stay the same. The exception is the
builder image, which the first `make build` downloads.

### Where each file comes from

A recipe names each file by its SHA-256, on a `sha256 =` line. Any copy with that hash is the right
file. `ports/fetch` tries these places in order, and stops at the first copy that matches:

1. The port's own directory.
2. The local cache, `ports/.srccache`. It holds each file once, and the port directories hold hard
   links into it.
3. The KDOS source archive, which is the numbered `sources-<N>` releases on GitHub.
   `ports/sources.idx` says where each file is.
4. Upstream, at the recipe's `source =` address.
5. For a vendor bundle only, making it again.

The archive comes before upstream because upstream files move and disappear. It also keeps the files
that older recipes named, so an old checkout can still be built.

### Vendor bundles

Rust, Go, Python, Haskell and Node software usually downloads its dependencies while it builds. Here
it cannot, so those dependencies are collected in advance into a **vendor bundle**,
`<name>-vendor-<version>.tar.xz`, with a hash of its own. About 180 ports carry one. See
[Vendoring](writing-ports.md#vendoring).

### Publishing a new source

A recipe that names a file the archive does not hold builds only on your machine. `ports/publish`
uploads the file and records it in `ports/sources.idx`. Turn on the hook that refuses such a push,
once per clone:

```sh
git config core.hooksPath script/hooks
```

See [Publishing sources](writing-ports.md#publishing-sources).

## The orchestrator and snapshots

Inside the container, the program `kdosbuild` runs the phases in order. It draws the build screen
and writes each step's log under `build/logs/<phase>/`. `make build` compiles it first.

A phase holds either numbered scripts or a list of ports. For a list, kdosbuild works out the
install order of every port and its dependencies. It then runs `kpkg install <port>` for each, one
at a time.

From `30_foundation` on, a list must name every port its phase installs.
[Preflight](../06-reference/glossary.md#preflight) checks this, so a changed dependency cannot
quietly move a port to another phase. See [Every phase installs exactly its list](build-system.md#every-phase-installs-exactly-its-list).

To build several ports at once, use `make build BUILD_ARGS="--port-jobs N"`. Ports that do not
depend on each other then build side by side. See [Building a package phase by level](build-system.md#building-a-package-phase-by-level).

### When a build fails

Fix the recipe, and press `R` in the failure panel to run the phase again. See
[Retrying a failed phase](build-system.md#retrying-a-failed-phase).

To be able to go back further, ask for snapshots with `--snapshot`, or with `S` in the startup
picker. None are written otherwise. A later build can then start from the end of any phase up to
`50_desktop`. See [Snapshots](build-system.md#snapshots).

## The cross toolchain: `00_cross`

The container's compiler makes programs for the container, linked to the container's libraries. So
the first phase builds a **cross toolchain**: a compiler that runs in the container and makes
programs for KDOS. Its target is called `x86_64-kdos-linux-musl`, and it is installed in
`build/cross`.

| Step | Builds |
|---|---|
| `00_binutils.sh` | The assembler and linker |
| `01_gcc.sh` | GCC for C and C++, without a C library, threads or a C++ library |

This GCC is incomplete because there is no C library for it to use yet. It is enough to compile one.
It looks for headers and libraries only in `build/fs`, never in the container.

Each script leaves a marker under `build/mark/cross/` when it finishes, and does nothing when it
finds the marker.

## A minimal KDOS: `10_bootstrap`

This phase builds, in `build/fs`, the smallest system that can build the rest of itself. It still
runs in the container and uses the cross toolchain. `kpkg` is made near the end, so no package
manager installs any of this.

| Script | Builds or does |
|---|---|
| `000_file_system.sh` | The directories, the links from `/bin`, `/sbin` and `/lib` into `/usr`, and a copy of `fs/`, KDOS's own configuration |
| `010_linux_headers.sh` | The kernel headers that the C library is compiled against |
| `020_musl_libc.sh` | musl, the C library |
| `030_libstdc++.sh` | The C++ standard library |
| `040_ncurses.sh` | ncurses, for readline and bash |
| `050_xz.sh`, `060_gzip.sh`, `061_tar.sh` | The tools that unpack sources |
| `062_coreutils.sh` to `068_sed.sh` | GNU coreutils, diffutils, findutils, gawk, grep, patch and sed |
| `070_readline.sh`, `080_bash.sh` | bash, which runs every `build.sh` |
| `090_binutils.sh`, `100_gcc.sh` | A compiler that runs on KDOS and makes programs for KDOS |
| `110_make.sh` | GNU make |
| `120_kpkg.sh` | `kpkg`, the package manager |
| `130_kinstall.sh` | `kinstall`, the installer |

Afterwards `build/fs` is a small, complete Linux system. You could `chroot` into it and compile a
program.

Each script leaves a marker in `build/mark/bootstrap/`, with two exceptions. `000_file_system.sh`
copies `fs/` again on every run, by the rules in [Syncing `fs/`](build-system.md#syncing-fs).
`120_kpkg.sh` runs again whenever the package manager's source has changed.

## Entering the chroot

From `20_selfhost` on, every command runs inside `build/fs`. The compiler, the shell and the
libraries are then KDOS's own, and the container's are out of reach.

For each command, `script/chroot/exec.sh` mounts `/dev`, `/proc`, `/sys` and an empty `/tmp` and
`/run`. It makes the repository visible at `/kdos` and the ports at `/ports`, and enters the tree.
The mounts belong to that command alone and go when it ends.

The command starts with an empty environment. A variable you set outside reaches it only if
`exec.sh` names it. See [The chroot](build-system.md#the-chroot) and [`env -i` means every variable
must be named](build-system.md#env--i-means-every-variable-must-be-named).

### The compiler cache

Once `30_foundation` has installed ccache, every CMake port compiles through it, and a repeated
build of the same file is quick. Meson and autotools ports are not cached. The cache is
`build/ccache`, limited to 20 GB.

- `make build KDOS_CCACHE=0` turns it off.
- `make cleanbuild` keeps it, and `make clean` removes it.

A cached object is the same as the one the compiler would write. Three settings hold that, and
preflight checks them: no `base_dir`, a compiler check made from the toolchain's recipe hashes, and
no ccache directory on `PATH`.

### The package store

```sh
make build KDOS_PKG_STORE=1
```

This keeps every package the chroot phases build in `build/pkgstore`. A later build that reaches a
port with the same recipe, settings and dependencies installs the stored package, and prints
`Reusing <pkg> from the store`. The store is off by default.

`KDOS_PKG_STORE=check` builds the port all the same and logs any difference. Use that, or no store,
for a release. `make cleanbuild` keeps the store and `make clean` removes it. `KDOS_PKG_STORE_MAX`,
by default `60G`, limits its size. See [The package store](../03-architecture/packaging.md#the-package-store).

## What a port build is

From here on, everything is built the same way, by `kpkg install <port>` in the chroot. This section
follows `pv`, a small tool that shows the progress of data through a pipe.

Its directory is `ports/core/cli/pv/`. Without the banner, its `kpkgbuild` is:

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

Its `build.sh` is ordinary bash:

```sh
./configure --prefix=/usr --disable-static --with-ncurses --disable-nls
make
make DESTDIR=$PKG install
install -Dm644 docs/COPYING "$PKG/usr/share/licenses/$name/COPYING"
```

Installing `pv` takes six steps:

1. **Order.** kdosbuild reads the lists of `41_system` and puts `ncurses` before `pv`.
2. **Decide.** `kpkg` skips a port that is installed from this exact recipe. This is what makes
   running a phase again cheap.
3. **Verify.** `kpkg` checks `pv-1.12.7.tar.gz` against the `sha256 =` line, and stops if it
   differs.
4. **Build.** `kpkg` unpacks the source and runs `build.sh` in it, stopping at the first command
   that fails. The program is installed into `$PKG`, an empty directory. The log is
   `build/logs/41_system/<N>_pv.install.log`.
5. **Package.** `kpkg` packs `$PKG` into `pv-1.12.7-2.tar.xz`, with a fixed order, owner and time,
   so that the same recipe on the same tree gives the same bytes.
6. **Install.** `kpkg` refuses a file that another package owns, unless the recipe names that
   package in `replaces =`. It then puts the files in place and records them under
   `/var/lib/kpkg/db`.

The package file is then deleted, unless the build keeps a binhost (`KDOS_MAKE_BINHOST=1`) or the
package store is on.

**When a port is rebuilt.** `kpkg` records a hash of the recipe: `kpkgbuild`, `build.sh`, the
patches, and the other files beside them. Editing any of these rebuilds the port at the next build.
The port's `kfs.md` is not counted. For KDOS's own programs the hash also covers the program's
source and all of `src/libs`.

See [Deciding what to rebuild](../03-architecture/packaging.md#deciding-what-to-rebuild) and
[Who owns a file](../03-architecture/packaging.md#who-owns-a-file).

## The toolchain rebuilt as packages: `20_selfhost`

This phase builds the C library and the compiler again, for two reasons:

- **Ownership.** `10_bootstrap` installed its programs without `kpkg`, so nothing records whose
  files they are. A package takes over a file that no other package owns, so building these again
  turns them into packages.
- **Self-hosting.** Afterwards, the C library and the compiler have been compiled on KDOS, by KDOS's
  own compiler.

Its list is `fortify-headers`, `tar`, `musl`, `zlib`, `binutils`, `diffutils`, `m4`, `gawk` and
`gcc`. `fortify-headers` comes first, because every later port is compiled against it (see [The release flags](writing-ports.md#the-release-flags)).

The compiler's target is now `x86_64-pc-linux-musl`. The `gcc` package deletes what the bootstrap
compiler left under the older name.

## The foundation and the compilers: `30_foundation` and `31_compilers`

These phases install everything needed to rebuild KDOS from KDOS. They are separate because the big
compilers take most of the time, and a failure among them should not cost you the foundation.

**`30_foundation`** installs the build systems (CMake, Meson, Ninja, the autotools), Python, Perl
and Lua, the GNU tools as packages, OpenSSL, curl and git, and the base of the system: sysvinit,
util-linux, eudev and shadow. It also installs ccache.

Its list begins with names in a fixed order: the compiler, the build tools, bash, and the GNU tools
every `build.sh` runs. They come first so that each is current before anything uses it.

**`31_compilers`** installs LLVM and clang, Rust, Go, GHC, Zig, Node.js and Ruby. Pandoc and
asciidoctor are here too.

From here on, the environment names the compiler (`CC=gcc`, `CXX=g++`). Otherwise some ports would
choose clang as soon as it was installed.

## The userland: `40_lang` to `44_apps`

Most of the system is in these five phases. What a port needs decides its phase, and everything it
needs is in the same phase or an earlier one:

| Phase | Holds |
|---|---|
| `40_lang` | Language modules and developer tools that need only the compilers |
| `41_system` | What needs no graphics and no toolkit: services, networking, storage, the command line, codecs, firmware, fonts, science |
| `42_graphics` | What needs Wayland, the X11 libraries, Mesa, GStreamer, FFmpeg or PipeWire, but no toolkit |
| `43_toolkits` | GTK, Qt 5 and 6, KDE Frameworks, wxWidgets, FLTK, WebKitGTK, the Plasma and Gear libraries, and the services built on them |
| `44_apps` | The graphical applications, KDE Gear's among them |

A port is sometimes in a later phase than its subject suggests. `podman` is in `43_toolkits`, for
example, because GnuPG's password prompt, which it needs, is built with Qt.

KDOS's own tools, icons, wallpapers, sounds and box launcher are built here too, from `src/system`
and `src/art`.

KDE comes in three releases: Frameworks, Plasma and Gear. Each is built as one set, and preflight
refuses a tree that mixes two releases of one. To update one of them, update all its ports together.

The toolkits are for applications. Each is built with Wayland as its default, and with X11 support
for [Xwayland](../06-reference/glossary.md#xwayland). KDOS's own desktop code uses only Qt 6, KDE
Frameworks and the Plasma libraries.

**The lists.** Each of these phases keeps its list in `packages.d/`, with one file for each shelf,
such as `41_system/packages.d/network.txt`. Ports of KDOS's own are in `src-system.txt` and
`src-art.txt`. To add a port, name it in its shelf's file, in the phase that its dependencies put it
in. `python3 testing/phaseclosure.py` tells you when the phase is wrong. See [Package lists](build-system.md#package-lists).

## The desktop: `50_desktop`

This phase builds the graphical desktop:

- **The Plasma session**: KWin, the Plasma shell, System Settings, Discover, the screen locker, and
  the network, audio and Bluetooth applets.
- **The login**: SDDM, and the module that opens your wallet with the login password.
- **The input method**: fcitx5 and the on-screen keyboard.
- **KDOS's desktop code**, from `src/desktop`: the look, the settings pages, the widgets, the KWin
  effects, the Discover backend, the KRunner plugin and the graphical installer.
- **The daemons**, from `src/daemons`. See [The daemons](../04-programs/daemons.md).
- **The groups**, which build nothing and only name other ports: `kde-plasma`, the `kde-gear` sets
  and `kde-all`.

No earlier phase may depend on a port of this one. The desktop is then a phase you can build again
with little else.

Each Plasma module's systemd units are removed, because `kpkg` refuses them. The modules start from
autostart files instead. See [The session](../03-architecture/session.md).

## The kernel: `60_kernel`

This phase builds Linux, and `dwarves`, a tool the kernel build needs. The kernel is installed as
`/boot/vmlinuz-kdos`, with its modules in `/usr/lib/modules`.

### The kernel configuration

The whole configuration is one file, `ports/core/boot/linux/kdos.config`. It lists only the options
that differ from the kernel's defaults, and a few that equal a default and must not change with it.

To change an option, work in an unpacked kernel tree, and write the file back:

```sh
cp ports/core/boot/linux/kdos.config .config && make olddefconfig
make menuconfig
make savedefconfig && cp defconfig ports/core/boot/linux/kdos.config
```

The first and last lines name `kdos.config` by its path in the repository, so put your own path in
front. Do this where the same `rustc`, `clang` and `pahole` are installed, such as in the chroot.
Without them the kernel drops Rust and BTF from the file, and prints nothing.

Then look at the difference with `git diff`. `savedefconfig` drops the file's banner and the options
that equal a default. Put these back. They include four hardening settings: `CONFIG_X86_X32_ABI`,
`CONFIG_UEVENT_HELPER` and `CONFIG_PM_AUTOSLEEP` off, and `CONFIG_PROC_MEM_FORCE_PTRACE` on.

The build stops when the kernel would differ from the file:

- an option has a value it cannot take, or this kernel does not have it;
- a line of `kdos.config` comes out changed, for example `=y` turned into `=m` by a dependency;
- Rust, BTF, the panic screen's QR code, or squashfs with zstd or xz is missing.

None of these sees an option that `kdos.config` does not name. A new kernel can split part of a driver
into an option that is off, so at every bump compare the two unpacked sources, in the chroot:

```sh
python3 testing/kconfigdiff.py <old source> <new source>
```

It lists what went off, what is new and off, and what has another value. Exit 1 means there is
something to read, and 2 that a tree could not be resolved or a tool such as `rustc` is missing.

`python3 testing/kfscheck.py --only kernel` checks the file against the tables in [Configuring the kernel](../../kfs/14-kernel/configuring.md), which explain the options KDOS depends on. Change the
table when you change one of them.

## Packaging: `70_image`

The last phase turns `build/fs` into the ISO. `build/fs` holds every package, and the ISO carries
only the [base](../03-architecture/packaging.md#the-base-image): the ports that `ports/base` names,
and everything they need. The others go to the [binhost](../06-reference/glossary.md#binhost), from
which a machine installs them.

The steps do this, in order:

1. **Save the packages.** With `KDOS_MAKE_BINHOST=1`, the build's packages go into a signed binhost
   in `build/binhost/`.
2. **Trim a copy.** The steps that follow work on the **image stage**, a writable layer over
   `build/fs`. Packages outside the base are removed there, and `build/fs` keeps them all. See [The image stage](build-system.md#the-image-stage).
3. **Clean and prepare.** Caches go. Accounts get their fixed numbers. The accent, the home
   directories, the hardware database, the font cache and Discover's catalogue are made.
4. **Check.** A missing library, a broken link, a launcher with no program or an unknown account
   fails the build. Every fault is printed before it stops.
5. **Make the initramfs**, the small system that finds and mounts the root at boot. See
   [The initramfs](../03-architecture/boot-and-init.md#the-initramfs).
6. **Add the recipes.** `/ports` on the image holds the recipes without their sources, so an
   installed machine can update itself. `/usr/share/kdos/SOURCES` says where the source of every
   package is.
7. **Write the ISO.** The system is compressed into `system.sfs`. Limine, the bootloader, is added
   for UEFI and BIOS, and the result boots from a USB stick or a disc.

[The packaging steps](build-system.md#the-packaging-steps) has every script. If you changed only
packaging, run this phase alone with `make build BUILD_ARGS="--phases 70_image"`.

**What the ISO carries.** It carries Plasma, Firefox and the everyday KDE applications, and no
compiler. `ports/base` names each. You install the rest from the release's binhost (see [Installing more software](../03-architecture/packaging.md#installing-more-software)). There are no boxed
applications on it.

**Its size.** A base ISO must stay under 2,040 MiB, so that it fits one GitHub release file. The
build fails when it is larger. See [The image ledger and the size gate](build-system.md#the-image-ledger-and-the-size-gate).

`KDOS_IMAGE=full` puts every package on the ISO, which is then about 20 GB. It needs a USB stick of
32 GB or more, and does not fit a DVD. The other switches are under [The first build](developing.md#the-first-build).

### The security pass before an image

Some programs get security fixes faster than one build takes. Before `70_image` of every release
build, read these advisories, and update each port that is behind:

| Component | Ports | Advisories |
|---|---|---|
| Chromium | `chromium` | The Chrome Releases blog, stable channel updates |
| Firefox ESR, Thunderbird | `firefox-esr`, `thunderbird` | Mozilla Foundation Security Advisories |
| LibreWolf | `librewolf` | LibreWolf's releases, which follow Firefox |
| WebKitGTK | `webkitgtk`, `webkitgtk6` | WebKitGTK Security Advisories (WSA) |
| OpenSSL | `openssl`, `openssl3` | The OpenSSL vulnerabilities page |
| curl | `curl` | curl's security page |
| Qt | `qt6-*`, `qt5-*` | Qt's security announcements, and the patches under `download.qt.io/official_releases/qt/*/CVE-*` |
| Linux | `linux` | The kernel.org stable releases and their announcements |

Build the image only when every row is current. The rest of a release is in
[Cutting a release](developing.md#cutting-a-release).

## Rebuilding a small part

You rarely need a full build. After a change to `pv`, this builds `pv` again and writes a new ISO:

```sh
make build BUILD_ARGS="--phases 41_system,70_image --rebuild pv"
```

Every other port is installed and current, so nothing is done for it. Add `KDOS_MAKE_BINHOST=1` when
you keep a binhost, or it will not get the new package.

The command for each kind of change is in [Rebuilding one thing](developing.md#rebuilding-one-thing). To try a changed desktop program without writing an ISO
at all, use [the fast loop](testing.md#the-fast-loop), `testing/quick.sh`.

## What a build costs

| What | Cost |
|---|---|
| The sources, downloaded once | About 43 GB |
| A complete build | About 70 GB under `build/`, and about 18 GB more for a binhost |
| The time for a complete build | More than a day |
| One desktop program, tried with `testing/quick.sh` | A few minutes |

Snapshots take more disk, and are written only when you ask.

`--fresh` runs every phase on the tree already in `build/`. It does not start from nothing. To do
that, see [Building from scratch](developing.md#building-from-scratch).

## See also

- [Developing](developing.md): the commands for every day
- [The build system](build-system.md): flags, snapshots, build plans and the chroot
- [Writing ports](writing-ports.md): the recipe format
- [Packaging](../03-architecture/packaging.md): `kpkg` and how a machine updates
- [Build troubleshooting](build-troubleshooting.md): what to do when a build fails
- [The ports catalogue](../06-reference/ports-catalogue.md): every port, by shelf and phase

<!-- book-nav -->
---

*Part V — Building and developing, chapter 30.* Previous: [29. kdos-bb](../04-programs/kdos-bb.md) · [Contents](../README.md) · Next: [31. Developing](developing.md)
