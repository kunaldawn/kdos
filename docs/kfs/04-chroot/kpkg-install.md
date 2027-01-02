# Anatomy of a kpkg install

`kpkg install <port>` builds and installs every package of KDOS. This chapter follows one port through
it, and every package page links here instead of repeating the steps. To run a port by hand, take the
commands below and put its name, version and files in place of `pv`'s.

The example is [pv](#port-pv), a small tool that shows the progress of data through a pipe.

## The port

The port is the directory `ports/core/cli/pv/`, which the chroot sees as `/ports/core/cli/pv`. git
tracks two files in it. The [recipe](../17-appendices/glossary.md#recipe), [`kpkgbuild`]{.idx}, is data
that kpkg reads and never runs:

<!-- kfs:include ports/core/cli/pv/kpkgbuild -->

[`build.sh`]{.idx} is a shell script:

<!-- kfs:include ports/core/cli/pv/build.sh -->

The third file is the source, `pv-1.12.7.tar.gz`, which `make fetch` put there (see
[Sources and the archive](../01-preparing/sources.md)).

`pv` is named in `script/phases/41_system/packages.d/cli.txt`, so `41_system` installs it. The step's
command is

```bash
script/chroot/exec.sh bash -c 'source script/phases/41_system/phase.env && kpkg install pv'
```

[Entering the chroot](entering.md) explains its first half. The rest of this chapter is the second half.

## What kpkg prints

These are kpkg's own lines, in order. The output of `build.sh` comes between `Building pv-1.12.7-2...`
and `Creating package...`:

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

All of it is in the step's log, `build/logs/41_system/<NNNN>_pv.install.log`.

## Deciding: resolution and the recipe hash

kpkg puts `pv` and everything it depends on in order, and leaves out each port that is installed and
current. Here `ncurses` is current, so only `pv` is left. With nothing left, kpkg prints
`Nothing to do`.

A port is current when its [recipe hash]{.idx} is the one recorded when it was installed. The hash
covers `kpkgbuild`, `build.sh`, `postinstall.sh`, the patches and any other file in the port's directory,
except `kfs.md` and the sources, whose own hashes are in the recipe. So an edit to any of these files
makes the next build rebuild the port.

- The comparison is on only with `KPKG_STRICT_RECIPE=1`, which every build phase sets. Without it, an
  installed package always counts as current.
- A package with no recorded hash counts as current.
- The hash is taken before the build and recorded after the install. A build that fails records
  nothing, and an edit made during the build is noticed by the next one.

`kpkg install -f pv` builds `pv` whether it is current or not, but not its dependencies. With the
[package store]{.idx} on, kpkg looks for a finished package here, and a hit skips everything up to
[Adopting](#adopting-kpkgadd).
[Deciding what to rebuild](../../kdos/03-architecture/packaging.md#deciding-what-to-rebuild) has the
rest of the rules.

## Building

kpkg works in the port's directory, with the umask set to 022. It refuses a recipe with no `name`,
`version` or `release`, and a port with no `build.sh`.

### Verify

Every source present must match its `sha256 =` line. This does the same:

```bash
cd /ports/core/cli/pv
echo '5326ed7ee95ef18039390c0b17891ac28985ac7c7a4235070fab767c1fe37bd8  pv-1.12.7.tar.gz' | sha256sum -c -
```

A difference stops the build with `sha256 MISMATCH for <file>`, and a source with no hash stops it
with `No sha256 for <file> in the recipe`.

### Unpack

Make an empty work directory, and unpack the first source into it without its top directory:

```bash
rm -rf /var/cache/kpkg/work/pv
mkdir -p /var/cache/kpkg/work/pv/pv-1.12.7 /var/cache/kpkg/work/pv/pkg
tar --no-same-permissions --warning=no-unknown-keyword \
    -xf pv-1.12.7.tar.gz -C /var/cache/kpkg/work/pv/pv-1.12.7 --strip-components=1
```

`--no-same-permissions` applies the umask, so a file that is world-writable in the archive is not in the
package.

A second archive is unpacked beside the first, with its top directory. Any other file is copied into the
source directory. For a port `foo` at version 1.2:

```bash
tar --no-same-permissions --warning=no-unknown-keyword -xf extra-3.4.tar.gz -C /var/cache/kpkg/work/foo
cp fix-3.5.txt /var/cache/kpkg/work/foo/foo-1.2
```

kpkg then replaces each `config.guess` and `config.sub` that is older than automake's. An old one does
not know musl, and takes the machine for a glibc one.

### Build

kpkg gives bash a short script, which sets the recipe's values and runs `build.sh`:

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

- `KPKG_CONF` is `/etc/kpkg.conf`. `PORT_SRC` is the port, `SRC` the source, and `PKG` the empty
  directory the build installs into.
- A recipe's own helper variables are set too. None of these are exported, so the programs a build runs
  do not see them.
- `set -e` stops the build at the first command that fails. There is no `pipefail` and no `set -u`,
  so a failure in the middle of a pipeline is not noticed, and an unset variable is empty.

The compiler, the release flags and the job count come from the phase's environment, so a recipe does
not name them. The switches of `pv`'s own `build.sh`:

`--prefix=/usr`
: Install under `/usr`, as every package does. An autotools port puts its configuration in `/etc` and
  `/var` all the same, because the chroot's environment names a site file, `CONFIG_SITE`, that says so.

`--disable-static`
: Link `pv` dynamically. In this source, `--enable-static` would link the program statically.

`--with-ncurses`
: Read the terminal's size and abilities through ncurses.

`--disable-nls`
: Build no translated messages. kpkg would remove them from the package anyway.

`make DESTDIR=$PKG install`
: Install into the staging directory. The build changes nothing in the root itself.

`install -Dm644 docs/COPYING …`
: Install the licence. kpkg finds one only at the top of the source, and `pv` keeps it in `docs/`.

### Package

kpkg first tidies the staging directory, the same way for every port:

- It adds the port's `postinstall.sh`, if there is one, as `.POSTINSTALL`.
- It deletes libtool's `.la` files and the index files that are made from every package together.
- It copies the licence files from the top of the source to `usr/share/licenses/<name>/`.
- It removes HTML and PDF manuals and every translation (see
  [Size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy)).
- It strips the symbol table from a program or library larger than 32 MiB, and compiles Python modules.

`Checking the staged tree...` is the
[package lint](../../kdos/03-architecture/packaging.md#the-package-lint). It refuses a package with a
file in the wrong place, a wrong mode, a broken `.pc` file, an executable stack or a library path into
the build directory.

kpkg then packs the directory so that the same files always give the same bytes:

```bash
tar --sort=name --format=gnu --numeric-owner --owner=0 --group=0 \
    --mtime=@$SOURCE_DATE_EPOCH \
    --use-compress-program='xz -0 -T0 --block-size=8MiB --no-adjust' \
    -cf /var/cache/kpkg/packages/pv-1.12.7-2.tar.xz.part -C /var/cache/kpkg/work/pv/pkg .
```

The order, the owner and the times are fixed, and kpkg ignores `XZ_OPT` and `XZ_DEFAULTS`. A package
that is kept, with `KDOS_MAKE_BINHOST=1`, is compressed with `xz -9 --block-size=32MiB` instead. The
`.part` file is renamed only when tar succeeds. See
[Reproducible packages](../../kdos/03-architecture/packaging.md#reproducible-packages).

`Cleaning up...` removes the work directory.

## Adopting: kpkgadd

So far nothing has touched the root. `kpkgadd`, the part of kpkg that installs a built package, now:

1. Checks the signature when a `.sig` file lies beside the package. One that does not verify stops the
   install. A package built here has none, which is allowed.
2. Unpacks the package into a directory under `/var/tmp`, keeping every mode, the setuid bits too.
3. Checks every path against the other packages. A path that another package owns stops the install with
   `File conflict detected`, unless the recipe names that package in `replaces =`. A file that exists
   and has no owner is [adopted](../../kdos/03-architecture/packaging.md#who-owns-a-file).
4. Renames each file into place. When the same version is installed again, files that have not changed
   are left alone. On an upgrade, files that only the old version had are removed.
5. Writes the database entry and runs the package's `.POSTINSTALL`, if it has one.
6. Rebuilds the shared indexes that the package's files belong to, such as the font cache (see
   [Shared indexes](../../kdos/05-developer/writing-ports.md#shared-indexes)). `index skipped: man` says
   that the manual index waits for `70_image`, which writes it once.

`kpkg install` then records the recipe hash, copies the package into the package store when that is on,
and deletes the package file.

## The database entry

An installed package leaves five small files under `/var/lib/kpkg/db/`. The first is the package's
version and the list of its paths:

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
...
./usr/share/licenses/pv/COPYING
./usr/share/man/
./usr/share/man/man1/
./usr/share/man/man1/pv.1
```

| File | Holds |
|---|---|
| `pv` | The version, the release and every path |
| `.files/pv` | The SHA-256 and mode of each file, which `kpkg check pv` compares with the disk |
| `.recipe/pv` | The recipe hash it was built from |
| `.pkgsha/pv` | The SHA-256 of the package file, which the package store uses |
| `.needs/pv` | What its files [need at run time](../../kdos/03-architecture/packaging.md#run-time-needs), here `so libc.so` and `so libncursesw.so.6` |

`kpkg needs --resolve pv` names the package behind each need.

In the build, kpkg installs all of a package. The image's `kpkg.conf` says `FACETS=run`, which leaves
development files and documentation out and lists them in `.facets/<name>` (see
[The facets](../15-image/017-stage.md#the-facets)).

## Building in levels

With `make build BUILD_ARGS="--port-jobs N"`, a phase builds several ports at once, and an install is
split in two. `kpkg install --build-only pv` does everything up to the end of [Package](#package), and
prints `pv: built`. A dependency that is not installed and current is an error there.

When every port of the level is built, one `kpkg install --commit` [adopts](#adopting-kpkgadd) them in
turn. Its log is `<NNNN>_L<n>.commit.log`. See
[Building apart from installing](../../kdos/03-architecture/packaging.md#building-apart-from-installing).

## See also

- [What kpkg does around build.sh](../../kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh): what a recipe can count on
- [Reading a package page](../00-front/reading-a-package-page.md): how a page sets out its port

<!-- book-nav -->
---

*Part IV. The chroot and kpkg, chapter 32.* Previous: [31. Entering the chroot](entering.md) · [Contents](../README.md) · Next: [Part V. Self-hosting](../05-selfhost/intro.md)
