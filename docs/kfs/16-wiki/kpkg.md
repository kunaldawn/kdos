# kpkg

[`kpkg`]{.idx} is the [package manager]{.idx} of KDOS: the program that installs software, removes
it, and keeps a record of which files belong to which piece of software. A *package* is one piece
of software, built and ready to install. A [*port*](../17-appendices/glossary.md#port) is the
directory that describes how to build one, and the files in it are its
[*recipe*](../17-appendices/glossary.md#recipe).

`kpkg` has two uses:

- The build of KDOS uses it to make every package from its port.
- The same program is on every installed system and on the live medium, the USB stick or disc
  that KDOS runs from without being installed. There it lists what is installed, checks the
  installed files against what was installed, removes packages, and builds and installs a port
  from the recipe tree at `/ports`.

This page is about that second use, on a running machine. Three related subjects have pages of
their own:

- Updating the whole system is [Updating](updating.md).
- Rebuilding a port with a recipe of your own is
  [Local rebuilds and kdos march](local-rebuilds-and-march.md).
- What `kpkg install` does step by step is
  [Anatomy of a kpkg install](../04-chroot/kpkg-install.md).

## Installation

You do not install `kpkg`. It is already on every image, and this section says how it gets there.

Building a port needs `kpkg`, so the first one cannot come from a port. The bootstrap step
`120_kpkg.sh` compiles it from `src/system/kdos-kpkg` and three of KDOS's own libraries, and
installs it as `/usr/bin/kpkg` with four symbolic links to it. A symbolic link is a name that
points at another file. [kpkg](../03-bootstrap/120-kpkg.md) in Part III describes the step.

`41_system` then builds the same sources as the [kdos-kpkg](#port-kdos-kpkg) package, which takes
ownership of those files. An update installs that package before the others, so they go in with
the `kpkg` of their own release.

That gives the one program five names. It looks at the name it was run under and acts on it:

| Name | Does |
|---|---|
| `kpkg` | The front end: every command below |
| [`kpkgadd`]{.idx} | Installs a package file that is already built |
| [`kpkgbuild`]{.idx} | Builds the port in the current directory into a package, and installs nothing |
| [`kpkgdel`]{.idx} | Removes packages |
| `kpkgdepends` | Prints the resolved install order, and nothing else |

Two more things `kpkg` uses are also on every image:

- **The recipe tree at `/ports`.** It holds each port's `kpkgbuild`, `build.sh` and patches,
  `ports/shelves`, `ports/sources.idx`, `ports/groups`, and KDOS's own programs under `/ports/src`.
  It holds no upstream source archive, which is the file of source code a project publishes
  ([105_ports](../15-image/105-ports.md) stages the tree).
- **The trust ring for prebuilt packages**, [`/etc/kdos/keys/`]{.idx term="/etc/kdos/keys"}. This
  is the directory of keys `kpkg` trusts. It comes from the base filesystem, `fs/etc/kdos/keys/`.

`kpkg` needs no service: nothing has to be running in the background for it to work. It downloads
sources with `curl`, which the [curl](#port-curl) port installs.

## Configuration

`kpkg` reads one configuration file, keeps one database, trusts the keys in one directory, and
takes a few settings from environment variables. This section covers each in turn.

### /etc/kpkg.conf

This file says where `kpkg` finds ports and where it keeps its trees. The bootstrap step copies it
into the root:

<!-- kfs:include script/phases/10_bootstrap/120_kpkg.sh lines=66-66 pin=67a31cf964ce -->

The file is `src/system/kdos-kpkg/kpkg.conf`:

<!-- kfs:include src/system/kdos-kpkg/kpkg.conf -->

Every line is `NAME="${VARIABLE:-default}"`. This form means: use the environment variable when
it is set, and the default otherwise. The variable is named after the key, except for `FACETS`,
whose variable is `KPKG_FACETS`.

`kpkg` reads the file as a key and a value, without running a shell. The variable wins over the
file, so one command can point `kpkg` somewhere else without editing anything:

```bash
PORT_REPO="/home/kdos/ports /ports/core" kpkg info foo
```

`PORT_REPO` is a list of directories. `kpkg` searches each one for a port at `<name>/`, and one
shelf down at `<shelf>/<name>/`. A [shelf](../17-appendices/glossary.md#shelf) is the subject
directory a port is filed under. The first directory that holds the name wins. The keys and their
limits are in [/etc/kpkg.conf](../../kdos/06-reference/configuration.md#etckpkgconf).

The `FACETS` key decides which classes of a package's files get installed. The file above says
`FACETS="${KPKG_FACETS:-all}"`, which is what the build uses. The image's copy says `run`
([The image stage](../15-image/017-stage.md#the-facets)). With `run`, an install on the medium, or
on a machine installed from it, leaves out these files of each package:

- its headers, static libraries, CMake and pkg-config files;
- man sections 0, 2 and 3;
- its manuals under `/usr/share/doc`, `info` and `gtk-doc`.

See [Development files](#development-files).

### The package database

The database is the record of what is installed. It lives in `/var/lib/kpkg/db/`, and only `kpkg`
itself writes it, as it installs and removes packages. Do not edit it by hand.

For each installed package it holds these files:

- `<name>`: the version and release, then every path the package owns.
- `.recipe/<name>`, `.pkgsha/<name>` and `.files/<name>` beside it.
- `.needs/<name>`: what the package's files need at run time.
- `.facets/<name>`: present for a package installed without its development and documentation
  files.

[The database entry](../04-chroot/kpkg-install.md#the-database-entry) shows the five files of one
package, and [`/var/lib/kpkg/`](../../kdos/06-reference/filesystem-and-ipc.md#varlibkpkg--the-host-package-database)
says what each file and the lock beside them hold.

### /etc/kdos/keys/

A signature shows that a file came from the holder of a particular key and has not changed since.
This directory holds the keys `kpkg` accepts a signature from. It uses them for a binary host's
index and for a package's own `.sig`. The image ships the directory with no key in it, only its
description:

<!-- kfs:include fs/etc/kdos/keys/README -->

The two subdirectories, `packs/` and `tree/`, are separate rings that `kpkg` does not read. They
belong to [Packs](packs.md) and [Updating](updating.md).

### Environment variables

Some settings change what `kpkg` does, rather than where its trees are. `kpkg` reads these from
the environment only. Two matter on a running machine:

- `KPKG_FETCH=1` lets a build download the sources it lacks.
- `KPKG_REQUIRE_SIG=1` refuses any package file without a good signature.

Two more name a different file or directory:

- `KPKG_CONF` names another configuration file.
- `KPKG_KEYRING` names another trusted-key directory.

`kpkg binhost` also reads the compiler variables `CC`, `CFLAGS`, `CXXFLAGS`, `LDFLAGS` and
`KDOS_TARGET`; see [Using a binary host](#using-a-binary-host). Every variable is in the table under
[kpkg](../../kdos/03-architecture/packaging.md#kpkg). The image sets none of them.

## Usage

In this section "the root" means the installed system's file tree, starting at `/`. "Running as
root" means running as the administrator account, which the examples do with `sudo`.

Every command that changes the root runs as root. The ones that only read it do not, except where
a file they read is root's own.

### Seeing what is installed

These commands only read, so the examples run them without `sudo`.

1. List every installed package with its version and release. `--json` prints the same list as
   JSON:

   ```bash
   kpkg list
   kpkg list --json
   ```

2. Show one package. For an installed package this prints its version, release, licence and file
   count. For one that is not installed, it prints the recipe's description, licence and
   `depends =` list, and `Status: not installed`:

   ```bash
   kpkg info zlib
   ```

   ```text
   Package: zlib
   Version: 1.4-1
   License: Zlib
   Files: 19
   ```

3. Find the package that owns a file. `kdos why` reads the database's own file lists. It prints the
   package, its version and its recipe, then any reason the system records for that path:

   ```bash
   kdos why /usr/bin/xz
   ```

   A path no package owns is reported as `none — provided by fs/ or 10_bootstrap, or not
   installed`. There are two reasons a file on the system can have no owner. The base filesystem
   is copied into the image rather than installed by a package. And `kpkg` and `kinstall` are
   compiled by `10_bootstrap` and are not packages either.

   You can also search the [manifest]{.idx} itself, the list of paths a package owns. This prints
   the database file of the package whose list has the path:

   ```bash
   grep -lx './usr/bin/xz' /var/lib/kpkg/db/*
   ```

4. Print a recipe's metadata as shell assignments, expanded:

   ```bash
   kpkg meta xz
   ```

### Checking the installed files

`kpkg check` tells you whether the files on disk are still the ones that were installed. It
compares the root with what was installed: every path a package's manifest lists, and the SHA-256
and mode of every regular file the package placed. A SHA-256 is a fingerprint computed from a
file's contents, and the mode is the file's permission bits.

1. Check one package, or all of them:

   ```bash
   sudo kpkg check openssh
   sudo kpkg check --all
   ```

2. Read the findings. Each line is one finding, and the exit status is the number the command
   hands back to the shell when it ends.

   - `missing`, `changed`, `mode` and `unreadable` lines are faults and make the exit status 1.
     The exception is an unreadable file under `/etc`, which counts like `config`.
   - A `config` line is a file under `/etc` that someone edited.
   - An `unowned` line (with `--all`) is a file under `/usr` or `/opt` that no package claims.
   - Neither of the last two changes the exit status.
   - A package that is not installed, or a usage error, exits 2.

   Every line but an `unowned` one names the package first, and the last line counts them:

   ```text
   libvirt: config ./etc/libvirt/qemu/networks/default.xml
   unowned ./usr/share/kdos/etc-pristine/image
   2107 packages checked: 0 missing, 0 changed, 0 mode, 25 config, 73 unowned
   ```

   That is the freshly booted image, and it exits 0. Three things explain what it prints:

   - Nothing is `missing`. The image leaves out the build's logs and caches but carries every
     directory a package claims under `/var/log` and `/var/cache`, empty
     ([110_iso](../15-image/110-iso.md)).
   - Its `config` lines are libvirt's network and filter files under `/etc/libvirt`. `libvirtd`
     rewrites them at its first start, so they differ from their recorded hashes.
   - The `unowned` ones are files the image steps write, such as the list of its own `/etc`.

   The meaning of each line is in
   [Checking an installed root](../../kdos/03-architecture/packaging.md#checking-an-installed-root).

3. Check another root, such as a mounted second slot, with `--root`. A
   [slot](../17-appendices/glossary.md#slot) is one of the two root filesystems, A and B, on an
   installed disk:

   ```bash
   sudo kpkg check --all --root /mnt/slot-b
   ```

4. Shape the output with three options:

   - `--brief` prints only the faults and the summary. It leaves the `config` and `unowned` lines
     off the terminal and still counts them in the summary.
   - `--log <file>` keeps every line in a file.
   - `--jobs <n>` sets how many processes hash the files. Without it `kpkg` uses one for each
     processor, and eight on a machine with eight or more processors; the output is the same for
     any number.

   Neither `--brief` nor `--log <file>` changes the exit status. `kdos update apply` checks a slot
   this way, with its list in `/var/log/kdos-update-check.log`:

   ```bash
   sudo kpkg check --all --brief --log /tmp/check.log --root /mnt/slot-b
   ```

### Development files

Some files in a package are used only when you build other software against it, or when you read
its manuals. The image installs each package without those files, and lists what it left out of
each one. You need them back before you compile a port on the machine.

1. See what a package was installed without:

   ```bash
   kpkg facets --list zlib
   ```

   ```text
   dev ./usr/include/zconf.h
   dev ./usr/include/zlib.h
   dev ./usr/lib/libz.a
   dev ./usr/lib/libz.so
   dev ./usr/lib/pkgconfig/zlib.pc
   dev ./usr/share/man/man3/zlib.3
   ```

   A package installed with every file prints `zlib: every facet installed`.

2. Bring them back. `kdos update install --dev` installs the package again, whole, from the
   release's binary host, and it stays whole across updates. A group name restores each member:

   ```bash
   sudo kdos update install --dev zlib
   ```

3. Strip them again, from one package or, with no name, from every package:

   ```bash
   sudo kpkg facets --strip zlib
   ```

   ```text
   ==> zlib: 6 files left out, 261K
   ==> facets: 1 package stripped, 267579 bytes (261K) freed
   ```

The rules, and the files each keeps a running program from losing, are in
[Facets](../../kdos/03-architecture/packaging.md#facets).

### What a package needs at run time

Use this to find out which other packages a package depends on once it is installed and running.
Each install records what the package's files need at run time:

- the libraries its programs link;
- the interpreters its scripts name;
- the QML modules and Python packages they import;
- what its recipe's `runtime =` line names.

1. Print the record, and which installed package provides each line:

   ```bash
   kpkg needs --resolve kirigami
   ```

   ```text
   qml QtQuick qt6-qtdeclarative
   qml org.kde.kitemmodels kitemmodels
   so libQt6Core.so.6 qt6-qtbase
   so libc.so musl
   ```

   A line ending `(nothing)` is an edge, one recorded need, that nothing installed provides, and
   the command then exits 1.
   A line ending `(unowned)` is a file no package claims.

2. A package installed before records were kept prints `no run-time needs recorded`. Measure it
   from its installed files instead. This writes nothing:

   ```bash
   kpkg needs --scan zlib
   ```

What each kind of line is found in, and how the image uses the records to prove its base, is in
[Run-time needs](../../kdos/03-architecture/packaging.md#run-time-needs).

### Building and installing a port

This is how you compile a piece of software on your own machine from its recipe and install the
result. The example port is `pv`.

On a running machine a port is built from `/ports` with its sources fetched over the network,
because `/ports` holds no [source archive]{.idx}. Two things follow:

- The build needs the network.
- It compiles on the machine against the headers and libraries of what it depends on, which the
  image left out ([Development files](#development-files)). Restore them first, as step 2 does.

Before you start, three notes on what to expect:

- The image carries only the base, and `pv` is not in it, so these steps work as written. An image
  built with `KDOS_IMAGE=full` carries every port, `pv` among them: remove it first with
  `sudo kpkg remove pv`.
- For a port that is installed, step 1 prints an empty line and step 4 prints `Nothing to do`.
- These steps are kpkg alone. `kdos update install --source <port>` does the same build and also
  records the port in the world set and its route in `/var/lib/kdos/origin`, so updates keep it
  and build it here again (see [Installing software](updating.md#installing-software)). The world
  set is the list of packages somebody asked for, which an update installs again.

1. Look at what would be built. `kpkgdepends` prints the install order, leaving out every package
   that is already installed, so with `ncurses` present it prints `pv` alone:

   ```bash
   kpkgdepends pv
   ```

2. Install the build tools the base does not carry, `binutils` and `make` among them. Then
   restore the development files of what `pv` compiles against: `ncurses`, which its recipe
   names, and `musl`, `linux` and `gcc`, which every compile reads. `kpkg install` refuses until
   they are back, and names them. `--dev --deps pv` restores that closure, the set listed above,
   though `pv` itself is not installed:

   ```bash
   sudo kdos update install build-tools
   sudo kdos update install --dev --deps pv
   ```

   `kdos update install --source pv` does this step itself.

3. Fetch the sources of the port. `kpkg fetch` looks at each file the recipe hashes and the
   machine lacks. It takes the file from the KDOS source archive first and from the recipe's own
   URL second. It keeps a copy in [`/var/cache/kpkg/sources`]{.idx} only when the copy matches the
   recipe's `sha256 =`:

   ```bash
   sudo kpkg fetch pv
   ```

   ```text
   ==> Fetching pv-1.12.7.tar.gz from the archive (sources-2)
   ```

   It exits 0 when every source is present, 1 when one could not be had, and 3 when nothing could
   be reached at all. See
   [Fetching sources on a machine](../../kdos/03-architecture/packaging.md#fetching-sources-on-a-machine).

4. Build and install it. With `KPKG_FETCH=1` the port, and each dependency built on the way,
   fetches whatever sources are still missing as `kpkg` reaches it. `sudo env` passes that
   variable to `kpkg` as it runs as root:

   ```bash
   sudo env KPKG_FETCH=1 kpkg install pv
   ```

   The build's output scrolls past, then `==> Package created:
   /var/cache/kpkg/packages/pv-1.12.7-2.tar.xz`, `==> Installing pv-1.12.7-2`, and
   `==> Package 'pv' installed successfully`. On an eight-thread virtual machine this takes about
   12 seconds. `--keep-cache` keeps the package file for a later `kpkgadd`.

5. Confirm the result. The first command shows the installed package and the second checks its
   files:

   ```bash
   kpkg info pv
   kpkg check pv
   ```

   ```text
   1 package checked: 0 missing, 0 changed, 0 mode, 0 config
   ```

On a running system an installed package counts as current whatever its recipe says. So
`kpkg install` of an installed port prints `Nothing to do` and builds nothing. `-f` rebuilds the
named ports. Even then a dependency is built only when it is not installed, and the walk stops at
an installed package, so nothing beneath one is built:

```bash
sudo env KPKG_FETCH=1 kpkg install -f pv
```

### Removing a package

```bash
sudo kpkg remove pv
```

`kpkg remove` is `kpkgdel`. It does three things:

- It removes the files in the package's manifest that no other package claims.
- It removes every directory of the package that is left empty.
- It drops the package's lines from the world set and the origin record, `/var/lib/kdos/world`
  and `/var/lib/kdos/origin`, so the next `kdos update` does not install it again.

The removal reaches only the running root. If an update is already waiting in the other A/B slot,
the package is still installed there, so run `kpkg remove` again after booting into it.

`kpkg remove` does not check reverse dependencies, the packages that depend on the one you remove:
`kpkg remove bash` removes bash. Before removing a library, list the recipes whose `depends =`
names it. This command prints the recipe file of each port that depends on `zstd`:

```bash
awk '$1 == "depends" { for (i = 3; i <= NF; i++) if ($i == "zstd") print FILENAME }' \
    /ports/core/*/*/kpkgbuild /ports/src/*/*/kpkgbuild
```

### Installing a prebuilt package

A package file that is already built can be installed without compiling anything. Such a file is
built elsewhere by `kpkgbuild`, or kept in `/var/cache/kpkg/packages` by
`kpkg install --keep-cache`. It is installed with `kpkgadd`. Its name is
`<name>-<version>-<release>.tar.xz`:

```bash
sudo kpkgadd /media/stick/pv-<version>-<release>.tar.xz
```

What `kpkgadd` does about a signature depends on what it finds:

- When a `.sig` file lies beside the package and `/etc/kdos/keys/` holds a key, `kpkgadd` verifies
  it and refuses a package whose signature does not verify.
- A package with no `.sig`, or a `.sig` with no key in the ring to check it, is installed, unless
  `KPKG_REQUIRE_SIG=1` is set. With that variable set, the package is refused with
  `<file>: signature check FAILED — not installing`.

### Using a binary host

A [binary host]{.idx} is a directory of prebuilt packages with a signed index, `PACKAGES`. It lets
a machine install a package that was compiled elsewhere.

A release's binhost, the short name for its binary host, is the package repository of that
release. `kdos update install` installs from it with every dependency, recording what it installed
(see
[Installing software](updating.md#installing-software)). This section uses a binary host by hand,
with kpkg alone.

A build machine writes a binary host to `build/binhost/` with `make build KDOS_MAKE_BINHOST=1`.
[010_binhost](../15-image/010-binhost.md) indexes and signs it, and puts the public key beside the
index as `kdos-binhost.pub`. The [full offline ISO](../15-image/112-offline.md) carries that
directory at `/mnt/iso/sources/binhost`, and so does a medium built with `KDOS_ISO_SOURCES=1`.

1. Have a public key for the index. For a binary host the build wrote, it is `kdos-binhost.pub`
   in the same directory. For a directory of packages of your own, make a key once and sign the
   index with it. `kpkg keygen` writes `builder.key`, mode `0600`, and `builder.pub` into the
   current directory and prints the key's id:

   ```bash
   kpkg keygen builder
   kpkg index /mnt/binhost --sign builder.key
   ```

2. On each client, trust the key by copying its public half into the ring (`builder.pub` for a
   key of your own):

   ```bash
   sudo cp /mnt/binhost/kdos-binhost.pub /etc/kdos/keys/
   ```

3. Check the index:

   ```bash
   kpkg verify-index /mnt/binhost
   ```

4. Install a package from it, with the compiler variables the index was written under.

   `kpkg binhost` compares a build-configuration hash, a fingerprint of how the packages were
   compiled. It takes the hash from `CC`, `CFLAGS`, `CXXFLAGS`, `LDFLAGS` and `KDOS_TARGET` in its
   own environment, with the version `$CC -dumpversion` prints. A binary host the build wrote was
   indexed under `script/env/chroot.env` of the tree that built it, which sets `CC=gcc` and the
   three flag variables and leaves `KDOS_TARGET` unset. Export those values, copied from that
   file, and pass them through `sudo`:

   ```bash
   sudo env CC="$CC" CFLAGS="$CFLAGS" CXXFLAGS="$CXXFLAGS" LDFLAGS="$LDFLAGS" \
       kpkg binhost /mnt/binhost zlib
   ```

   When you type the command at a shell with none of them set, it answers every package with
   `==> <name>: different build config (<hash>... vs <hash>...) — build from source`.

`kpkg binhost` uses a package only when its architecture, its build-configuration hash and its
[recipe hash]{.idx} all equal this machine's. The recipe hash is a fingerprint of the port's
recipe. `kpkg binhost` installs the one package named and nothing it depends on. It records the
recipe hash it matched, as `kpkg install` records the hash of what it built.

The full form is `kpkg binhost [--root <path>] <dir> <port> [--dry-run] [--insecure]`:

- `--root` installs into another root, as it does for `kpkg install`.
- `--dry-run` says what it would do.
- An option it does not know, or a second port, is refused with exit 1.

Its exit status says what happened:

| Exit | Meaning |
|---|---|
| 0 | It used the package |
| 1 | Nothing matched (build from source instead) |
| 2 | It refused: no index (`ERROR: no index at <dir>/PACKAGES`), no trusted key, a failed verification, or a package whose checksum does not match the index |

As shipped the ring is empty, so until step 2 `kpkg verify-index` answers
`ERROR: no trusted keys in /etc/kdos/keys` and exits 2. See
[The binary host](../../kdos/03-architecture/packaging.md#the-binary-host) and
[`B:` — the build-config hash](../../kdos/03-architecture/packaging.md#b--the-build-config-hash).

### On the live medium

`kpkg` works the same on the live medium, with one difference. The root it installs into is an
overlay held in RAM, a writable layer over the read-only system. Everything `kpkg` installs or
removes is therefore gone at power-off, unless the medium has a persistence store (`kdos persist`;
see [kdos persist](../../kdos/04-programs/kdos-command.md#kdos-persist)).

A large build on the live medium also compiles into RAM: `/var/cache/kpkg/work` is on the same
overlay.

## Tips

- `kpkg help` prints the full command list. `kpkg` has no update command. `kdos update` updates
  the system and installs software the base leaves out ([Updating](updating.md)).
- `kpkg install --root DIR <port>` installs into another root, such as a mounted target or a
  second slot, and `kpkg list --root DIR` lists one. The usage is `kpkg [--root <path>] <command>
  [options]`, and these rules apply:
  - `--root` may come before the command word or among its options.
  - A `-` word before the command that `kpkg help` does not list under Options prints
    `kpkg: unknown option '<word>' — try: kpkg help` and exits 2.
  - Only `install`, `remove`, `list`, `info`, `check`, `facets`, `needs` and `binhost` read a
    root. A leading `--root` before any other command prints
    `kpkg: option '--root' is not for '<command>' — try: kpkg help` and exits 2.
  - An install-only option before a command other than `install` is refused the same way.
- `kpkg check` reads the record taken after the package's install hook ran, so a mode a hook sets
  is not a finding. An install hook is a script a package runs when it is installed.
- A failed `kpkg` build leaves its work directory, `/var/cache/kpkg/work/<name>`, for you to look
  at. The next build of the same port empties it; delete it yourself to reclaim the space. A build
  `kdos update` starts, for `install --source`, `install --dev` or an `apply` that builds, removes
  it instead (`KPKG_CLEAN_FAILED`; see
  [Installing host software](../../kdos/02-user-guide/administration.md#installing-host-software)).
  A build stopped or killed keeps it either way.
- Python software that is not a port goes in a virtual environment, `python3 -m venv DIR`. The
  system's `site-packages` belongs to `kpkg`, and `pip install` outside an environment is refused
  with `error: externally-managed-environment`, whose text suggests `python3 -m venv ~/.venvs/NAME`.
- `kpkg check` run as an ordinary user cannot read a file only root may read, and reports it as
  `unreadable`. A line such as `openssh: unreadable ./usr/lib/openssh/ssh-keysign` says nothing
  about the file. Run the check with `sudo` to check those files.
- `/var/cache/kpkg` does not exist on a fresh image; the first `kpkg fetch` or build makes it.

## Troubleshooting

Each entry below is a message or a symptom, followed by what it means and what to do.

`sha256 MISMATCH for <file>`
: The copy of a source does not hash to the recipe's `sha256 =`, so it is not the file the recipe
  names. Delete it from `/var/cache/kpkg/sources` and fetch it again with
  `sudo kpkg fetch <port>`. A second mismatch means the archive and upstream both serve a
  different file from the one the recipe names.

`ERROR: Source not found: <file> (checked /ports/core/<shelf>/<name> and /var/cache/kpkg/sources)`
: The build reached a port whose source is not on the machine, and `KPKG_FETCH=1` was not set, so
  it did not download it. Run `sudo kpkg fetch <name>`, or repeat the install with
  `sudo env KPKG_FETCH=1`. A dependency that has to be built on the way, for example under
  `--root` into an empty root, stops the same way.

`No sha256 for <file> in the recipe`
: The recipe names a source it gives no hash for, and `kpkg` refuses to unpack it. The recipe is
  wrong; see [Checksums](../../kdos/05-developer/writing-ports.md#checksums).

`kpkg fetch` exits 3
: Nothing could be reached. Check the network with `nmcli general status` and try again.

`kpkg fetch` exits 1
: Neither the archive nor the recipe's upstream URL gave a copy with the recipe's hash. The file
  has to come from somewhere else. One such place is a medium built with `KDOS_ISO_SOURCES=1`,
  which holds every source beside its recipe under
  `/mnt/iso/sources/ports/core/<shelf>/<name>/`. Copy the file into `/var/cache/kpkg/sources`.

`ERROR: File conflict detected`
: The package holds a path another installed package owns. `kpkg` takes such a path only when the
  recipe names the owner in `replaces =`; see
  [Who owns a file](../../kdos/03-architecture/packaging.md#who-owns-a-file). Find the owner with
  `kdos why <path>`.

`Nothing to do`
: Every port named is installed, and on a running system that is enough. Add `-f` to rebuild it.

`ERROR: <port> builds against <pkg>, installed without its development files`
: The image left out the headers and libraries the build needs. Run the
  `sudo kdos update install --dev <pkg>...` the message names, then the install again. See
  [Development files](#development-files).

`ERROR: Build failed`
: Read the build's output above the line; the unpacked source is still in
  `/var/cache/kpkg/work/<name>/`. A build on a running machine does not get the compiler flags the
  tree's build sets; see
  [Local rebuilds and kdos march](local-rebuilds-and-march.md#troubleshooting).

`kpkg check` reports `changed` files under `/usr`
: Something wrote over a package's file. Rebuild that package with
  `sudo env KPKG_FETCH=1 kpkg install -f <name>`, and find what wrote it before trusting the root.

A `kpkg install` or `kpkg remove` waits and never finishes
: Another `kpkgadd` or `kpkgdel` holds the database's lock, `/var/lib/kpkg/db/.lock`. The lock
  lets one of them change the database at a time. Find the one that holds it with
  `pgrep -a kpkg`, which lists the running processes whose name contains `kpkg`. An install hook
  that runs `kpkg` itself waits on its own installer for ever.

## Known gaps

- [No published release's update has been applied to an installed machine](../../kdos/06-reference/known-gaps.md#no-published-releases-update-has-been-applied-to-an-installed-machine)
- `kpkg` has no `update` command: `kpkg update` prints
  `kpkg: unknown command 'update' — try: kpkg help` and exits 2. Updating is `kdos update`; see
  [Packaging](../../kdos/06-reference/command-index.md#packaging) in the command index.

## See also

- [Packaging](../../kdos/03-architecture/packaging.md): ports, packages, the solver, the recipe hash and the binary host
- [Anatomy of a kpkg install](../04-chroot/kpkg-install.md): one `kpkg install` followed from start to finish
- [kpkg](../03-bootstrap/120-kpkg.md): how the bootstrap compiles it
- [/etc/kpkg.conf](../../kdos/06-reference/configuration.md#etckpkgconf): every key
- [Updating](updating.md), [Local rebuilds and kdos march](local-rebuilds-and-march.md): the two wiki pages built on it

<!-- book-nav -->
---

*Part XVI. System administration, chapter 434.* Previous: [433. Firmware updates](firmware-updates.md) · [Contents](../README.md) · Next: [435. Updating](updating.md)
