# Local rebuilds and kdos march

This page shows how to build a KDOS package again on your own machine. It is for an administrator
who wants to change how a package is built, check that a build is reproducible (it produces the
same package every time), or tune a package for their own processor.

A KDOS machine carries its own build recipes. Each one is a
[port](../17-appendices/glossary.md#port): one directory per package under `/ports`, holding the
instructions that turn the package's source code into the package. The machine can also be given
the compilers that build them, so any package can be built again on the machine itself.

The page covers three sizes of job:

- rebuilding one port as it ships, or from a recipe you changed;
- measuring whether building a port for this processor's instruction-set level makes it faster,
  with `kdos march` (a level is a named set of instructions that newer processors have and older
  ones lack);
- running the whole KDOS build from a developer medium, with `kdos rebuild`.

Two neighbouring subjects have their own pages. Updating to newer recipes is
[Updating](updating.md). The commands of [`kpkg`]{.idx} itself, the KDOS package manager, are on
[kpkg](kpkg.md).

## Installation

The commands come from these places:

- [kdos-tools](#port-kdos-tools) installs `kdos march` and `kdos rebuild`. Both are subcommands of
  the `kdos` command.
- `kpkg`, [`kpkgbuild`]{.idx} and `kpkgdepends` are installed by the bootstrap; see
  [kpkg](../03-bootstrap/120-kpkg.md). `kpkgbuild` is two things on this page: the command that
  builds a port into a package without installing it, and the file of the same name in each port
  that holds the recipe's settings.

None of these is a service: nothing runs in the background, and each command runs only when you
type it.

A port builds with the compilers and tools the machine has, so what you can build depends on what
is installed:

- **The base has no toolchain.** A toolchain is the set of programs that turn source code into
  programs: a compiler, an assembler and a linker. The ISO is the disc image you install KDOS
  from, and the [base](../17-appendices/glossary.md#base), the set of packages it carries, leaves
  the toolchain out.
  `sudo kdos update install build-tools` adds the assembler, the linker, `make`, the build systems
  and [fortify-headers](#port-fortify-headers) (the `/usr/include/fortify` the build's flags
  include). It also restores the development files of `gcc`, `musl` and `linux`, so `cc` is there
  with the C library's and the kernel's headers.
- **Other compilers arrive as dependencies.** A port whose recipe needs a compiler the base leaves
  out, such as `rust`, `go` or `nodejs`, brings it in as a dependency, a package that another
  package needs. `kpkg install` builds that compiler first. `kdos update install --source` takes
  it prebuilt under `build-deps = prebuilt`
  (see [Installing software](updating.md#installing-software)).
- **`kdos rebuild` checks its tools before it starts.** It refuses to start without `cc`, `make`,
  `bash`, `tar` and `xz`. Three more tools are needed only to write the ISO: `mksquashfs`
  ([squashfs-tools](#port-squashfs-tools)), `xorriso` ([libisoburn](#port-libisoburn)) and
  `mkfs.fat` ([dosfstools](#port-dosfstools)). When one of them is missing, `kdos rebuild` names
  the first one in a `note` line and goes on: the packages still build, but no ISO comes out. The
  base the ISO carries has those three.
- **`kdos rebuild` needs the whole source tree.** The source tree, which this page also calls the
  tree, is the KDOS repository: the recipes, the build scripts and KDOS's own source code.
  `kdos rebuild` needs either a
  [medium](../../kdos/06-reference/glossary.md#medium) built with
  `make build KDOS_ISO_SOURCES=1`, which carries the source tree under `/mnt/iso/sources`, or a
  checkout of the repository on the machine. The ordinary image carries neither: its medium has no
  `sources` directory, and `/ports` is recipes, not a tree `kdos rebuild` accepts.

## Configuration

The settings below matter when you build from a recipe of your own, want the same compiler flags
as the tree's build, or measure a port with `kdos march`.

### Where a port is found

`PORT_REPO` is the setting that tells `kpkg` where the ports are. It names a list of directories.
`kpkg` looks for a port in those directories in order, and the first that holds the name wins.

The default comes from `/etc/kpkg.conf` (`src/system/kdos-kpkg/kpkg.conf` in the tree). A
`PORT_REPO` in the environment replaces it; the environment is the set of named values a shell
hands to each command it starts. This is the default:

<!-- kfs:include src/system/kdos-kpkg/kpkg.conf lines=11-13 pin=9c67adf101ce -->

A directory of your own named first in `PORT_REPO` therefore shadows a port of `/ports`: `kpkg`
finds your copy first and uses it. You do not have to touch `/ports` itself, which matters because
every `kdos update fetch` replaces `/ports` whole.

### The build's flags

Compiler and linker flags are the options a build passes to the compiler and the linker, such as
the optimisation level. The tree's own build exports its flags from `script/env/chroot.env`, a
file `/ports` does not carry. These are the C, C++, Fortran and link lines:

<!-- kfs:include script/env/chroot.env lines=69-73 pin=74e867687239 -->

On a running machine nothing sets them. A port rebuilt there gets the environment of the shell
that ran `kpkg`, and with no `CFLAGS` each build system uses its own defaults.

Two more sets of settings are missing on a running machine:

- the rest of [`chroot.env`]{.idx}: the compiler names, `CMAKE_BUILD_TYPE`, the Go and Cargo
  settings, and the locale;
- `script/env/common.env`, which holds the settings that make a package the same from one build
  to the next; see
  [Reproducible packages](../../kdos/03-architecture/packaging.md#reproducible-packages).

### A benchmark line

A benchmark is a command whose running time is measured. `kdos march` measures only a port whose
recipe has a `bench =` line, which names that command. A `bench_setup =` line names a command that
makes the fixtures, the files the benchmark works on. `kdos march` runs it once per build and does
not time it.

These are `lz4`'s two lines, from `ports/core/archiver/lz4/kpkgbuild`:

<!-- kfs:include ports/core/archiver/lz4/kpkgbuild lines=19-20 pin=e77f5c669a61 -->

This command searches the recipes under `/ports/core` and lists the ones that carry a `bench` line:

```bash
grep -l '^bench ' /ports/core/*/*/kpkgbuild
```

### The ledger and its variables

The ledger is the file where `kdos march` keeps its results. `kdos march run` appends its verdicts
to [`/var/lib/kdos/march.ledger`]{.idx}. Three environment variables change how it works:

- `KDOS_MARCH_RUNS` sets the number of timed runs per build. The default is 5.
- `KDOS_MARCH_LEVEL` sets the level to measure against.
- `KDOS_MARCH_LEDGER` names another ledger.

See [kdos march](../../kdos/04-programs/kdos-command.md#kdos-march) for the details.

### The developer medium

A developer medium is an ISO that carries the KDOS source tree as well as the system, so that
`kdos rebuild` can build from it. You make one by building with `KDOS_ISO_SOURCES=1`. That setting
makes the image's last step copy the tree onto the medium beside the system image. It also writes
a stamp, a small file named `SOURCES` that records the number of ports, the size of the copy and
the time it was made. `kdos rebuild` prints the stamp before it starts:

<!-- kfs:include script/phases/70_image/110_iso.sh lines=227-250 pin=0b3f5e742938 -->

## Usage

### Rebuilding a port as it ships

Use this when you want the same package again, built on your own machine. The example is `pv`.

1. Fetch its sources and rebuild it. The first command downloads the source code of `pv`. The
   second builds the package and installs it.

   ```bash
   sudo kpkg fetch pv
   sudo env KPKG_FETCH=1 kpkg install -f pv
   ```

   `-f` forces a rebuild of the port you name, and of that port only. A dependency is built only
   when it is not installed, and `kpkg` reaches nothing beneath a dependency that is installed.
   `KPKG_FETCH=1` fetches the sources of any dependency that has to be built on the way.

2. Check the installed files against the new package:

   ```bash
   kpkg check pv
   ```

### Rebuilding from a recipe you changed

Use this when you want a package built differently: another version, another option, another
build script. You work on a copy of the port, so `/ports` stays as it is.

This works for a port under `/ports/core`. KDOS's own programs under `/ports/src` are different.
They reach the libraries beside them by a relative path (`$PORT_SRC/../../libs`), so a copy of one
taken out of that tree does not find them. Change those in a checkout of the repository instead.

1. Copy the port into a directory of your own. A repository is searched at `<name>/` and one
   [shelf](../17-appendices/glossary.md#shelf) down, so a flat directory will do:

   ```bash
   mkdir -p ~/ports
   cp -r /ports/core/cli/pv ~/ports/
   ```

2. Edit `~/ports/pv/kpkgbuild` or `~/ports/pv/build.sh`. A new version needs a new `sha256 =`
   line. That line holds the hash of the source file, a checksum that identifies its exact
   contents, and `kpkg` refuses a source whose hash it does not have. The rules a recipe keeps are
   in [Writing ports](../../kdos/05-developer/writing-ports.md).

3. Build and install it. Put your directory first in `PORT_REPO`, so that your copy is the one
   found, and the shipped repositories after it, so that its dependencies are still found:

   ```bash
   sudo env KPKG_FETCH=1 \
       PORT_REPO="$HOME/ports /ports/core /ports/src/system /ports/src/art /ports/src/desktop /ports/src/daemons" \
       kpkg install -f pv
   ```

   With `release = 3` in the copy (the shipped recipe has `release = 2`), `kpkg info pv` then
   reports `Version: 1.12.7-3`. The package file is deleted from `/var/cache/kpkg/packages` once
   it is installed.

4. You can also see whether a change alters the package, before installing it or instead of
   installing it. Keep the shipped recipe as the copy's `kpkgbuild`, and put the changed one
   beside it as `kpkgbuild.new` (and `build.sh.new` when the script changes too). Then run
   `kpkg verify`, which builds both and compares the two packages:

   ```bash
   cp ~/ports/pv/kpkgbuild ~/ports/pv/kpkgbuild.new       # the changed recipe
   cp /ports/core/cli/pv/kpkgbuild ~/ports/pv/kpkgbuild   # the shipped one
   sudo env PORT_REPO="$HOME/ports /ports/core" kpkg verify pv
   ```

   It prints `==> Building with kpkgbuild...`, then `==> Building with kpkgbuild.new...`, and
   ends with one verdict line. A change of `release` alone changes no file in the package, so
   that one ends `==> pv: the two packages are BYTE-IDENTICAL (<hash>...)`.

5. To check that a recipe is reproducible, run `kpkg verify --repro pv`. It builds the same recipe
   twice instead, and requires the two packages to be byte-identical. `pv` passes with the same
   line.

A package installed from your own recipe does not stay for ever. The next `kdos update apply`
whose tree pins a newer version or release than the one installed replaces it. Until then
`kdos update check` does not count it as behind: with `pv` at `1.12.7-3` against a tree's
`1.12.7-2`, it reports `0 behind`.

### Building with the tree's flags

Use this when you want a port built with the same compiler flags the tree's build uses. Pass the
values from [the excerpt above](#the-builds-flags) in the build's environment:

```bash
sudo env KPKG_FETCH=1 CFLAGS='<the CFLAGS value>' CXXFLAGS='<the CXXFLAGS value>' \
    LDFLAGS='<the LDFLAGS value>' kpkg install -f pv
```

The rest of `chroot.env` and all of `common.env` are still unset, so the package can still differ
from the one the image carries.

### Measuring a port with kdos march

`kdos march` answers one question: does building a port for this processor's instruction-set
level make it faster here. The levels are `-march=x86-64-v2`, `-v3` or `-v4`. Each is a compiler
flag that lets the compiler use a named set of processor instructions.

It works like this:

- It builds the port twice with `kpkgbuild`, once with the default `CFLAGS` and once with the
  flag added.
- It runs the recipe's benchmark against both builds.
- It records the verdict `kept` only when the win is more than 3 per cent plus the noise it
  measured on this machine. Noise is how much the timings vary from one run to the next.

The steps:

1. See which levels this processor has:

   ```bash
   kdos march probe
   ```

   ```text
     x86-64-v2    yes
     x86-64-v3    yes
     x86-64-v4    missing avx512f missing avx512bw missing avx512dq missing avx512vl

   highest usable: x86-64-v3
   nothing is built with it until `kdos march run <port>` measures a win
   ```

   On a processor with only the baseline level there is nothing to measure, and `run` exits 1.

2. Quieten the machine (close what is running), then measure:

   ```bash
   sudo kdos march run lz4
   ```

   `/ports` holds no source, so the run first takes the port's sources with `kpkg fetch`, from
   the archive and then upstream, and prints ``==> Fetching lz4-1.11.1.tar.gz from the archive
   (sources-1)`` for each it downloads. A source it cannot have stops that port before anything
   is built, and the run exits 1.

   Each build is timed `KDOS_MARCH_RUNS` times and the medians, the middle values, are compared.
   `sudo` clears the environment, so a different count is passed through it, as
   `sudo env KDOS_MARCH_RUNS=9 kdos march run lz4`.

   A verdict is one of these:

   - `kept`: the win is larger than the threshold;
   - `reverted`: the win is inside the noise;
   - `unmeasurable`: no `bench =` line, or no result;
   - `unbuildable`: the build with the flag failed.

   A baseline build that fails records nothing, and the run exits 1.

   Nothing is installed. Both packages are written under a temporary directory,
   `/tmp/kdos-march.*` (under `$TMPDIR` when that is set), which the run removes. The builds
   themselves use `/var/cache/kpkg/work/<name>`. The run ends with one line per port:

   ```text
   measuring against x86-64-v3, 3 runs per build

   lz4: building twice (baseline, then -march=x86-64-v3)...
   lz4: benchmarking 3 runs each...
   lz4                      x86-64-v3  baseline 0.380s  -march=x86-64-v3 0.403s  -5.9% (noise 9.0%) -> reverted
                              this machine's noise floor is 9.0% — close things down or raise KDOS_MARCH_RUNS
   ```

   That run, `sudo env KDOS_MARCH_RUNS=3 kdos march run lz4` on an eight-thread virtual machine,
   took 2 minutes 40 seconds.

3. Read the ledger:

   ```bash
   kdos march report
   ```

   It prints one line per verdict and a count of kept, reverted and unmeasurable ones. When
   nothing has been measured it exits 1 with ``nothing measured yet — `kdos march run <port>` ``.
   After the run above it prints:

   ```text
   port                     level          baseline  optimised   change
   lz4                      x86-64-v3        0.380s     0.403s    -5.9%  reverted

   0 kept, 1 reverted, 0 unmeasurable
   ```

   The ledger itself holds one line per verdict: `lz4 x86-64-v3 0.3801 0.4026 -5.9 reverted`.

The ledger is a record, and only `kdos march report` reads it. A `kept` verdict changes nothing
about how `kpkg` or `kdos update apply` builds that port.

To install the faster build, rebuild the port yourself, with the level added to the flags it was
measured with. `kdos march` takes `CFLAGS` from its own environment, or `-O2 -pipe` when it is
unset, as it is under `sudo`. It uses the same value for `CXXFLAGS`. For `lz4` measured under
`sudo` against `x86-64-v3`, the rebuild is:

```bash
sudo env KPKG_FETCH=1 CFLAGS='-O2 -pipe -march=x86-64-v3' CXXFLAGS='-O2 -pipe -march=x86-64-v3' \
    kpkg install -f lz4
```

A package built for a level runs only on a processor that has it. On one that does not, the
program dies with `SIGILL`, the signal for an instruction the processor cannot run. A disk moved
to an older machine takes those packages with it.

### Rebuilding KDOS from a developer medium

`kdos rebuild` runs the whole KDOS build on a booted machine, with no network, from a tree that
carries every source. No rebuild from a medium has been run through every phase; see
[Known gaps](#known-gaps).

1. On a build machine, in a checkout of the repository, make a developer medium. The first
   command downloads every source, and the second builds KDOS and an ISO that carries the tree:

   ```bash
   make fetch
   make build KDOS_ISO_SOURCES=1
   ```

2. Write `build/iso-build/kdos.iso` to a USB stick and boot it.

3. Mount a real disk with at least 25 GB free, for example at `/mnt/disk`. It must not be a tmpfs
   (a filesystem held in memory) and not an
   [overlay](../../kdos/06-reference/glossary.md#overlay).

4. Check first, then run. `--dry-run` creates nothing, copies nothing and builds nothing, and it
   is the only form that runs as any user. The real run
   needs root, because the build enters a
   [chroot](../17-appendices/glossary.md#chroot) for most of its phases. `kdos rebuild` without
   root stops before it copies anything.

   ```bash
   sudo kdos rebuild --dry-run /mnt/disk/work
   sudo kdos rebuild /mnt/disk/work
   ```

What `kdos rebuild` does, in order:

- **It finds the tree.** It looks in `$KDOS_SOURCES` (passed through `sudo` as
  `sudo env KDOS_SOURCES=<dir> kdos rebuild ...`), then `/mnt/iso/sources`, `/kdos` and the
  current directory. It takes the first that has `script/kdosbuild.sh`, `ports/core`, `fs/etc` and
  `src/devtools/kdosbuild`.
- **It copies the tree** to `<work-dir>/kdos`. A second run with the same work directory reuses
  the copy.
- **It compiles the build orchestrator**, the program that runs the build's
  [phases](../17-appendices/glossary.md#phase), into
  `<work-dir>/kdosbuild`, and runs it with `--fresh`.

Two settings change the run:

- `--iso-only` runs only the image phase, `70_image`.
- The job count is `KDOS_JOBS` when you set it, passed through `sudo env` in the same way.
  Otherwise it is one job per thread, but no more than one per 2 GiB of memory.

See [kdos rebuild](../../kdos/04-programs/kdos-command.md#kdos-rebuild) for every option.

### On the live medium and on an installed system

Where a build's files end up depends on how the machine was started.

On the live medium `/var/cache/kpkg` is on the overlay in RAM. A large build there compiles in
memory, and what it installs is gone at power-off without a
[persistence store](live-persistence.md). On a 4 GB machine `df -h /` shows that overlay as
2.0 GB, and every source, work tree and package of a build shares it.

`kdos rebuild` refuses a work directory on the live root for that reason. It still refuses it with
a persistence store, because `/` is then an overlay on the store.

On an installed system the same commands write to the disk and stay.

## Tips

- A failed build leaves `/var/cache/kpkg/work/<name>/`, the unpacked source as the build left it.
  The next build of the port empties it.
- `kdos march run` takes several ports at once: `sudo kdos march run lz4 zip bzip2`.
- `kdos march decide <baseline> <optimised> <noise%>` applies the decision rule to three numbers
  and exits 0 for `kept`. It is there for testing the rule. `kdos march decide 100 90 1` prints
  `+10.0% kept`, and `kdos march decide 100 99 1` prints `+1.0% reverted`.
- `kdos rebuild` on the same work directory a second time reuses the copy, so an edit made in
  `<work-dir>/kdos` is what the next run builds.

## Troubleshooting

A port that builds in the tree fails on the machine
: The machine's build has none of the tree's environment: no `CFLAGS`, `CXXFLAGS` or `LDFLAGS`,
  and none of `script/env/common.env`. Build it with the flags, as in
  [Building with the tree's flags](#building-with-the-trees-flags), and compare.

`No sha256 for <file> in the recipe`, or `sha256 MISMATCH`
: A changed recipe names a source file and gives the wrong hash for it, or none. Run `sha256sum`
  on the file and put the result on the recipe's `sha256 =` line. See
  [kpkg](kpkg.md#troubleshooting).

`kdos: kpkg and kpkgbuild must be on PATH`
: `kdos march` runs `kpkg fetch` and `kpkgbuild`, a link to `/usr/bin/kpkg`. Check that
  `/usr/bin/kpkg` and `/usr/bin/kpkgbuild` exist.

`kdos march run` reports `<port>: its source is not on this machine and no copy could be reached`
: Neither the archive nor the port's upstream answered: the machine is offline. Connect it, or
  copy the file the recipe's `sha256 =` line names into `/var/cache/kpkg/sources`, and run it
  again.

`kdos march run` reports `<port>: its source could not be had — nothing was built`
: A copy was reached but did not match the recipe's hash, or the archive does not hold a file no
  `source =` entry names. The line `kpkg` printed above it names the file. See
  [kpkg](kpkg.md#troubleshooting).

`kdos march run` reports ``unmeasurable — no `bench =` line in the recipe``
: Only a port with a `bench =` line can be measured. Add one to a copy of the recipe, as in
  [Rebuilding from a recipe you changed](#rebuilding-from-a-recipe-you-changed). Then run
  `kdos march` with that copy first in `PORT_REPO`, passed through `sudo` as
  `sudo env PORT_REPO="$HOME/ports /ports/core" kdos march run <port>`.

Every verdict is `reverted`, and the output warns about the noise floor
: The machine's own variation is wider than the win. A floor above 5 per cent is reported with
  that advice. Close what is running, or raise `KDOS_MARCH_RUNS`. It takes 3 to 31, and an even
  count is raised to the next odd one, so the median is one of the runs.

`kdos rebuild` refuses the work directory
: It is on tmpfs, ramfs or an overlay, or has less than 25 GB free. A live medium's root is an
  overlay in RAM. Mount a real disk and name a directory on it.

`kdos rebuild` finds no source tree
: It prints `kdos: no KDOS tree found.` and exits 1. The medium was not built with
  `KDOS_ISO_SOURCES=1`. Point `KDOS_SOURCES` at a checkout of the repository. A `KDOS_SOURCES`
  that lacks any of the four marks is named first, as `kdos: KDOS_SOURCES=/ports is not a KDOS
  tree`, which is what `/ports` gives.

## Known gaps

- [An offline kdos rebuild from the medium has not been run to the end](../../kdos/06-reference/known-gaps.md#an-offline-kdos-rebuild-from-the-medium-has-not-been-run-to-the-end)
- [The kernel package differs between two builds of the same tree](../../kdos/06-reference/known-gaps.md#the-kernel-package-differs-between-two-builds-of-the-same-tree)
- [`python3` differs between two builds of the same tree](../../kdos/06-reference/known-gaps.md#python3-differs-between-two-builds-of-the-same-tree)
- [`libcamera` differs between two builds of the same tree](../../kdos/06-reference/known-gaps.md#libcamera-differs-between-two-builds-of-the-same-tree)
- [Build times and snapshot sizes are measured for part of the build only](../../kdos/06-reference/known-gaps.md#build-times-and-snapshot-sizes-are-measured-for-part-of-the-build-only)

## See also

- [kdos march](../../kdos/04-programs/kdos-command.md#kdos-march) and [kdos rebuild](../../kdos/04-programs/kdos-command.md#kdos-rebuild): every option
- [Tuning for this machine](../../kdos/02-user-guide/administration.md#tuning-for-this-machine) and [kdos rebuild](../../kdos/02-user-guide/administration.md#kdos-rebuild) in the user guide
- [`-march` measured per machine, not chosen for a population](../../kdos/01-philosophy/decisions.md#-march-measured-per-machine-not-chosen-for-a-population): why levels are measured per machine rather than chosen for the image
- [How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md): the build `kdos rebuild` runs
- [Writing ports](../../kdos/05-developer/writing-ports.md): the rules a changed recipe keeps
- [kpkg](kpkg.md), [Updating](updating.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 434.* Previous: [433. Updating](updating.md) · [Contents](../README.md) · Next: [435. Packs](packs.md)
