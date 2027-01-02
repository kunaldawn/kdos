# Local rebuilds and kdos march

Every KDOS machine has the recipe of every package in `/ports`, so you can build any of them again
yourself. This page shows how to rebuild a [port](../17-appendices/glossary.md#port), as it ships or
changed; how to find out whether building it for your own processor makes it faster; and how to rebuild
the whole of KDOS.

## Installation

[kdos-tools](#port-kdos-tools) provides `kdos march` and `kdos rebuild`, and
[kdos-kpkg](#port-kdos-kpkg) provides [`kpkg`]{.idx} and [`kpkgbuild`]{.idx}. The image has no
compiler. Install the compilers and build tools first:

```bash
sudo kdos update install build-tools
```

A port that needs another compiler, such as `rust` or `go`, has it among its dependencies. `kpkg` would
build that compiler too. `kdos update install --source` takes it prebuilt.

## Configuration

### Where a port is found

`PORT_REPO` in `/etc/kpkg.conf` lists the directories `kpkg` looks in, and the first that has the port
wins. Put a directory of your own first, in the environment, and your copy is used instead of the one
in `/ports`. **Do not change `/ports` itself**: every `kdos update fetch` replaces it whole.

### The build's flags

The release was built with compiler flags from `script/env/chroot.env`. These are the C, C++, Fortran
and link flags:

<!-- kfs:include script/env/chroot.env lines=69-73 pin=74e867687239 -->

The image records them in `/etc/kdos/chroot.env`. `kdos update` loads that file before every build, and
plain `kpkg` does not.

### A benchmark line

`kdos march` measures a port only when its recipe has a `bench =` line, the command to time. An
optional `bench_setup =` line makes the files it works on. To list those ports:

```bash
grep -l '^bench ' /ports/core/*/*/kpkgbuild
```

### The ledger and its variables

The results are kept in [`/var/lib/kdos/march.ledger`]{.idx}.

| Variable | Default | Sets |
|---|---|---|
| `KDOS_MARCH_RUNS` | `5` | How often each build is timed, 3 to 31 |
| `KDOS_MARCH_LEVEL` | The highest this processor has | The level to measure |
| `KDOS_MARCH_LEDGER` | `/var/lib/kdos/march.ledger` | Another ledger |

Pass them behind `sudo`, as in `sudo env KDOS_MARCH_RUNS=9 kdos march run lz4`.

## Usage

### Rebuilding a port as it ships

The example is `pv`:

```bash
sudo kdos update install --dev --deps pv      # the headers it is built against
sudo env KPKG_FETCH=1 kpkg install -f pv
kpkg check pv
```

`KPKG_FETCH=1` downloads the sources. `-f` builds the port you name and nothing beneath it.

### Rebuilding from a recipe you changed

1. Copy the port. A flat directory will do:

   ```bash
   mkdir -p ~/ports
   cp -r /ports/core/cli/pv ~/ports/
   ```

2. Edit `~/ports/pv/kpkgbuild` or `build.sh`. A new version needs a new `sha256 =` line. The rules are
   in [Writing ports](../../kdos/05-developer/writing-ports.md).

3. Build it, with your directory first and the shipped ones after it:

   ```bash
   sudo env KPKG_FETCH=1 \
       PORT_REPO="$HOME/ports /ports/core /ports/src/system /ports/src/art /ports/src/desktop /ports/src/daemons" \
       kpkg install -f pv
   ```

**The next system update that has a newer version or release replaces your package.** To keep yours,
build it again afterwards.

KDOS's own programs, in `/ports/src`, need the libraries beside them, so a copy of one does not build.
Change those in a checkout of the repository.

### Comparing two builds

To see whether a change alters the package at all, keep the shipped recipe in the copy and put yours
beside it as `kpkgbuild.new`, and as `build.sh.new` when the script changes too:

```bash
sudo env PORT_REPO="$HOME/ports /ports/core" kpkg verify pv
```

It builds both and says whether they are `BYTE-IDENTICAL`. `kpkg verify --repro pv` builds one recipe
twice, which tests that the build is reproducible. Neither installs anything.

### Building with the tree's flags

Read the recorded flags, and pass them on:

```bash
mapfile -t flags < /etc/kdos/chroot.env
sudo env "${flags[@]}" KPKG_FETCH=1 kpkg install -f pv
```

These are bash commands. `kdos update install --source pv` builds with the same flags.

### Measuring a port with kdos march

Newer processors have instructions that older ones lack, grouped in the levels `x86-64-v2`, `-v3` and
`-v4`. `kdos march` builds a port with and without your processor's level, and times both.

1. See which levels you have:

   ```bash
   kdos march probe
   ```

2. Close other programs, then measure:

   ```bash
   sudo kdos march run lz4
   ```

   ```text
   lz4                      x86-64-v3  baseline 0.380s  -march=x86-64-v3 0.403s  -5.9% (noise 9.0%) -> reverted
   ```

   | Verdict | Means |
   |---|---|
   | `kept` | Faster by more than 3% plus the noise of this machine |
   | `reverted` | Not faster by that much |
   | `unmeasurable` | The recipe has no `bench =` line, or it gave no result |
   | `unbuildable` | The build with the level failed |

3. Read the results again later:

   ```bash
   kdos march report
   ```

**Nothing is installed, and a `kept` verdict changes no later build.** To use the faster build, make it
yourself with the flags it was measured with:

```bash
sudo env KPKG_FETCH=1 CFLAGS='-O2 -pipe -march=x86-64-v3' CXXFLAGS='-O2 -pipe -march=x86-64-v3' \
    kpkg install -f lz4
```

Such a package runs only on a processor that has the level. On an older one the program dies with
`SIGILL`, so think of that before you move the disk to another machine.

### Rebuilding KDOS from a developer medium

`kdos rebuild` runs the whole KDOS build on a booted machine, with no network.

1. On a build machine, in a checkout of the repository, make a medium that carries every source:

   ```bash
   make fetch
   make build KDOS_ISO_SOURCES=1
   ```

2. Write `build/iso-build/kdos-sources.iso` to a USB stick and start from it.

3. Mount a real disk with at least 25 GB free, for example at `/mnt/disk`. A directory of the live
   session is refused, because it is in memory.

4. Install the compilers, check, then build:

   ```bash
   sudo kdos update install build-tools
   kdos rebuild --dry-run /mnt/disk/work
   sudo kdos rebuild /mnt/disk/work
   ```

It looks for the sources in `$KDOS_SOURCES`, `/mnt/iso/sources`, `/kdos` and the current directory, in
that order, and copies them to `<work-dir>/kdos`. A second run with the same directory uses that copy,
with any change you made in it. `--iso-only` runs the image phase alone. Set the number of jobs with
`sudo env KDOS_JOBS=4 kdos rebuild …`.

On an installed system, a checkout of the repository works as well as the medium. See
[kdos rebuild](../../kdos/04-programs/kdos-command.md#kdos-rebuild).

## Tips

- `kdos march run` takes several ports: `sudo kdos march run lz4 zip bzip2`.
- On the live medium a build works in memory, and what it installs is gone at the restart without a
  [persistence store](live-persistence.md).
- A failed build leaves its files in `/var/cache/kpkg/work/<name>/`.

## Troubleshooting

A port that builds in the tree fails on the machine
: Plain `kpkg` does not set the flags of the tree's build. Try
  [Building with the tree's flags](#building-with-the-trees-flags).

`No sha256 for <file> in the recipe`, or `sha256 MISMATCH`
: Run `sha256sum` on the file you meant, and put the result on the recipe's `sha256 =` line.

`its source is not on this machine and no copy could be reached`
: The machine is offline. Connect it, or put the file in `/var/cache/kpkg/sources`.

`its source could not be had — nothing was built`
: The line above names the file. See [kpkg](kpkg.md#troubleshooting).

``unmeasurable — no `bench =` line in the recipe``
: Add one to a copy of the recipe, and run
  `sudo env PORT_REPO="$HOME/ports /ports/core" kdos march run <port>`.

Every verdict is `reverted`
: The machine's own variation hides the gain. Close what is running, or raise `KDOS_MARCH_RUNS`.

`kdos rebuild` refuses the work directory
: It is in memory, or has less than 25 GB free. Name a directory on a mounted disk.

`kdos: no KDOS tree found.`
: The medium has no sources. Use one made with `KDOS_ISO_SOURCES=1`, or point `KDOS_SOURCES` at a
  checkout. `/ports` alone is not enough.

`kdos rebuild` notes that `mksquashfs`, `xorriso` or `mkfs.fat` is missing
: The packages are built, and no ISO is made. Install [squashfs-tools](#port-squashfs-tools),
  [libisoburn](#port-libisoburn) or [dosfstools](#port-dosfstools).

## Known gaps

- [An offline kdos rebuild from the medium has not been run to the end](../../kdos/06-reference/known-gaps.md#an-offline-kdos-rebuild-from-the-medium-has-not-been-run-to-the-end)
- [The kernel package](../../kdos/06-reference/known-gaps.md#the-kernel-package-differs-between-two-builds-of-the-same-tree),
  [`python3`](../../kdos/06-reference/known-gaps.md#python3-differs-between-two-builds-of-the-same-tree) and
  [`libcamera`](../../kdos/06-reference/known-gaps.md#libcamera-differs-between-two-builds-of-the-same-tree)
  differ between two builds of the same tree

## See also

- [kdos march](../../kdos/04-programs/kdos-command.md#kdos-march): every option
- [`-march` measured per machine](../../kdos/01-philosophy/decisions.md#-march-measured-per-machine-not-chosen-for-a-population): why the image is not built for a level
- [How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md): the build `kdos rebuild` runs
- [kpkg](kpkg.md), [Updating](updating.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 438.* Previous: [437. Updating](updating.md) · [Contents](../README.md) · Next: [439. Packs](packs.md)
