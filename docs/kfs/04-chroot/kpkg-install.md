# Anatomy of a kpkg install

This chapter follows one package through its whole build and install, so that you know what
happens every time the book says a package is installed. Every package page in the book stands
for the steps shown here.

From `20_selfhost` on, one command builds and installs every package of KDOS. It is
`kpkg install <port>`, and it runs inside the [chroot](../17-appendices/glossary.md#chroot), the
directory tree the build treats as its root. The build runs it once for every
[port](../17-appendices/glossary.md#port), a few thousand times over.

The example is a real port: [pv](#port-pv), a small tool that shows the progress of data through
a pipe. The chapter covers, in order:

- the port's two files;
- what kpkg decides before it builds anything;
- each of the steps that turn the source into a package;
- how kpkgadd installs that package;
- the entry the package database is left with.

## The port

A port is a directory that holds everything kpkg needs to build one package. `pv` is filed on the
`cli` [shelf](../17-appendices/glossary.md#shelf), so its port is the directory
`ports/core/cli/pv/`. In the chroot the same directory is `/ports/core/cli/pv`.

git tracks two files in it. The first is the [recipe](../17-appendices/glossary.md#recipe),
[`kpkgbuild`]{.idx}. It is metadata that kpkg parses and never runs:

<!-- kfs:include ports/core/cli/pv/kpkgbuild -->

The second is [`build.sh`]{.idx}, the only part of a port that is a shell script:

<!-- kfs:include ports/core/cli/pv/build.sh -->

The third file in the directory is the source itself, `pv-1.12.7.tar.gz`. `make fetch` put it
there and git does not track it; see [Sources and the archive](../01-preparing/sources.md).

`pv` is installed by `41_system`. That [phase](../17-appendices/glossary.md#phase) has a list for
the `cli` shelf, `script/phases/41_system/packages.d/cli.txt`, and the list names `pv`. When the
phase runs, kdosbuild, the program that orders and runs the build, makes `pv` one
[step](../17-appendices/glossary.md#step). The step's command is the one the package page for `pv`
gives. It runs from the top of the repository, in the container:

```bash
script/chroot/exec.sh bash -c 'source script/phases/41_system/phase.env && kpkg install pv'
```

[Entering the chroot](entering.md) explains the first half of that command. The rest of this
chapter explains the second half: `kpkg install pv`, run as root in `/kdos` inside the chroot,
with the `41_system` environment loaded.

## What kpkg prints

The outline comes first, and the detail after it. These are the lines kpkg itself prints for
`pv`. Each starts with `==>`, and they are in the order a serial `kpkg install pv` prints them.

The build's own output, which is the configure checks and the compiler lines, falls between
`Building pv-1.12.7-2...` and `Creating package...`. It is left out here:

```text
==> Resolving dependencies...
==> Packages to install: pv
==> Building pv...
==> Preparing...
==> Extracting pv-1.12.7.tar.gz with stripping...
==> Refreshed 2 config.guess/config.sub from automake (2026-05-17)
==> Building pv-1.12.7-2...
==> Creating package...
==> Checking the staged tree...
==> Packaged pv: 0 MB in 0.1 s
==> Cleaning up...
==> Package created: /var/cache/kpkg/packages/pv-1.12.7-2.tar.xz
==> Installing pv-1.12.7-2
==> index skipped: man
==> Package 'pv' installed successfully
==> Removing cached package /var/cache/kpkg/packages/pv-1.12.7-2.tar.xz...
```

All of it goes to the step's log, `build/logs/41_system/<NNNN>_pv.install.log`, in the order it
was written. The order holds because kpkg's standard output is line-buffered wherever it goes,
which means each line is written out as soon as it is complete. Each of kpkg's own lines is
therefore out before the build it forks, a child process, writes to the same descriptor.

## Deciding: resolution and the recipe hash

Before it builds anything, kpkg works out which ports need building at all. This section explains
how it decides, because the same decision is what lets a later build skip a port you have not
touched.

### What counts as current

`Resolving dependencies...` asks a solver for the install order of `pv` and everything it depends
on. A solver here is the code that turns a list of ports into the order they must be installed in.
It is the same solver [`kpkgdepends`](../17-appendices/glossary.md#kpkgdepends) uses. The order
leaves out every port that is already installed and current.

**Current** means that the hash of the port's recipe as it stands now equals the hash recorded when
the package was installed. A hash is a short fingerprint computed from a file's contents, so a
changed file gives a different hash. A package with no recorded hash counts as current, because an
unknown hash is not evidence of a change.

The phase environment sets `KPKG_STRICT_RECIPE=1`, which turns that comparison on. Without it, as
on a running system, an installed package counts as current whatever its recipe says.

`pv` depends on [`ncurses`]{.idx}. `30_foundation` installed `ncurses` long before, and its recipe
has not changed, so `ncurses` is dropped and the order is `pv` alone: `Packages to install: pv`.
On a tree where `pv` itself is installed and current, the order is empty and kpkg prints
`Nothing to do`. The same command with the database hidden shows the whole order instead, as
[Entering the chroot](entering.md#a-shell-in-the-chroot) shows.

### What the recipe hash covers

The **[recipe hash]{.idx}** is a SHA-256 over these files:

- `kpkgbuild`, `build.sh`, any `postinstall.sh` and every patch;
- every other file in the port directory that no `sha256 =` line names, except `kfs.md`, the
  port's note for this book (see
  [the recipe hash](../../kdos/03-architecture/packaging.md#e--the-recipe-hash)).

The source tarball is not hashed again, because its own `sha256 =` line already pins it. For `pv`,
the hashed files are the two shown above.

Editing either file is therefore enough for the next build to rebuild the port without being told
to, and editing nothing is enough for it to be skipped.

kpkg takes the hash before it starts building and records it only after the install succeeds. Two
things follow. A build that fails part-way records nothing. An edit made during the build is seen
as a change on the next run.

The rules, and what a port of KDOS's own hashes, are in
[Deciding what to rebuild](../../kdos/03-architecture/packaging.md#deciding-what-to-rebuild).

### The package store and forced builds

With `KDOS_PKG_STORE` on, kpkg also computes the port's key in the [package store]{.idx} at this
point. When the store holds a package with that key, kpkg installs it in place of everything up to
[Adopting](#adopting-kpkgadd) below, and prints `Reusing pv from the store` with the start of the
key.

`Building pv...` starts the build proper. `kpkg install -f pv` would print
`Rebuilding pv (forced)...` instead, and build `pv` whether it is current or not.

Only the ports named on the command line are forced, never their dependencies. A dependency is
ordered only when it is not installed at its current recipe, and the walk stops at an installed
one. With ncurses current, `Packages to install` lists `pv` alone.

## Building

The build turns the source tarball into a package file in four steps: verify, unpack, build and
package. kpkg now works in the port directory, `/ports/core/cli/pv`.

It first parses `kpkgbuild` again. It refuses a recipe with no `name`, `version` or `release`, and
one with no `build.sh` beside it.

It then sets the umask to 022. The umask is the setting that takes permission bits away from each
new file a process creates. With it fixed, every file the build creates without an explicit mode
gets the same mode on every machine.

### Verify

This step checks that each source file is the one the recipe expects, before anything is unpacked.

kpkg hashes every file a `sha256 =` line names, if the file is in the port directory or in kpkg's
own source directory, `/var/cache/kpkg/sources`. A mismatch stops the build with
`sha256 MISMATCH for <file>` and both hashes. For `pv` this is the equivalent of:

```bash
cd /ports/core/cli/pv
echo '5326ed7ee95ef18039390c0b17891ac28985ac7c7a4235070fab767c1fe37bd8  pv-1.12.7.tar.gz' | sha256sum -c -
```

A source that the recipe names but gives no hash for is refused when it is about to be unpacked,
with `No sha256 for <file> in the recipe`. See
[Checksums](../../kdos/05-developer/writing-ports.md#checksums).

### Unpack

This step gives the build a clean place to work and puts the source in it.

`Preparing...` empties the port's work directory and creates the two directories the build uses:

```bash
rm -rf /var/cache/kpkg/work/pv
mkdir -p /var/cache/kpkg/work/pv/pv-1.12.7 /var/cache/kpkg/work/pv/pkg
```

`Extracting pv-1.12.7.tar.gz with stripping...` unpacks the first source into the first of them.
It drops the archive's own top directory:

```bash
tar --no-same-permissions --warning=no-unknown-keyword \
    -xf pv-1.12.7.tar.gz -C /var/cache/kpkg/work/pv/pv-1.12.7 --strip-components=1
```

The two options at the start do this:

- `--no-same-permissions` makes tar apply the umask to every mode in the archive. As root, tar
  otherwise would not. With the option, a world-writable file in an upstream tarball does not
  become one in the package.
- `--warning=no-unknown-keyword` silences tar about the extra header fields that archives made by
  `git archive` or `bsdtar` carry.

Other kinds of source are handled differently. A second tarball, in a recipe with more than one,
would be unpacked unstripped into `/var/cache/kpkg/work/pv`. A source that is not a tarball would
be copied into the source directory as it is.

`Refreshed 2 config.guess/config.sub from automake (2026-05-17)` comes next. `config.guess` and
`config.sub` are the scripts an autotools source tree uses to work out and name the kind of
machine it is being built on and for. Autotools is the GNU build system, whose `configure` script
adapts a source tree to the machine before `make` compiles it.

kpkg replaces every `config.guess` and `config.sub` in the unpacked source that is older than
automake's own with automake's. It does so because an old one does not know the `musl` target and
names the machine as a glibc one. musl and glibc are two C libraries, and KDOS is built on musl.

Age is judged by the `timestamp=` line each script carries, and the date printed is that of
automake's copies. `pv`'s tarball carried two older ones.

### Build

This step runs the port's own script, which compiles the program and installs it into an empty
directory.

`Building pv-1.12.7-2...` runs `build.sh`. kpkg does not run the file directly. It hands bash a
short script of its own, which sets the recipe's values as shell variables and then sources
`build.sh`, that is, reads and runs it, in a subshell under `set -e`. For `pv` that script is:

```bash
[ -f "$KPKG_CONF" ] && . "$KPKG_CONF" || true
name='pv'
version='1.12.7'
release='2'
source='https://codeberg.org/ivarch/pv/releases/download/v1.12.7/pv-1.12.7.tar.gz'
sha256='5326ed7ee95ef18039390c0b17891ac28985ac7c7a4235070fab767c1fe37bd8  pv-1.12.7.tar.gz'
PKGNAME=pv-1.12.7-2.tar.xz
PORT_SRC=/ports/core/cli/pv
SRC_ROOT=/var/cache/kpkg/work/pv
SRC=/var/cache/kpkg/work/pv/pv-1.12.7
PKG=/var/cache/kpkg/work/pv/pkg
cd "$SRC"
( set -e; . "$PORT_SRC/build.sh" )
```

The lines mean this:

- `KPKG_CONF` is kpkg's configuration file, `/etc/kpkg.conf`.
- The five values from `name` to `sha256` are the recipe's own, as `kpkg meta pv` prints them,
  expanded and single-quoted. A recipe's helper variables would follow them.
- The descriptive keys, `description`, `homepage`, `license` and `depends`, are not passed to the
  build.
- `PORT_SRC` is the port directory.
- `SRC` is the unpacked source, and the working directory.
- `PKG` is the empty staging directory the build installs into.

They are shell variables, not exported ones, so the programs the build runs do not see them.

`set -e` stops the build at the first command that fails. There is no `set -o pipefail` and no
`set -u`, so a failure in the middle of a pipeline is not caught, and an unset variable is empty.
See [build.sh](../../kdos/05-developer/writing-ports.md#buildsh).

`pv`'s own `build.sh` is the ordinary three steps of an autotools package, configure, make and
make install, and one line that installs the licence. The environment the phase loaded supplies
the compiler (`CC=gcc`), the release flags in `CFLAGS` and `LDFLAGS`, and the job count in
`MAKEFLAGS`, so none of them appears in the recipe.

#### The meaning of the configure options

`--prefix=/usr`
:   Install under `/usr`, as every package of KDOS does. The chroot's environment names a site
    file in `CONFIG_SITE`. That file places in `/etc` and `/var` the configuration that an
    autotools package would put under `/usr/etc` and `/usr/var`.

`--disable-static`
:   Keep the program linked dynamically against the C library and ncurses, so that it loads them
    when it starts. In `pv`'s configure, `--enable-static` adds `-static` and links the program
    statically.

`--with-ncurses`
:   Look up the terminal's size and capabilities through ncurses, the one dependency the recipe
    names. The link line in the log ends in `-lncurses`.

`--disable-nls`
:   Build no message catalogues, the files that hold a program's translated messages. KDOS ships
    English only; kpkg removes every non-English catalogue from a package anyway, and this saves
    building them.

`make DESTDIR=$PKG install`
:   Install into the staging directory rather than into the live root. Nothing a build does touches
    the root itself; the files reach it only when kpkgadd installs the package.

`install -Dm644 docs/COPYING "$PKG/usr/share/licenses/$name/COPYING"`
:   Put the licence text where every package's licence goes. kpkg copies licence files only from
    the top of the source tree, and `pv` keeps its `COPYING` under `docs/`.

### Package

This step turns the staging directory into one compressed archive, the package.

`Creating package...` starts it. For every port, kpkg first does the same tidying, so that no
recipe has to:

- It adds a `postinstall.sh` from the port directory, when there is one, as `.POSTINSTALL` at the
  top of the staging tree. `pv` has none.
- It deletes libtool's `.la` files, the info directory index `usr/share/info/dir`,
  `usr/share/applications/mimeinfo.cache` and every `fonts.dir`. Each is either wrong on the
  target or an index over every package's files, which kpkgadd rebuilds from what is installed.
- It copies the licence files from the top of the source tree (`LICENSE`, `COPYING`, `NOTICE` and
  the like) into `usr/share/licenses/<name>/`. `pv` keeps its `COPYING` under `docs/`, not at the
  top, so kpkg finds none there. The last line of `pv`'s `build.sh` installs it into
  `usr/share/licenses/pv/` itself, and `make install` puts a second copy in `usr/share/doc/pv/`.
  A recipe with no source whose licence names MIT is KDOS's own, and its package gets
  `usr/share/licenses/<name>/LICENSE` as a link to KDOS's text, `../kdos/LICENSE`.
- It removes HTML and PDF manuals and every non-English message catalogue, handbook and manual page;
  see [Size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy).
- It strips the symbol table from any executable or shared library over 32 MiB, and compiles the
  bytecode of any Python modules the package ships.

`Checking the staged tree...` is the package lint. It reads the tree that is about to be archived
and refuses the package for a fault no later step could repair:

- a file outside the directories a root has;
- a mode that is wrong for its place;
- a broken `.pc` file, the kind of file pkg-config reads to tell a build how to use a library;
- an executable stack, which is stack memory that the program is allowed to run code from;
- an RPATH, a library search path recorded inside a program, that points into the build
  directories.

See [The package lint](../../kdos/03-architecture/packaging.md#the-package-lint).

The staging tree is then rolled into the package. The command is written so that the same tree
gives the same bytes on any machine:

```bash
tar --sort=name --format=gnu --numeric-owner --owner=0 --group=0 \
    --mtime=@$SOURCE_DATE_EPOCH \
    --use-compress-program='xz -0 -T0 --block-size=8MiB --no-adjust' \
    -cf /var/cache/kpkg/packages/pv-1.12.7-2.tar.xz.part -C /var/cache/kpkg/work/pv/pkg .
```

Each part of the command removes something that could differ between two machines:

- `--sort=name` fixes the order of the entries, which a directory listing does not.
- `--owner=0`, `--group=0` and `--numeric-owner` record every file as root's, by number.
- `--mtime` gives every entry the time in `SOURCE_DATE_EPOCH`, which the phase environment fixes.
- `--format=gnu` holds long paths without the clock times a pax header, the extended header of
  the POSIX tar format, would add.
- The compressor and its settings are fixed, and kpkg removes `XZ_OPT` and `XZ_DEFAULTS` from the
  environment while it runs.

The compression level depends on what happens to the package afterwards. A package that is
installed and then deleted, as every package of an ordinary build is, is compressed with `xz -0`.
One that is kept, with `KDOS_MAKE_BINHOST=1`, is compressed with `xz -9 --block-size=32MiB`
instead.

The archive is written to a `.part` file and renamed only when tar succeeds, so a package under
its final name is always complete. See
[Reproducible packages](../../kdos/03-architecture/packaging.md#reproducible-packages).

`Packaged pv: 0 MB in 0.1 s` reports the staged size and the time the roll took; `pv` stages less
than a megabyte. `Cleaning up...` removes `/var/cache/kpkg/work/pv` again.

## Adopting: kpkgadd

Up to here nothing has touched the root. This step puts the package's files there and records
them. kpkg hands the package to kpkgadd, the part of kpkg that installs a built package. In order,
it:

1. Checks the package's signature when a `.sig` file lies beside it. A locally built package has
   none, which is allowed; a signature that does not verify stops the install.
2. Reads the name, version and release back from the file name, and prints
   `Installing pv-1.12.7-2`. When an older `pv` is installed it prints
   `Upgrading pv (<old> => <new>)` with both versions.
3. Unpacks the package into a staging directory under `/var/tmp`. That directory is on the root's
   own filesystem, so that placing a file is a rename. The unpacking uses `tar -xp`, so that every
   mode comes out as packed. That includes the setuid and setgid bits, which make a program run as
   the file's owner or group. xz decodes with one thread, which
   keeps a large package installable on a machine with little memory.
4. Takes the package database's lock, `/var/lib/kpkg/db/.lock`, and checks every path in the
   package against every other package's. A path another package owns is refused, with
   `File conflict detected`, unless the recipe names that package in `replaces =`. See
   [Who owns a file](../../kdos/03-architecture/packaging.md#who-owns-a-file).
5. Places every file by renaming it into the root, without a line per file. When the version and
   release going in are the ones already installed, as in a forced reinstall, a file whose size,
   mode, owner and bytes already match is left where it is. Programs that have it open then keep a
   live file, and the install says `Keeping <n> unchanged files in place`. On an upgrade it removes
   the files the old version had and the new one does not.
6. Writes the database entry and the package file's hash. After any `.POSTINSTALL` hook has run,
   it writes the record of each placed file's hash and mode and the record of what the files need
   at run time.
7. Rebuilds the shared indexes the package's paths feed, such as the GSettings schemas, the MIME
   database, the font cache or the manual index. `pv` installs a manual page, so the manual index
   is due. The build sets `KPKG_SKIP_INDEX=man`, because `70_image` writes that index from scratch,
   and the line says `index skipped: man`. See
   [Shared indexes](../../kdos/05-developer/writing-ports.md#shared-indexes).

`Package 'pv' installed successfully` ends the install. Back in `kpkg install`, three things
happen. The recipe hash taken before the build is recorded. The package is copied into the package
store when the store is on. The package file is deleted: `Removing cached package`.

## The database entry

The package database is how kpkg knows what is installed. Besides the files in the root, what is
left of the whole operation is five small files under `/var/lib/kpkg/db/`. This section goes
through each of them.

### The list of paths

In the chroot, this command prints the first of the five:

```bash
cat /var/lib/kpkg/db/pv
```

```text
1.12.7 2
./
./usr/
./usr/bin/
./usr/bin/pv
./usr/share/
./usr/share/doc/
./usr/share/doc/pv/
./usr/share/doc/pv/ACKNOWLEDGEMENTS.md
./usr/share/doc/pv/CONTRIBUTING.md
./usr/share/doc/pv/COPYING
./usr/share/doc/pv/DEVELOPERS.md
./usr/share/doc/pv/INSTALL
./usr/share/doc/pv/NEWS.md
./usr/share/doc/pv/README.md
./usr/share/licenses/
./usr/share/licenses/pv/
./usr/share/licenses/pv/COPYING
./usr/share/man/
./usr/share/man/man1/
./usr/share/man/man1/pv.1
```

The first line is the installed version and release. Every line after it is a path the package
contains, and a directory has a trailing `/`. This is the file kpkg reads to know that `pv` is
installed and what it owns, and `kpkg info pv` counts its twenty paths as `Files: 20`.

The chroot's `kpkg.conf` says `FACETS=all`, so the manifest lists every file the package holds,
the manual under `usr/share/doc/pv/` among them, and there is no `.facets/pv`. The image's says
`run`, and there an install leaves the development and documentation files out and lists them in
`.facets/<name>` ([The image stage](../15-image/017-stage.md#the-facets)).

### The other four records

`/var/lib/kpkg/db/.files/pv` holds, for each file placed, its SHA-256, its mode and its path.
`kpkg check pv` compares these against the disk:

```text
9d4e5bd3d5c1606e255684123fdd7c06f928c3e44bf1abf54a9ce7524b39aa97 0755 ./usr/bin/pv
3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986 0644 ./usr/share/doc/pv/COPYING
352f56f591f9fbccef5b7dde694c5405285af5f22f0e3d61dabf0c1c99f7012a 0644 ./usr/share/man/man1/pv.1
```

(three of its ten lines).

`/var/lib/kpkg/db/.recipe/pv` holds the recipe hash the package was built from. It is the value the
next build compares the port against:

```text
946af4acd831e26ecd8c7a6fafbdb6d6a72143078e2bb15743ca60dd663b4ef2
```

`/var/lib/kpkg/db/.pkgsha/pv` holds the SHA-256 of the package file itself, which goes into the
package-store key of every port that depends on `pv`.

`/var/lib/kpkg/db/.needs/pv` holds what the package's files need at run time. kpkg finds these in
the files; the recipe does not declare them. `pv` is one program, and it links the C library and
ncurses:

```text
so libc.so
so libncursesw.so.6
```

`kpkg needs --resolve pv` names the package providing each line, `musl` and `ncurses`. The image
uses the records to prove its base
([Run-time needs](../../kdos/03-architecture/packaging.md#run-time-needs)).

These values are those of one build of the tree. A package rebuilt from the same recipe, on the
same tree and with the same compressor settings, is meant to reproduce every one of them, which is
what makes them worth recording. The layout of every file kpkg keeps is in
[Files kpkg keeps to itself](../../kdos/03-architecture/packaging.md#files-kpkg-keeps-to-itself).

## Building in levels

Everything above describes a serial build, one port after another. Under
`make build BUILD_ARGS="--port-jobs N"` a package phase builds several ports at once, and the same
install is split in two.

The first half is `kpkg install --build-only pv`. It runs everything up to the end of
[Package](#package), keeps the package file, and prints `pv: built` with its path. A dependency
that is not installed and current is an error there, never a build.

The second half comes later, once every port of the level is built. One step runs
`kpkg install --commit` over the whole level, which runs [Adopting](#adopting-kpkgadd) and the
recording for each port in turn.

A port's log then holds the build, and the level's `<NNNN>_L<n>.commit.log` holds the install. See
[Building apart from installing](../../kdos/03-architecture/packaging.md#building-apart-from-installing).

## See also

- [What a port build is](../../kdos/05-developer/how-kdos-is-built.md#what-a-port-build-is): the same walk through `pv` in the KDOS book
- [What kpkg does around build.sh](../../kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh): the contract a recipe is written against
- [Packaging](../../kdos/03-architecture/packaging.md): ports, packages, the solver and the recipe hash
- [Reading a package page](../00-front/reading-a-package-page.md): how a generated page sets out these steps for its port

<!-- book-nav -->
---

*Part IV. The chroot and kpkg, chapter 32.* Previous: [31. Entering the chroot](entering.md) · [Contents](../README.md) · Next: [Part V. Self-hosting](../05-selfhost/intro.md)
