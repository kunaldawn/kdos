# kpkg

[`kpkg`]{.idx} is the KDOS [package manager]{.idx}. It builds a
[port](../17-appendices/glossary.md#port) into a package, installs and removes packages, and checks
installed files against what was installed.

To update the system or to add software, use `kdos update`, which drives `kpkg` and keeps the lists an
update reads; see [Updating](updating.md). This page is for what `kpkg` does by itself on a running
machine. What one install does, step by step, is in
[Anatomy of a kpkg install](../04-chroot/kpkg-install.md).

## Installation

`kpkg` is on every image, from the [kdos-kpkg](#port-kdos-kpkg) port. The bootstrap compiles the first
one; see [kpkg](../03-bootstrap/120-kpkg.md) in Part III. The program has five names:

| Name | Does |
|---|---|
| `kpkg` | Every command below |
| [`kpkgadd`]{.idx} | Installs a package file |
| [`kpkgbuild`]{.idx} | Builds the port in the current directory, and installs nothing |
| [`kpkgdel`]{.idx} | Removes packages |
| `kpkgdepends` | Prints the install order |

The recipes it builds from are in `/ports`. Their source archives are not: `kpkg` downloads them.

## Configuration

### /etc/kpkg.conf

This file says where `kpkg` finds ports and keeps its files:

| Key | Default | Sets |
|---|---|---|
| `PORT_REPO` | `/ports/core` and the four directories of `/ports/src` | Where ports are looked up. The first directory that has the name wins |
| `SOURCE_DIR` | [`/var/cache/kpkg/sources`]{.idx} | Downloaded sources |
| `PACKAGE_DIR` | `/var/cache/kpkg/packages` | Packages it builds |
| `WORK_DIR` | `/var/cache/kpkg/work` | Where it builds |
| `PKGDB_DIR` | `/var/lib/kpkg/db` | The package database |
| `FACETS` | `run` | `run` installs a package without its development files and manuals; `all` installs every file |

A variable of the same name in the environment wins over the file. For `FACETS` the variable is
`KPKG_FACETS`:

```bash
PORT_REPO="$HOME/ports /ports/core" kpkg info foo
```

A port is found at `<name>/` in such a directory, or one [shelf](../17-appendices/glossary.md#shelf)
down.

### The package database

`/var/lib/kpkg/db/` records every installed package and the files it owns. Only `kpkg` writes it. Do
not edit it. What each file holds is in
[The database entry](../04-chroot/kpkg-install.md#the-database-entry).

### /etc/kdos/keys/

The keys whose prebuilt packages this machine accepts. The image ships those of its own build. See
[Signing keys and trust](signing-keys-and-trust.md).

### Environment variables

| Variable | Does |
|---|---|
| `KPKG_FETCH=1` | Lets a build download the sources it lacks |
| `KPKG_REQUIRE_SIG=1` | Refuses a package file with no good signature |
| `KPKG_CONF` | Names another configuration file |
| `KPKG_KEYRING` | Names another directory of trusted keys |

`sudo` drops variables, so write `sudo env KPKG_FETCH=1 kpkg …`. The others are in
[Packaging](../../kdos/03-architecture/packaging.md#options-and-environment-variables).

## Usage

### Seeing what is installed

```bash
kpkg list                  # every package, its version and release; --json for a script
kpkg info zlib             # one package, installed or not
kpkg meta xz               # a recipe's metadata, as shell assignments
kdos why /usr/bin/xz       # which package owns a file
```

`kpkg list --json --long` adds each package's licence, homepage and description, from the recipes in
`/ports`. `kdos why` answers `none` for a file that no package owns.

### Checking the installed files

```bash
sudo kpkg check openssh
sudo kpkg check --all
sudo kpkg check --all --root /mnt/slot-b     # another root
```

It compares every file with what the package installed:

```text
libvirt: config ./etc/libvirt/qemu/networks/default.xml
unowned ./usr/share/kdos/etc-pristine/image
```

| Line | Means |
|---|---|
| `missing`, `changed`, `mode`, `unreadable` | A fault. The exit status is 1 |
| `config` | A file in `/etc` was edited, as it is meant to be |
| `unowned` | With `--all`: a file in `/usr` or `/opt` that no package owns |

A package that is not installed, or wrong usage, exits 2. `--brief` prints the faults and the totals
alone, `--log <file>` keeps every line, and `--jobs <n>` sets the number of processes. Run it with
`sudo`, or files only root can read are reported as `unreadable`.

### Development files

The image leaves out each package's headers, static libraries, CMake and pkg-config files, programmers'
manuals and `/usr/share/doc` files. You need them back to compile against a package:

```bash
kpkg facets --list zlib                  # what was left out
sudo kdos update install --dev zlib      # bring it back, and keep it across updates
sudo kpkg facets --strip zlib            # take it out again; every package when none is named
```

See [Facets](../../kdos/03-architecture/packaging.md#facets).

### What a package needs at run time

```bash
kpkg needs --resolve kirigami
```

```text
qml QtQuick qt6-qtdeclarative
so libQt6Core.so.6 qt6-qtbase
so libc.so musl
```

Each line is one need and the package that provides it. `(nothing)` means that nothing installed does,
and the exit status is then 1. `(unowned)` is a file no package owns. Use `--scan` for a package that
has no record; it reads the installed files. See
[Run-time needs](../../kdos/03-architecture/packaging.md#run-time-needs).

### Building and installing a port

`kdos update install --source <port>` does all of this in one step, and makes updates keep the port.
Use `kpkg` alone when you do not want that. The example is `pv`.

1. See what would be built. Packages that are installed are left out:

   ```bash
   kpkgdepends pv
   ```

2. Install the compilers, and the development files of what `pv` is built against:

   ```bash
   sudo kdos update install build-tools
   sudo kdos update install --dev --deps pv
   ```

3. Build and install it, downloading the sources on the way:

   ```bash
   sudo env KPKG_FETCH=1 kpkg install pv
   ```

   A source comes from the KDOS archive, or from the recipe's own address, and is used only when it
   matches the recipe's `sha256 =`. `sudo kpkg fetch pv` downloads without building.

4. Check the result:

   ```bash
   kpkg check pv
   ```

An installed package counts as current whatever its recipe says, so installing it again prints
`Nothing to do`. `-f` builds the ports you name again, and nothing beneath them:

```bash
sudo env KPKG_FETCH=1 kpkg install -f pv
```

`--keep-cache` keeps the package file in `/var/cache/kpkg/packages`, where `kpkgadd` can take it.

### Removing a package

```bash
sudo kpkg remove pv
```

**It does not check whether another package needs this one**: `kpkg remove bash` removes bash. Use
`kdos update remove <port>`, which does check. To list the recipes that name a library, such as
`zstd`:

```bash
awk '$1 == "depends" { for (i = 3; i <= NF; i++) if ($i == "zstd") print FILENAME }' \
    /ports/core/*/*/kpkgbuild /ports/src/*/*/kpkgbuild
```

Later updates do not bring the package back. Only the running system changes: when an update is waiting in
the other slot, remove the package again after you restart into it.

### Installing a prebuilt package

```bash
sudo kpkgadd /media/stick/pv-<version>-<release>.tar.xz
```

A `.sig` beside the file is checked against `/etc/kdos/keys/`, and a bad one is refused. **A package
with no signature is installed**, unless you set `KPKG_REQUIRE_SIG=1`.

### Using a binary host

A [binary host]{.idx} is a directory of prebuilt packages with a signed index. `kdos update install`
uses your release's by itself. To install one package from another by hand, on a machine that trusts
its key:

```bash
sudo cp /mnt/binhost/kdos-binhost.pub /etc/kdos/keys/
kpkg verify-index /mnt/binhost
mapfile -t flags < /etc/kdos/chroot.env
sudo env "${flags[@]}" kpkg binhost /mnt/binhost zlib
```

A package is used only when it has the architecture, the compiler flags and the recipe this machine
would build it with. The third line reads this release's flags. Without them, every answer is
`different build config`.

`kpkg binhost` installs the package you name and nothing it needs. `--dry-run` only says what it would
do.

| Exit | Means |
|---|---|
| 0 | Installed |
| 1 | Nothing matches: build it from source |
| 2 | Refused: no index, no trusted key, or a checksum that does not match |

To make a binary host, see
[Trusting a binary host](signing-keys-and-trust.md#trusting-a-binary-host).

### On the live medium

Everything `kpkg` installs, and everything it builds, is in memory there. It is gone at the restart
unless the medium has a [persistence store](live-persistence.md).

## Tips

- `kpkg help` lists every command. There is no `kpkg update`; that is `kdos update`.
- `--root DIR` makes `install`, `remove`, `list`, `info`, `check`, `facets`, `needs` and `binhost` work
  on another root. A build still uses this system's compiler and libraries.
- Python software that is not a port goes in a virtual environment: `python3 -m venv ~/.venvs/NAME`.
  `pip install` outside one is refused with `externally-managed-environment`.
- A failed or stopped build leaves `/var/cache/kpkg/work/<name>`. Delete it to get the room back.

## Troubleshooting

`sha256 MISMATCH for <file>`
: The download is not the file the recipe names. Delete it from `/var/cache/kpkg/sources` and run
  `sudo kpkg fetch <port>`. If it happens again, do not use the file.

`Source not found`
: The source is not on the machine. Run `sudo kpkg fetch <port>`, or repeat with `KPKG_FETCH=1`.

`No sha256 for <file> in the recipe`
: The recipe is wrong; see [Checksums](../../kdos/05-developer/writing-ports.md#checksums).

`kpkg fetch` exits 3, or 1
: 3 means nothing could be reached: check the network. 1 means no server had a file with the right
  hash. Get it elsewhere and put it in `/var/cache/kpkg/sources`.

`File conflict detected`
: The package holds a file that another one owns. `kdos why <path>` names the owner. See
  [Who owns a file](../../kdos/03-architecture/packaging.md#who-owns-a-file).

`<port> builds against <pkg>, installed without its development files`
: Run the `sudo kdos update install --dev …` the message names, then build again.

`Build failed`
: Read the output above the line. The source is still in `/var/cache/kpkg/work/<name>/`. Plain `kpkg`
  does not set the compiler flags KDOS is built with; see
  [Building with the tree's flags](local-rebuilds-and-march.md#building-with-the-trees-flags).

`kpkg check` reports `changed` files in `/usr`
: Something wrote over them. Find out what, then install the package again with
  `sudo env KPKG_FETCH=1 kpkg install -f <name>`.

`kpkg` waits and never finishes
: Another `kpkg` holds the database's lock. Find it with `pgrep -a kpkg`.

## Known gaps

- [A package built here is not counted against the root before its build](../../kdos/06-reference/known-gaps.md#a-package-built-here-is-not-counted-against-the-root-before-its-build)
- [`kdos restarts` tells replaced code from removed code by its path](../../kdos/06-reference/known-gaps.md#kdos-restarts-tells-replaced-code-from-removed-code-by-its-path)

## See also

- [Packaging](../../kdos/03-architecture/packaging.md): ports, packages, recipe hashes and the binary host
- [/etc/kpkg.conf](../../kdos/06-reference/configuration.md#etckpkgconf): every key
- [Updating](updating.md), [Local rebuilds and kdos march](local-rebuilds-and-march.md),
  [Signing keys and trust](signing-keys-and-trust.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 436.* Previous: [435. Firmware updates](firmware-updates.md) · [Contents](../README.md) · Next: [437. Updating](updating.md)
