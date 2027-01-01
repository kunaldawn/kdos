# Writing ports

A [port](../06-reference/glossary.md#port) is the recipe for one host package. It describes a piece
of upstream software, meaning software written by another project, so that KDOS can fetch it,
verify it, build it offline and package it. This chapter is the reference for the recipe format.
Read it when you add a port, change one, or bump one to a new upstream release.

The tree holds about 2,400 ports under `ports/core`, filed on 102 shelves by subject. The ports of
KDOS's own under `src/` are written in the same format.

Three other chapters cover the ground around this one:

- [How KDOS is built](how-kdos-is-built.md) shows where ports sit in the build.
- [Developing](developing.md) covers setting up a checkout and `make fetch`.
- [Packaging](../03-architecture/packaging.md) explains what a package is and how one is verified.

The chapter moves from the format to the procedure to the special cases:

- The first sections describe the two files of a port, the environment the build runs in and the
  canonical build shape for each build system.
- A worked example and a step-by-step procedure for adding a port follow.
- After them come the rules every recipe keeps and the topics a particular port may need: desktop
  entries, manual pages, install hooks, shared indexes, vendored dependencies, parallel versions
  and second builds of one source.
- The last sections cover checking a change, keeping ports current with upstream, and publishing
  sources to the archive other checkouts fetch from.

When a build fails, go to [Build troubleshooting](build-troubleshooting.md), which is indexed by
the message you see.

## Anatomy of a port

A port is a directory. Most ports hold two files that you write and one file that `make fetch`
places there:

```text
ports/core/games-rpg/frotz/
├── kpkgbuild                  declarative metadata: parsed, never run
├── build.sh                   the build: ordinary bash
├── postinstall.sh             optional install-time hook
├── *.patch                    optional patches, applied by build.sh
├── kfs.md                     optional: why the flags and patches are what they are
└── frotz-2.55.tar.gz          the source: fetched, gitignored, not in git
```

The two files you write have different jobs:

- **`kpkgbuild`** holds the port's metadata. It has no interpreter line and is never executed.
  [`kpkg`](../06-reference/glossary.md#kpkg), the host package manager, parses it with a small
  reader written in C (`src/system/kdos-kpkg/decl.c`). A tool that reads a recipe therefore starts
  no shell and cannot run anything by accident.
- **`build.sh`** holds the build commands. It is a real bash script, so syntax checking, linting,
  highlighting and diffing all work on it. `testing/preflight.sh`, the check that the tree's
  wiring is consistent, runs `bash -n` on every one. That command checks a script's syntax without
  running it.

The reasoning behind the two-file split is in
[Decisions](../01-philosophy/decisions.md#the-build-shell-lives-beside-the-recipe), and
[How KDOS differs](../01-philosophy/how-kdos-differs.md#packages-and-recipes) sets it beside other
distributions' recipe formats.

The upstream source is not in git. Its `sha256 =` line in the recipe is its identity. A SHA-256
checksum is a short fingerprint computed from a file's contents, so a file whose contents differ
has a different checksum. `make fetch` puts the file beside the recipe, taking it from a local
cache, the KDOS source archive, or upstream (see
[Where sources come from](developing.md#where-sources-come-from)). After you add or change a
source, [publish it](#publishing-sources) so that other checkouts can fetch it.

### Other files beside the recipe

A few ports keep other files in git beside the recipe. Leaving out `kpkgbuild`, `build.sh`,
`postinstall.sh`, `*.patch` and `kfs.md`, git tracks 57 files under `ports/core`. They fall into
two groups, and an edit to a file in either group rebuilds the port.

**Files named by a `sha256 =` line.** Forty of the 57 are small inputs that are part of the
source, such as `bash`'s and `readline`'s upstream patch-level files and the IANA registries under
`iana-etc`. A named file cannot change without its `sha256 =` line changing, so an edit to it
changes the recipe and rebuilds the port.

**Files hashed with the recipe.** Every other file beside the recipe, subdirectories included, is
hashed into the [recipe hash](../06-reference/glossary.md#recipe-hash) itself. The recipe hash is
a SHA-256 over the port's recipe files, and it decides what the build rebuilds. The seventeen such
files in git are:

- `linux/kdos.config`, `linux/kdos-logo-mono.pbm`, `linux/x509.genkey`, `epy/epy.desktop`,
  `musl/ldconfig` and `open-vm-tools/tools.conf`, which `build.sh` reads from `$PORT_SRC`, the
  port's own directory;
- the licence texts an upstream download leaves out, which `build.sh` installs from `$PORT_SRC`
  into `/usr/share/licenses/<name>/` (`movit/COPYING`, `wine-mono/COPYING`, `yarn/LICENSE.md` and a
  `LICENSE` beside `font-caladea`, `meshtastic-firmware`, `rnode-firmware`, `python3-scour` and
  `whisper-model-base-en`);
- `pandoc/cabal.project.freeze`, which `ports/fetch` reads when it generates the
  [vendor bundle](../06-reference/glossary.md#vendor-bundle);
- `linux/genlogo-mono.py` and `ffmpeg/LICENSE.notice`, which no build reads.

A stray file beside a recipe, such as an editor backup or a `kpkgbuild.new`, also changes the hash
and rebuilds the port, so keep the directory clean.

The one exception is `kfs.md` directly beside the recipe, the port's note in the KDOS from Scratch
book. It is never hashed, so editing it rebuilds nothing (see
[Packaging](../03-architecture/packaging.md#e--the-recipe-hash)).

### Shelves, and how a port is found

The `games-rpg` in the path is the port's **shelf**: the subject directory it is filed under. The
shelves are a closed list, kept in the file `ports/shelves`. Each line of that file describes one
shelf: its id, the source-archive volume that keeps its files, and what belongs on it.
[Choosing a shelf](#choosing-a-shelf) is how a new port is placed, and
[Decisions](../01-philosophy/decisions.md#ports-are-shelved-by-subject-identity-is-the-bare-name)
says why the tree is shelved this way.

A port's identity is its bare name, never its shelf:

- `name =` equals the directory's name.
- One name is one port across every shelf and every `src/` area.
- Nothing that names a port (a `depends` line, a package list, `kpkg`, `ports/fetch`,
  `ports/publish`) spells the shelf.

Moving a port to another shelf is therefore one `git mv ports/core/<old>/<name> ports/core/<new>/`.
Nothing else has to follow the move:

- The recipe hash covers the port's files and not their path.
- The installed database, the binary host and `ports/sources.idx` are keyed by name or by hash.
- The port's archived sources stay where they are, under the old shelf's name and in its volume,
  where the index still finds them, until `ports/publish --rehome` moves them.

The one exception is a `.gitignore` pattern for files generated inside one port's directory, which
spells the shelf (`/ports/core/graphics/digikam/*.jpeg`). When you move such a port, edit that line
too: `testing/preflight.sh` fails with "names a port directory that holds no port" until you do.
For the same reason, prose, comments and notes name a port by its name. A
`ports/core/<shelf>/<name>` path goes stale at the next move.

#### How kpkg finds a port

`kpkg` finds a port by name through `PORT_REPO`, a space-separated list of at most eight
repositories that it searches in order. A repository here is a directory that holds ports.

- In each repository `kpkg` tries `<repo>/<name>/` and then `<repo>/<shelf>/<name>/` under every
  shelf. A shelf is any directory of the repository that has no `kpkgbuild` of its own.
- The first repository holding the name wins.
- `ports/core` holds its ports one shelf down, and each `src/` area holds its ports directly.
- Inside one repository, a name found at two paths is an error that names both paths. `kpkg`,
  `kdos update`, `kdos cve` and `kdos-portup` stop on it rather than pick one.
- A walk over every port, such as `kdos update`'s, also refuses a port nested deeper than one
  shelf.
- Shelves are never listed on `PORT_REPO`. A list naming more than eight repositories warns and
  the rest are ignored.

Which repositories are on the list depends on the build
[phase](../06-reference/glossary.md#phase), one stage of the build:

| Phases | `PORT_REPO` |
|---|---|
| `20_selfhost`, `30_foundation`, `31_compilers` | `/ports/core`: the default in `/etc/kpkg.conf`, whose `/ports/src` entries exist only on a shipped image |
| `40_lang` to `44_apps`, `60_kernel` | `/ports/core /kdos/src/system /kdos/src/art` |
| `50_desktop` | `/ports/core /kdos/src/system /kdos/src/art /kdos/src/desktop /kdos/src/daemons` |

A port of KDOS's own names no upstream source and builds out of its own directory, `$PORT_SRC`; see
[A port of KDOS's own](#a-port-of-kdoss-own).

### A port of KDOS's own

KDOS's own programs are ports too. Their sources live in git beside the recipe, each at
`src/<area>/<name>/`, exactly two levels below `src/`. None of the recipes under `src/system`,
`src/art`, `src/desktop` and `src/daemons` has a `source =` line. With no source there is nothing
to fetch or hash. `$SRC`, the directory an unpacked source normally fills, is created empty, and
`build.sh` compiles out of `$PORT_SRC`, the port's own directory.

`src/art/kdos-theme`, the generators of the KDOS look, is a small one. Its `kpkgbuild`, after the
banner, is seven lines:

```ini
name        = kdos-theme
version     = 2.0.0
release     = 1
description = KDOS identity generators — KDE colour schemes, editor themes, Konsole, qt5ct, wallpapers, greeter palette
homepage    = https://github.com/kunaldawn/kdos
license     = MIT
depends     = libpng
```

Its `build.sh` does four things:

1. It compiles the program together with the two KDOS libraries it uses, straight from `src/libs`.
2. It links the external libraries the program needs (`libpng` and the maths library).
3. It installs the program.
4. It runs the program once to write the syntax-highlighting themes into the package.

```bash
LIBS="$PORT_SRC/../../libs"

gcc $CFLAGS -O2 -std=gnu11 -D_GNU_SOURCE -Wall -Wextra \
	-I"$LIBS/libkbase" -I"$LIBS/libkcolor" -I"$PORT_SRC" \
	-o kdos-theme \
	"$PORT_SRC"/*.c \
	"$LIBS"/libkbase/*.c "$LIBS"/libkcolor/*.c -lpng -lm $LDFLAGS

install -Dm755 kdos-theme "$PKG/usr/bin/kdos-theme"
./kdos-theme syntax-themes "$PKG/usr/share/org.kde.syntax-highlighting/themes"
```

A Qt piece under `src/desktop` has the same two files, with a CMake `build.sh` configured from
`$PORT_SRC`. Its shape is in
[Writing desktop software](writing-desktop-software.md#the-buildsh).

For a port of KDOS's own, the [recipe hash](../06-reference/glossary.md#recipe-hash) covers the
whole port directory, subdirectories included, and the whole of `src/libs`, because nothing else
records what the program was built from. This has two consequences:

- Any edit under the directory rebuilds the port.
- An edit to any library rebuilds every port of KDOS's own, not only the ones that use it (see
  [Decisions](../01-philosophy/decisions.md#a-library-edit-rebuilds-every-in-tree-port)).

How to write the program itself is in [Writing desktop software](writing-desktop-software.md) and
[The C libraries](c-libraries.md).

### A meta port

A meta port is a way to install a group of ports under one name. It has no source and installs no
file. Its recipe names other ports in `depends` and nothing else, and its `build.sh` is the banner
alone. Its package is therefore empty, and installing it installs everything it names. The
installer and Discover show a meta port in a group as the ports it names, and tell one by both
marks: a recipe with no source whose `build.sh` writes files (`noto-cjk-prefer-zh`) is shown as
itself. `kde-all` is one:

```ini
name        = kde-all
version     = 1
release     = 1
description = All of KDE: the Plasma session and every KDE Gear application, as the two metas kde-plasma and kde-gear
homepage    = https://github.com/kunaldawn/kdos
license     = MIT
depends     = kde-plasma kde-gear
```

The KDE install set is eleven metas on the `kde` shelf, listed in the `meta` section of
`50_desktop`'s list:

- `kde-plasma`, the session;
- eight `kde-gear-*` metas, one per kind of Gear application (core, devtools, education, games,
  graphics, multimedia, PIM and utilities);
- `kde-gear`, the eight as one;
- `kde-all`, Plasma and all of Gear, which is what `kpkg install kde-all` gives a machine.

The phase lists are what the build builds, and the metas are what a machine installs. The image is
the closure of `ports/base`, meaning the ports reached from the ones that file names by following
`depends` lines, without following one into a build-only port (see
[The base image](../03-architecture/packaging.md#the-base-image)). Every other port reaches a
machine from the release's [binhost](../06-reference/glossary.md#binhost), its directory of
prebuilt packages.

Three rules shape a meta:

- **A `depends` line names at most 128 ports**, and a longer one is refused (see
  [Keys the package manager reads](#keys-the-package-manager-reads)). That is why Gear is split by
  kind.
- **Every Gear application that no other port depends on is named by exactly one `kde-gear-*`
  meta.** `testing/preflight.sh` checks this, so `kpkg install kde-gear` leaves none out and
  removing one meta takes none of another's.
- **A port may not share a shelf's name.** That is why the whole set is `kde-all` and not `kde`.

Because the metas are listed in `50_desktop`, a Gear application they name is still a port nothing
depends on as far as the phase rule is concerned, and stays in `44_apps` (see
[Which phase lists a port](#which-phase-lists-a-port)).

## kpkgbuild

`kpkgbuild` is the file that describes a port: what it is called, which version it is, where its
source comes from and what it depends on. This section lists every key the file can hold, how
values are expanded, and how sources and their checksums are handled.

Every recipe opens with the KDOS banner header: the fixed block of `#` comment lines, the KDOS
name drawn in box characters followed by the tagline, that begins frotz's `kpkgbuild` and every
other recipe. Copy it verbatim from any of them, because `testing/preflight.sh` fails a
`kpkgbuild`, `build.sh` or `postinstall.sh` without it. A block of `key = value` lines follows.
Here is frotz's, with its checksum shortened:

```ini
name        = frotz
version     = 2.55
release     = 1
source      = $name-$version.tar.gz::https://gitlab.com/DavidGriffith/frotz/-/archive/$version/frotz-$version.tar.gz
sha256      = a8c4c4d7…  frotz-2.55.tar.gz
description = Z-machine interpreter — Infocom-era interactive fiction in a terminal
homepage    = https://661.org/proj/if/frotz/
license     = GPL-2.0-or-later
depends     = ncurses pkgconf
```

The syntax is small:

- A key is an identifier (letters, digits and `_`, not starting with a digit), followed by `=` and
  the value.
- Blank lines and lines starting with `#` are skipped.
- A recipe without `name`, `version` or `release` is not a recipe: `kpkg` refuses it with
  `not a recipe: name, version or release is missing`.

### Keys the package manager reads

`kpkg`'s parser recognises the seventeen names below. Everything else on a `key = value` line
becomes a recipe helper, a variable of the recipe's own (see [Recipe helpers](#recipe-helpers)).
The *Repeats* column marks the keys that may appear on more than one line.

| Key | Required | Repeats | Means |
|---|---|---|---|
| `name` | yes | | The package name |
| `version` | yes | | Upstream's version, written without a hyphen. A package file is named `<name>-<version>-<release>.tar.xz` and is taken apart from the right, so a hyphenated version makes that name ambiguous, and preflight refuses it. Spell a tag like `1.9.0-Jumbo-1` as `1.9.0.jumbo1`, and carry upstream's own form in a helper the `source` line reads |
| `release` | yes | | The recipe's own revision number. Bump it to force a rebuild for a reason the recipe hash cannot see; when a library the package links changes its soname, or a private API it binds (Qt's) moves, while the port's version stays (see [Installed consumers of a bump](#installed-consumers-of-a-bump)); and, between two releases, in every port under `src/` whose recipe changed and every other port whose package installs or does something the previous release's did not, at an unchanged version. A machine with one slot takes a package only when its version or release moved (see [Packaging](../03-architecture/packaging.md#updating-a-machine)); `ports/kept-v0.4` lists the changed ports of `ports/core` whose previous build still serves |
| `source` | | yes | An upstream URL, a `filename::url` pair, or a bare file name beside the recipe |
| `sha256` | | yes | `<64 hex>  <filename>`, one per declared file: every `source`, plus a vendor bundle or anything else beside the recipe the build opens |
| `description` | preflight | | One line. `kpkg info` prints it and the binary-package index carries it; it is not a comment. It reads exactly as the port's row in [the ports catalogue](../06-reference/ports-catalogue.md) |
| `homepage` | preflight | | Upstream's home page. The version checker reads it |
| `license` | preflight | | Upstream's licence as an SPDX expression, written with the standard short licence identifiers: `MIT`, `GPL-2.0-or-later`, `MIT OR Apache-2.0`, `GPL-2.0-only WITH Linux-syscall-note`. `kpkg info` prints it. `kpkg` copies the licence texts at the top of the source into the package (see [What kpkg does around build.sh](#what-kpkg-does-around-buildsh)). A text kept anywhere else (`doc/COPYING`, a README section or a header's opening comment) is installed by `build.sh` as `install -Dm644 <file> "$PKG/usr/share/licenses/$name/<file>"`. A licence the source only names is copied the same way from a package already in the tree that ships its text (`vpnc-script` takes iproute2's GPL-2.0, `tessdata-eng` OpenSSL's Apache-2.0). A public-domain or CC0 source holds no licence text and installs none. A port of our own under `MIT` needs nothing for that part: kpkg links its `LICENSE` to `/usr/share/licenses/kdos/LICENSE`. One under `MIT AND` another licence installs that other text. A port the ISO carries (the closure of `ports/base`) whose licence names a `LicenseRef-` id or a Creative Commons NC or ND id stops `make sitecheck` until that id is put in `LICENCE_LIMITS` or `LICENCE_READ` in `script/site/mksite.py`, which decide whether kdos.dev's spec sheet lists it as a component with redistribution limits |
| `depends` | | | One line of space-separated port names, at most 128: the ports that must be installed before this one builds. The solver, which decides build order, reads the first `depends` line and ignores any other |
| `replaces` | | | One line of space-separated package names whose paths this package may take. `kpkgadd`, which installs a package file, refuses to install a path another package owns unless its owner is named here. When the owner is named, it moves the path from the owner's manifest to this package's; see [Who owns a file](../03-architecture/packaging.md#who-owns-a-file). Name a package only when this one is meant to supersede some of its files, and name it in `depends` too: the named package installing after this one, a reinstall included, is refused while this one holds the paths. The one exception is a package whose current recipe installs none of those paths, so that only an older build of it holds them: its install after this one contends for nothing. `linux-firmware` is such a package, a meta that installs no file and depends on the eight `firmware-*` ports that name it here, which cannot name it in `depends` because it depends on them (see [linux-firmware's note](../../../ports/core/boot/linux-firmware/kfs.md)). A path claimed by accident is fixed in the build, by not installing it |
| `facet_dev` | | | One line of whitespace-separated globs that add files to the development [facet](../03-architecture/packaging.md#facets), the class of files left out on a `FACETS=run` machine. Each glob is matched against the package's own paths without the `./` (`*` crosses `/`). A file that matches is in the development facet even where the rules call it run time. It only adds to `dev`. Read verbatim by `kpkgadd` and `kpkg facets --strip`, never expanded and never passed to `build.sh`; it is part of the recipe hash. `gcc` names its compiler with it |
| `runtime` | | | One line of space-separated port names the package loads by name at run time, which no file of it shows: a plugin found in a directory, a library opened with `dlopen()`, a program run through a configured name, or a Python module imported only from a submodule or through a `.pth` directory, which the needs record does not read (`gnuradio` names `python3-mako` this way). A port of [`ports/buildonly`](../03-architecture/packaging.md#the-base-image) reaches a prebuilt install only through such an edge, so a build-only port a program imports at run time is named here, and `testing/pyimports.py` lists the imports that need it ([Testing](testing.md#python-imports-a-prebuilt-install-leaves-unmet)). `kpkgadd` writes each name as a `need <port>` line of the package's [run-time needs](../03-architecture/packaging.md#run-time-needs), beside the sonames (the names shared libraries are loaded by), interpreters, QML and Python imports it finds itself. `imageset.py --verify` fails a base image that keeps this port and drops one named here. It is not a dependency: the solver never reads it, so a port that must also be installed first goes in `depends` too. Read verbatim, never expanded and never passed to `build.sh`; it is part of the recipe hash |
| `vendoring` | | | `rust`, `go`, `python`, `haskell` or `node`. See [Vendoring](#vendoring) |
| `pypackages` | | yes | An explicit list of Python packages to vendor: the package and everything it depends on, directly or indirectly |
| `secdb` | | | The name the security database uses, when it differs from ours. `kdos cve` reads it |
| `bench` | | | A command `kdos march` times |
| `bench_setup` | | | A command that runs once before `bench` and is not timed |

**Keys marked *preflight*.** `kpkg` builds a recipe without one of these, but
`testing/preflight.sh` refuses the recipe for lacking it. `license` is checked by
`testing/recipemeta.py`, which preflight runs. It refuses a recipe without a `license`, and one
whose value does not parse as an SPDX expression.

**Keys are not comments.** `description`, `homepage` and `depends` are keys. The parser skips a
`#` line entirely, so a fact written as a comment reaches nothing.

**One `depends` line.** `source`, `sha256` and `pypackages` accumulate across lines. `depends`
does not: the solver and `kpkg info` both take the first `depends` line and stop, so a second line
is a dependency the build order does not know about. Keep every dependency on one line, of at most
128 names (`KP_MAX_DEPS` in `libkpkg`). A longer line is refused, never read short:

- `kpkg` stops with `<port>: depends names N ports; the limit is 128`.
- `testing/preflight.sh` fails the recipe before a build reads it, because the first 128 names
  alone would be a closure the build trusts.

A meta port that would outgrow the limit is split into metas that each fit (see
[A meta port](#a-meta-port)).

**Values other tools read literally.** `build.sh` does not receive `description`, `homepage`,
`license`, `depends`, `replaces`, `facet_dev` or `runtime` as variables. `kpkg info`, the version
checker, `kdos cve`, `kdos march` and `kpkgadd` read `description`, `homepage`, `license`,
`depends`, `secdb`, `bench`, `bench_setup`, `replaces`, `facet_dev` and `runtime` literally from
their first line, without expanding helpers. Write those values without `$` references.

### Keys other tools read

The keys below matter to tools other than `kpkg`. As far as `kpkg` is concerned they are ordinary
helpers: it stores them as variables and passes them to `build.sh`. Another tool gives each a
defined meaning:

| Key | Read by | Means |
|---|---|---|
| `vendordir` | `ports/fetch` | Where the vendoring tool must run, when that is not the top of the tree |
| `hsplan` | `ports/fetch` | A bootstrap plan, relative to `vendordir`, that is the Haskell dependency set; see [The Haskell bundle](#the-haskell-bundle) |
| `vendorsync` | `ports/fetch` | Further Cargo manifests, relative to `vendordir`, whose crates go into the same Rust bundle; see [Where the bundle goes](#where-the-bundle-goes) |
| `pyrequirements` | `ports/fetch` | `no`: a requirements file is *not* the dependency set here |
| `pyruntime` | `ports/fetch` | `no`: do not vendor the runtime dependencies |
| `npmflags` | `ports/fetch` | Words added to the `npm install` that writes a node bundle, such as `--legacy-peer-deps`; see [Vendoring](#vendoring) |
| `group` | `ports/update`, `testing/preflight.sh` | Override the derived version-check grouping (see [Outcomes](#outcomes)); `plasma` and `gear` also place a port in a KDE release set (see [KDE Frameworks, Plasma and Gear](#kde-frameworks-plasma-and-gear)) |
| `devseries` | `ports/update` | Upstream's development-series convention: `odd-minor`, `preview-minor`, or both; see [Filtering](#filtering) |
| `series` | `ports/update` | The line the port stays on, as a version prefix matched on whole components: `21` for `llvm21`, `5.4` for `lua54`; see [Filtering](#filtering) |
| `watch` | `ports/update` | Where upstream lists its releases when nothing reached from the source URL does: a forge repository, whose tags are read, or a page, listing, JSON index or manifest that names the release files; see [Discovery](#discovery) |

### Recipe helpers

A helper is a variable you define in the recipe for your own use, for example to hold upstream's
own form of a version tag for the `source` line to read. Any key that is not one of `kpkg`'s
own is a helper: `_tag`, `_commit`, `_date`, `debrev`, `vrsn` and the rest. Helpers reach
`build.sh` as shell variables. A recipe holds at most 32 helpers, and the longest in the tree,
`josm`'s, has 25.

Declare them between `release` and `source`. Each value is expanded as it is read, so a helper can
use `$version` and any helper above it, and `source` can use the helpers above it. Declared in any
other order, a reference expands to nothing.

Values expand with these forms:

```text
$var   ${var}   ${var#p}   ${var##p}   ${var%p}   ${var%%p}
${var/a/b}      ${var//a/b}            ${var:off:len}
```

- `#` and `%` take a glob pattern of `*` and `?`. The needle of `/` is literal.
- A name that is neither `name`, `version`, `release` nor a helper declared above is taken from
  the environment of the process reading the recipe, which is rarely what a recipe wants.
- Command substitution, the shell's `$(…)`, is not available. Where upstream's convention needs a
  transformation, use the pattern operators: a version with its dots removed is `${version//./}`
  rather than a pipeline, and `linux` builds its mirror directory from `v${version:0:1}.x`.

### Sources, and what each one becomes

A recipe can name more than one source file: `source` repeats to add more. What happens to each
file depends on its position and its extension. First, the name it is saved under:

| Source | Saved as |
|---|---|
| The first URL (`http://`, `https://`, `ftp://`), with a recognised archive extension | `<name>-<version>.<ext>`, whatever the URL's basename is |
| A later URL | The URL's basename |
| A bare file name, not a URL | That file name, looked for beside the recipe |
| Anything written `filename::url` | `filename`, first or not |

Then, how it is unpacked before `build.sh` runs:

| Source | Unpacked |
|---|---|
| A tarball, first | Into `$SRC`, with `--strip-components=1` |
| A tarball, later | Into `$SRC_ROOT`, unstripped, beside `$SRC` |
| Anything else: a data file, a `.zip`, a `.tar.zst` | Copied into `$SRC` as it is |

Here `$SRC` is the directory `build.sh` starts in, and `$SRC_ROOT` is the directory that contains
it. `--strip-components=1` tells `tar` to drop the first directory of every path, so the files
inside the tarball's one wrapping directory land directly in `$SRC`.

**When a later tarball lands on the first.** "Beside `$SRC`" holds only while the later tarball's
top directory has another name. `$SRC` is `$SRC_ROOT/<name>-<version>`, so a later tarball whose
top directory is also `<name>-<version>` unpacks over the first source, file by file, with nothing
reported. `libreoffice`'s help tarball does so by design, because upstream ships the help to be
merged into the source tree. `docbook-xsl`'s second release must not, so its `build.sh` unpacks
both tarballs again, each into a directory of its own, and installs from those.

**Why the first source is renamed.** The rename is on purpose. A forge is a site that hosts source
repositories, such as GitLab. One that generates an archive named after a tag would otherwise
leave every port holding a file called `2.55.tar.gz`. The standardised name is what the port
directory, the checksum line and the source archive all agree on. Use `filename::url` when the
saved name needs to be something else, for example when a second port builds the same tarball (see
[A second build of the same source](#a-second-build-of-the-same-source)).

**Which extensions are recognised.** The two extension sets differ:

- The standardised name is derived from `.tar.gz`, `.tgz`, `.tar.bz2`, `.tbz2`, `.tar.xz`, `.txz`,
  `.tar.zst` and `.zip`.
- What is unpacked is `.tar.gz`, `.tgz`, `.tar.bz2`, `.tbz2`, `.tar.xz`, `.txz` and `.tar`.

A first source that is a `.zip` or a `.tar.zst` is therefore saved as `<name>-<version>.zip` or
`.tar.zst` and copied into `$SRC` whole. A recipe that wants one unpacks it in `build.sh`.

**Archives with an unusual layout.** The strip of one component from the first tarball assumes
upstream's usual layout, one wrapping directory. Two other layouts are handled by the recipe, and
preflight checks both once the tarball has been fetched:

- **A flat archive**, with several entries at the top level. The strip removes every top-level file
  and promotes each subdirectory's contents in its place, so the build finds the wrong `Makefile`
  or none. The recipe unpacks the tarball itself, with a `tar x… $PORT_SRC/…` line in `build.sh`.
- **A `./`-prefixed archive with one wrapping directory** (`./dir/…`, as `tar -c ./dir` writes it).
  The strip removes the `.`, so the tree lands one level down at `$SRC/<dir>`, and `build.sh` has
  to `cd` into that directory, named from `$name` or `$version`.

**Submodules.** A git submodule is another repository that a project includes at a fixed path. A
release archive carries a submodule's directory empty, because the archive is generated from the
repository without recursing. If upstream's build expects a submodule, add it as a later `source`
extracted where the build looks, or make it a port.

### Checksums

Every file a recipe declares has a `sha256 =` line, and `kpkg` checks the file against it before
the build uses it.

Checksums are matched to files by **basename**, the file name without its directory, not by
position. Reordering the `source` lines therefore cannot pair a hash with the wrong file.

Before anything is unpacked, `kpkg` checks every `sha256 =` entry whose file is in the port
directory or its source directory. That includes entries no source names, such as a vendor bundle.

- A mismatch stops the build with `sha256 MISMATCH for <file>` and both hashes.
- An entry whose file is present in neither place is skipped at that step. A source the build
  needs is caught when it is extracted.

A source with no hash is a refusal, not a pass: `kpkg` prints `No sha256 for <file> in the recipe`
and stops before extracting that file. Any source listed before it is already unpacked.

While you bring up a new port and do not know the hash yet, `KDOS_ALLOW_UNVERIFIED=1` in the
environment lets that one build through with an `UNVERIFIED` warning. It has three limits:

- It works only where `kpkg` is run by hand: on a KDOS system, or in a shell opened with
  `script/chroot/enter.sh`.
- `make build` cannot pass it. `script/chroot/exec.sh` enters the
  [chroot](../06-reference/glossary.md#chroot), the build's own directory tree, with a cleared
  environment that does not name the variable. Under `make build` the hash has to be recorded
  first.
- Preflight fails any recipe that mentions the variable, so it cannot be committed as a permanent
  answer.

A source is looked for in the port directory first and then in `kpkg`'s source directory,
`/var/cache/kpkg/sources` (`SOURCE_DIR` in `/etc/kpkg.conf`). That directory is not the source
cache `ports/.srccache` that `make fetch` fills on the build host. If the file is in neither, the
build stops with `Source not found: <file> (checked <port dir> and <source dir>)`.

## build.sh

`build.sh` holds the commands that turn the unpacked source into installed files. This section
covers how the script is run, which variables it can read, and what `kpkg` does before and after
it, so that you know what the script has to do and what it can leave alone.

`kpkg`'s build command is `kpkgbuild`. It is one of the names of the same `kpkg` binary, a single
program file that acts as several commands depending on the name it is run under; do not confuse
it with the recipe file of the same name. It runs `build.sh` by sourcing it inside `( set -e )`,
with the working directory set to the unpacked source. `set -e` is the shell option that stops a
script at the first command that fails. There is no `pipefail` and no `set -u`. Together that
means:

- A failing command stops the build.
- A failure in the middle of a pipeline does not.
- An unset variable expands to nothing.

Everything the script prints goes to the port's build log under `build/logs/<phase>/`.

The recipe's keys and helpers arrive as shell variables, each single-quoted on the way in. They
are not exported, so a child process such as `make` does not see them unless you export them
yourself. Alongside them come five paths and names, and the settings of `/etc/kpkg.conf`, which
the same shell sources first:

| Variable | Is |
|---|---|
| `$name`, `$version`, `$release` | From the recipe |
| `$source`, `$sha256`, `$vendoring`, `$pypackages`, `$secdb`, `$bench`, `$bench_setup` | From the recipe, when set |
| Every helper | From the recipe |
| `$PKGNAME` | `<name>-<version>-<release>.tar.xz`, the package file being made |
| `$PORT_SRC` | The port's own directory, where patches and vendor bundles are |
| `$SRC_ROOT` | `$WORK_DIR/<name>`, where a later tarball lands |
| `$SRC` | `$SRC_ROOT/<name>-<version>`: the unpacked source, and the working directory. It exists, empty, for a port with no source |
| `$PKG` | `$SRC_ROOT/pkg`, the staging tree: install here, never into `/` |
| `$SOURCE_DIR`, `$WORK_DIR`, `$PACKAGE_DIR`, `$PORT_REPO`, `$PKGDB_DIR` | From `/etc/kpkg.conf`: kpkg's source directory, work area, package output, ports tree and package database. Each takes the environment's value when one is set |

`$PKG` is the one to remember. A build installs its files into this staging tree, and `kpkg`
makes the package from what it finds there.

The rest of the environment comes from the phase and is exported, so child processes see it:

- the compiler flags (`CFLAGS`, `CXXFLAGS`, `LDFLAGS`);
- the job count, `KDOS_JOBS`, also exported as `MAKEFLAGS=-j$KDOS_JOBS`,
  `CMAKE_BUILD_PARALLEL_LEVEL` and `CARGO_BUILD_JOBS`;
- `CC=gcc` and `CXX=g++`, from `30_foundation` on;
- the reproducibility settings: `SOURCE_DATE_EPOCH`, `TZ=UTC`, `LC_ALL`, `-ffile-prefix-map` and
  `--build-id=sha1`.

These settings are layered in three files:

- The `script/phases/<phase>/phase.env` of every chroot phase sources `script/env/chroot.env`.
- `chroot.env` holds the compilers, the release flags and `PKG_CONFIG_PATH`, and sources
  `script/env/common.env` in turn.
- `common.env` holds the reproducibility settings, the job count and `KPKG_STRICT_RECIPE=1`.

`20_selfhost` unsets `CC` and `CXX` again, and a phase.env adds only what is its own, such as
`PORT_REPO`. The flags from `20_selfhost` on are listed in
[The release flags](#the-release-flags), and no phase adds `-Werror`. Extend the flags rather than
replace them: `export CFLAGS="$CFLAGS -Wno-error"`.

**The job count.** The job count is how many compile jobs a build runs at once. Ninja takes it
without being told. Once ninja is installed, `chroot.env` puts `script/bin` first on `PATH`. The
`ninja` in that directory is a wrapper: it adds `-j$KDOS_JOBS` to every `ninja` call that names no
job count, and then runs `/usr/bin/ninja`. A bare `ninja`, `meson compile`, `meson install` and a
CMake Ninja build therefore all follow `KDOS_JOBS`. A call that passes its own `-j`, a tool (`-t`)
or `--version` goes through unchanged. The same directory holds a `meson` wrapper, described under
[meson](#meson).

Four cases need care:

- **Passing a job count explicitly.** A recipe that has to pass a job count to a build system of
  its own reads `$KDOS_JOBS`, never `nproc` and never a parse of `MAKEFLAGS`. `nproc` ignores both
  a lowered `KDOS_JOBS` and the memory clamp (`common.env` caps the count at one job per 2 GiB of
  memory).
- **Under `kdosbuild --port-jobs`.** The port also has `KDOS_JOBSERVER`, the FIFO (a named
  pipe) that make, ninja and cargo take their job slots from (see
  [Building a package phase by level](build-system.md#building-a-package-phase-by-level)), and
  `KDOS_JOBS` is its share.
- **Lowering the count to save memory.** A recipe that lowers `KDOS_JOBS` unsets `KDOS_JOBSERVER`,
  `GNUMAKEFLAGS` and `CARGO_MAKEFLAGS` on the same line, as `orcaslicer`'s does. Otherwise those
  tools keep taking slots from the whole build's count.
- **Running a `make` serially.** A recipe that does so by clearing `MAKEFLAGS` clears
  `GNUMAKEFLAGS` with it, as `qemu`'s firmware build does. Otherwise the jobserver still makes it
  parallel.

The minimal autotools recipe is three lines. They configure the source for installation under
`/usr`, compile it, and install the result into `$PKG`:

```bash
./configure --prefix=/usr --libdir=/usr/lib --disable-static
make
make DESTDIR=$PKG install
```

### What kpkg does around build.sh

`kpkg` does a good deal of work before and after your script, so a recipe can stay short. A recipe
does not delete `.la` files, write an info `dir`, compile Python bytecode, copy a top-level
licence, remove manuals or translations, or pack anything itself. The build command, `kpkgbuild`,
does all of that by wrapping the script in a fixed sequence:

1. **Set the umask to `022`**, before anything below. The umask is the setting that decides the
   default permissions of new files. Setting it here means `$SRC`, `$PKG` and every file the build
   creates without an explicit mode, including what `make install` writes, have the same mode on
   every builder.
2. **Check every declared `sha256 =` entry**, before the work directory is touched. With
   `KPKG_FETCH=1` in the environment, a source in neither the port directory nor `kpkg`'s source
   directory is downloaded first (see
   [Fetching sources on a machine](../03-architecture/packaging.md#fetching-sources-on-a-machine));
   the tree's own build never sets it.
3. **Unpack the sources.** Remove `$SRC_ROOT`, create `$SRC` and `$PKG`, and unpack or copy the
   sources. Each source must have a `sha256 =` entry; its bytes are not hashed again, having been
   checked at step 2. `tar` runs with two options:
   - `--no-same-permissions`, so the umask masks every mode the archive carries and no file comes
     out group- or world-writable;
   - `--warning=no-unknown-keyword`, so the pax keywords of a `git archive` or bsdtar tarball do
     not each print a line.
4. **Refresh `config.guess` and `config.sub`.** These two scripts, shipped inside many source
   archives, tell a `configure` script what kind of machine it is building for. Every copy under
   `$SRC_ROOT` whose `timestamp=` line is older than automake's (`/usr/share/automake-*/`) is
   replaced with automake's copy. An old `config.guess` names this host `x86_64-pc-linux-gnu`
   instead of `x86_64-pc-linux-musl`, and the `configure` script then believes it builds for
   the wrong C library. A copy newer than automake's is left alone. So is any copy inside a
   vendored Rust crate (a directory with `.cargo-checksum.json`), whose recorded hashes cargo
   checks. Nothing is replaced before automake is installed.
5. **Run `build.sh`.**
6. **Carry the install hook.** Copy `postinstall.sh`, when there is one, into the package as
   `.POSTINSTALL`, preceded by the recipe's keys and helpers as shell assignments.
7. **Delete every libtool `.la` file under `$PKG`.** Each names build-time paths that do not exist
   on the target and would put them on every consumer's link line.
8. **Delete shared indexes.** These are `usr/share/info/dir`,
   `usr/share/applications/mimeinfo.cache` and every `usr/share/fonts/*/fonts.dir`. Each is a
   shared index that `kpkg` regenerates on install (see [Shared indexes](#shared-indexes));
   shipped in two packages, one would conflict with the other.
9. **Copy the licence texts.** The rules are:
   - Every regular file at the top of `$SRC` whose name starts with `LICENSE`, `LICENCE`,
     `COPYING`, `COPYRIGHT` or `NOTICE`, in any case, goes to `$PKG/usr/share/licenses/<name>/`.
     The files of a top-level directory of that name (REUSE's `LICENSES/`) go to a subdirectory of
     the same name there.
   - A source file that only starts like one (`license.c`, `copyright.h`, `COPYING.in`) is not
     copied.
   - A symlink is followed only into the source tree or `/usr/share` (automake's `--add-missing`
     links `COPYING` there).
   - Whatever `build.sh` already put at a target name, a file or a symlink, is kept and never
     written through. Nothing is copied when `usr/share/licenses/<name>` or a parent of it is a
     symlink.
   - A licence that lives elsewhere in the source, under `doc/`, in a README or in a header's
     opening comment, is installed by `build.sh`. So is the text of a tarball whose paths begin
     with `./`, which leaves the real top one directory down (`appstream`, `hdf5`).
   - A recipe with no `source` whose `license =` names `MIT` as one identifier is KDOS's own work
     (every recipe under `src/`, and `ports/core` ones such as `containers-common`). When `$PKG`
     holds at least one file and `usr/share/licenses/<name>/LICENSE` is not there already, kpkg
     makes it a link to `../kdos/LICENSE`. That is the repository's text, which every KDOS root
     carries unowned from
     [10_bootstrap](../../kfs/03-bootstrap/000-file-system.md#kdoss-licence-text) on, so the
     package carries its licence from the binhost as on the image.
   - `MIT-0` and a meta package get no link, and a recipe under `MIT AND` another licence installs
     the other text itself.
   - The image gates list every package that ends with no `usr/share/licenses/<name>`.
10. **Apply the [size and language policy](#size-and-language-policy):** remove HTML and PDF
   manuals and every non-English catalog, handbook and manual page, and the symbol table of an
   executable or shared object over 32 MiB.
11. **Prepare the Python files.** Delete every `*.dist-info/direct_url.json` and the bin
   directories' `__pycache__`, and compile every other `.py` outside `etc` and `var` into
   checked-hash bytecode in `$PKG`, so the package owns the `.pyc` files the image ships; see
   [Packaging](../03-architecture/packaging.md#what-a-build-verifies).
12. **Run the [package lint](#what-the-package-lint-refuses)**, which refuses the package on any
   failure.
13. **Roll `$PKG` into `$PACKAGE_DIR/$PKGNAME` reproducibly:** names sorted, owner and group 0,
   every modification time set to `SOURCE_DATE_EPOCH`, GNU tar format, and a pinned multi-threaded
   `xz` (`-9 --block-size=32MiB`, or `-0` for a package `kpkg install` deletes once installed).
   A package built twice from the same tree is therefore byte-identical. The archive is written
   as `$PKGNAME.part` and renamed once complete. The time it took is logged as
   `Packaged <name>: <N> MB in <s> s`.

#### Debug information

Debug information is the extra data a compiler writes for a debugger when it is given the `-g`
flag; DWARF is the format it is written in. Apart from the symbol table of the largest objects,
`kpkg` strips nothing: a package carries what the port's flags compiled. No port is to ship DWARF
debug information, so a recipe overrides every upstream default that adds `-g`. It does so by flag and
never by editing the source. The cases are:

- **The build system's release mode:** meson's `--buildtype=release`, CMake's
  `-DCMAKE_BUILD_TYPE=Release`, Go's `-ldflags "-s -w"`.
- **The build system's own variable, where it has one:** GCC's `CFLAGS_FOR_TARGET` and
  `CXXFLAGS_FOR_TARGET` for the libraries it builds for its target; CPython's `OPT`, and its
  `ac_cv_prog_cc_g=no`, without which `--with-lto` adds `-g` to the LTO compile and link flags.
- **A `-g` the build puts ahead of `$CFLAGS`** is cancelled by `-g0` at the end of `CFLAGS` or
  `CXXFLAGS` (`newsboat`, `aubio`, `valgrind`, and `ocaml`'s C runtime).
- **A `-g` in a make variable of its own** is cancelled or left out through that variable
  (`linuxcnc`'s `EXTRA_DEBUG=-g0` and `ULFLAGS`, `luajit`'s empty `CCDEBUG` with `TARGET_STRIP=:`
  so its symbols stay).
- **A `-g` in a configure script's own bootstrap**, which reads none of the tree's flags, is
  followed by `strip --strip-debug` on the installed program (Qt 5's qmake, whose bootstrap
  makefile puts `-g` after every compile flag and takes its link flags only from the mkspec).
- **A `-g` appended after the exported flags** by a makefile or CMake project, one in compile rules
  that never read them, or one carried in from a linked archive (the OCaml runtime `kalzium`
  links), is dropped at the link by `-Wl,--strip-debug` in `LDFLAGS` (`frotz`, `nextpnr`,
  `darktable`), or left out by a command-line `CFLAGS` that replaces the makefile's own line
  (`stfl`, `hfsprogs`, `routino`, `bcc`'s libbpf-tools).
- **A compiler that writes DWARF itself and has no switch for it** is followed by
  `strip --strip-debug` on the installed executables, which keeps `.symtab` (`zls`, and the native
  tools `ocaml` builds with its own `-g`). `gcc` strips every ELF file and archive it installs the
  same way: libgcc puts its own `-g` after every flag, and GCC's top-level makefile passes no
  command-line variable down to it, so without the strip `libgcc.a` would carry DWARF into every
  program that links a piece of it.

`make debuginfo` lists what a built tree still carries, by package, and fails above 1 MiB; see
[Testing](testing.md#debug-information-in-the-built-tree). The packages that still carry it, and
why, are in [Known gaps](../06-reference/known-gaps.md#built-packages-still-carry-debug-information).

## Canonical build shapes

This section gives you a starting `build.sh` for each build system, the tool a project uses to
compile and install itself. Each build system has one shape that works on this tree. Start from it
and change only what the project needs. Most of the failures in
[Build troubleshooting](build-troubleshooting.md) come from leaving one of these flags out.

Of the recipes under `ports/core`:

- about 890 run CMake (every KDE module among them);
- 620 run a `configure` script;
- 240 run meson;
- 58 run `cargo build`.

The KDE modules add the flags of ECM, KDE's shared CMake code, to the CMake shape; see
[KDE Frameworks, Plasma and Gear](#kde-frameworks-plasma-and-gear).

Every shape below builds a release, the form of a program meant for users rather than for the
people debugging it. In this tree that means:

- optimised;
- with no debug information;
- with assertions compiled out where the build system's release mode does that. An assertion is a
  check a programmer wrote into the code, which stops the program when something that should
  always be true is not;
- with upstream's SIMD and assembly on. SIMD instructions are processor instructions that work on
  several values at once, and assembly here means routines upstream wrote by hand in the
  processor's own instructions.

How the flags and the checks were chosen is in
[Decisions](../01-philosophy/decisions.md#one-release-flag-set-raised-per-port).

### The release flags

The release flags are the compiler and linker options every port is built with. You do not type
them into a recipe: the build environment sets them, and a build system picks them up from
variables such as `CFLAGS`. This subsection lists them, and says what each one can cost a port, so
that you recognise the failure when a build trips over one.

From `20_selfhost` on, `script/env/chroot.env` exports these to every `build.sh`:

| Variable | Value |
|---|---|
| `CFLAGS` | `-O2 -pipe -std=gnu11 -fPIC -fno-semantic-interposition -fstack-clash-protection -D_FORTIFY_SOURCE=2 -isystem /usr/include/fortify -ffile-prefix-map=/var/cache/kpkg/work=/build` |
| `CXXFLAGS` | the same, without `-std=gnu11` and with `-D_GLIBCXX_ASSERTIONS` |
| `FFLAGS`, `FCFLAGS` | `-O2 -pipe -fPIC -fno-semantic-interposition -fstack-clash-protection -ffile-prefix-map=/var/cache/kpkg/work=/build` |
| `LDFLAGS` | `-Wl,-O1,--sort-common,--as-needed,-z,now,-z,pack-relative-relocs -Wl,--build-id=sha1` |
| `CMAKE_BUILD_TYPE` | `Release`, the type of a CMake project whose recipe names none |
| `CARGO_PROFILE_RELEASE_DEBUG` | `0`, so no crate's release profile turns debug information back on |
| `GOFLAGS` | `-trimpath -buildvcs=false -buildmode=pie` |
| `CGO_CFLAGS`, `CGO_CXXFLAGS`, `CGO_LDFLAGS` | copies of `CFLAGS`, `CXXFLAGS` and `LDFLAGS` |

The same file exports four more things:

- `LANG` and `LC_ALL` as `C.UTF-8`;
- `PIP_ROOT_USER_ACTION=ignore`;
- `CONFIG_SITE` (see [autotools](#autotools));
- from `40_lang` on, the Rust `-sys` switches (see [rust](#rust)).

The compiler adds PIE and the stack protector by default (`--enable-default-pie`,
`--enable-default-ssp`). PIE stands for position-independent executable, a program that can be
loaded at a different memory address on every run. The stack protector is a check the compiler
adds to a function, which stops the program when the function's stack memory has been overwritten.

#### What each option costs a port

A port that builds with these flags needs nothing from this list. It is for the port that does
not. Each entry says what the option does and what a port that cannot live with it needs. Several
entries mention [musl](../06-reference/glossary.md#musl), the C library KDOS uses.

- **`-std=gnu11`** replaces GCC's own default, GNU C23. A source that uses `bool` without
  `<stdbool.h>` needs C23 named after it; see
  [Build troubleshooting](build-troubleshooting.md#a-source-written-for-c23). The option is valid
  for C only. A build that hands `CFLAGS` to the C++ compiler takes the standard in `CC` instead;
  see [Build troubleshooting](build-troubleshooting.md#c-flags-handed-to-the-c-compiler).
- **`--as-needed`** records a library only when an object before it on the link line uses it. A
  makefile that names `-lfoo` ahead of its objects, or a library needed only for its constructor,
  needs `-Wl,--no-as-needed`; see
  [Build troubleshooting](build-troubleshooting.md#a-library-dropped-by---as-needed).
- **`-z,now`** stops musl deferring an unresolved symbol in a plugin opened with `RTLD_LAZY`. A
  plugin that takes symbols from a library loaded after it needs `-Wl,-z,lazy`; see
  [Build troubleshooting](build-troubleshooting.md#a-plugin-that-needs-lazy-binding).
- **`-z,pack-relative-relocs`** writes relative relocations as `DT_RELR`, which musl 1.2.4 and
  later loads. A binary from this tree cannot run under an older C library.
- **`-fno-semantic-interposition`** lets GCC inline an exported function into callers in the same
  file. `LD_PRELOAD` then cannot replace that one call; calls from other files still can be.
- **`-D_FORTIFY_SOURCE=2`** turns on checking wrappers around C library calls. It has enough
  consequences to need its own list, under
  [Fortified C library calls](#fortified-c-library-calls) below.
- **`-D_GLIBCXX_ASSERTIONS`** turns on libstdc++'s precondition checks: an out-of-range
  `operator[]`, `front()` on an empty container, `*` on an empty `optional`. A failed one aborts
  the program with the assertion's text, where it would otherwise read or write out of bounds.
- **`FFLAGS` and `FCFLAGS`** are the set less the C-only options. Unset, a configure falls back to
  `-g -O2` for Fortran and records it in what it installs (R's `Makeconf`).
- **`-buildmode=pie`** makes every Go executable `ET_DYN`, loaded at a random address. A Go program
  built with cgo off is still linked by Go itself and names musl's loader as its interpreter.

#### Fortified C library calls

`-D_FORTIFY_SOURCE=2` is read by the `fortify-headers` port, not by musl. Its headers in
`/usr/include/fortify` wrap `memcpy`, `read`, `snprintf`, `strcpy` and the rest. A call that would
write past an object whose size the compiler knows executes a trap instruction (`SIGILL`) instead
of writing. Only an optimised object is checked.

The wrappers change how a few kinds of source build:

- **A makefile that replaces `CFLAGS` with its own line** drops the include directory and builds
  unchecked.
- **A build that compiles with `-nostdinc` and its own `<string.h>`** keeps its own header,
  because `-I` directories come first.
- **A source that defines `_GNU_SOURCE` after its first system header** still compiles. The port's
  `late-feature-macro.patch` declares each wrapped function that a feature macro gates (`mempcpy`,
  `strlcpy`, `realpath` and the rest) before wrapping it.
- **A program that takes the address of a fortified function** links, and that one call is
  unchecked. The port's `lto-no-always-inline.patch` drops `always_inline` from the wrappers GCC
  sees. A fortified function whose address a program takes (libstdc++'s `std::to_string` passes
  `vsnprintf`) becomes a direct call only after link-time optimisation has partitioned the
  program. There, an `always_inline` body the linker may replace cannot be inlined, and GCC stops
  the link. Without the attribute that one call goes to the C library's own function, unchecked.
  GCC still inlines these small wrappers at every direct call in an optimised build, so those stay
  checked.
- **A source that defines a name as itself, to dodge its own ban on it,** loses that macro when it
  includes a system header, because the wrappers `#undef` each function they wrap before defining
  it. Ghostscript's `stdio_.h` turns `sprintf` into `DO_NOT_USE_SPRINTF` unless it is already a
  macro, and `ghostscript` ships `sprintf-guard.patch` to drop the ban after the includes in the
  two files that call it.
- **A header that has the wrappers cannot be included inside a function body.** The wrappers are
  function definitions, and the headers concerned are `<string.h>`, `<stdio.h>`, `<sys/socket.h>`
  and the rest. A configure test that includes one inside a function fails as a nested function
  and turns the feature off without an error. waf's `CHECK_CODE` wraps its code in `main()` unless
  given `addmain=False`, and `samba`'s `musl-netlink.patch` gives its netlink checks their own
  `main`.

#### What the hardening does not reach

Hardening is the name for options that make a bug in a program harder to turn into an attack. The
hardening these flags give every port is PIE, the stack protector, stack-clash probes, a read-only
GOT (`-z,now`) and fortified C library calls. What it does not reach, measured on the built tree:

| Where | What is missing | Why |
|---|---|---|
| Go | the stack protector, fortification | Go's own compiler and runtime; a cgo object gets the C flags |
| GHC | PIE in the compiler and what it links | GHC's static libraries are not position-independent, so a `-pie` link fails; only a `-dynamic` program links as PIE. `-z,now` is in GHC's target link flags (`CONF_GCC_LINKER_OPTS_STAGE2` in the `ghc` recipe), so the shipped compiler and every program it links bind now |
| Rust | the stack protector | Rust has none by design; `-crt-static` and the C flags reach a crate's C code |
| yices2, wine, valgrind, LuaJIT (and texlive's `luajittex`), mednafen | the stack protector | upstream's own build adds `-fno-stack-protector` after the exported flags |
| mednafen | PIE | upstream's build compiles with `-fno-pic` and links with `-no-pie`; its recipe takes `-fPIC` out of the exported flags so the code matches the executable |
| `librepcb`'s `liblibrepcbslint.so` | a link without the `/usr/lib` `RPATH` entry the lint warns on | the vendored `qttypes` crate's build script passes `-rpath` to Qt's library directory on every Unix target and has no switch for it, and a changed vendored crate fails its checksum file. The entry is the default search path, so it costs one lookup and changes nothing that loads |
| `00_cross`, `10_bootstrap` (`kpkg` among them) | fortification | built before `fortify-headers` is installed; `kpkg`'s and `kinstall`'s compile lines carry the rest of the hardening themselves |

There is no control-flow protection: `-fcf-protection` is ruled out while musl enables no user
shadow stack; see [Decisions](../01-philosophy/decisions.md#one-release-flag-set-raised-per-port).

#### Adding to the flags in a recipe

A recipe adds to these flags and does not replace them. Write
`export CFLAGS="$CFLAGS -Wno-error"`, never `export CFLAGS="-O2 …"`: the second form drops the
prefix map, the hardening and the interposition flag at once.

A package's bytes change with every change to the flags. `KPKG_STRICT_RECIPE` compares recipes,
though, not flags, so an installed port picks a flag change up only when it is rebuilt.

### What the package lint refuses

The package lint is a set of checks on the files a build installed. `kpkgbuild` reads the staged
tree, the files under `$PKG`, before it rolls it into a package, and refuses the package on any of
the rules below. Read this subsection when a build stops at the lint, or before you write a recipe,
to see which install paths and file properties a package may have.

The full table, with every allowlist, is in
[Packaging](../03-architecture/packaging.md#the-package-lint). An allowlist is the list of files
excused from one rule. An entry on it is for a file that is right as it is; anything else is fixed
in the recipe.

**Where files go.** A payload path, the path of a file inside the package, lives under `usr`,
`etc`, `var` or `boot` (`bin`, `sbin` and `lib` are the merged-`/usr` spellings). Some build
systems install by default under prefixes this tree does not use. Those prefixes are refused, each
with its fix:

| Refused | Fix |
|---|---|
| `usr/etc` | `--sysconfdir=/etc`, or the build system's own switch |
| `usr/var`, `usr/com` | `--localstatedir=/var`; `--sharedstatedir=/var/lib`, or `/usr/share` for data shipped beside the package's own (`units` keeps `currency.units` with its definitions) |
| `usr/doc` | `--docdir=/usr/share/doc/$name`, or move it in `build.sh` |
| `usr/lib64`, `lib64` | `-DCMAKE_INSTALL_LIBDIR=lib`, `--libdir=/usr/lib` |
| `usr/lib/systemd`, `lib/systemd` | the build system's switch to skip units, or `rm -rf` after the install: KDOS runs no systemd units, and a KDE module's user units are started by the session's autostart and D-Bus activation instead |
| `etc/grub.d` | the switch that skips it, or `rm -rf` after the install |
| `etc/bash_completion.d` | move each file to `usr/share/bash-completion/completions`, named after the command it completes; a file that must load when the shell starts, such as one that only extends another command's completion (`pass-otp`), goes to `usr/share/bash-completion/startup` as `<name>.bash` |
| `run`, `var/run` | `rm -rf`: both are tmpfs at run time and a staged file is lost |
| `usr/local` | `--prefix=/usr`. Only a `kdos-*` program may ship it |
| `etc/X11` | the build system's switch, or `rm -rf` after the install: KDOS has no X server configuration, and no package ships it |

The same rule fails an ELF file that names `/usr/etc` or `/usr/var` as a path. ELF is the file
format of Linux programs and shared libraries. A configure run without `--sysconfdir=/etc`
compiles that directory in, and the program then never reads `/etc`.

**Modes.** A file's mode is its permission bits. Three rules apply:

- A regular file is readable by everyone unless it is a credential on the allowlist.
- A file in `usr/bin` or `usr/sbin` has an `x` bit.
- Nothing is world-writable without the sticky bit.

`install -m` sets a mode. A generator that writes `0600` (neverball's `mapc`) is followed by
`chmod -R a+rX` on what it wrote. A group-writable path is reported as a warning.

**Patch leftovers.** GNU `patch` keeps the original as `<file>.orig` when a hunk applies with fuzz,
and `make install` of a header directory ships it. Apply patches with
`patch -p1 --no-backup-if-mismatch`, or refresh the patch so it applies exactly.

**pkg-config files.** A `.pc` file tells other builds which compiler and linker flags a library
needs. A `.pc` the port installs keeps to these rules:

- It states its `Version`.
- It names no `/usr/local` and no work directory.
- It does not carry the tree's `LDFLAGS` into its `Libs`, because those reach every consumer's
  link line. A build that writes `$LDFLAGS` into `Libs` takes the value it needs on the
  `make install` line instead, or `Libs` is set from the build system's own variable for it.
- Every module must resolve with `pkgconf --cflags --libs` for an ordinary user, so each module it
  `Requires` is a port in `depends`, under the name that port's `.pc` file has.

Flags upstream puts in `Libs` on purpose (`-Wl,--export-dynamic` in `gmodule`, `-Wl,-E` in LuaJIT)
stay.

**ELF objects.** The rules sit beside the hardening above, on x86-64 executables and shared
objects outside `testdata/` directories. Several concern `RPATH` and `RUNPATH`, the lists of
directories a program records for the loader to search for its shared libraries. Three things
fail the package:

- **An executable stack.** It comes from one of two sources, and each has its own fix:
  - An assembly file without a `.note.GNU-stack` section. `-Wl,-z,noexecstack` in `LDFLAGS` fixes
    it (`libretro-melonds`, and `onnxruntime` with `-Wa,--noexecstack` in `ASMFLAGS`).
  - A trampoline for a nested function in C or a Fortran internal procedure passed as an argument.
    `-ftrampoline-impl=heap` in the language's flags puts the trampolines in heap memory and fixes
    it (`wsjtx`'s `jt9`, through `FFLAGS`). `-z noexecstack` alone would leave a program that
    faults the first time it calls one.

  A build that links `-z execstack` itself is told not to through its own switch (Ardour's waf
  `--no-execstack`).
- **`TEXTREL`:** a shared object with non-PIC code, which is code that is not position-independent.
  Build the object with `-fPIC`.
- **A build directory or a relative entry in `RPATH` or `RUNPATH`.** An entry under `/var/cache`,
  `/workspace` or `/tmp` is a build directory, which on the target is absent or writable by
  others. A relative entry such as `lib` is searched by the loader from the working directory of
  whoever runs the program. `$ORIGIN`-relative entries pass; `$ORIGIN` stands for the directory
  the object itself is in. The fix is the build system's install-time setting:
  - For CMake, `CMAKE_INSTALL_RPATH` (or `-DCMAKE_SKIP_INSTALL_RPATH=ON` for a program whose
    libraries are in `/usr/lib`).
  - For libtool, `make install` rather than copying a binary out of the build tree, because
    libtool relinks a program without its `.libs` path only when it installs it.
  - A CMake project that copies its libraries into place with `install(DIRECTORY)` ships them
    with their build RPATH, which `-DCMAKE_SKIP_BUILD_RPATH=ON` leaves out (`tenacity`).

Three more are warned about, not failed: an object linked without `BIND_NOW` (the build dropped
`$LDFLAGS`), an `RPATH` entry that is `/usr/lib` (the default search path, so the entry only adds
a lookup), and an empty `RPATH` component.

**Removing a `/usr/lib` entry.** The build system's own switch removes it:

- CMake's `-DCMAKE_SKIP_INSTALL_RPATH=ON` (`openbabel`, `sundials`, `libjpeg-turbo`, `ledger`).
- configure's `--disable-rpath` or `--without-rpath` (`tcl`, `sqlite`, `notmuch`, and gettext's
  libintl search in `cryptsetup`, `libexif` and `partclone`).
- The make variable that carries it (`slang`'s `RPATH=`, `readline`'s `SHLIB_XLDFLAGS` without its
  `-rpath`, `lm-sensors`' `EXLDFLAGS`).
- A configure cache variable (boost.m4's `boost_cv_rpath_link_ldflag=-L` in `liborcus` and
  `libixion`, which turns its `-rpath` into a second `-L`).

Qt adds none. `qt6-qtbase` is built with its `rpath` feature off, so qmake and pyqt-builder
consumers (`gpxsee`, `python3-pyqt6`, `calibre`) link without one. A Qt QML plugin's `$ORIGIN`
entry is turned off with `QT_NO_QML_PLUGIN_RPATH` (`gcompris`, through a toolchain file, because
its Box2D plugin is a CMake external project that receives only the toolchain file from the outer
build).

Where upstream writes the entry itself and no switch exists, a `.patch` drops it:

- perl's `liblist-default-dirs.patch` keeps `/usr/lib` and `/lib` out of `LD_RUN_PATH` for every
  XS module built with MakeMaker.
- `aalib`'s `config-no-rpath.patch` takes the `-rpath` out of `aalib-config --libs`.
- `gnucash`'s `install-rpath.patch` keeps only its private `/usr/lib/gnucash`.

**Restoring `BIND_NOW`.** A build drops `BIND_NOW` where its link line does not take `$LDFLAGS`.
Hand the flags to the variable that line reads:

- A configure that assigns `LDFLAGS` itself takes them again on the `make` line (`gavl`).
- An old libtool that drops `-Wl,` flags from a shared link takes them through `CC` (`aalib`).
- A makefile rule that reads only the compile flags takes them there (`perf`'s `EXTRA_CFLAGS`,
  which its `dlfilters` link reads).
- A bootstrap makefile takes them in the variable it leaves undefined (`qt5-qtbase`'s qmake,
  `EXTRA_LFLAGS`).

A Haskell program binds now because GHC's own link flags carry `-z,now` (the `ghc` row above), so
`pandoc`, `shellcheck` and `cabal-install` need nothing of their own.

### Every port

This is the checklist for a recipe. It asks whether the port is built as a release, whether it
takes the tree's flags, and whether it carries code tied to the machine that built it. Check each
of these against the recipe, whichever build system it uses.

**Compare with Alpine and T2 SDE.** Both are Linux distributions that publish their recipes, so
you can read how each builds the same project.

- Alpine's recipe is
  `https://gitlab.alpinelinux.org/alpine/aports/-/raw/master/<repo>/<pkg>/APKBUILD`, with `<repo>`
  one of `main`, `community` and `testing`.
- T2 SDE's is under `https://svn.exactcode.de/t2/trunk/package/<category>/<pkg>/` (`*.conf`,
  `*.desc`).

Look for `${CFLAGS/-Os/-O2}` or `-O3`, `-flto`, `--optflags`, `-DNDEBUG`, `--enable-*asm`, `nasm`
among the build dependencies, and `CMAKE_BUILD_TYPE`.

**No debug build.** None of these appear in a recipe:

- `-O0`;
- `-g` or `-ggdb` added by the recipe;
- `--enable-debug`, `--with-debug` or `-DDEBUG`;
- CMake's `Debug`, `RelWithDebInfo` or an empty build type;
- meson's `debug`, `debugoptimized`, or `plain` with no flags;
- `cargo build` without `--release`;
- zig without an optimize mode;
- qmake's `CONFIG+=debug` or `debug_and_release`.

A switch that only makes a debug path available at run time is not a debug build: `ocl-icd`'s
`--enable-debug` is upstream's default and prints nothing unless `OCL_ICD_DEBUG` is set.

**Every compile and link line takes the exported flags.** A build system that reads none from the
environment is handed them through its own variable. The check is the build log's compile and
link lines, not the recipe. The tree's examples:

- b2's toolset declaration in a `user-config.jam` (`boost`, as Alpine does; a b2 argument would
  split `LDFLAGS` at its commas).
- qmake's release variables through `--qmake-setting` (`python3-pyqt6`, `python3-qscintilla`).
- A makefile's link command or flag variable given on the command line, with the makefile's own
  entries restated after the exported flags (`zip`'s `BIND`, `stk`, `ladspa`, `hfsprogs`,
  `routino`).
- The one variable a makefile appends to its own (DarkPlaces' `CPUOPTIMIZATIONS` in `xonotic`,
  which carries `LDFLAGS` as well because its release link line repeats it).

Where the build system overwrites the flags and no variable reaches the compile, a patch puts
them first: `translatelocally`'s `marian-honour-flags.patch`, because marian sets
`CMAKE_CXX_FLAGS` outright.

Upstream's own level and maths options come after the exported flags and stand, even `-Ofast`,
`-ffast-math` or `-Os`, where upstream chose them for its code: `goxel`, `hydrogen`,
`sauerbraten`, `cataclysm-dda`, `retroarch` and `routino` build as upstream intends. A realtime or
kernel-side part upstream compiles with fixed flags keeps them (`linuxcnc`'s realtime components).

**No machine-specific code.** The build machine's CPU is not the one that runs the package, so a
recipe never asks the compiler to use what the build machine happens to have. That rules out
`-march=`, `-mtune=`, `-mcpu=native`, zig's `-Dcpu=native`, rustc's `target-cpu`, `GOAMD64` above
v1, and a project's own "optimise for this machine" switch, such as libsodium's `--enable-opt`.
The feature level is [`kdos march`](../04-programs/kdos-command.md#kdos-march)'s to choose, per
machine. What to do instead depends on upstream:

- **Upstream selects SIMD code at run time.** Turn that on: gmp's `--enable-fat`, stockfish's
  `ARCH=x86-64-universal`, and the dispatch dav1d, x265, libjpeg-turbo and ffmpeg carry.
- **Upstream selects it only at build time.** Build one copy per level and let the program choose
  among them as it starts. `john` ships an AVX-512BW, AVX2, XOP, AVX and SSE2 build, each compiled
  with `-DCPU_FALLBACK` to hand over to the next when the processor lacks its level. `satdump`
  builds its DVB plugin with SSE4.1 and again without, and each copy registers its decoders only
  where the other does not.
- **A default is above x86-64 v1 or taken from the build machine.** Watch for these. numpy's
  `cpu-baseline` defaults to x86-64 v2, so its recipe passes `-Dcpu-baseline=none` and keeps the
  run-time dispatch. duckdb's `DUCKDB_OPTIMIZATION_PROFILE` defaults to `CLI`, which compiles
  every target with `-march=x86-64-v3`, so its recipe passes `NONE`. OpenBLAS infers the CPU for
  its code outside the kernels unless `TARGET` names one.
- **Upstream's code has a floor it cannot go below.** The floor stays, with nothing added above
  it. marian, in `translatelocally`, compiles with `-msse4.1` whatever it is given, so its
  `BUILD_ARCH` is `x86-64` rather than its default `native`, and the package needs SSE4.1.
  Blender compiles with `-march=x86-64-v2`, and the package needs SSE4.2. Each such floor is
  named in [Known gaps](../06-reference/known-gaps.md#blender-needs-a-processor-with-sse42).

**SIMD and assembly on, with the assembler in `depends`.** The assembler is `nasm` for ffmpeg,
x264, x265, dav1d, libvpx (`--as=nasm`), libjpeg-turbo (`-DWITH_SIMD=ON`) and libass
(`--enable-asm`), and openssl is never configured with `no-asm`. SIMD options above SSE2 stay off,
since the baseline is x86-64 v1 (kodi's `ENABLE_SSE3=OFF` and its siblings). lame's assembly
routines are written for i386 alone, so on x86-64 its configure leaves them out whatever
`--enable-nasm` says.

**`-O3` for a hot port by pattern.** A hot port is one whose code a running system spends much of
its time in. Where upstream's own default is `-O3` and the exported `CFLAGS` replaces it, as for
zstd, lz4, xxhash, openssl and sqlite in Alpine, raise the level in `build.sh`:

```bash
export CFLAGS="${CFLAGS/-O2/-O3}" CXXFLAGS="${CXXFLAGS/-O2/-O3}"
```

meson needs this form: it puts the exported `CFLAGS` after its own `-O3`, so `-Doptimization=3`
alone loses to `-O2`.

**LTO only for the hot libraries.** Link-time optimisation (LTO) lets the compiler optimise across
all of a program's source files when it links them. It is for code that most of the desktop's time
is spent in. In this tree that is:

- python, built with PGO and `--with-lto`. PGO is profile-guided optimisation: the compiler
  optimises with measurements taken from a trial run of the program;
- Pillow's imaging modules;
- cmake, through its own `CMake_BUILD_LTO`;
- the media and drawing libraries: ffmpeg, x264, x265, dav1d, libvpx, zstd, lz4, flac, opus,
  pipewire, pixman, cairo and harfbuzz.

Nothing else gets it, however large: not Qt, nodejs, perl, R, LibreOffice, WebKit, the browsers or
the applications. Turning it on takes these steps:

- **The switch.** Use the project's own switch where it has one (`--enable-lto` in x264,
  `--enable-lto=auto` in ffmpeg, `-Db_lto=true` in meson,
  `-DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON` in CMake) and `-flto=auto` in both `CFLAGS` and
  `LDFLAGS` otherwise.
- **A fixed seed.** Each of the thirteen media and drawing libraries above also adds
  `-frandom-seed=<port>` to `CFLAGS` (and `CXXFLAGS` for C++). GCC names each object's
  `.gnu.lto_*` sections with a random number unless that flag fixes it, and an archive keeps those
  sections, so without it a port that ships a `.a` differs on every build.
- **Fat objects in a shipped archive.** A port that ships a `.a` also adds `-ffat-lto-objects`, or
  the archive holds only bytecode and links only through GCC's plugin; zstd and lz4 do both.
- **GCC's archive tools.** binutils' own `ar` and `nm` load no such plugin here
  (`/usr/lib/bfd-plugins` holds none). A build that links its programs against internal archives
  of LTO objects therefore exports `AR=gcc-ar NM=gcc-nm RANLIB=gcc-ranlib`, or the archive index
  is empty and the link fails on every symbol in it. flac does, and so does Pillow, whose
  `_imaging` module links a static library of `Mode.c`. A Python extension or any other shared
  object may leave symbols undefined, so there the link succeeds and the failure comes at import,
  as `symbol not found`. Meson and CMake's own LTO switches choose the `gcc-` tools themselves.
- **Two identical builds.** Keep the change only once the port builds byte-identically twice.
  python does not: it passes no `-frandom-seed`, and its profile-guided build differs on every run
  anyway ([Known gaps](../06-reference/known-gaps.md#python3-differs-between-two-builds-of-the-same-tree)).

**The job count is `$KDOS_JOBS`**, never `nproc`: `scons -j"$KDOS_JOBS"`, not
`scons -j"$(nproc)"`. `nproc` reports the machine's processors and ignores the count the build was
given.

### autotools

Autotools is the build system behind a `./configure` script: you run the script to set the build
up, then `make` to compile and `make install` to install. The shape is:

```bash
./configure --prefix=/usr --sysconfdir=/etc --libdir=/usr/lib --disable-static
make
make DESTDIR=$PKG install
```

**Where the directories come from.** configure takes the exported flags, and reads
`script/env/config.site` through `CONFIG_SITE` before anything else. Under `--prefix=/usr` that
file puts `sysconfdir`, `localstatedir` and `sharedstatedir` at `/etc`, `/var` and `/var/lib`,
where autoconf's defaults are `/usr/etc`, `/usr/var` and `/usr/com`. A directory named on the
command line keeps its value. The paths are compiled into the program as well as installed. Name
them anyway, as the shape above does: the site file is the tree's default, and a recipe built
outside the chroot phases does not read it.

**Translation catalogs under `/usr/lib/locale`.** A configure that uses glib's
`AM_GLIB_GNU_GETTEXT` sets `DATADIRNAME=lib` on musl, which lacks glibc's `_nl_msg_cat_cntr`, and
so compiles in and installs its catalogs under `/usr/lib/locale`. configure assigns the variable
itself, so neither the environment nor the site file reaches it. Pass `DATADIRNAME=share` on both
the `make` and the `make install` line.

**Release switches.** Read `./configure --help` for `--disable-debug`, `--disable-assert`
(autoconf's `AC_HEADER_ASSERT`, which defines `NDEBUG`), and `--enable-asm`, `--enable-simd` or
`--enable-sse2`, and pass the release side of each.

### meson

meson is a build system that sets a project up in a separate build directory and compiles it with
ninja. The shape has three commands: set up, compile, and install into `$PKG`.

```bash
meson setup build --prefix=/usr --sysconfdir=/etc --libdir=lib \
      --buildtype=release -Dtests=disabled -Ddocs=disabled
meson compile -C build
DESTDIR=$PKG meson install --no-rebuild -C build
```

**The wrapper and subprojects.** `meson` in a chroot phase is `script/bin/meson`, which adds
`--wrap-mode=nodownload` to every setup whose arguments choose no wrap mode. A subproject is a
second project that a meson project builds as part of itself. One whose source the recipe does not
carry then fails the setup with the subproject's name, instead of meson trying to clone it with no
network. A recipe that wants the system library or nothing passes `--wrap-mode=nofallback`, which
the wrapper leaves alone.

**The library directory.** Every meson setup needs `--prefix=/usr --libdir=lib`. Without
`--libdir`, meson picks the library directory from the machine it runs on: `lib64` wherever
`/usr/lib64` is a real directory, `lib` where it is a link, as it is in the build tree. Naming
`lib` keeps the payload the same wherever the setup runs, and a `usr/lib64` path in a package is
refused (see [What the package lint refuses](#what-the-package-lint-refuses)).

**The buildtype.** Every meson setup also names its buildtype, `--buildtype=release` or
`-Dbuildtype=release`. meson's default is `debug`, which compiles `-g -O0` into every object.
`kpkg` strips no debug information, so the package would ship unoptimised code and its DWARF.
`testing/preflight.sh` fails a recipe that runs `meson setup` without naming a buildtype.

**Assertions stay on.** The buildtype does not define `NDEBUG`, the macro that compiles
`assert()` checks out, so a meson port keeps them, and a recipe leaves them on. In a library that
parses a file, a peer's message or a kernel interface, an assertion is the last check between bad
input and memory corruption, and outside an inner loop it costs nothing that can be measured. The
security- and hardware-facing libraries never turn them off: p11-kit, pcsc-lite, ccid, libdrm,
libepoxy, libglvnd, libva, libva-intel-driver, libplacebo, wayland, bubblewrap and xdg-dbus-proxy.

`-Db_ndebug=if-release` is for a port whose assertions sit in a hot path it spends its time in,
and only these pass it:

| Port | What `NDEBUG` removes |
|---|---|
| gtk4 | the checks in the roaring bitmaps under `GtkBitset`, walked on every list-view update |
| openh264 | the encoder's per-slice checks; upstream's own release `Makefile` defines `NDEBUG` |
| mesa | `-D b_ndebug=true`, the driver's checks on every draw call |

harfbuzz sets `b_ndebug=if-release` in its own `default_options` and needs nothing from the
recipe. Before adding a port to that table, read what its `meson.build` hangs on the buildtype
rather than on `b_ndebug`. gtk3 and gtk4 take `G_DISABLE_ASSERT` and `G_DISABLE_CAST_CHECKS` from
`optimization`, and glib takes `G_DISABLE_ASSERT` from its own `glib_debug` option, so for gtk3 and
glib `b_ndebug` changes nothing.

**The optimisation level.** meson's release optimisation is `-O3`, but the exported `CFLAGS`
follows it on the command line, so a meson port builds at `-O2` unless its recipe raises `CFLAGS`
itself (see [Every port](#every-port)).

**Option names.** Check option names against the tarball's own `meson_options.txt` or
`meson.options`. meson fails at setup on an unknown option, before a line is compiled, and there
is no universal spelling: one project's disable flag is fatal in the next. meson's built-in
options are always valid.

`testing/preflight.sh` checks every `-D` against the option files of every tarball the port
carries, and checks the values of the option types that take a closed set. It does so only for a
port whose tarball has been fetched, so run `make fetch` (or `ports/fetch <port>`) before trusting
that check.

**Documentation.** `-Ddocs=disabled` turns off the HTML and API references. Where a project puts
its manual pages behind their own option (`-Dman=true`, `-Dman-pages=enabled`), that option stays
on; see [Manual pages](#manual-pages).

### cmake

CMake is a build system that reads a project's `CMakeLists.txt` and writes the files another tool,
`make` or ninja, then builds from. The shape configures in a `build` directory, compiles, and
installs into `$PKG`:

```bash
mkdir build && cd build
cmake .. -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_INSTALL_LIBDIR=lib \
      -DBUILD_SHARED_LIBS=ON -DBUILD_TESTING=OFF
make
make DESTDIR=$PKG install
```

**The policy floor.** The tree's CMake is 4.5.1, which refuses a project that declares a minimum
version below 3.5; `CMAKE_POLICY_VERSION_MINIMUM=3.5` raises that floor without a patch. `-G Ninja`
with `ninja` and `DESTDIR=$PKG ninja install` works equally well and is common in the tree.

**The library directory.** The tree's `GNUInstallDirs` defaults `CMAKE_INSTALL_LIBDIR` to `lib`,
never `lib64` (`gnuinstalldirs-lib.patch` in the `cmake` port), because `/usr/lib64` is only a
link to `/usr/lib` and a `usr/lib64` payload path is refused. Name it anyway: a project that sets
its own default ignores `GNUInstallDirs`, and the command line is what a reader sees.

**The build type and assertions.** Release appends `-O3 -DNDEBUG` after the exported `CFLAGS`, so
a CMake port builds at `-O3` with assertions off. Three things follow:

- Name the build type in the recipe even though `CMAKE_BUILD_TYPE` is exported: the command line
  is what a reader sees.
- A recipe that sets `CMAKE_C_FLAGS_RELEASE` or `CMAKE_CXX_FLAGS_RELEASE` itself keeps `-DNDEBUG`
  in it.
- A project can put `-UNDEBUG` back behind its own switch whatever the build type. LLVM's
  `LLVM_ENABLE_ASSERTIONS` follows the build type and is off in Release, but
  `LIBUNWIND_ENABLE_ASSERTIONS` defaults to on, so the `libunwind` recipe names it off. Look for
  an `*_ENABLE_ASSERTIONS` option before trusting Release alone.

**SIMD and LTO.** Turn on the project's SIMD options, such as `WITH_SIMD`, `ENABLE_ASSEMBLY` and
`*_ENABLE_ASM`, and leave `CMAKE_INTERPROCEDURAL_OPTIMIZATION` off except in a port on the LTO
list in [Every port](#every-port).

**Option names.** A misspelt CMake option is a warning, not an error, the opposite of meson. Read
the warning about unused variables in the log rather than trusting the exit status, and take
option names from the project's own `option()` declarations.

### rust

A Rust program is built by `cargo`, Rust's build tool, from the libraries it depends on, called
crates. A build has no network, so the crates come from a vendor bundle beside the recipe (see
[Vendoring](#vendoring)). The shape unpacks the bundle, sets the environment, builds, and installs
the program:

```bash
tar xf $PORT_SRC/${name}-vendor-${version}.tar.xz
export CARGO_HOME="$SRC_ROOT/.cargo"
export RUSTFLAGS="-C target-feature=-crt-static"
export LIBCLANG_PATH=/usr/lib
export CARGO_NET_OFFLINE=true
cargo build --release --frozen --offline
install -Dm755 target/release/<program> $PKG/usr/bin/<program>
```

**Dynamic linking.** The `RUSTFLAGS` line is required. The musl target links statically unless
told otherwise, and a crate that binds a system library then fails to link, or carries a private
copy of the library that no update to its port reaches. Preflight fails any recipe that runs
`cargo build`, `install`, `cbuild` or `cinstall` without `-crt-static`.

`LIBCLANG_PATH` matters when a crate runs bindgen, which loads `libclang` at build time and cannot
do so from a static binary. `ports/fetch` warns when it vendors `bindgen` for a recipe that lacks
the `RUSTFLAGS` line.

A meson project with Rust code takes the flag in `RUSTC="rustc -C target-feature=-crt-static"`,
not in `RUSTFLAGS`. meson asks the bare compiler command whether the target is `crt-static`, and
with the answer yes it links Rust's own `libc.a` into every shared library that takes a Rust
static library. See
[Rust with a binding generator](build-troubleshooting.md#rust-with-a-binding-generator).

**System libraries, not bundled copies.** A `-sys` crate is one that binds a C library, and it may
carry a copy of that library's source. From `40_lang` on, `script/env/chroot.env` exports the
switches that make a `-sys` crate link the system library through pkg-config instead of compiling
the copy it carries:

- `LIBGIT2_NO_VENDOR=1` (libgit2-sys, even under a `vendored-libgit2` feature);
- `RUSTONIG_SYSTEM_LIBONIG=1` (onig_sys);
- `LIBSQLITE3_SYS_USE_PKG_CONFIG=1` (libsqlite3-sys, even under `bundled`);
- `ZSTD_SYS_USE_PKG_CONFIG=1` (zstd-sys).

`libgit2` is built in `30_foundation`, so `rust` and `cargo-c` in `31_compilers`, whose cargo
links it, export `LIBGIT2_NO_VENDOR=1` themselves. Their cargo also links the `curl`, `zlib`,
`openssl` and `libssh2` ports through pkg-config, and each `-sys` crate compiles its bundled copy
in silence when pkg-config finds none. libssh2-sys asks pkg-config only under
`LIBSSH2_SYS_USE_PKG_CONFIG=1`, which both export too.

What a recipe does about it:

- **A crate whose library is not installed,** or whose pinned library version the system's does
  not satisfy, fails in its build script with the library's name. Add the library's port to
  `depends`.
- **`build.sh` then checks the program** with `readelf -d … | grep -q 'NEEDED.*\[<library>\]'`
  after `cargo build`, as `bat`'s, `atuin`'s and `caligula`'s do. A crate that falls back to its
  own copy then stops the build instead of shipping it.
- **A crate with no switch keeps its copy only through a feature.** `lzma-sys` probes pkg-config
  for `liblzma` unless its `static` feature is on. Where the program's own `Cargo.toml` turns that
  on (`xz2` with `features = ["static"]`), a patch beside the recipe drops the feature, as
  `caligula`'s `xz2-shared-liblzma.patch` does.

**TLS is the same rule.** rustls' default crypto provider is AWS-LC, compiled into the binary by
`aws-lc-sys`, where no package database sees its version.

- A crate with a `native-tls` feature builds with it and the system OpenSSL (`openssl` and
  `pkgconf` in `depends`), and `build.sh` checks the binary NEEDs `libssl.so`, as `xh`'s does.
- A crate without one keeps AWS-LC and gets a row in `src/system/kdos-tools/secdb/bundled.txt`
  with the version its vendored `aws-lc/include/openssl/base.h` states, which a bump of the vendor
  bundle rewrites. See [Bundled copies](../03-architecture/packaging.md#bundled-copies).

**The release profile.** `cargo build` always takes `--release`; `cargo install` builds the
release profile by default, and no recipe passes `--profile dev` or `--debug`. The profile's
optimisation level, codegen units and LTO stay at cargo's defaults: one codegen unit with LTO
roughly doubles a Rust build. Where Alpine's recipe sets them for a hot program, set them in that
recipe alone, with `CARGO_PROFILE_RELEASE_LTO=true` and `CARGO_PROFILE_RELEASE_CODEGEN_UNITS=1`.
In a mixed build, meson's buildtype or corrosion's `CMAKE_BUILD_TYPE` chooses the cargo profile.

### go

A Go program is built by the `go` command, from a vendor bundle of the modules it depends on. The
shape unpacks the bundle, turns cgo off, builds one program and installs it. cgo is the part of Go
that lets a Go program call C code.

```bash
tar xf $PORT_SRC/${name}-vendor-${version}.tar.xz
export CGO_ENABLED=0
go build -mod=vendor -ldflags "-s -w" -o <program> ./cmd/<program>
install -Dm755 <program> $PKG/usr/bin/<program>
```

**`-s -w` on every link.** Every `go build` and `go install` passes `-s -w` in its `-ldflags`.
Without them the Go linker writes DWARF and a symbol table, which `kpkg` does not strip. Two
details matter:

- A recipe that stamps a version puts both in the same string,
  `-ldflags "-s -w -X main.version=$version"`, because a second `-ldflags` replaces the first.
- `GOFLAGS` does not carry them, because a recipe's own `-ldflags` replaces the one it names.

`testing/preflight.sh` fails a `go build` or `go install` whose `-ldflags` lacks either flag,
and a `build.sh` that runs `make.bash` without both in `GO_LDFLAGS`.

**The exported `GOFLAGS`.** `-trimpath`, `-buildvcs=false` and `-buildmode=pie` come from the
exported `GOFLAGS`. A recipe that sets `GOFLAGS` itself extends it,
`GOFLAGS="$GOFLAGS -mod=vendor"`, or loses all three. A `-buildmode` on the command line
(`c-shared`, `c-archive`) overrides the exported one. The `go` port's own `make.bash` clears
`GOFLAGS`, so that recipe gives the toolchain's linker `-buildmode=pie -s -w` through
`GO_LDFLAGS` instead. `GOAMD64` stays unset, which is v1.

**cgo.** Most Go ports build with cgo off. A program that binds a C library sets `CGO_ENABLED=1`,
and cgo then compiles and links its C with the exported `CGO_CFLAGS` and `CGO_LDFLAGS`.

**A Go program built through a makefile.** One whose upstream builds through a makefile passes the
vendor flag through it: `make PREFIX=/usr GOFLAGS="$GOFLAGS -mod=vendor"`, then
`make PREFIX=/usr DESTDIR=$PKG install` (`aerc` is the example). A makefile that writes its own
`-ldflags` passes `-s -w` only when told:

- podman's, buildah's and skopeo's append `EXTRA_LDFLAGS="-s -w"` and aerc's
  `GO_EXTRA_LDFLAGS="-s -w"`.
- A binary such a makefile builds with no `-ldflags` at all takes them from
  `GOFLAGS="$GOFLAGS \"-ldflags=-s -w\""`, which a command-line `-ldflags` replaces.

Preflight does not see inside a makefile, so read its `go build` lines.

**The output name.** Build into an output name that is not also a directory in the source, or
`go build` writes the binary inside that directory.

**The installed Go.** The `go` port installs upstream's `$GOROOT/go.env` with `GOTOOLCHAIN=local`
(`go-env-toolchain-local.patch`). On the system, `go get` and `go install <module>@latest` use
the module proxy and checksum database, and a `go.mod` that asks for a newer Go fails instead of
downloading a toolchain. A port's build reaches neither, because it builds from its vendor bundle.
The `testdata` directories under `$GOROOT/src` are not installed; only `go test std` reads them.

### zig

A Zig project is built and installed by one command, `zig build`:

```bash
zig build -Doptimize=ReleaseSafe -Dcpu=baseline --prefix "$PKG/usr"
```

Name an optimize mode, `-Doptimize=ReleaseFast` or `ReleaseSafe` (or `--release` where the
project's `build.zig` offers it), and always pass `-Dcpu=baseline`. zig compiles for the build
machine's own CPU unless told otherwise, and the package then stops with an illegal instruction on
an older one.

A `build.zig` that links a system library through pkg-config needs `unset PKG_CONFIG_PATH`. Zig
reads the whole of `pkg-config --list-all` and stops with `error: ReadFailure` past 400 KiB, and
the tree's `PKG_CONFIG_PATH` makes pkgconf list every package several times.

### qmake

qmake is Qt's own build tool: it reads a project's `.pro` file and writes a makefile. The shape
runs it, then `make`, then installs into `$PKG`:

```bash
qmake6 CONFIG+=release QMAKE_CFLAGS_RELEASE="$CFLAGS" QMAKE_CXXFLAGS_RELEASE="$CXXFLAGS" \
       QMAKE_LFLAGS_RELEASE="$LDFLAGS" PREFIX=/usr
make
make INSTALL_ROOT=$PKG install
```

Pass `CONFIG+=release`, never `debug` or `debug_and_release`. Qt's qmake reads no flags from the
environment, so the three flag variables carry them. Each replaces the mkspec's release value
(`-O2`, `-Wl,-O1`), which the exported flags already hold, and leaves alone the base
`QMAKE_LFLAGS` that a project's `.pro` adds to. A PyQt binding built by `sip-build` takes the same
three as `--qmake-setting "QMAKE_CXXFLAGS_RELEASE = $CXXFLAGS"` and so on.

### SCons, waf and other build tools

SCons and waf are two build tools written in Python. What a recipe checks for each:

- **SCons** ignores the environment unless the project's `SConstruct` imports it. Pass the release
  switch it defines (`mode=release`, `debug=no`, `optimize=yes`) and hand it `CFLAGS`, `CCFLAGS`
  or `LINKFLAGS` where it takes them.
- **waf** reads `CFLAGS` from the environment. Check that no `--debug` or `--enable-debug` is
  passed.

### Python, Perl, Haskell, Node and OCaml modules

A module for one of these languages is built by the language's own packaging tool. For each
language, this is what a recipe has to check or add.

**Python** (setuptools or a PEP 517 backend). A C extension compiles with the interpreter's own
`-DNDEBUG -O3` followed by the exported `CFLAGS`, so there is nothing to add. Check two things:

- **The accelerated build is on,** with no `*_NO_EXTENSIONS` set and its Cython build enabled.
  Where a failed compile falls back to pure Python without an error, make the extension required:
  MarkupSafe and wcwidth take `CIBUILDWHEEL=1` for that, PyYAML `PYYAML_FORCE_LIBYAML=1`.
- **An installed test suite is removed.** A package that installs its own test suite has its
  `tests` directories removed after the install: numpy, scipy, pandas, sympy and matplotlib lose
  every one, and astropy every one below its top-level `astropy/tests`, which
  `astropy/__init__.py` imports. A package whose other modules import its tests (twisted, samba)
  keeps them.

**Perl.** A `perl-*` recipe adds nothing, because XS modules (Perl modules with C code in them)
take the settings the `perl` port recorded when it was built. What that port does:

- **Flags.** `Configure` ignores the exported `CFLAGS` and `LDFLAGS`, so the `perl` port passes
  them: `-Doptimize="$CFLAGS"` (as Alpine does), `-Dldflags="$LDFLAGS"` and
  `-Dlddlflags="-shared $LDFLAGS"`, with `-Dloclibpth=' ' -Dlocincpth=' ' -Dglibpth=/usr/lib` so
  no `-L/usr/local/lib` is recorded with them.
- **Threads.** perl is threaded (`-Dusethreads`, archname `x86_64-linux-thread-multi`). An XS
  module is compiled for that ABI, and a change to it rebuilds every `perl-*` port with C in it.
- **The same output from any build host.** The recipe writes a `config.over`, which `Configure`
  loads last, setting the host name, the kernel version (from the installed kernel headers) and
  `cf_time` (from `SOURCE_DATE_EPOCH`), so `Config_heavy.pl` and `CORE/config.h` are the same
  from any build host.
- **Manual pages.** Module manual pages are section `3pm`, so they never share a name with a C
  library's section 3 page.
- **The interpreter library.** `/usr/lib/libperl.so` links the interpreter library in `CORE/`, so
  a program that embeds perl (PostgreSQL's PL/Perl) finds it without an `RPATH`.
- **Berkeley DB.** `-Ui_db` keeps `DB_File` out of the interpreter whatever Berkeley DB the build
  tree holds; it is the `perl-db-file` port, built after `db`.

**Haskell** (cabal). Keep the default `-O1`, pass no `--enable-debug-info`, and `-O2` only where
upstream asks for it.

**Node** native modules. node-gyp builds Release by default; pass no `--debug`.

**OCaml.** Build the native `ocamlopt` targets where upstream offers them beside bytecode.

### java

No Ant, Maven or Gradle is a port, so a Java program is compiled with `javac` and packed with
`jar` directly. Each dependency is a recipe source: its `-sources.jar` from Maven Central, or its
repository's tarball when no sources jar is published.

The shape unpacks the dependencies' sources, compiles the program against them, packs the classes
into one jar, and installs it:

```bash
mkdir -p build/depsrc build/classes
for j in <dep>-<ver>; do
	unzip -q -o "$j-sources.jar" -d build/depsrc
done
rm -rf build/depsrc/META-INF
find src/main/java -name '*.java' | LC_ALL=C sort > build/sources.list
javac -encoding UTF-8 -nowarn -proc:none -implicit:class -d build/classes \
	-sourcepath "build/depsrc:src/main/java" @build/sources.list
cp -r src/main/resources/. build/classes/
( cd build/classes && find . -type f | LC_ALL=C sort | sed 's/.*/"&"/' > ../classes.list )
( cd build/classes && jar --create --file ../<program>.jar --manifest ../manifest.txt \
	--date="$(date -u -d "@$SOURCE_DATE_EPOCH" '+%Y-%m-%dT%H:%M:%SZ')" @../classes.list )
install -Dm644 build/<program>.jar $PKG/usr/share/<program>/<program>.jar
```

How the shape works:

- **Only what the program reaches is compiled.** The program's own sources are the list, and the
  dependencies sit on the source path. `javac` therefore compiles only the classes the program
  reaches (`-implicit:class`), and an optional integration that would need a library nobody ships
  is never compiled.
- **Two builds write the same jar.** `--date` stamps every jar entry with the tree's pinned time,
  and the sorted list fixes their order.
- **Starting the program.** The manifest names `Main-Class`, and a launcher script in `/usr/bin`
  runs `java -jar` on it.

`digital`, `josm` and `logisim-evolution` are the examples; each depends on `openjdk`.

### make-only

Some projects have no configure step at all, only a makefile. The shape exports the flags, builds,
and installs into `$PKG`:

```bash
export CFLAGS="$CFLAGS -Wno-error"
make PREFIX=/usr
make DESTDIR=$PKG PREFIX=/usr install
```

**Export the flags; do not pass them as arguments.** A variable on the make command line beats
both the environment and the makefile's own assignment. For flags that is the wrong end of that
precedence, for two reasons:

- A makefile's own definitions are its *configuration* (architecture width, installation paths,
  feature constants).
- A makefile that appends with `+=` loses what it appends, `-fPIC` included.

Passing flags as arguments discards those, and the build then fails somewhere else, on an
undeclared constant that reads like a missing header.

**The one exception.** Check the makefile for a debug default of its own, such as
`CFLAGS = -g -O0`. A plain assignment ignores the environment, so that one variable is the
exception: once you have read that it carries nothing but flags, pass it on the command line,
`make CFLAGS="$CFLAGS"`.

### A graphical application

An application with a window of its own is ported natively the same way as any other program, with
the shape of its build system above. This subsection covers what is particular to a graphical
program: which toolkits it may use, how it reaches the screen, and the habits the tree's
application recipes share. A toolkit is the library a program draws its windows and controls with.

The toolkits an application may build on are ports built in `43_toolkits` (`tk` in `42_graphics`):

- GTK 3 and 4 (`gtk3`, `gtk4`);
- `libadwaita`;
- WebKitGTK (`webkitgtk`, `webkitgtk6`);
- Qt 5 and 6 (`qt5-qtbase`, `qt6-qtbase` and their modules);
- KDE Frameworks 6 and the Plasma libraries applications link;
- `wxwidgets`, `fltk` and `tk`.

KDOS's desktop runs on Wayland, the display protocol a program uses to put its windows on the
screen; X11 is the older one, and [Xwayland](../06-reference/glossary.md#xwayland) runs X11
programs inside a Wayland session. Each toolkit that has a Wayland backend is built with it as the
default and with its X11 backend as well, so a program that has only an X11 path runs under
Xwayland with no change to the recipe. Tk has one windowing system on Linux, X11, so every Tk
window is an Xwayland client.

Of KDOS's own code, only the Plasma pieces under `src/desktop` may link a toolkit, and only Qt 6
and KF6 (see [Writing desktop software](writing-desktop-software.md#the-toolkit-rule)).

**Choosing the backend.** The session chooses the backend, from
`fs/etc/profile.d/10-wayland.sh`, through the variables in the table below. A recipe overrides it
only in its own desktop entry's `Exec=` (`env QT_QPA_PLATFORM=xcb`, `env GDK_BACKEND=x11`) when the
program's Wayland path is broken, as Candle2's and Brasero's are, and says why in its `kfs.md`:

| Variable | Value | Effect |
|---|---|---|
| `QT_QPA_PLATFORM` | `wayland;xcb` | Qt uses Wayland, and falls back to Xwayland only when its Wayland plugin cannot start |
| `GDK_BACKEND` | unset | GDK tries Wayland first by itself, and an X11-only program's own `GDK_BACKEND=x11` is not overridden |
| `GTK_USE_PORTAL` | `1` | GTK 3's native file chooser and print dialog go through the portals, so a GTK 3 application that uses them opens the desktop's file chooser; GTK 4 uses the portals without it |
| `QT_QPA_PLATFORMTHEME` | `kde` | A Qt 6 application reads the `~/.config/kdeglobals` that `kdos theme` writes, and a Qt 5 application the qt5ct files it writes, and both follow the desktop's colours |
| `SDL_VIDEODRIVER`, `CLUTTER_BACKEND` | `wayland` | The same preference for SDL and Clutter programs |

A few habits recur in the tree's application recipes, and a new one should follow them:

- **Pin every optional dependency.** An option left on auto turns a feature on or off according to
  whatever happens to be installed when the port builds. A meson recipe sets each feature option
  explicitly. A CMake recipe names what it wants with `CMAKE_REQUIRE_FIND_PACKAGE_<Name>=ON` and
  what it must not pick up with `CMAKE_DISABLE_FIND_PACKAGE_<Name>=ON` (about 260 build scripts
  use one or both). Three traps come with the CMake form:
  - The requirement also applies to any config-package search a find module makes under the same
    name, so a module that first asks for a config file the library does not install stops the
    configure.
  - Requiring curl takes `-DCURL_NO_CURL_CMAKE=ON` as well: CMake's FindCURL first asks for a
    `CURLConfig.cmake`, which curl does not install here.
  - Where a module has no such switch, the recipe leaves that package unrequired and, after the
    configure, checks the generated build for what the package enables. Krita's
    Findlibjpeg-turbo passes its own required component to a config file that never marks it
    found; LabPlot's FindCantor and FindnetCDF pass `<Name>_FIND_REQUIRED` to that search as a
    bare argument. See
    [A requirement a find module misreads](build-troubleshooting.md#a-requirement-a-find-module-misreads).
- **A CMake project that finds GLEW ignores GLEW's own package.** Pass
  `-DCMAKE_IGNORE_PATH='/usr/lib/cmake/glew;/usr/lib64/cmake/glew;/lib/cmake/glew;/lib64/cmake/glew'`.
  It names all four because `/lib`, `/usr/lib64` and `/lib64` are the same directory and CMake
  matches the path it searched, not the directory it reached. The reason for the flag: CMake's
  FindGLEW prefers `glew-config.cmake`, then reads a shared GLEW's path from it only as a Windows
  import library, so `GLEW_LIBRARY` is NOTFOUND and generation stops. Ignored, FindGLEW finds
  `libGLEW.so` itself.
- **KDE software installs into Qt's own paths.** Every Framework, Plasma module and Gear
  application is built with ECM's flags; the shape and the reason for each flag are in
  [KDE Frameworks, Plasma and Gear](#kde-frameworks-plasma-and-gear). A project that takes only
  ECM's find modules and includes `GNUInstallDirs` itself (`fcitx5`, `obs-studio`, `flameshot`)
  keeps `CMAKE_INSTALL_LIBDIR`, since it never reads the `KDE_` name.
- **Ship a desktop entry and an icon Plasma can draw.** A desktop entry is the `.desktop` file
  that lists a program in the desktop's menus. A graphical program with no entry cannot be started
  from the application launcher; see
  [Desktop entries belong to the port](#desktop-entries-belong-to-the-port). `celluloid`'s recipe
  writes its own entry. An icon upstream ships as SVG is installed as SVG and drawn as it is; a
  recipe does not rasterise it to PNG.

**Which phase lists an application.** These applications are named in `44_apps`, the phase after
the toolkits and libraries they need, each in the list file of its shelf. An application another
port depends on is named in `43_toolkits` instead, so its dependants can build after it:
`konsole`, which `dolphin` depends on, and `vlc`, which `phonon-backend-vlc` links.
[The ports catalogue](../06-reference/ports-catalogue.md) lists them by shelf.

#### How Qt 6 is built

Qt 6 is split into modules, each a port named `qt6-*`, and `qt6-qtbase` is the one the rest build
on. Read this when you bump Qt, add a Qt module, or wonder why a Qt program behaves as it does on
KDOS.

**One release, moved together.** Every `qt6-*` module but `qt6-qtwebengine` is one Qt release, and
the set moves and is rebuilt together. The modules use `qt6-qtbase`'s private
headers, which carry no compatibility promise from one release to the next, so a module left
behind fails to compile or breaks at run time.

**One install layout.** Every module other than `qt6-qtbase` inherits its install layout from
`qt6-qtbase` through `Qt6BuildInternals`, so no module passes an `INSTALL_*` path of its own; a
path set in one module alone would scatter it away from the rest.

`qt6-qtbase` decides these:

- **Layout.** The tools live in `/usr/lib/qt6/bin`, and `INSTALL_PUBLICBINDIR` links each
  user-facing one into `/usr/bin` with a `6` suffix (`qmake6`), so Qt 5's `qmake` sits beside it.
  Changing a path here moves it for every module.
- **No RPATH.** `QT_DISABLE_RPATH=ON` and `FEATURE_rpath=OFF`. Qt's own libraries and tools carry
  none, and `qmake6` adds none to the programs it links, because the feature is what its `qt.prf`
  reads before it appends `/usr/lib`. Every Qt library is in `/usr/lib`, the loader's default path,
  so an entry only adds a lookup. With the feature on, every qmake and `sip-build` program
  (`gpxsee`, PyQt6) carries one and the package lint warns about each.
- **Wayland and xcb, Wayland first.** `xcb` is Qt's name for its X11 backend.
  `QT_QPA_PLATFORMS="wayland;xcb"` makes Wayland the default platform plugin, so `xcb` is reached
  only by a program that asks for it and then runs under Xwayland. Each backend's `FEATURE_`
  switch is named, so a missing `xkbcommon-x11` or GLX stops the configure instead of dropping the
  backend.
- **No EGLFS, LinuxFB or VNC.** A Qt program started outside the Plasma session would otherwise
  take the card and the input devices from KWin, which is drawing on them. Without those backends
  it says it found no platform and exits.
- **Named, so their absence stops the configure:** the AT-SPI accessibility bridge (without it
  every Qt program is invisible to a screen reader), ICU, OpenSSL linked, GSSAPI, CUPS and the
  system copies of every library the tree ports. The bundled md4c and BLAKE2 are used because
  neither is a port.
- **Off:** journald (no systemd), libproxy and the GTK 3 platform theme (the session themes Qt
  through `QT_QPA_PLATFORMTHEME=kde`), and every SQL driver but SQLite and PostgreSQL. The
  PostgreSQL driver is Qt 6 only: `libpq` links OpenSSL 4, and a Qt 5 program links OpenSSL 3.
- **Patches.** `qt6-qtbase` carries five:
  - `musl-lfs64.patch` and `musl-dns-resolver.patch`: musl has no `*64` file calls and no `res_n*`
    resolver, so these point Qt at the plain names.
  - `no-source-tree.patch` installs `Qt6BuildInternals` with an empty `QT_SOURCE_TREE`, which
    would otherwise record the build directory under `/var/cache/kpkg` in the package. The recipe
    fails if any file under `/usr/lib/cmake` still names that directory.
  - `openurl-local-file.patch` changes how Qt opens a local `file:` URL that carries a fragment or
    a query (a page of this book at a section). Outside a sandbox it opens it through `xdg-open`,
    fragment included, rather than through the desktop portal's OpenURI, which refuses `file:`
    URIs. Inside a Flatpak or Snap sandbox it goes to the portal's OpenFile, which drops the
    fragment.
  - `print-default-filename.patch` gives the print dialog's Print to File a default file name.

  The port's `kfs.md` and each patch's own header say more about why.

**The modules on their own versions.** Two ports do not follow the set exactly:

- **`qt6-qtwebengine`.** Qt numbers Qt WebEngine by the Chromium it builds, so the release made for
  a Qt minor release carries a version of its own: Qt WebEngine 6.140 is the one for Qt 6.12, built
  on Chromium 140. The port holds the Qt WebEngine line made for the set's minor release and is
  built against the set's `qt6-qtbase`. Its recipe carries `series =` that line (`6.140`), so the
  checker offers its patch releases and never the next line, which belongs to the next Qt.
  `qt6-qtwebview`, which links Qt WebEngine's private libraries, is a module of the set and stays
  at the set's version; Qt WebView of a Qt release is built against that release's Qt WebEngine.
- **`python3-pyside6`** is generated from the Qt headers of one minor release and its patch
  releases come after Qt's, so it stays at the set's minor version and may lag its patch release.

**Chromium from Qt's branch.** Qt WebEngine builds Chromium from Qt's fork, `qtwebengine-chromium`,
in the branch named for its Chromium (`140-based`). Qt backports Chromium's security fixes to that
branch as they are published, and a Qt WebEngine release carries only those made before its tag.
The recipe therefore takes two sources: Qt WebEngine's release tag from GitHub, whose
`src/3rdparty` is an empty submodule directory, and the branch at one commit, the `_chromium`
helper, which `build.sh` moves into that directory. The commit is the one `qtwebengine`'s branch
for the next patch release (`6.140.1`) pins as its `src/3rdparty` submodule, the commit Alpine
builds too; a GitHub archive of a commit is named by its `sha256 =` like any other source. The
port's `kfs.md` says what the commit carries.

`testing/preflight.sh` refuses a tree that breaks any of the three rules: a `qt6-*` module other
than Qt WebEngine at a version other than the set's, Qt WebEngine on a line made for another Qt
minor release, or PySide6 at another minor version. Which Qt minor release a Qt WebEngine line is
made for is a table in the check, one row per line (`6.140` for `6.12`); a line the table does not
name is refused until a row is added, and a version numbered the old way (`6.11.3`) is its own Qt
minor release. It proves itself first on `testing/fixtures/qtset`.

### KDE Frameworks, Plasma and Gear

Read this when you add, change or bump a port of KDE software. KDE releases its software as three
sets, and the tree holds all three:

- **KDE Frameworks 6**, the libraries;
- **Plasma**, the desktop session and its libraries;
- **KDE Gear**, the applications and the libraries they share.

Each set is built and tested upstream as one release, and the tree keeps each at one version.
Where a module's source comes from depends on its set:

- a Framework's from `download.kde.org/stable/frameworks/<major.minor>/` (`${version%.*}` in the
  recipe's URL);
- a Plasma module's from `stable/plasma/<version>/`;
- a Gear module's from `stable/release-service/<version>/src/`.

Every KDE recipe is the CMake shape with ECM's flags. ECM is Extra CMake Modules, the CMake code
KDE's projects share. From `kcoreaddons`:

```bash
cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D BUILD_TESTING=OFF \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D KF_SKIP_PO_PROCESSING=ON \
	-D BUILD_PYTHON_BINDINGS=OFF \
	-D CMAKE_REQUIRE_FIND_PACKAGE_UDev=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
```

| Flag | Why |
|---|---|
| `KDE_INSTALL_LIBDIR=lib` | ECM's `KDEInstallDirs` picks `lib64` by itself, apart from the tree's `GNUInstallDirs` default, and a `usr/lib64` payload path is refused. `CMAKE_INSTALL_LIBDIR=lib` reaches it too, with a warning at every configure |
| `KDE_INSTALL_USE_QT_SYS_PATHS=ON` | Plugins, QML modules and mkspecs go into Qt's own directories (`/usr/lib/qt6/plugins`, `/usr/lib/qt6/qml`), which is where Qt, Plasma and KIO look for them |
| `BUILD_TESTING=OFF` | The test programs are not built or installed |
| `KF_SKIP_PO_PROCESSING=ON` | The interface translations are not built. The image is English only and the package prune removes every other language anyway (see [Size and language policy](#size-and-language-policy)), so the flag saves build time. It also leaves out the few English catalogues some Frameworks ship, which hold only plural forms, so a count those Frameworks spell out reads as the source writes it (`5 millisecond(s)`); each such port's `kfs.md` says so. A module whose `CMakeLists.txt` depends on the translations target without checking that it exists stops the configure under it. Such a module needs a patch that adds the dependency only when the target exists |
| `CMAKE_REQUIRE_FIND_PACKAGE_<Name>=ON` | ECM's feature summary drops an optional component that is not found and the build carries on, so every optional dependency the port has is named, and one that is missing stops the configure. `CMAKE_DISABLE_FIND_PACKAGE_<Name>=ON` names what must not be picked up, such as `KF6UserFeedback` and `PackageKitQt6` |
| `-Wno-dev` | CMake's developer warnings about upstream's own CMake code fill the log and say nothing about the build |

**systemd user units.** A module that installs systemd user units under
`KDE_INSTALL_SYSTEMDUSERUNITDIR` has them deleted after the install
(`rm -rf "$PKG/usr/lib/systemd"`), because the package lint refuses that directory. Plasma's
session is started with `startkderc`'s `systemdBoot=false`, and the services those units describe
are started through XDG autostart and D-Bus activation instead (see
[The session](../03-architecture/session.md)).

**One release per set.** `testing/preflight.sh` refuses a tree that holds two releases of one set,
and names the ports at each. The check decides which set a port belongs to, and what counts as one
release, like this:

- A port belongs to a set by the release directory its source comes from.
- A port on the `kf6` shelf is a Framework whatever its source.
- `group = plasma` or `group = gear` places a port whose source is somewhere else.
- A Plasma or Gear release is the first three components of its version and a Frameworks release
  the first two, so a respin (`6.8.2.1`, `6.31.1`) is part of the release it fixes.
- Plasma's side releases from directories of their own, such as `plasma-wayland-protocols` and
  `kirigami-addons`, belong to no set.

The check proves itself first on `testing/fixtures/releaseset`, where moving one port of each set
to the next release must be refused.

**A bump is the whole set.** A bump is a move to a newer version. The version checker groups the
three sets by the rule preflight applies, so it offers each set as one bump exactly when every
member has the same newer release (see [Outcomes](#outcomes)): Plasma, the Frameworks and Gear. A
group bump rewrites no `sha256 =` line, so record each member's hashes by hand. A Plasma bump also
rebuilds and retests the KDOS pieces tied to a Plasma release (see
[Writing desktop software](writing-desktop-software.md#pieces-tied-to-a-plasma-release)) and
rebases every patch carried on a Plasma module.

**Shelves.** A [shelf](../06-reference/glossary.md#shelf) is the directory under `ports/core` that
a port is filed in. For KDE software:

- A Framework goes to `kf6`.
- A Plasma or Gear module that is platform rather than subject (KWin, the Plasma shell, the
  session's daemons, KIO workers, thumbnailers, Plasma integration) goes to `kde`, as do the meta
  ports.
- An application goes to the shelf of what it does, whatever its set: `dolphin` on `files`,
  `konsole` on `shells`, `spectacle` on `graphics`.

A release set spans shelves, which is why `group = plasma` is the one family the shelf rule lets
split (see [Choosing a shelf](#choosing-a-shelf)).

**Phases.** A [phase](../06-reference/glossary.md#phase) is one stage of the build, and each port
is listed in one:

- **`43_toolkits`:** the Frameworks, the Plasma libraries applications link (`libplasma`,
  `kpipewire`, `plasma-activities`, `union` and the rest), the Gear libraries, and a Gear
  application another port depends on (`konsole`).
- **`44_apps`:** a Gear application nothing depends on.
- **`50_desktop`:** the Plasma session itself (KWin, `plasma-workspace`, `plasma-desktop`, SDDM,
  the portal, the input method, Discover, KDOS's own Plasma code and daemons) and the meta ports.
  No port from `41_system` to `44_apps` may depend on one of them (see
  [Which phase lists a port](#which-phase-lists-a-port)).

**Patches.** A KDE module is patched only where no flag does the job, like any other port, and
every patch is to be proposed upstream as well as carried here. Its `Subject:` says what it
changes, and the port's `kfs.md` says why KDOS needs it. One line of the patch's own description,
after the `Subject:` (or of its `## Patches` bullet in `kfs.md`, for a patch with no `Subject:`),
says where it stands with upstream, in one of three forms:

```
Offered upstream: https://invent.kde.org/plasma/kwin/-/merge_requests/1234
To offer upstream: plasma/kwin
KDOS-only: it lists boot entries through kdos-bootctl, KDOS's boot-entry tool
```

What each form means:

- The first names the merge request, or the upstream commit a patch was taken from
  (`/-/commit/<sha>`).
- The second is a patch whose merge request is still to be opened, the line its URL replaces.
- The third says why upstream is not offered it.

`testing/kfscheck.py`'s `upstream` check refuses a patch that gives none of the three or more
than one, and prints how many are still to offer. It applies to every patch of a KDE module. For
this check a KDE module is a port on the `kf6` shelf, one whose recipe says `group = plasma` or
`gear`, or one with a source on `download.kde.org`, `invent.kde.org` or `files.kde.org`.

Most fall into a few kinds:

- **A desktop entry corrected so Plasma can match a window to it:** `dolphin`'s `app-id.patch` and
  the same patch on thirteen other KDE applications, setting `StartupWMClass` to the Wayland app
  id.
- **A "Get New…" entry hidden when KNewStuff is turned off:** `plasma-systemmonitor`, `kalzium`,
  `klettres`, `kwordquiz`.
- **A path musl's layout differs on:** `plasma-workspace`'s `locales.patch`.
- **KDOS's own features where they must live inside a module:** `kwin`'s sandbox policy and CRT
  effect, the sandbox badge in `kdecoration`, `breeze`, `plasma-workspace` and `plasma-desktop`,
  the boot entries on `plasma-workspace`'s logout screen, `discover`'s offline ratings,
  `plasma-welcome`'s early pages, `libksysguard`'s scope aggregation. This kind is rebased on
  every release of its module, so each such patch is kept as small as the feature allows.

## Worked example: frotz

This section walks through one real port so you can see the parts of the format working together.
frotz is a Z-machine interpreter: it plays Infocom-era interactive fiction, which this section
calls stories, in a terminal. Its recipe exercises most of the format. It renames its source,
ships a desktop entry that opens a file, and defines a MIME type that a shared index has to pick
up on the target. A MIME type is a standard name for a kind of file, such as
`application/x-zmachine`.

**The metadata.** The metadata is the block shown under [kpkgbuild](#kpkgbuild). It declares the
source under the name the tree expects: the `::` form names the saved file outright. For a first
source the automatic rename would give the same `frotz-2.55.tar.gz`. Spelling the name out keeps
it fixed whatever shape the URL takes.

**The build.** `build.sh` is the make-only shape, with two options chosen rather than defaulted:

```bash
export CFLAGS="$CFLAGS -Wno-error"
export LDFLAGS="$LDFLAGS -Wl,--strip-debug"
make curses PREFIX=/usr SOUND_TYPE=none
make install PREFIX=/usr SOUND_TYPE=none DESTDIR=$PKG
```

Each choice in those four lines has a reason:

- **`make curses`** builds the curses interface, which draws in a terminal, and no other. The SDL
  one wants a window server and the dumb one has no screen model.
- **`SOUND_TYPE=none`** keeps an audio stack off every image for the handful of stories that use
  sound.
- **`-Wno-error`** has no effect on this release: frotz 2.55's makefile adds no `-Werror` and no
  phase adds one. `-Werror` is the compiler flag that turns every warning into a failure. If a
  later upstream release adds it, `-Wno-error` keeps this compiler's newer warnings from becoming
  failures, with no patch needed (see
  [An upstream `-Werror`](build-troubleshooting.md#an-upstream--werror)).
- **`-Wl,--strip-debug`** leaves debug information out of the linked program. The makefile appends
  `-O3 -g` after `CFLAGS`, so the objects carry that information.

The flags are exported through `CFLAGS` and `LDFLAGS`, and the make variables are upstream's own
configuration knobs, as the [make-only shape](#make-only) describes.

**The desktop entry.** The package carries no story. The desktop entry is `Exec=frotz %f` with
`Terminal=true` and `NoDisplay=true`. Every terminal program here that opens a file and exits
without one uses this shape (`timg`, `fx`). You open a story from the file manager, or from any
other program that opens a file by its type. The launcher lists no row for frotz, because that row
would print a usage line and close.

**The MIME types.** The entry claims two MIME types, `application/x-zmachine` and
`application/x-blorb`. `shared-mime-info` 2.5.1 has neither, so the port has to define them first:

```bash
install -Dm644 /dev/stdin \
	"$PKG/usr/share/mime/packages/kdos-zmachine.xml" <<'MIMEXML'
…
MIMEXML
```

`build.sh` cannot do one job: rebuilding the MIME database on the target. Installing the package
does that; see [Shared indexes](#shared-indexes).

## Adding a port, end to end

This section is the whole procedure for adding a port, from an empty directory to a source other
people can fetch. Each step links to the section that explains it.

1. **Find the canonical upstream URL and the latest stable version.** Watch for projects whose
   releases are on a different host from their documentation, and for archives whose top-level
   directory is not `<name>-<version>`. List the archive's contents before writing the recipe
   ([Sources, and what each one becomes](#sources-and-what-each-one-becomes)).
2. **Choose the shelf** from `ports/shelves`, by the rules in
   [Choosing a shelf](#choosing-a-shelf). Check that the name is not taken: one name is one port
   across every shelf and every `src/` area.
3. **Write `kpkgbuild`** in `ports/core/<shelf>/<port>/`, with the banner header, the
   [keys](#keys-the-package-manager-reads), and any [helpers](#recipe-helpers) between `release`
   and `source`. Leave the `sha256 =` lines out for now.
4. **Fetch the source and record its checksum:**
   ```sh
   ports/fetch <port>
   sha256sum ports/core/<shelf>/<port>/<name>-<version>.tar.*
   ```
   The first command downloads the port's sources. The second prints the checksum of the file it
   saved.

   - `ports/fetch` takes the bare name and finds the port on whatever shelf it sits.
   - With no `sha256 =` line, it downloads from upstream and warns
     `no sha256 for <file> in the recipe`.
   - A download that arrives with no bytes fails instead (`<url> answered with an empty body`),
     since a server can answer 200 with an empty body for a file it does not have.

   Add the line (`sha256 = <hash>  <file>`) straight away: `kpkg` refuses to extract an unhashed
   source, and nothing else can verify it. For a port with `vendoring =`, the same run generates
   `<name>-vendor-<version>.tar.xz`; hash and record that file too.

   `make fetch` takes no port name and walks the whole tree of about 2,400 ports, so use
   `ports/fetch <port>` here. When you do want the whole tree, `make fetch` works on eight ports
   at once (`FETCH_JOBS=1` for one at a time); each port's lines then print together when it
   finishes.
5. **Write `build.sh`** from the [canonical shape](#canonical-build-shapes) for its build system.
   Apply any [patches](#patches) before it configures, each with a `Subject:` line. Write the
   reasons for its flags and patches in a [`kfs.md`](#the-ports-note-kfsmd) beside it. A port
   with a patch, a vendor bundle, a `build.sh` over 30 lines or 20 reverse dependencies cannot be
   pushed without one. A reverse dependency of a port is another port that depends on it.
6. **Wire it in.** Two places have to name the port. The first is the `depends` line of whatever
   needs it. The second is the list of the phase that installs it, in the file of its shelf. Every
   package phase from `30_foundation` on names every port it installs, a dependency as much as a
   program nothing depends on. [Which phase lists a port](#which-phase-lists-a-port) says which
   phase and which file.
7. **Check the wiring**, in two to three minutes rather than hours into a build:
   ```sh
   testing/preflight.sh
   ```
   Among much else, this script checks that:

   - the port sits on a listed shelf under a name no other port has;
   - every `depends` name exists;
   - every phase installs exactly the ports its list names;
   - every source is hashed;
   - the first source's layout is accounted for;
   - every meson option exists.

   The phase check on its own is `python3 testing/phaseclosure.py`, which takes a fraction of a
   second.
8. **Build only that port**, in the phase that lists it, and package the result:
   ```sh
   make build BUILD_ARGS="--phases 41_system,70_image --rebuild <port>"
   ```
   Put the port's own phase where `41_system` stands. Drop `70_image` to build the package without
   making an ISO.
9. **Read the log** under `build/logs/<phase>/`. When the build fails, look the message up in
   [Build troubleshooting](build-troubleshooting.md).
10. **Publish the source** before pushing the commit (see [Publishing sources](#publishing-sources)).
    Uploading needs a maintainer's token. With one:
    ```sh
    ports/publish <port>
    make book-data
    git commit ports/core/<shelf>/<port> ports/sources.idx script/phases/41_system/packages.d/<shelf>.txt docs/kfs/data
    ```
    The first command uploads the source to the archive. The second, `make book-data`, rewrites
    *KDOS from Scratch*'s recipe stamp, which every recipe change makes stale, and adds the new
    package's size and contents from the tree step 8 built. Where there is no built tree,
    `make book-stamp` rewrites the stamp alone (see [kfscheck.py](testing.md#kfscheckpy)).

    In the commit, name the list file step 6 edited, and the recipe of any port whose `depends`
    line now names the new one.

    Without a token, run `ports/publish --check <port>` to list the hashes the archive lacks, and
    name those ports in your pull request so a maintainer publishes them.

### Choosing a shelf

A [shelf](../06-reference/glossary.md#shelf) holds the ports a reader would look for together.
`ports/shelves` lists all 102, with a line saying what belongs on each. Apply these rules in
order; the first that matches decides.

1. **A `group =` family stays together.** Every port sharing a `group =` key sits on the shelf of
   the family's lead port, so that `ports/update` bumps ports of one directory: `python3-pyside6`
   is on `qt6` with Qt, `python3-qscintilla` on `qt-extra` with `qscintilla`, `stk-assets` on
   `games-action` with `supertuxkart`. Preflight fails a family split over two shelves.

   The KDE release sets are the exception. `group = plasma` joins modules filed by what each one
   does (`spectacle` on `graphics`, `plasma-systemmonitor` on `sysmon`) into the one bump their
   release needs, and the release-set check holds them to one version instead (see
   [KDE Frameworks, Plasma and Gear](#kde-frameworks-plasma-and-gear)).
2. **A name-prefix family decides, over the port's domain.** `python3-*` goes to a `python*` shelf
   (rule 7), `perl` and `perl-*` to `perl-cpan`, `qt6-*` to `qt6` and `qt5-*` to `qt5`,
   `libretro-*` and `retroarch*` to `libretro`, `sdl*-*` to `game-libs`, `font-*`, `noto-*`,
   `ttf-*` and `terminus-*` to `fonts`, `libX*`, `xcb-*` and `xorgproto` to `x11`, `gst-*` and
   `gstreamer` to `media-frameworks`, `soapy*` to `sdr-hw` and `gr-*` to `sdr`, `kicad*` to `eda`,
   `fcitx5*` to `input`, `lua54-*` to `lang`, and `texlive*` to `doctools`.
3. **KDE Frameworks go to `kf6`**: any port whose homepage is under `invent.kde.org/frameworks` or
   `api.kde.org/frameworks`, whatever it does. A KDE-hosted library outside the frameworks, such as
   `kirigami-addons`, goes to `qt-extra`.
4. **The kind of data decides for data.**
   - Font files go to `fonts`.
   - Icon, cursor and sound themes go to `themes`.
   - Firmware for the host goes to `boot`, and firmware for an external device to that device's
     shelf (`meshtastic-firmware` on `hamradio`).
   - A data, asset, help or model package, or a plug-in that exists for one program, follows that
     program: `gimp-help` is on `graphics`, `mpv-mpris` on `video-players`, and `flare-engine`, an
     engine for one game, on `games-rpg`.
5. **An application is filed by what it does**, never by its toolkit or desktop project. There is no
   GNOME shelf, and the `kde` shelf holds KDE's platform pieces, never an application that has a
   subject: `dolphin` is on `files`, `konsole` on `shells`, `okular` on `documents`, and `kpat` and
   `gnome-mines` on `games-board`.
6. **A library goes to its domain's shelf when it has one**: `libsoup3` to `net-libs`, `librsvg` to
   `graphics-libs`, `libksane` to `printing`, `libkdegames` to `game-libs`. The other cases:
   - Only a library whose job is the toolkit or the desktop platform itself goes to that stack's
     shelf (`gtk`, `qt-extra`, `kde`, `wl`, `x11`), and a Qt or GTK widget library goes to
     `qt-extra` or `gtk` however generic it is.
   - A general-purpose C or C++ library with no domain goes to `devlibs`, even when it has one
     main consumer (`tllist`, `talloc`), and so does a portable SIMD or parallel runtime
     (`highway`, `onetbb`), unless it belongs to one framework (`orc` is on `media-frameworks`).
   - A low-level library the base system links goes to `base-libs`.
7. **Python.** Only `python3-*` ports go to the Python shelves, split by domain: `python` (the
   interpreter, build and packaging), `python-libs` (general libraries and file formats),
   `python-net`, `python-sci`, `python-gui`, `python-dev` (Jupyter, language servers, debugging)
   and `python-hw`. An unprefixed Python module goes by its domain (`numpy` is on `sci-libs`,
   `sympy` on `math`), and a Python application by what it does (`calibre` is on `documents`,
   `meson` on `buildtools`).
8. **Other languages.** Every language without a module shelf of its own goes to `lang` with its
   modules: Lua, Ruby, Haskell, Go, Rust, Node, OCaml, Java, Tcl/Tk, Guile, R, Zig and Vala. A
   language that reaches about ten module ports gets its own shelf, named `<language>-<something>`
   and never after the interpreter's port. Vendored crates, Go modules and Hackage packages stay
   inside their port and are not ports.
9. **Tie-breakers.**
   - A client-and-server program that ships a daemon goes to `servers` (`openssh`, `mosh`), and a
     database server to `database`.
   - Terminal emulators go to `shells`.
   - File managers and disk-usage tools go to `files`; partitioning, RAID, LVM and block
     encryption to `disk`; filesystem tools and FUSE filesystems to `filesystem`; burning and CD
     reading to `optical`.
   - Sandbox primitives and container networking go to `containers`, remote-desktop protocols and
     VNC to `virt`, and code and binding generators (`bison`, `flex`, `swig`, `bindgen`) to
     `toolchain`.
10. **Still ambiguous:** the shelf of the port's only main consumer, and failing that the shelf a
    reader would open first. Say why in the commit message, never in the recipe, because a recipe
    carries no explanatory comments (see [Rules a recipe must keep](#rules-a-recipe-must-keep)).
    [The shelves](../06-reference/ports-catalogue.md#the-shelves) in the ports catalogue lists what
    each shelf holds today, which is the quickest way to see where a port's neighbours are.

**Adding a shelf.** A new shelf is a new line in `ports/shelves`, `<id> - <description>`, and a
new directory. `make publish-plan` then replaces the `-` with the shelf's source-archive volume
(see [Volumes and shelves](#portspublish)), and preflight fails the line until it has one.

The shelf's id is lowercase letters, digits and `-`. Three names are ruled out:

- `libs`, because a source-less port hashes `<portdir>/../../libs` and a shelf by that name would
  be hashed into those ports;
- `core`;
- the name of a port, which could not be told from a loose port.

Preflight and the [pre-push hook](#the-pre-push-hook) refuse a tree that breaks any of this. A
listed shelf must also hold at least one port, which preflight alone checks.

### Which phase lists a port

A [phase](../06-reference/glossary.md#phase) is one stage of the build, and each package phase
has a list of the ports it installs. This section tells you which phase's list a new port goes
in, and which file of that phase holds the line.

**The rule.** A port is installed by the first package phase whose list names it, and every port
it depends on is installed by that phase or an earlier one. A later list may name it again only
in its order run (described below), to hold an order, as `30_foundation`'s pinned run names
`20_selfhost`'s ports again. There it is built again only when its recipe hash has changed.

From `30_foundation` on, a list names every port its phase installs and nothing it does not. Put
precisely: the dependency closure of the list, minus what an earlier phase installed, must equal
the list. A closure is the listed ports, the ports they depend on, the ports those depend on, and
so on.

**The check.** `testing/phaseclosure.py`, run by preflight, checks this rule. It names a port
pulled in without being listed, the phase that installs it, and the later phase that names it. It
also refuses:

- a port an earlier phase installs named anywhere but an order run;
- a name listed twice in one phase;
- a name that is not a port on that phase's `PORT_REPO`, the list of repositories the phase finds
  ports in;
- a dependency that only a later phase's `PORT_REPO` can reach.

For `41_system` to `44_apps` it also holds every port to the table below. When a port's closure
puts it in a different phase from the one that lists it, the check names the phase the table
gives. Two examples are a codec library with no graphics in its closure listed in `44_apps`, and
an application another port depends on listed there. What a closure cannot say the check leaves
alone, so a library over a toolkit that nothing depends on passes in `43_toolkits`, and the rows
from `30_foundation` to `40_lang` are not checked.

**Ports no phase builds.** A recipe can be kept in the tree for `kpkg install` on a machine, and
deliberately built by no phase. Such a port is named in `ports/unbuilt` instead of a list. That
file names none: the lists install every recipe in the tree. The catalogue row of a port named
there says `not built`, and `70_image/040_orphans.sh` removes its package if an earlier build left
it installed. `testing/bookcounts.py` fails on any other recipe no phase builds.

**The table.** So a new port goes in the earliest phase its dependencies allow and its kind admits:

| Phase | A port belongs here when |
|---|---|
| `30_foundation` | It is a build system, an interpreter or a base library that later phases build with |
| `31_compilers` | Its closure reaches one of the large compilers (LLVM, Rust, Go, GHC, Zig, Node, Ruby) |
| `40_lang` | It is a language module, a language, or a build, documentation, debugging or version-control tool, and its closure needs nothing past `31_compilers` |
| `41_system` | Nothing graphical and no toolkit is in its closure: services, networking, storage, command-line programs, codecs, science and hardware libraries |
| `42_graphics` | Its closure reaches Wayland, libX11, Mesa, libdrm, cairo, pango, GStreamer, FFmpeg or PipeWire but no toolkit, and it is not a port nothing depends on that sits on an application shelf |
| `43_toolkits` | Its closure reaches GTK, Qt, wxWidgets, FLTK or Motif, and it is a library (a toolkit, a KDE Framework, or something an application links) or an application another port depends on (`konsole`, `vlc`) |
| `44_apps` | Nothing installed by `44_apps` or an earlier phase depends on it, and its closure reaches a toolkit, or it sits on an application shelf and its closure reaches the graphics stack |
| `50_desktop` | It is part of the Plasma session (KWin, the shell and its daemons, SDDM, the portal, the input method), KDOS's own Plasma code or root daemons, or a meta port. No port from `41_system` to `44_apps` names it in `depends` |
| `60_kernel` | It is the kernel or what the kernel build needs |

The application shelves are `3d`, `browsers`, `cad`, `chat`, `editors`, `emulators`, `files`,
`games-action`, `games-board`, `games-rpg`, `games-shooter`, `games-strategy`, `graphics`,
`libretro`, `mail`, `mobile`, `music-players`, `pim`, `studio`, `video-players` and `video-tools`.
A port on any other shelf whose closure reaches the graphics stack but no toolkit stays in
`42_graphics` even when nothing depends on it, as `koreader` on `documents` and `nvtop` on
`sysmon` do.

"Nothing depends on it" counts only the `depends` lines of ports that `44_apps` or an earlier
phase installs. A later phase builds after every phase in the table and orders nothing in them, so
the meta ports in `50_desktop`, which name every Gear application, leave each one a `44_apps` port.
The reverse never holds: a port from `41_system` to `44_apps` that named a `50_desktop` port in
`depends` would need a port its phase cannot reach, and the closure check fails it.

`20_selfhost` installs `fortify-headers`, rebuilds the toolchain once inside the chroot, and takes
no other port.

A dependency a port gains later moves nothing by itself. When the dependency is listed in a later
phase than the port, the check fails until one line moves: the dependency's to the port's phase
or earlier, or the port's to the dependency's phase or later.

**Which file holds the line.** A phase keeps its list in one of two layouts.

`20_selfhost`, `30_foundation`, `31_compilers`, `50_desktop` and `60_kernel` each keep one list,
`script/phases/<phase>/packages.txt`:

- Its order run is the names ahead of the first shelf banner, a comment line
  `# <shelf> — <description>`.
- After the order run, the ports sit under the banner of their shelf. A port of KDOS's own sits
  under a `# src-<area> — <description>` banner (`50_desktop`'s `src-art`, `src-desktop` and
  `src-daemons`), and `50_desktop`'s meta ports under a `# meta` banner at the end.
- A new port goes under its shelf's or its area's banner, added in the same form when the list has
  none.

The five userland phases, `40_lang` to `44_apps`, split their list into
`script/phases/<phase>/packages.d/`:

- one file per shelf, `<shelf>.txt`, holding the phase's ports from that shelf;
- `src-<area>.txt` for ports of KDOS's own, where the phase installs any (`src-system.txt` in
  `41_system`, `42_graphics` and `43_toolkits`, and `src-art.txt` in `41_system` and
  `43_toolkits`);
- and, in `41_system`, `00-order.txt`, the order run, which sorts first and holds the runs whose
  order a comment pins.

The files are read in byte order as one list, so which file a port is in changes nothing but
where a reader finds it. A new port goes in its shelf's file, created with the same header as its
siblings when the phase has none for that shelf yet.

A phase has `packages.txt` or `packages.d/`, never both. Preflight fails a file in `packages.d/`
whose name is not a listed shelf, a `src-` area or `00-order`, and a port in the file of a shelf
or area it is not on.

**The order run.** The order run is also what `kdosbuild --port-jobs` keeps serial: its ports,
and every port the resolved order puts among them, build one at a time and before any other port
of the phase. Pin a pair there when their order matters for a reason `depends` cannot say. One
such reason is a port whose recipe takes paths from another through `replaces =`. It must install
after the port it replaces, because that port installing after it is refused. A build by level
names such a pair when a commit moves a path the serial order would have refused.

## Rules a recipe must keep

This section lists the conventions every recipe follows, each with the reason for it. They apply
to every recipe in the tree, including KDOS's own under `src/`. Several are checked by
`testing/preflight.sh`.

| Rule | Why |
|---|---|
| No explanatory comments in a recipe, `kpkgbuild` or `build.sh`: the banner header, then the metadata keys or the commands, nothing else | The recipe is data and commands. Why a flag is passed or a patch applied, and a trap a future editor must not fall into, goes in the port's [`kfs.md`](#the-ports-note-kfsmd), which *KDOS from Scratch* prints beside the commands; mechanism shared by many ports belongs in this book, and a constraint that holds for a whole shelf in its Notes in [the ports catalogue](../06-reference/ports-catalogue.md) |
| No source edits with stream editors (`sed -i` and the like) | Use a build flag. Patch only where no flag exists, and then ship a real `.patch` beside the recipe (see [Patches](#patches)), so the change is reviewable and covered by the recipe hash. Preflight refuses `sed -i`, `sed --in-place` and `perl -i` (`-pi`, `-0pi`) in any `build.sh`; `gnutls`, whose edit of its own generated `libtool` has no flag yet proven in a built tree, is the one port it lets through, and the check fails once `gnutls` makes no such edit and is still let through |
| Every optional feature explicit, and every library it needs in `depends` | Many build systems answer a missing library by quietly disabling the feature. Dropping a dependency then gives a build that succeeds and is narrower than its recipe claims, and the library is absent from the host with nothing to say so. `python3 testing/optdeps.py` lists every `--without-`, `--disable-`, `-D…=OFF` and `-D…=disabled` switch whose feature a port provides, so a feature switched off on the belief that its library is not a port is found; the features whose library really has no port are in [known gaps](../06-reference/known-gaps.md#features-whose-library-has-no-port) |
| A `description`, a `homepage` and a `license` in every `kpkgbuild` | `kpkg info` reads the description and the licence from the recipe, and the version checker the homepage; no other file carries them, and the licence is known from nothing else. Preflight refuses a recipe that lacks one, and a `license` that is not an SPDX expression |
| Every recipe named in a phase list (or in `ports/unbuilt`) and given one row in the catalogue | A recipe no phase installs is never built, and the counts and rows in [the ports catalogue](../06-reference/ports-catalogue.md), [Status](../06-reference/status.md) and [Packaging](../03-architecture/packaging.md) are recomputed from the tree: `testing/bookcounts.py`, which `testing/docscheck.sh` runs, fails on an unlisted recipe, a missing or duplicated row, a row whose version or phase differs from the tree, and a count the new port changes |
| The `description` is the catalogue's wording, exactly | The recipe is the source of truth and [the ports catalogue](../06-reference/ports-catalogue.md) repeats it, so the two cannot drift: preflight fails while any port's row says something else |
| The first `source` spells the version as `$version` | A literal version is a URL that still names the old release after a bump: the fetch takes the old tarball, and the bump's new hash refuses it. Preflight flags a first source that carries the version's literal text; `docbook-xml`, which fetches several DTD versions on purpose, is the exception |
| Every port of the same phase it builds against in `depends`, tools included | A serial build installs a phase's ports in list order, which can hide a missing entry: the library happens to be installed first. `kdosbuild --port-jobs` builds a level's ports side by side against the lower levels only, and the levels come from `depends`, so an undeclared same-phase dependency is absent there and the port fails or loses the feature. See [Building a package phase by level](build-system.md#building-a-package-phase-by-level). `testing/depdrift.py` reads a built tree and names every same-phase library a package links or requires without declaring it; see [Undeclared link dependencies](testing.md#undeclared-link-dependencies) |
| Every library the port links in `depends`, whatever its phase | The [package store](../03-architecture/packaging.md#the-package-store) keys a port on its declared dependencies. After an install `kpkg` reads the package's ELF files and prints `<port> links <owner> without declaring it` for each library owned by a port outside that closure; the store entry then re-checks that library's bytes on every lookup, but a library found and used without being linked (a plugin, a header, a tool) stays invisible to it. Add the owner to `depends` |
| The exported flags extended, never replaced: `CFLAGS="$CFLAGS …"`, `LDFLAGS="$LDFLAGS …"`, `GOFLAGS="$GOFLAGS …"` | A bare assignment drops the reproducibility flags, the hardening and the release options at once, and the package still builds. See [The release flags](#the-release-flags) |
| No `-march`, `-mtune`, `native` CPU or feature level above x86-64 v1 | The build machine is not the one that runs the package; [`kdos march`](../04-programs/kdos-command.md#kdos-march) chooses a feature level per machine. zig needs `-Dcpu=baseline` to keep this |
| Every meson `-D` is an option the port defines | meson stops at setup on an unknown option. Preflight checks each one against the tarball's own option file, and checks the two option types that take a closed set of values |
| A command named in a diagnostic is in single quotes | A backtick inside double quotes is a command substitution, not a name: an `echo` telling somebody to run something runs it instead. Preflight checks the build system's own scripts under `script/` |
| Nothing reaches the network | The build runs with no network. A meson subproject fallback, a CMake download call, or a Python build backend fetching a tool from a package index all fail hours in. See [Build troubleshooting](build-troubleshooting.md#a-build-that-reaches-the-network) |
| Shipped configuration uses only glyphs the console font has | The console font holds 512 glyphs, a kernel limit; a Nerd Font icon renders as a blank cell on the Linux console |

The last row needs a little more. A Nerd Font icon is a private-use codepoint the console font
cannot carry, so on the Linux console (`Ctrl+Alt+F2`) it appears as a blank cell in front of every
name. What to do about it:

- Turn icons off where the program has a switch (`yazi`'s `[icon]`, `starship`'s `format`,
  `eza --icons=never`).
- Check the default before writing anything (`lazygit` 0.65's is already off).
- Where a program draws them with no way to turn them off, add it to
  [known gaps](../06-reference/known-gaps.md).

The answer is never a patched console font.

## Patches

A patch is a file that records a change to upstream's source, as a unified diff: the removed and
added lines with a little context around them. Reach for one only when no build flag does the
job. It is a file, never an edit made in place. It is kept beside the recipe as `<topic>.patch`,
where it can be read and reviewed.

About 780 patches sit in port directories under `ports/core`. Those carried on KDE modules follow
the rules in [KDE Frameworks, Plasma and Gear](#kde-frameworks-plasma-and-gear).

**Applying a patch.** `kpkg` does not apply patches. `build.sh` does, from the unpacked source it
starts in, normally before it configures:

```bash
patch -p1 -i "$PORT_SRC/lua-root-usr.patch"
```

Write the diff with paths one directory deep (`a/src/…`, `b/src/…`), as `git diff` or
`diff -ru old new` does. `-p1` then strips that directory and the paths resolve against `$SRC`.
`patch -p1 -i "$PORT_SRC/<file>.patch"` is the form nearly every port uses.

**Naming a patch.** Name a patch `*.patch`. The
[recipe hash](../06-reference/glossary.md#recipe-hash) covers every file beside the recipe that no
`sha256 =` names, so a `*.diff` rebuilds the port when edited too. But `.patch` is what the hash
takes first and by name, and what a port of KDOS's own is read for. A patch is tracked by git with
the recipe and is not published to the source archive.

**Describing a patch.** Every new or changed patch opens with a mail header whose `Subject:` line
says, in one line, what the patch changes. Anything between that header and the first `diff `,
`--- ` or `Index: ` line is its body, and may say why:

```
Subject: look for plugins under /usr/lib, not /usr/local/lib

The search path is compiled in, and nothing on KDOS installs under /usr/local.

--- a/src/config.h
+++ b/src/config.h
```

*KDOS from Scratch* prints the subject and body on the port's page, and a patch without them as
"undescribed". `git format-patch` writes the header already; a bare `[PATCH]` tag is not a
subject.

`testing/preflight.sh` and the [pre-push hook](#the-pre-push-hook) refuse a patch with no
`Subject:` line once it is new or changed, which means on no remote yet. A patch that predates the
rule passes until somebody edits it, and a move that keeps its content whole is not an edit. Such
an older patch can be described without touching it, in a `## Patches` bullet of the port's
[`kfs.md`](#the-ports-note-kfsmd). The gate itself is met only by the header.

**Upstream's own patch series.** A numbered patch series that upstream publishes is a source, not
a file of ours. `readline` names each of its official patches as a later `source =` with its own
`sha256 =`. Each is copied into `$SRC` unchanged, and `build.sh` applies them in order. They are
diffs from the top of the release tree, so they take `-p0`:

```bash
for p in "$_pfx"-[0-9][0-9][0-9]; do
	patch -p0 -i "$p"
done
```

`bash` applies its own series the same way.

## The port's note: kfs.md

`kfs.md` is where you write down why a port is built the way it is. A recipe carries no
reasoning, but *KDOS from Scratch*, the project's second book, explains every port's build to a
reader. So the reasoning lives in a third file beside the recipe, `kfs.md`, in
`ports/core/<shelf>/<name>/` or `src/<area>/<name>/`. It is Markdown with no banner, and it has at
most four sections, each optional, in this form:

```markdown
## About
What this port is to KDOS, in a paragraph or two.

## Flags
- `--disable-static` — why it is passed
- `-DBUILD_TESTING=OFF` — why it is passed

## Patches
- `0001-foo.patch` — what it changes, for a patch with no Subject: header

## Notes
Traps, ordering constraints, and what breaks if the build changes.
```

**Where each section appears.** The renderer, the program that turns the recipes and notes into
the book, places each section on the port's page:

- About goes under the page title.
- The Flags list goes after the verbatim `build.sh`, as "the switches, and why each is set".
- A Patches bullet goes beside its patch, where the patch has no `Subject:` of its own. A
  paragraph of the Patches section that is not a bullet is kept before or after the patch list,
  where it stands in the note.
- Notes go at the end.

A section other than these four is refused, so is a section written twice, and so is a heading of
any level but `##`. A `## ` line inside a fenced block is code and starts no section.

**Links in a note.** A link is written relative to `kfs.md` itself, so it works on GitHub. The
renderer then maps each link:

- A link to a page of `docs/kfs` becomes that page's anchor in the book.
- Any other link becomes the file's GitHub URL. The exception is under
  `kfsgen.py --kdos-book PREFIX`, which the installed book's port and kdos.dev's render pass: it
  sends a link to a page of `docs/kdos` to PREFIX plus its `.html`.
- A `#port-<name>` link, or a link to a page's own anchor in the rendered book, is left as it is.

Links are mapped a paragraph at a time, in a note and in a hand-written page of `docs/kfs` alike,
so a link whose text wraps onto the next line is mapped like any other. A link inside a fenced
block is code and stays as written.

**How the note is checked.** `testing/kfscheck.py`'s `sidecars` check keeps the file in step with
the recipe:

- Each `## Flags` bullet opens with the flag in backquotes, and the port's `build.sh` must still
  name that flag whole. A note about a switch the recipe has dropped therefore fails the check
  instead of describing a build that does not happen.
- Whole means not as the start of a longer flag or value: `-DCMAK` is not named by
  `-DCMAKE_BUILD_TYPE=Release`, nor `--with-foo=1` by `--with-foo=10`. A bullet with no `=`, such
  as `--with-foo`, matches the flag with any value.
- Each `## Patches` bullet is one line, `` - `file` — text ``, the file a patch in the port's
  directory that has no `Subject:` of its own. A note on a patch with a `Subject:` is refused,
  because the page shows the header instead.
- A bullet that opens without backquotes is refused in either section.

**What editing a note rebuilds.** `kfs.md` directly beside the recipe is the one file there that
the [recipe hash](../03-architecture/packaging.md#e--the-recipe-hash) leaves out, so writing or
editing a note never rebuilds its own port. It does change the book, so it makes the book's
stamp, `docs/kfs/data/recipes.stamp`, stale. `make book-stamp` rewrites the stamp, and that
rebuilds `kdos-kfs`, the one port that ships the book. A `kfs.md` deeper in the port, such as in a fork's
`src/`, is hashed like any other file.

**A port that needs a note.** Four criteria mark a port whose build a reader cannot follow from
its commands alone:

- it carries a patch;
- it vendors its dependencies;
- it has a `build.sh` of more than 30 lines;
- it is a dependency of 20 or more ports.

Such a port, once it is new or changed (on no remote yet), must have a `kfs.md` with an About or a
Notes section. `kfscheck.py`'s `notes` check and the pre-push hook refuse it otherwise, naming the
criteria it meets.

The criteria are `assign_tiers` in `script/book/kfsgen.py`, and they also decide how much of the
book a port gets:

- **Tier A** is a port named in `docs/kfs/data/tier-a.txt`. It gets a full page with the most
  hand-written prose.
- **Tier B** is any other port meeting a criterion. It gets a full generated page, which says the
  note is missing while its `kfs.md` has neither an About nor a Notes section, the same rule the
  check applies (`has_note` in `kfsgen.py`).
- **Tier C** is every remaining port. It gets a compact card, for which a note is welcome and
  never required.

## What is built from source

This section sets out which files a package may contain without KDOS having compiled them, and
what a recipe does about the rest.

Everything the host installs and runs on its own processor is compiled here from source. The
Debian packages in boxes are outside the rule. A recipe that installs a program, a library, a
module or a shared object it did not compile breaks the claim the whole tree makes: the binary
cannot be read, cannot be rebuilt by `kdos rebuild`, and carries whatever its builder put in it.

Five classes of payload are exempt. Each is exempt for a reason, and a new recipe that wants an
exemption has to be able to name that reason.

| Class | What it covers | Why it cannot be compiled here |
|---|---|---|
| Code for another processor | `linux-firmware`'s vendor ports (`firmware-intel` and the ten others), `intel-ucode`, `sof-firmware`; the closed EU kernels `intel-media-driver` compiles in with `ENABLE_KERNELS=ON` and `BUILD_KERNELS=OFF`, and the GPU kernels `vpl-gpu-rt` compiles in with `MFX_ENABLE_KERNELS=ON` and `BUILD_KERNELS=OFF`; the assembled i965 shader kernels `libva-intel-driver` includes from `src/shaders`; the SOF coefficient `.bin` files in `alsa-ucm-conf`; the flasher stubs and flash algorithms inside `espflash`, `probe-rs`, `python3-esptool` and `openfpgaloader`; the riscv64 EDK2 image `qemu` installs from its `pc-bios/` (every other guest firmware it ships is compiled from its `roms/`); the radio firmware images `meshtastic-firmware` and `rnode-firmware` install for flashing; the Perseus FX2 firmware and FPGA bitstreams `libperseus-sdr` compiles in; the guest ROMs and programs the emulators install (`fuse-emulator`'s Spectrum ROMs, `vice`'s Commodore ROMs, `openmsx`'s C-BIOS, `amiberry`'s AROS Kickstart and WHDLoad boot binaries, `dosbox-staging`'s DOS utilities and FreeDOS keyboard drivers), and the replacement console BIOSes compiled in as byte arrays (`libretro-melonds`'s `FreeBIOS.h`; `mgba`'s and `libretro-mgba`'s `hle-bios.c`); `wine-mono` and `wine-gecko`, the Windows .NET runtime and HTML engine Wine installs into a prefix | It runs on a DSP, a GPU, a microcontroller, a radio or a guest (an emulated machine, or a Windows program under Wine), not as a host program. For most of it no source is published; the rest needs a cross toolchain this tree does not carry (an ARM assembler for the GBA BIOS, MinGW and a .NET SDK for Wine's two) |
| Compiled font data | `noto-fonts`, `noto-fonts-extra`, `noto-cjk`, `nerd-fonts-symbols`, `font-carlito`, `font-caladea`; the Type 1, OpenType and TFM files in `texlive`'s texmf tree; `ttf-jetbrains-mono`, the desktop's monospace face, which upstream compiles from its Glyphs sources with `gftools builder`; the faces bundled inside `mupdf`, `matplotlib`, `seqkit`, `kodi`, `koreader`, `qcad`, `freecad`, `solvespace`, `stellarium`, `mupen64plus`, `ppsspp`, `dosbox-x`, `retroarch-assets` and `uosc`; the Fork Awesome face `qtforkawesome` compiles into its library | Upstream publishes the built face, and the sources compile through a toolchain or a source tree this one does not carry. A face whose upstream build runs on ports is compiled: `ttf-dejavu`, `terminus-ttf`, `noto-emoji`, `font-liberation`, and the X.org bitmap fonts (`font-adobe-75dpi`, `font-cursor-misc`, `font-misc-misc`) from BDF |
| Bootstrap seeds | The `rust` stage-0 `rustc`, `rust-std` and `cargo`; the `go` bootstrap toolchain; `zig`'s `stage1/zig1.wasm`; the upstream musl GHC `ghc` builds with; the Adoptium musl JDK `openjdk` boots from; `ocaml`'s `boot/ocamlc` and `boot/ocamllex` bytecode images; the Apache Groovy and Commons jars `kodi`'s add-on binding generator runs on | A compiler written in its own language needs a working one first, and Kodi's generator is a Groovy script, which is not a port. Each seed is used only to build, and never ships |
| Data with no other source form | The `tessdata-eng` OCR models for `tesseract`, `whisper-model-base-en`'s speech model, `fluidr3-gm-sf3`'s SoundFont, the `perl-xml-parser` `.enc` encoding maps, the `fcitx5-chinese-addons` pinyin and stroke tables, `john`'s `.chr` files, the RP2350 boot-ROM tails `picotool` embeds from `model/`, recorded audio such as the `speaker-test` samples in `alsa-utils`; trained network weights (`digikam`'s face models, `piper`'s diacritisation models, `stockfish`'s NNUE network, `rnnoise`'s `rnnoise_data.c`, `freedv-gui`'s Opus, RNNoise and RADE weights); map and lookup data (`organicmaps`' world maps and style tables, `sniffnet`'s country and ASN databases, `josm`'s tag2link index, `koreader`'s certifi CA bundle); game and learning content (`gcompris`' word, voice and music archives, `openttd-opengfx`, `openttd-opensfx` and `openttd-openmsx`, `xonotic-data`, `stk-assets`, `devilutionx.mpq`, `retroarch-assets`) | The file is the form upstream maintains, or the tool that made it (a trainer, a map generator, nml and grfcodec, a 3D map compiler, each package's own TeX setup) is not something this tree runs; there is nothing earlier to build it from here |
| Built JavaScript | The JavaScript of `libkiwix`'s server skin; the web clients `transmission` (`web/public_html`), `deluge` (its ExtJS library), `kolibri` (its webpack bundles), `pat` (`web/dist`) and `kodi` (`webinterface.default`) ship; `yarn`'s `cli-dist` bundle, which inlines an emscripten build of libzip; the React and MathJax bundles `ghostwriter`'s preview loads, and the foliate-js renderer with the built `pdf.js`, `zip.js`, `fflate.js` and `jszip.min.js` that `arianna` compiles into its resources; the two solver bundles of `python3-yt-dlp-ejs`, installed from upstream's wheel | Each is the output of a JavaScript toolchain over an npm dependency tree. Rebuilding one takes a node vendor bundle of its own (`cncjs` is the port that carries one) and upstream's bundler, so each ships as upstream released it |

Every exempt payload is still a `source =` line with a `sha256`, so the offline build and the
checksum hold for it exactly as for a tarball of C.

What follows for a recipe:

- **A prebuilt object for the host that fits no class is removed.** When a source tarball carries
  one, use the flag that rebuilds it, or delete it from `$PKG` after the install. `go` deletes the
  race detector's runtime and the BoringCrypto module. `john` deletes the `ztex` bitstreams and
  controller image, which no program it builds can load. Shipping such an object makes the package
  contain a binary nobody here compiled.
- **A Java library is compiled from its published sources.** Maven Central's `-sources.jar` for
  each dependency is a `source =` line like a tarball, and `javac` compiles it on the source path
  with the program (see [java](#java)). A binary `.jar` is class files somebody else compiled. The
  only class files the tree fetches are `kodi`'s build-time seeds above, which never reach `$PKG`
  (`josm`'s tag2link jar is a JSON index packed as a jar, and only the index is taken from it).
- **A new exemption names its class.** A payload that needs one of the five goes in the table
  above and in the [inventory](../01-philosophy/why-kdos.md#what-is-not-built-from-source) in the
  same change. Otherwise the list of exceptions is incomplete and cannot be relied on.
- **A bootstrap seed never reaches `$PKG`.** What ships is what the seed built. A recipe that
  installs the seed ships a compiler this tree did not compile.

## Desktop entries belong to the port

A desktop entry is a `.desktop` file: a small text file that tells the desktop a program's name,
its icon, the command that starts it and the file types it opens. This section says where a port's
entry is written and what each of its lines has to get right.

A program that draws in a terminal is an application on this desktop, and almost none of them ship
a `.desktop` file: upstream writes one for a GUI or writes none at all. Write it in `build.sh`,
into `$PKG/usr/share/applications/`. A package owns its entry, so installing the port adds the
row to the application launcher and removing the port takes it away. The same file under `fs/` is
owned by nothing and outlives the program it names.

### Entries kept under fs/

The four entries under `fs/usr/share/applications/` are all `NoDisplay=true`:

| Entry | What it is for |
|---|---|
| `kdos-openarchive.desktop` | A handler that exists for its `MimeType=` line. It names a script that is itself under `fs/` (`fs/usr/local/bin/kdos-openarchive`), so entry and program have the same lifetime |
| `kdos-doc.desktop` | Names `kdos-doc`, the book viewer the `kdos-doc` port installs |
| `kdos-nomail.desktop` | Claims `mailto:`, so that a mail link on the base, where no mail program is installed, opens a `kdialog` note naming the `internet` group |
| `kdos-nooffice.desktop` | Claims every OpenDocument and Office Open XML type that `/etc/xdg/mimeapps.list` removes Ark from, so that an office document opens a `kdialog` note naming the `office` group |

The last three break the rule that an entry under `fs/` names only a program under `fs/`. Each
names a program a port installs, and without that port it names a program that is not there.
`kdialog` is a port on the base, and with it removed a mail link or an office document with
neither program installed starts nothing.

**Why the office entry exists.** GLib honours a removed association only for the type it names. It
then walks on to the parent type `application/zip`, which Ark claims. A claim on the type itself
outranks that parent claim in GLib and KService alike, and the office entry makes that claim.

No mimeapps list names the entry as a default, and `kde-mimeapps.list` names a LibreOffice default
for every type it claims, so LibreOffice opens those documents once the `office` group is
installed. The named default matters because GLib ignores `InitialPreference`, so a type with no
named default could still open the note beside LibreOffice. A type added to the removed rows is
added to the entry's `MimeType=` and given a LibreOffice default too; `testing/selftest.sh` fails
on either one missing.

**What the notes pass to `kdialog`.** Each note passes `--icon` with its entry's `Icon=`, from
which `kdialog` takes its window and task icon, and `--desktopfile` with its entry's name, which
becomes the window's application id. The mail entry passes the link as `%u`, without which KIO
hands it to `kioexec`, which reads it as a file. The office entry passes the file as `%f`.

### Writing an entry in build.sh

This is how `calcurse`'s `build.sh` writes its entry:

```bash
install -d "$PKG/usr/share/applications"
cat > "$PKG/usr/share/applications/calcurse.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Calendar (calcurse)
GenericName=Calendar and Todo
Comment=Appointments, todos and reminders
Exec=calcurse
Icon=x-office-calendar
Terminal=true
Categories=Office;Calendar;
Keywords=calendar;appointment;todo;reminder;calcurse;
EOF
chmod 644 "$PKG/usr/share/applications/calcurse.desktop"
```

### What each line has to get right

The paragraphs below take the lines of an entry one at a time. Each says what the line has to get
right and what goes wrong otherwise.

**`Terminal=true` and a bare `Exec`.** `Terminal=true` says the program runs in a terminal, and
whoever starts the entry wraps it in the desktop's terminal:

- Plasma's launcher uses the one `kdeglobals` names (`TerminalApplication=konsole`).
- `kdos-appbox open` and `xdg-open` use the one `kb_terminal()` names.
- GLib's launcher, which a portal uses to open a link for a boxed application, uses
  `/usr/local/bin/xdg-terminal-exec`, which names the same.

All three answer Konsole in the session. On a bare console `kdos-appbox open` runs the program
where it already is. Naming an emulator in `Exec` pins the entry to that one emulator and breaks
it on the console. Konsole draws sixel, iTerm2 and kitty pictures, so a terminal program that
shows pictures (`yazi`'s previews) needs nothing beyond `Terminal=true`.

**Never `X-KDOS-TUI=true`.** That key is `kdos app tui`'s own marker. It means "this command wrote
this file", which is what makes `kdos app tui rm` safe to run. A shipped entry carrying it would be
an application that command could delete.

**An `Icon=` the image can draw.** Plasma resolves an icon name the freedesktop way:

- A name resolves when some installed theme (KDOS, the Breeze theme it inherits from, or
  `hicolor`) carries it as SVG or PNG, at any size and in any context, or when
  `/usr/share/pixmaps` has it.
- An absolute path must exist.

An SVG is drawn as it is, so a port installs upstream's SVG icons and does not rasterise them with
`rsvg-convert` or any other tool. Preflight refuses `rsvg-convert` in a `build.sh`, except in the
ports its `RSVG_OK` list names:

- `kdos-addons`, whose login-screen pictures are PNGs;
- the ports that still rasterise an icon. Each leaves the list in the change that drops its
  `rsvg-convert`.

The check fails while the list names a port whose `build.sh` does not run `rsvg-convert`. When a
build tree exists, `testing/preflight.sh` resolves every visible entry's `Icon=` and `Exec=` by
these rules against `build/fs` and names the ones that miss.

**A file name equal to the window's Wayland app id, and a `StartupWMClass=` equal to its X11
instance name.** The app id is the name a program gives its windows, and the desktop uses it to
find the entry a window belongs to:

- KWin draws a Wayland window's title-bar icon from the one entry whose file name, without
  `.desktop`, is the window's app id, and consults no `StartupWMClass=` for it.
- An X11 window under Xwayland it matches by comparing `StartupWMClass=` with the window's
  instance name, ignoring case.
- Plasma's task manager finds a window's icon, name and pinned launcher through the same names.

A window that matches no entry shows the generic Wayland icon and opens a second task beside a
pinned launcher.

So an entry is named after the app id the program actually sets, which is not always its
executable's name. Qt builds one from the organisation domain when the program names no desktop
file (`org.QCAD.qcad-bin`), and a program can set a name of its own (`org.surfer-project.surfer`).
Measure it from the running window (`kdos appid`).

Some programs need a patch to make the two agree:

- Where the program's app id differs from the name upstream's entry and metainfo launchable use
  (`org.kicad.kicad`, `space.celestiaproject.celestia_qt6`, `org.horizon_eda.HorizonEDA`), or
  comes from a window shown before the program sets its name (Octave's welcome wizard), a patch
  makes the program set the entry's name, so the launchable keeps working.
- A program that sets no app id at all (`vkcube`) gets the same patch.
- Where upstream's entry names a class the program never uses, a patch corrects it (see
  [KDE Frameworks, Plasma and Gear](#kde-frameworks-plasma-and-gear)).

**A `Name=` no other visible entry uses.** The application launcher and KRunner list entries by
name, so two rows both reading `Calendar` are two rows nobody can choose between. The program
filling a role (the file manager, the agenda) keeps the plain name, and every alternative is
qualified: `Files (lf)`, `Files (yazi)`, `Calendar (calcurse)`. An entry with `NoDisplay=true` is
not visible and does not count. When a build tree exists, `testing/preflight.sh` refuses a
collision.

**`NoDisplay=true` on an entry that is not how a person starts the program.** The application
launcher and KRunner list every visible entry, so an entry for something the session, another
program or a configuration step starts is a row that opens nothing a person wanted. Six kinds are
hidden:

1. A server, and a client that needs one nothing starts (`freeciv-server`, and `rmpc`, whose mpd
   runs only once somebody configures it).
2. A session picker (`kdevelop --ps`, which the main entry already offers as an action).
3. A launch pad that only lists the program's other entries (PDF4QT's).
4. A diagnostic (LinuxCNC's latency test).
5. A tray helper that something else starts.
6. A terminal program that exits at once when started from the launcher, with no argument, in the
   home directory (`tig` needs a repository, `ledger` a journal, `presenterm` a file,
   `taskwarrior-tui` a `~/.taskrc`, `newsboat` a feed list, `iamb` and `toot` an account,
   `zbarcam` a camera, and `timg`, `fx`, `frotz` and Inlyne a file; `dust` prints its report and
   closes).

The sound-card modems `direwolf` and `ardopcf` are servers, which their clients reach over a port.
A game engine whose data is not shipped and that exits without saying so, Yamagi Quake II, is
hidden the same way.

Some entries stay visible:

- A terminal program that has a way to stay open on its own is given it instead: `w3m -v` opens
  w3m's welcome page.
- A server or tray program that is itself what a person opens, with no other way in, keeps its
  entry visible: `cncjs`'s entry starts the server its browser interface is served from, and
  `syncthingtray` is the Syncthing interface.

A hidden entry stays installed, for its `MimeType=` and its actions. How you set the key depends
on who writes the entry. Write the key into an entry the recipe writes. On one upstream installs,
run `desktop-file-edit --set-key=NoDisplay --set-value=true` on the file under `$PKG`, with
`desktop-file-utils` in `depends`.

When a build tree exists, `testing/preflight.sh` matches every visible entry's `Name=` and `Exec=`
against the words the first five kinds carry (server, daemon, session, launch pad, tray, latency,
diagnostic) and refuses a match that `testing/visible-entries.allow` does not name. That file is
the reviewed list of entries that match and are launchable, one file name per line.

**`MimeType=` only where nothing else claims the type.** When two entries claim one type, the
machine opens those files in whichever entry sorted first, which is not a decision anybody made.
`mimeapps.list` is where a default is chosen, and KDOS's defaults are in
`/usr/share/kdos/xdg/kde-mimeapps.list`.

**`MimeType=` only for a type that exists.** The field names a type in the shared MIME database.
A name with nothing behind it resolves to nothing and reports that nowhere. Plasma (through Qt's
MIME database) and `kdos-appbox open` (through `libkxdg`, which reads `/usr/share/mime/globs`)
both read the database generated from `/usr/share/mime/packages`. A port that introduces a type
installs its own XML there, and `kpkg` regenerates the database (see
[Shared indexes](#shared-indexes)). `frotz` is the [worked example](#worked-example-frotz).

**`Keywords=` with the words people will search for.** The launcher and KRunner search this field,
and a program is found by the words people know it by, which are often not its name.

**A check at the recipe for the game ports.** For the game ports (`nethack`, `frotz`, `bsd-games`
and `moon-buggy`), `testing/selftest.sh` reads the entries out of the `build.sh` heredocs. It
fails a missing `Terminal=true`, a `Categories=` with no `Game` token, or an `Exec=` naming a path
rather than a command. The failure comes at the recipe rather than after a packaging run.

## Size and language policy

`kpkg` trims every package as it makes it. It applies one policy to every package: it removes
some kinds of file, such as translations and HTML manuals, and leaves others alone. The policy
runs after `build.sh` and before the lint (see
[What kpkg does around build.sh](#what-kpkg-does-around-buildsh)), so no recipe carries it and you
do not write any of it into yours. A path the policy removes is never in the package, so the
package database never records it either.

A few terms the table uses:

- A static archive is a `.a` file: a library whose code is copied into a program when the program
  is linked.
- An ELF file is a compiled program or library in the binary format Linux uses.
- A symbol table is the list of function and variable names inside a compiled file.
- A message catalog is a file that holds a program's translated text for one language.

| What | The rule |
|---|---|
| Static archives | Every `.a` a build installs ships, `libpython3.14.a` and the archives nothing in the tree links included |
| Symbol tables | `.symtab` and `.strtab` are removed from every ELF executable and shared object over 32 MiB, with `objcopy --strip-all --keep-section=.debug_*`: that removes the two sections and nothing a loader, a debugger's link or a build ID reads (`.dynsym`, `.gnu_debuglink` and the notes stay). This catches Chromium's `chromium` and the `libxul.so` of LibreWolf, Firefox ESR and Thunderbird. Everything smaller keeps its symbols, so a backtrace names its functions. Relocatable objects, kernel modules and static archives are never touched: their symbol table is what a link reads. Nor is a file with bytes after its last section and its section header table, which is a program carrying an appended payload that `objcopy` would drop. A port whose upstream strips on install keeps that switched off (`--disable-strip`, `--disable-install-strip`) |
| Manuals | HTML and PDF manuals are removed under `usr/share/doc` and `usr/share/texmf-dist/doc`: every `*.html`, `*.htm` and `*.pdf`, and every directory named `html`. Manual pages other than the unit pages below and info pages ship, and so do the API references gtk-doc installs under `usr/share/gtk-doc/html`, which is outside both trees. Exempt is the HTML a program opens itself, where the prune would break a feature rather than drop a manual: `usr/share/doc/mednafen`, whose manual upstream writes only in HTML; `usr/share/doc/kdos`, this book; `usr/share/doc/kfs`, *KDOS from Scratch* in HTML and its PDF; `usr/share/doc/HTML/en/kdos`, the link through which KIO's `help:` worker finds this book; `usr/share/doc/R/html`, the index of R's `help.start()` and the `R.css` every page of its dynamic help links; the manuals behind a Help menu, `usr/share/doc/geany/html`, `usr/share/doc/gimagereader`, `usr/share/doc/texstudio`, `usr/share/doc/wsjtx`, `usr/share/doc/wireshark` (Help > Manual Pages) and `usr/share/doc/hatari`; and the pages an About dialog shows, `usr/share/doc/freecad` and `usr/share/doc/packages/smplayer`. The list is `DOC_KEEP` in `src/system/kdos-kpkg/prune.c`; a port whose program opens HTML from another path adds that path there. TeX Live's package manuals are the `texlive-doc` port, which `42_graphics` builds for the binhost and whose PDFs this prune removes, so `texdoc` finds nothing |
| Unit pages | A file in `usr/share/man/man8` named for a systemd unit (`*.service.8`, `.socket`, `.timer`, `.target`, `.path`, `.mount`, `.automount`, `.slice`, `.scope`, compressed or not) is removed: `kpkg` never installs a unit, so the page would send its reader to a mechanism that does not exist. Section 5 is untouched, because a page there such as `avahi.service(5)` documents a program's own file format |
| Languages | English only. Removed: every message catalog (`.mo`, `.gmo`, `.qm`) in a `<lang>/LC_MESSAGES/` directory, whatever holds it (`usr/share/locale`, `usr/lib/locale`, R's `po/` and `translations/`, a Python package's `locales/`); any `.mo`, `.gmo` or `.qm` elsewhere, Qt's and `usr/share/<program>/translations/` among them, whose file name ends in a language tag (`de.mo`, `app_pt_BR.qm`), while one with no tag (`app.qm`, the source language) stays; every translated KDE handbook (`usr/share/doc/HTML/<lang>/`); and every directory in `usr/share/man` that is not a `man<section>` one, which removes translated manual pages and empty `cat*` directories alike. A tag is a language, then optionally a region, script or UN area, a codeset after a region and a variant (`pt_BR`, `zh_Hant`, `es_419`, `zh_TW.Big5`, `sr@latin`). A tag that is `en`, or starts with `en_`, `en-` or `en@`, is English and stays: some programs keep their English plural forms in their catalog |
| What the language rule keeps | Input-method engines and dictionaries, fonts for every script, keyboard layouts, X11's compose tables, `locale.alias`, and any data a program reads that is not a catalog (TeX's babel files, gnucash's tax tables) |
| Licences | `usr/share/licenses` is never pruned |

When the prune empties a directory, it removes the directory too, and so on up to the package
root. A port whose manuals were all HTML therefore leaves no empty `usr/share/doc/<name>`.

Because `kpkg` does all of this, a recipe deletes none of these files itself. You may still turn
translations off at configure time (`--disable-nls`) where that saves build time and changes
nothing else, but the result does not need it. A KDE recipe passes `-DKF_SKIP_PO_PROCESSING=ON` as
part of its shape (see [KDE Frameworks, Plasma and Gear](#kde-frameworks-plasma-and-gear)).

The same rule holds for a file that no package owns. One example is a copy that the `10_bootstrap`
[phase](../06-reference/glossary.md#phase) installed and that its port does not adopt. The
`70_image` phase removes such a file. It also fails the image if anything unowned is left under
`usr/share/locale`, `man`, `doc` or `info` (see
[Databases stamped into the image](build-system.md#databases-stamped-into-the-image)).

The policy has a cost, which
[Known gaps](../06-reference/known-gaps.md#every-program-speaks-english) states: a person who
reads another language has no translated interface anywhere on the system.

## Manual pages

A manual page is the reference text that the `man` command shows for a program, a file format or
a function. A port installs every manual page upstream ships or can generate, into
`$PKG/usr/share/man/man<section>/`, where `$PKG` is the staging tree a build installs its files
into. `man` reads the pages in place. Installing the package also indexes them for `apropos` and
`whatis`, the commands that look pages up by keyword and by name (see
[Shared indexes](#shared-indexes)). Nothing else supplies a page that a package leaves out, so a
page missing from a package is missing from the machine.

What the recipe has to do depends on how upstream provides its pages:

| Upstream | The recipe |
|---|---|
| Installs its pages from `make install` or `meson install` | Nothing, unless a flag turned them off |
| Puts them behind an option | Turns on the manual-page option only (`--enable-man`, `-Dman=true`, `-DENABLE_MAN=ON`), not a full-documentation one that pulls in an HTML toolchain |
| Ships finished pages that its installer skips (most Rust, Go, Zig and Python projects) | `install -Dm644 doc/foo.1 -t "$PKG/usr/share/man/man1"` |
| Has the program write its own page (`foo --generate man`, a `man` subcommand) | Runs the freshly built binary into `$PKG/usr/share/man/man1` |
| Generates them with a tool | Adds the tool to `depends` when it is a port |

The last row needs a generator, a tool that turns a source file into a manual page. These
generators are ports: `scdoc`, `help2man`, `asciidoc` (`a2x`), `asciidoctor`, `xmlto`,
`libxslt` (`xsltproc`) with `docbook-xsl`, `python3-docutils` (`rst2man`), `perl` (`pod2man`),
`texinfo`, `go-md2man`, `lowdown`, `xmltoman` and `python3-sphinx` (`sphinx-build -b man`). A page
that needs a generator that is not a port, such as `ronn`, is not generated.

Some builds look for `asciidoctor` on `$PATH` and use it whenever it is there. A recipe that does
not name it then ships a different package once any other port pulls it into the
[chroot](../06-reference/glossary.md#chroot), the tree the build runs inside. Name it in `depends`
and set the documentation switches explicitly.

Where upstream has no switch for the manual pages alone, there are two ways to get them:

- Build the pages' own targets (`newsboat`, `git-lfs`).
- Run upstream's page script (`ccache-manual`, a port of its own because ccache is built a phase
  before asciidoctor).

Either way, the package carries the pages and no HTML manual. An HTML manual ships only where the
program opens it itself: `wireshark`'s Help menu reads the HTML form of each page, so that package
carries both forms.

### Pages written in Markdown

Markdown pages come in two dialects, and each has its converter:

| Source | Converter | The recipe |
|---|---|---|
| A `*.1.md` that upstream's docs `Makefile` feeds to `$(GOMD2MAN)` (the containers stack) | `go-md2man` | Runs upstream's own docs and install targets |
| A page that starts with a pandoc `%` title block and that upstream renders with `pandoc -s -t man` | `lowdown` | `lowdown -s -Tman -o <page> <page>.md`, then installs it |

`lowdown` stands in for `pandoc`. `pandoc` is a port, but it is a GHC build (GHC is the Haskell
compiler) whose freeze pins 259 Hackage packages, which is too heavy a dependency for a manual
page. `lowdown` reads the same `%` title block into `.TH`, the line of a manual page that holds
its title. Two options cover what else a pandoc invocation does:

- `-M key=value` supplies what a pandoc invocation passes as `--variable`:
  `-M title=YQ -M section=1` for a page with no title block, `-M source=v$version` where the title
  block carries an unexpanded `$version` or a version older than the release.
- `--out-no-smarty` is for a page that writes long options outside code spans. Without it, each
  leading `--` renders as an en dash.

One pandoc-only escape does not carry over. `\ `, which stands for a non-breaking space, reaches
the page as a literal backslash. `shellcheck` ships a patch that replaces it with a space in its
option headings. Inside a code span the backslash is literal in both renderers, so leave those
alone.

Render a new page once and read it with `mandoc -Tlint`, which checks a manual page and prints
what it finds, before you ship it. A page that only draws style warnings is fine.

`lowdown` is built with `bmake`, because its makefile is BSD make and GNU make stops at the first
`.if`. `bmake` in turn depends on `tzdata`, because the `bmake` install runs its unit tests, and
two of them convert a time in a named zone. Without the zoneinfo database they print UTC and the
install fails.

### Pages built with Sphinx

Sphinx is a documentation generator written in Python. The `python3-sphinx` port installs Sphinx,
and the part of its closure that is not a port, under `/usr/lib/python3-sphinx` rather than in
`site-packages`, the directory Python loads installed modules from. (A closure is a package
together with everything it depends on.) The separate prefix avoids a conflict: `requests` and
`urllib3` are ports in `site-packages` already, and two packages owning one path is a conflict.
The closure carries the default theme, `myst-parser` for Markdown sources and `sphinx-argparse`.

The commands in `/usr/bin` put that prefix on `PYTHONPATH` and run Sphinx, and they are the only
way in. `import sphinx` from a plain `python3` fails, so a build that probes for Sphinx as a
module instead of running `sphinx-build` does not find it.

A Sphinx recipe builds the man builder's output alone. A few situations need care:

- **Warnings turned into errors.** Where a build system turns warnings into errors behind an
  option (`SPHINX_WARNINGS_AS_ERRORS` in LLVM), turn it off. The build has no network, so every
  intersphinx inventory fails to load and warns. (An intersphinx inventory is an index of another
  project's documentation, which Sphinx downloads so that pages can link to it.)
- **An extension the tree does not carry.** Where a `conf.py` loads an extension this tree does
  not carry and the pages do not use, run `sphinx-build` directly with
  `-D extensions=<the list without it>`, which replaces the list `conf.py` sets (`khal`, `khard`).
  The same switch drops `sphinx.ext.intersphinx`, whose only work in a man build is the inventory
  fetch that fails (`python3-sphinx`'s own pages).
- **No workaround.** Two cases have none: a `conf.py` that refuses to load without an HTML theme,
  and a documentation switch that builds the HTML manual and the pages together.

### Pages of a second version

A port that installs a version beside another version installs no pages the other one installs,
or the two packages conflict. `openssl3`, `lua54`, the `llvm21`
[slot](#a-second-version-beside-the-first) and the cross toolchains ship none of the native port's
pages. `man-pages` supplies the kernel and C library sections (2, 3, 4, 5, 7) and leaves out every
page another port installs.

## Shipping a script the port carries

Some ports install a small script of KDOS's own beside the upstream program, such as a filter for
`aerc`. Where you keep that script matters.

A script kept in its own file beside the recipe is not missed: editing it rebuilds the port. The
[recipe hash](../06-reference/glossary.md#recipe-hash) decides whether a port needs rebuilding. It
covers `kpkgbuild`, `build.sh`, `postinstall.sh`, every `.patch` and every other file in the
port's directory that no `sha256 =` line names, except the book's `kfs.md` (see
[Anatomy of a port](#anatomy-of-a-port)). Every phase sets `KPKG_STRICT_RECIPE=1`. Under that
setting, an installed package whose recipe hash has changed counts as not installed and is
rebuilt. A helper script in its own file therefore reaches the image on the next build after an
edit.

`testing/preflight.sh`, however, checks only a script written into `build.sh`. That is the reason
to keep it there.

Write such a script into `build.sh`, in a quoted heredoc whose delimiter is `KDOS_SH`. A heredoc
is shell syntax that hands a command the lines that follow, up to a closing word called the
delimiter, as its input:

```bash
install -d "$PKG/usr/libexec/aerc/filters"
cat > "$PKG/usr/libexec/aerc/filters/kdos-part" <<'KDOS_SH'
#!/bin/sh
...
KDOS_SH
chmod 755 "$PKG/usr/libexec/aerc/filters/kdos-part"
```

The delimiter is what `testing/preflight.sh` looks for. It runs two checks on each `KDOS_SH` body:

- It extracts the body into a file of its own and parses it with `bash -n`, which reads a script
  for syntax errors without running it. (`bash -n` on the recipe reads a heredoc as one word and
  sees nothing inside it.)
- When a build tree is present, it checks that every program the script names as the first word of
  a line, after `if `, or after `set -- ` is on the image. A name inside a command substitution or
  a `trap` string is not seen.

Quote the delimiter, as the example does. Otherwise `$1` and `$PATH` expand while the recipe runs
rather than while the script does.

## postinstall.sh

`postinstall.sh` is an optional hook: a script that runs on the target machine, the one the
package is being installed on, each time the package is installed. It is for the few jobs that a
build cannot do in advance, such as creating the account a program runs as.

The hook travels inside the package as `.POSTINSTALL`. That file is a bash script that begins with
the recipe's keys and helpers as variable assignments and then carries the hook verbatim, so a
hook can read `$name` and `$version`.

### What the existing hooks do

Thirty-two ports have one:

- `avahi`, `clamav`, `geoclue`, `gnuhealth`, `kolibri`, `libstoragemgmt`, `maddy`,
  `minidlna`, `mosquitto`, `mumble`, `networkmanager-openconnect`, `networkmanager-openvpn`,
  `ngircd`, `nut`, `pcsc-lite`, `polkit`, `postgresql`, `prosody`, `radicale`, `tcpdump`, `tor`
  and `usbmuxd` create their system accounts. Some of these hooks do a little more:
  - `avahi` makes two accounts, `avahi` and `avahi-autoipd`, and gives `/var/lib/avahi-autoipd`
    to the second. `mumble`'s is `mumble-server`.
    `usbmuxd`'s is `usbmux`, the account its udev rule starts `usbmuxd` as. `nut`'s is also in
    `dialout`.
  - `clamav`, `kolibri`, `maddy`, `mosquitto`, `prosody`, `postgresql`, `radicale` and `tor` also
    give their `/var/lib` directories to their accounts.
  - `gnuhealth` gives `/var/lib/gnuhealth` and its `attach/` directory to its account.
  - `minidlna` gives `/var/lib/minidlna` and `/var/log/minidlna`.
  - `mumble` gives `/var/lib/mumble-server` to its account and `mumble-server.ini` to its group.
  - `networkmanager-openvpn` gives its chroot to its account.
  - `gnuhealth`, `kolibri`, `maddy`, `mumble`, `postgresql`, `radicale` and `tor` set that
    directory's mode as well, because `kpkgadd` creates every directory 0755.
- `libvirt` creates the `libvirt` group its polkit rule admits, and a `qemu` account in `kvm`.
- `virtualbox-guest-additions` creates the `vboxsf` group that `VBoxService` gives shared folders
  to, and puts the desktop account in it when it first creates it.
- `swtpm` gives `/var/lib/swtpm-localca` to `tss` at mode `0750`. libvirt runs `swtpm_setup` as
  `tss`, and `swtpm_localca` refuses a CA directory it cannot write, so without the hook a
  system-mode guest with an emulated TPM never starts.
- `linux` removes the module trees of other kernels. It keeps the running kernel's and those of
  every kernel on the [ESP](../06-reference/glossary.md#esp), the partition the firmware boots
  from. It then runs `depmod` and builds the new kernel's
  [initramfs](../06-reference/glossary.md#initramfs) into the root as
  `/boot/initramfs-kdos.cpio.gz`. Installing into the running system, it then puts both into the
  running [root slot](../06-reference/glossary.md#root-slot)'s ESP directory with
  `kdos-bootctl deploy /`; `kdos update` deploys the inactive slot itself
  ([A new kernel](../03-architecture/boot-and-init.md#a-new-kernel)).
- `dbus` gives `dbus-daemon-launch-helper` back its group, `messagebus`, and its mode `4110`. The
  package is rolled `root:root`, and the bus can run the helper only through that group, so
  without the hook no `User=root` service is ever activated.
- `ca-certificates` writes `/etc/ssl/cert.pem` with its own `update-ca-certificates`. The file
  holds the Mozilla bundle the port ships plus the administrator's local roots, which a
  package-owned file would lose on every upgrade.
- `brltty` creates the `brlapi` group its polkit rule admits to BrlAPI, and puts the desktop
  account in it when it first creates it.
- `gcc` removes what `10_bootstrap`'s compiler left under its own target name,
  `x86_64-kdos-linux-musl`: `/usr/lib/gcc/x86_64-kdos-linux-musl`, the binutils tool directory
  `/usr/x86_64-kdos-linux-musl`, the C++ headers of that name, the seven
  `/usr/bin/x86_64-kdos-linux-musl-*` drivers and `gccinstall.info`. The native compiler's target
  is `x86_64-pc-linux-musl`, so its package replaces none of them. No package owns them, and
  without the hook about 195 MB of a second toolchain ships. The hook runs once the native
  compiler is installed, and finds nothing on any later install.
- `kdos-base-files` and `kdos-kpkg` run `/usr/lib/kdos/etc-defaults`, which puts their `/etc`
  defaults in place and keeps every edited file (see
  [Files KDOS ships from `fs/`](../03-architecture/packaging.md#files-kdos-ships-from-fs)).

### Writing a hook

Every hook works on `PKG_ROOT`, the root `kpkgadd` is installing into, never on `/`. A package is
not always installed into the running system: `kpkg install --root` and an A/B update (one that
installs into the root slot that is not running) both install into a tree that is not the running
system. A hook that wrote `/etc/passwd` or ran `depmod` on `/` would then change the wrong machine
and leave the new root without what it needs.

In practice:

- Take the root as `"${PKG_ROOT:-/}"`, prefix it on every path, and hand it to the tool:
  `groupadd -R`, `useradd -R`, `depmod -b`.
- `chown` resolves a name against the running root's `/etc/passwd`. Read the ids out of
  `$PKG_ROOT/etc/passwd` and pass them as numbers, as the `dbus` hook does.
- An account a hook makes needs a `user` and a `group` line in `ports/accounts`, in the same
  change, with the next free number from 70 up. The image gives every account the number that
  table gives it, and stops at `70_image/018_accounts.sh` on an account it does not name (see
  [Account numbers](build-system.md#account-numbers)). Keep the hook's `useradd -r` and `groupadd -r`
  behind its guard. The image carries the accounts of every port the build installed, so an
  installed machine's root already has the account and the guard skips them; a root that lacks it
  still gets an id no other account of that root holds.
- A hook runs on every install and reinstall, so each step checks before it acts.
- `PKG_OLD_VERSION` is the `<version>-<release>` the install replaced, and it is empty on a first
  install. A hook that compares it with its own `$version-$release` can tell a same-version
  reinstall, as `linux`'s does to leave the ESP alone.

The one exception is `linux`'s write to the ESP. The ESP is not part of any root: each slot's
kernel lives in its own `EFI/kdos/<slot>/` there. The hook runs `kdos-bootctl deploy /` only when
`PKG_ROOT` is the running system and `/boot/efi` is mounted. For any other root it only builds
`/boot/initramfs-kdos.cpio.gz` into that root, and `kdos update` deploys it once the whole run has
gone in.

Anything a hook writes into the root while the package is installed into the image is baked into
that image, and it is identical on every machine installed from it. `linux`'s ESP write is the one
step that depends on the machine, and it runs at every kernel update into the running system.
Per-machine state therefore cannot come from a hook. It is generated on first boot by the init
script that needs it.

### When a hook is the right tool

Use a hook only for a job that must happen on the target, with the target's own programs, and that
belongs to this one package. Finishing a build belongs in `build.sh`, and rebuilding an index that
other packages also feed belongs to `kpkg` (see [Shared indexes](#shared-indexes)).

## Shared indexes

Some files do nothing until an index built from every package's copy is rebuilt: GSettings
schemas, MIME types, fonts, manual pages and a few more. The index is the cache or database that
programs read in place of the separate files. You do not rebuild these yourself. `kpkgadd` and
`kpkgdel`, `kpkg`'s install and remove commands (see
[Packaging](../03-architecture/packaging.md)), do it. They read the manifest of the package they
installed or removed, and rebuild each index whose directory it touched, once, from what is then
on disk:

| A file under | Rebuilds |
|---|---|
| `/usr/share/glib-2.0/schemas/` | `glib-compile-schemas` |
| `/usr/lib/gio/modules/` | `gio-querymodules` |
| `/usr/lib/gdk-pixbuf-2.0/` | `gdk-pixbuf-query-loaders --update-cache` |
| `/usr/share/mime/packages/` | `update-mime-database` |
| `/usr/share/fonts/`, `/etc/fonts/` | `fc-cache -s`, into `/usr/lib/fontconfig/cache`, not `/var/cache`, which the image and every pack exclude |
| `/usr/share/info/` | the info `dir`, regenerated with `install-info` over every page |
| `/etc/udev/hwdb.d/`, `/usr/lib/udev/hwdb.d/`, `/lib/udev/hwdb.d/` | `udevadm hwdb --update`, into `/etc/udev/hwdb.bin` |
| `/usr/share/man/` | `makewhatis`, the `mandoc.db` that `apropos` and `whatis` search; skipped during the build, where `70_image` writes it once over the finished tree |
| `/usr/share/fonts/` | `mkfontdir`, the `fonts.dir` of every subdirectory holding PCF or BDF faces, which Xwayland's core font path reads |
| `/usr/share/texmf-dist/`, `/usr/share/texmf-local/` | `mktexlsr` over those two trees and `/usr/share/texmf-var`, the `ls-R` files through which every TeX program finds a file |
| `/usr/share/applications/` | `update-desktop-database`, the `mimeinfo.cache` that `kdos-appbox open` reads for a type no `mimeapps.list` names, and the `intent.cache` it writes beside it |
| `/usr/share/icons/<theme>/` | `gtk-update-icon-cache -q -t -f`, the `icon-theme.cache` of each theme the package touched that holds an `index.theme`; without one, every GTK program walks the theme's directories at start |
| `/usr/lib/vlc/plugins/` | `/usr/lib/vlc/vlc-cache-gen`, the `plugins.dat` libvlc reads each plugin's description from; without it libvlc loads every plugin into the program that starts it, and a Qt 6 program such as Kasts crashes in VLC's Qt 5 interface. Under `--root` it runs inside the root, which needs root; a root whose `vlc-cache-gen` has gone loses the cache |

A port therefore installs its schema, loader, MIME XML, font, info page, hwdb file, manual page,
TeX file, desktop entry, icon or VLC plugin and does nothing else. A per-port hook would be the
wrong tool for this: it would rebuild the index only when that port is installed, not when the
next one adds to it or the last one leaves.

The rest of this section is the detail behind the table. You need it when an index is missing or
stale, not to write an ordinary recipe.

### Leaving an index alone

`KPKG_SKIP_INDEX` names indexes to leave alone. The names are space-separated, and each is the
name `kpkg` prints in `index skipped: <name>`: `schemas`, `gio`, `pixbuf`, `mime`, `fonts`,
`info`, `hwdb`, `man`, `xfonts`, `texmf`, `desktop`, `icons` and `vlc`. The build's chroot phases
set it to `man`. A running system does not set it, and there every index above is kept current.

### When the tool is missing or fails

A missing tool is skipped. The index is written when the package carrying the tool arrives,
because that package's own files touch a watched directory. fontconfig installs no font, so the
font cache also watches `/etc/fonts/`; without that directory on the list, a system whose fonts
all came before fontconfig would have no cache. A failing tool is a warning, not a failed install.

### Index files a package does not ship

The build step drops `usr/share/info/dir`, `usr/share/applications/mimeinfo.cache` and every
`usr/share/fonts/*/fonts.dir` from every package (see
[What kpkg does around build.sh](#what-kpkg-does-around-buildsh)). Each of these files is the
index itself, and two packages that each ship one conflict, as `font-misc-misc` and
`font-cursor-misc` would, both installing into `misc/`. A font directory left with no bitmap face
loses its `fonts.dir`, and with it the directory.

### The font cache

The font cache a build's installs leave is not the one the image ships. `SOURCE_DATE_EPOCH` is the
variable that gives a reproducible build one fixed time to stamp on its output. Under it,
fontconfig stores the epoch as each font directory's time. A directory whose real time differs
makes its cache stale, and fc-cache then deletes it as invalid. `70_image/085_fontcache.sh`
therefore sets every directory under `/usr/share/fonts` to the epoch, writes the cache again with
`fc-cache -sf` and fails unless fontconfig accepts it; see
[Databases stamped into the image](build-system.md#databases-stamped-into-the-image).

### TeX files

kpathsea, the library TeX programs find their files with, searches the TeX distribution and local
trees through `ls-R` only. A file another port adds under either tree is therefore invisible to
TeX until the trigger has run. `texlive` ships the `ls-R` files it writes at build time, and every
later install or removal under those trees rewrites them in place.

### Icon caches

GTK reads a theme's `icon-theme.cache` only while the cache is no older than the theme's
directory, and the image is packed with every timestamp set to `SOURCE_DATE_EPOCH`. Before writing
a cache, `kpkg` therefore sets every directory of the theme whose modification time is later than
`SOURCE_DATE_EPOCH` back to it, when the variable is set. The cache it then writes is never the
older of the two.

The install that places `gtk-update-icon-cache` itself writes the cache of every theme then
installed. `hicolor-icon-theme` and `kdos-icons` install before `gtk3`, whose own files touch at
most `hicolor`, so those themes would otherwise have none until another port added an icon to
each. A theme whose `index.theme` has been removed loses its cache, and with it the directory once
nothing else is left in it.

A port installs no `icon-theme.cache` of its own, and turns off any install step that writes one
(meson's `-Dupdate-icon-cache=false`, for one). The cache covers every package's icons in the
theme, so one shipped by a single package is stale as soon as another adds an icon.

### The manual index

The manual index is the one that is merged rather than rebuilt, and only when nothing was removed.
Two packages in three carry manual pages, and reading every page on the system again for each one
would add seconds to every install.

The pages an install places, and the manual directory itself, go to `makewhatis -d` by absolute
path, a relative `--root` resolved first. The absolute path matters for two reasons:

- The tool changes into its base before reading a page, so a relative name resolves inside the
  base and the page is left out.
- A symlinked page named relative to the manual root crashes the tool and drops its whole batch
  from the index, while by absolute path the link is indexed as an alias of its target.

A removal, an upgrade that orphans a page, or a missing `mandoc.db` rebuilds the whole tree,
because a merge cannot drop an entry for a file that is already gone. The build skips this index
altogether and `70_image` writes it once over the finished tree.

### Installing into another root

Under `--root`, each tool is handed the root-prefixed directory, and `udevadm` and `fc-cache` get
the root itself. The pixbuf loader cache cannot take a directory, because the tool writes the path
it was compiled with. Under `--root` it therefore runs as the root's own
`gdk-pixbuf-query-loaders`, through `chroot`, the command that runs a program with another
directory as its `/`. That needs root, which `kdos update` has when it installs into the inactive
root slot. `kpkg` warns rather than skips when it lacks it.

## Vendoring

The build has no network, so a program whose language fetches its dependencies at build time
(Rust crates, Go modules, Python packages, Hackage packages) needs them downloaded in advance. That
is vendoring: `ports/fetch` runs the language's own tool against the port's source and packs what
it downloads into `<name>-vendor-<version>.tar.xz` beside the tarball. `build.sh` unpacks that
bundle and builds offline. Set `vendoring =` in the recipe to ask for it; 174 ports do (86 Rust,
39 Go, 43 Python, 4 Haskell, 2 Node).

A bundle with a `sha256 =` line is an archived source like any other. `ports/fetch` takes it from
the port directory, the cache or the source archive first, and generates it only when none of them
has it. A generated bundle is held to the recipe's hash like a download, and a mismatch (a bundle
resolved by other toolchain versions, or against a registry that has moved) is refused.

Generating needs `cargo`, `go`, `npm`, `pip` and `cabal` at the versions this tree compiles with.
By default it therefore runs in a container, with the engine `KDOS_ENGINE` names. Which container
depends on the toolchains the KDOS SDK holds:

- The KDOS SDK, when its toolchain labels equal the versions the `rust`, `go`, `nodejs`, `ghc` and
  `cabal-install` recipes name.
- Otherwise the `kdos-fetch` container (`ports/Containerfile.fetch`), whose toolchains are built
  at those versions.

See [Fetching sources in a container](build-system.md#fetching-sources-in-a-container).
`KDOS_FETCH_HOST=1` generates with this machine's own toolchains instead.

The table shows what each value of `vendoring` produces, and how the build then uses it:

| `vendoring` | Produces | Build then |
|---|---|---|
| `rust` | `vendor/`, `.cargo/config.toml` and `Cargo.lock`, from `cargo vendor` | `cargo build --frozen --offline` |
| `go` | The module `vendor/` tree, from `go mod vendor` | `go build -mod=vendor` |
| `python` | Source distributions only (`pip download --no-binary :all:`), including each one's build requirements, followed recursively | Install from the local directory |
| `haskell` | Hackage source tarballs and their revised `.cabal` files, as a local repository | `cabal v2-install` against that repository alone, or upstream's bootstrap script |
| `node` | `node_modules/` and the `package-lock.json` npm writes, from `npm install --ignore-scripts` plus the recipe's `npmflags` | `npm` with `--offline` and the same `npmflags`; `cncjs` and `krohnkite` are the two |

A recipe with `pypackages` gets a Python bundle whether or not it sets `vendoring`. A Python fetch
that ends with an empty `vendor/` is a failure, not an empty bundle.

`npmflags` is a recipe helper. Its words are added to the `npm install` that writes a node bundle.
`cncjs` sets `npmflags = --legacy-peer-deps`, because its upstream resolves with Yarn and holds a
peer pin npm's strict check refuses. The lock file rides in the bundle because an offline
`npm prune` or `npm ci` needs one and cannot write it without the registry. `build.sh` passes the
same flags to its own offline `npm` calls; without them npm resolves the tree differently from the
bundle.

### Where the bundle goes

Two directories matter here, and they are not always the same one: where `build.sh` unpacks the
bundle, and where `ports/fetch` runs the vendoring tool. The manifest in this subsection is the
file that lists a project's dependencies, such as Cargo's `Cargo.toml`.

**Where to unpack.** Unpack the bundle in the directory the tool will run from, not beside the
manifest. Cargo finds its configuration by walking up from the current directory. A build that
invokes it from a subdirectory therefore never reads a configuration placed next to the manifest,
and every crate in the bundle resolves as *missing* while sitting in the vendor directory.

A Python bundle goes outside the source tree, in `$SRC_ROOT/vendor`, when the package keeps its
code at the top of the tree and names no packages of its own. setuptools then discovers packages
by itself, takes a `vendor/` beside the real one for a second top-level package, and refuses to
build. `python3-keyring` is the example. A `src/` layout, or a `packages` list in the project's
configuration, is safe with `vendor/` in the tree.

**Where the tool runs.** `vendordir` is the other half: it says where the vendoring tool must run,
which is beside the manifest. Eleven ports set it:

- `chromium` (`tools/crates/gnrt`)
- `gopls` (`gopls`)
- `libdovi` (`dolby_vision`)
- `lnav` (`src/third-party/lnav-rs-ext`)
- `python3-bcrypt` (`src/_bcrypt`)
- `python3-cryptography` (`src/rust`)
- `ghc` (`hadrian/bootstrap`)
- four KDE ports whose Rust half sits in a subdirectory of a CMake tree that Corrosion builds:
  `kdeplasma-addons` (`kdeds/kameleon/qmk/kameleon-qmk-helper`), `cxx-rust-cssparser` (`rust`),
  `akonadi-search` (`agent/rs/htmlparser`) and `kdepim-addons`
  (`plugins/webengineurlinterceptor/adblock`)

Corrosion runs `cargo` from CMake's build, so the recipe of each of those four unpacks the bundle
into that subdirectory and sets `CARGO_NET_OFFLINE=true` before the configure.

**More than one manifest.** `vendorsync` names every other Cargo manifest the build runs,
space-separated and relative to `vendordir`. A helper crate outside the workspace, such as an
`xtask` that generates a manual page, resolves against its own lock file. A bundle made from the
top manifest alone lacks its crates, and the offline build fails naming the first one.
`ports/fetch` passes each entry to `cargo vendor --sync`, and the one bundle and its one
configuration then serve every manifest. `oxipng` is the example: `vendorsync = xtask/Cargo.toml`,
and `build.sh` runs `cargo run --frozen --offline --manifest-path xtask/Cargo.toml -- mangen` from
the top of the tree.

### The three Python keys

By default a Python bundle vendors everything `requirements.txt` and the package's own metadata
name, plus their build requirements. Three keys narrow that.

`pyrequirements = no` says `requirements.txt` is not the dependency set. The file name is a
convention with no defined meaning, and projects often use it for the *optional* list.
`visidata`'s reaches pandas, scipy and a Fortran compiler, for a program whose actual dependency
is a single date library. With the key set, the source distribution's own metadata is vendored
instead, and the fetch prints that it skipped the file. 31 ports set it.

`pypackages` is an explicit closure, the full list of packages to bundle: space-separated PyPI
names, each optionally pinned as `name:version`
(`pypackages = svgelements:1.9.6 shxparser:0.0.2`). It is downloaded without resolving
dependencies, because that key *is* the closure the recipe wants. Letting the tool resolve from
there drags in every dependency that is already a port and builds each one's metadata to find that
out. 31 ports set it.

`pyruntime = no` says the runtime dependencies are all ports already, so only what the *build*
needs is vendored. Without it, downloading a runtime dependency such as `numpy` can drag in that
package's own build chain. It has no effect alongside `pypackages`. 27 ports set it.

#### Installing from a Python bundle

A recipe names each package its bundle installs into `site-packages`, the directory Python loads
installed modules from, and installs it with `--no-deps`. A resolving install packages whatever
the build root lacks, which follows build order.

A module that more than one package carries is a path two packages own, and `kpkgadd` refuses
whichever installs second (see
[Who owns a file](../03-architecture/packaging.md#who-owns-a-file)). A module that more than one
program imports is therefore a `python3-*` port of its own in both `depends` lines, never a member
of either bundle. `wcwidth`, `urwid`, `configobj`, `pytz`, `pyxdg`, `pysocks`, `click-log` and
`rich` with its `markdown-it-py` and `mdurl` are the shared ones that `khal`, `khard`,
`vdirsyncer`, `toot`, `ipython`, `python3-esptool` and `ocrmypdf` would otherwise each carry.

A Python package's declared build backend is part of its version pin. Read the build-system
requirements before you pick a version: a version that requires a newer backend than the tree
carries can cost several additional ports.

Every `pip install --root="$PKG"` passes `--ignore-installed`. Without the flag, pip looks for
each distribution it is about to install in the build root's own `site-packages`. It finds one
whenever a port is rebuilt over its installed version, and then uninstalls it from the build root
before writing the new copy into `$PKG`. The files leave the live tree that every later build runs
against, and a module another package also claims is deleted from under that package. With the
flag, pip writes into `$PKG` and touches nothing else. `--target` implies it.
`testing/preflight.sh` refuses a `pip install` that names `--root` without it.

`python3` marks its `site-packages` as externally managed (PEP 668). The marker does not affect
`pip install --root="$PKG"`, `--prefix` or `--target`, so a port's install into its package needs
no flag for it.

A build-time package that is not a port goes into a directory of the build's own and onto
`PYTHONPATH`. It never goes into the build root, where every file it wrote would be one no package
owns. `expandvars` is such a package: `frozenlist`, `propcache` and `yarl` in `vdirsyncer`'s
bundle need it to build. `vdirsyncer` installs it there with `hatch-fancy-pypi-readme`:

```bash
_back="$SRC_ROOT/backends"
pip3 install --no-deps --no-index --find-links=vendor --no-build-isolation \
	--target "$_back" expandvars hatch-fancy-pypi-readme
export PYTHONPATH="$_back${PYTHONPATH:+:$PYTHONPATH}"
```

### The Haskell bundle

Haskell programs are built with cabal, Haskell's build and package tool, from packages published
on Hackage, its package registry. `vendoring = haskell` writes a `vendor/` directory that cabal
reads as a local `file+noindex` repository. The directory holds:

- each dependency's `<pkg>-<ver>.tar.gz` from Hackage,
- the `<pkg>-<ver>.cabal` revision in force for it, beside the tarball,
- `SHA256SUMS` over both.

`ports/hackage-vendor` does the downloading, and it checks every file against a hash from
somewhere other than the download before writing it.

The dependency set comes from the first of these that the port has. A freeze, in the second and
third, is a file that pins the version of every dependency:

- **`hsplan`**, a bootstrap plan inside the source: `plan-bootstrap-<seed>.json` under
  `hadrian/bootstrap` for `ghc`, `bootstrap/linux-<ghc>.json` for `cabal-install`. A plan pins
  each package's revision and both of its hashes. Those two ports build before any `cabal`
  exists, so their `build.sh` lays the bundle out where upstream's `bootstrap.py` looks for
  prefetched sources, and the script builds every package with its `Setup.hs` alone.
- **`cabal.project.freeze` in the port directory**, a freeze pinned by hand. `pandoc` carries one
  because the solver is free to turn a flag off to reach a solution. An unpinned freeze of
  `pandoc-cli` settles on `-lua -server`, a `pandoc` without `--lua-filter` or the server. It also
  settles on the library's `-embed_data_files`, which leaves pandoc's templates in the build's
  cabal store and fails every DOCX and EPUB conversion on the installed system. Write the freeze
  with `cabal freeze --constraint="<pkg> +<flag>"` beside the manifest, and pass the same flags
  and constraints to `cabal v2-install`. A freeze that disagrees then fails the solve instead of
  building the smaller program. A hand freeze pins the program's own library to its version, so a
  version bump rewrites it before `ports/fetch` runs.
- **`cabal freeze`**, run beside `vendordir`'s manifest by the fetch container's GHC and cabal,
  which are the versions the `ghc` and `cabal-install` recipes name. `shellcheck` takes this
  route: its solve needs no flag pinned.

A freeze's tarballs are checked against the sha256 in Hackage's signed index, and each `.cabal`
is the last revision at or before the freeze's `index-state`. A package the resolving GHC ships
in its global package database is left out.

The freeze goes into the bundle, and `build.sh` puts it back beside the manifest, so the offline
solve lands on the set that was downloaded:

```bash
tar xf "$PORT_SRC/$name-vendor-$version.tar.xz" -C "$SRC_ROOT"
cd "${vendordir:-.}"
cp "$SRC_ROOT/vendor/cabal.project.freeze" .
export CABAL_DIR="$SRC_ROOT/cabal"
mkdir -p "$CABAL_DIR"
printf 'repository hackage.haskell.org\n  url: file+noindex://%s\n' "$SRC_ROOT/vendor" \
    > "$CABAL_DIR/config"
cabal v2-install --installdir="$PKG/usr/bin" --install-method=copy exe:<program>
```

Three details of that block have a reason:

- The repository takes Hackage's name because the freeze's `active-repositories` line does. Under
  any other name cabal warns that no repository provides `hackage.haskell.org`.
- The repository's URL is the bundle and no other repository is configured, so a package missing
  from the bundle fails the solve by name instead of reaching for the network.
- `--offline` is not passed, because cabal counts a `file+noindex` package as a download and
  refuses every one of them under it.

### A vendor bundle hashes the same twice

A bundle that is generated a second time has to come out as the same file. A plain archive records
the extraction time and the builder's identity, so two generations of the same bundle would hash
differently and the recipe's `sha256 =` line could never match a regenerated one. Bundles are
therefore packed with the tar flag set packages use (names sorted, the pinned timestamp, owner and
group 0, GNU format) and a compressor of their own, single-threaded `xz -9 -T1`, which every
bundle's `sha256 =` line depends on.

### A bundle no tool writes

A few bundles cannot be generated by `ports/fetch` and are made by hand. Each is described here
with the steps that rebuild it.

#### pdfium

`pdfium` carries a vendor bundle that `ports/fetch` cannot produce, because the dependencies it
holds are gclient checkouts and not a language's packages: Chromium's `//build`,
`third_party/abseil-cpp` and `generate_shim_headers.py`. (gclient is the tool Chromium projects
use to check out the repositories they depend on.) Gitiles generates its archives on request and
no two downloads of one hash the same, so the bundle is the one in the source archive and its
`sha256 =` line is its identity.

Rebuild it by hand on a version bump:

1. Take each repository at the revision the new branch's `DEPS` names (`build_revision`,
   `abseil_revision`), and the script from the matching Chromium tag.
2. Lay them out under `vendor/` as they sit in a checkout.
3. Pack them with the flag set above plus `--mode=go-w`.
4. Record the new bundle's hash in the recipe and publish it with `ports/publish pdfium`: no other
   checkout can produce it.

The recipe's `_build_rev` and `_abseil_rev` name those revisions, and `build.sh` refuses a tarball
whose `DEPS` disagrees with them.

#### bat

`bat` carries `bat-assets-<version>.tar.xz`, the inputs to its highlighting sets. bat embeds
`assets/syntaxes.bin`, `themes.bin` and `acknowledgements.bin` with `include_bytes!`. These are
serialized syntect sets compiled from 92 git submodules of Sublime grammars and TextMate themes,
and the release archive carries those submodules empty.

The bundle is those submodules at the tag's pinned commits, cut down to what bat's asset build
reads: every `.sublime-syntax`, every `.tmTheme`, and every `LICENSE*`, `NOTICE*` and `COPYING*`
file. The cut is not a guess: sets built from it are byte-identical to sets built from the full
checkout.

`build.sh` unpacks the bundle over the empty directories and applies upstream's `assets/patches`.
It builds once, runs
`bat cache --build --blank --acknowledgements --source=assets --target=assets`, and builds again;
the second build recompiles only the bat crate. `--source` stays relative, because the syntax set
records each grammar's path as it was given, and an absolute path would make the set's bytes
depend on the build directory.

Rebuild the bundle on a version bump:

```sh
git clone --depth 1 --branch v<version> https://github.com/sharkdp/bat
cd bat && git submodule update --init --depth 1
find $(git submodule status | awk '{print $2}') -name .git -prune -o -type f \
    \( -name '*.sublime-syntax' -o -name '*.tmTheme' -o -iname 'license*' \
       -o -iname 'notice*' -o -iname 'copying*' \) -print | sort > list
tar --sort=name --mtime=@1735689600 --owner=0 --group=0 --numeric-owner --mode=go-w \
    --format=gnu --use-compress-program='xz -9 -T1' -cf bat-assets-<version>.tar.xz -T list
```

As with `pdfium`, record the new hash and run `ports/publish bat` afterwards.

The port installs the three sets and a plain-text `acknowledgements.txt` under
`/usr/share/bat/assets`. `delta` and `presenterm` embed bat's sets too, so both depend on `bat`
and copy these files over their own copies before cargo runs.

For `delta` the copies are inside the vendored `bat` crate, and cargo verifies every vendored file
against the crate's `.cargo-checksum.json`. `build.sh` therefore replaces the three entries with
the new files' hashes, and cargo still checks the rest of the crate.

The sets are bincode dumps of syntect's types and carry no version tag. `delta` refuses to build
unless its vendored bat is the version installed, and a bump of `bat` or `presenterm` checks that
both `Cargo.lock` files name the same syntect.

#### The other hand-made bundles

Five more bundles are made by hand. Each is packed with the flag set above, recorded by its hash
and published with `ports/publish <port>` on every version bump. One source is made by a tool of
its own:

| Bundle | What it is, and how to rebuild it |
|---|---|
| `texlive-tlpdb-<version>.tar.xz` | `tlpkg/texlive.tlpdb` at the `texlive-<year>.0` svn tag, the package database the texmf tarball was cut from, which `texlive` reads to select its files. tug.org answers the download with 406 unless the request carries `Accept-Encoding: zstd` |
| `koreader-thirdparty-<version>.tar.xz` | Every `base/thirdparty/*/build/downloads` directory after `make TARGET= KODEBUG= download-all`, run in the `kdos-fetch` container with stand-ins for `meson` and `nasm` on `PATH`, leaving out `thirdparty/fonts`, tesseract's `eng.traineddata` and every `*.lock` file, packed with `--mode=go-w` as well |
| `surfer-vendor-<version>.tar.xz` | `cargo vendor` run by the fetch container's cargo over the tag tree with the `f128` and `instruction-decoder` submodule tarballs unpacked in place; `ports/fetch` vendors from the first source alone, where those path dependencies are missing |
| `libreoffice-vendor-<version>.tar.xz` | Every file LibreOffice's `download.lst` names, at the name and sha256 it gives, fetched from `dev-www.libreoffice.org/src` or `/extern` into `externals/` and packed with `--mode=go-w` as well. `--with-external-tar` points the build at them and `--disable-fetch-external` makes a missing one an error; the `--with-system-*` flags decide which are unpacked |
| `librepcb-vendor-<version>.tar.xz` | `cargo vendor --sync libs/slint/Cargo.toml`, run in `libs/librepcb/rust-core` by the fetch container's cargo, one bundle for both Cargo workspaces; `ports/fetch` unpacks only tarballs, and LibrePCB's source is a zip |
| `fwupd-snapshot-<date>.tar.xz` | The `fwupd-snapshot` port's source: the LVFS firmware metadata and the signature over it, made by `ports/fwupd-snapshot` when a release is cut. The tool checks the signature against the LVFS certificates in the hash-checked `fwupd` tarball before it writes anything, packs both files reproducibly (sorted, owner 0, every time the snapshot's date) and writes the recipe's `version` and `sha256` lines; `ports/publish fwupd-snapshot` follows. fwupd trusts a local remote outright, so a snapshot that was not the LVFS's own would be believed on every machine |

### Archives preflight accepts

Preflight checks every archive in a port directory against the recipe. `testing/preflight.sh`
accepts an archive in a port directory in three cases:

- a `source =` line resolves to it,
- it is the vendor bundle,
- it has its own `sha256 =` line.

`kpkg` verifies every `sha256` entry, including the ones no source names. Any other archive fails
preflight when git tracks it. An untracked, gitignored one is a stale fetch that a version change
left behind, and preflight lists it instead of failing.

Preflight also fails two more kinds of archive:

- One that is empty, or whose first bytes are none of gzip, bzip2, xz, zstd, lzip, zip or tar.
  That is what a mirror's HTML error page saved under a tarball's name looks like.
- Any recipe-hashed archive that git tracks, because sources belong in the archive and not in git.

#### Stale archives that make fetch removes

`make fetch` removes a stale fetch itself when the file is a hard link to its own entry in
`ports/.srccache`. (A hard link is a second name for the same file on disk; the two names share
one inode.) That is how a fetch places every source when the cache and the checkout share a
filesystem. The file that goes is an untracked file in the port directory that no `sha256 =` or
`source =` line of the recipe names, and that is the same inode as the cache entry for its hash.
The cache keeps the bytes.

The removal is needed. The [recipe hash](../03-architecture/packaging.md#e--the-recipe-hash)
covers every file beside a recipe that no `sha256 =` line names, so a tarball a version change
left behind would change the port's hash and rebuild it.

`make fetch-check` lists the same files without removing them. A file with no other link, a copy
made across filesystems, or a file git tracks is never removed; preflight still lists it, and it
is the only copy on that machine.

### A Rust port's version is pinned by this tree's compiler

Cargo refuses a crate whose declared minimum Rust version is higher than the toolchain, rather
than degrading. The toolchain is the `rust` port (1.100.1). Pin the port to the newest release
that builds. Moving past it means bumping the toolchain and regenerating every vendored Rust
bundle together, which is a project of its own rather than a version bump. The fetch container
needs no edit of its own: `ports/fetch` builds it with the versions the `rust`, `go`, `nodejs`,
`ghc` and `cabal-install` recipes name, so it follows the toolchain recipe.

The declared minimum is not an oracle. It gates the refusal, and it says nothing about what the
code uses, so a release declaring an older minimum can still fail on a feature stabilised later.
The only reliable test is compiling.

## A second version beside the first

Some software cannot move to the version the tree ships, and gets an older one installed beside it.
A port that installs such a second version beside the tree's main one is called a slot in this
chapter: `llvm21`, `clang21`, `lld21`, `lua54` and `openssl3` are slots. (It is unrelated to the
A/B root slots of an installed disk.) Neither copy may write a path the other writes, or `kpkg`
reports a conflict and one package shadows the other. There are three ways to keep them apart.

One term comes up throughout: a soname is the name a program records for a shared library it
needs, such as `libssl.so.3`, and the loader finds the library by that name when the program
starts.

### Versioned names

`lua54` renames every path it installs: the interpreter is `lua5.4`, the headers are in
`include/lua5.4`, the library is `liblua5.4` and the pkg-config file is `lua5.4.pc`. This works
when the upstream build lets every name be chosen.

### The runtime only

`openssl3` installs `libssl.so.3` and `libcrypto.so.3` and nothing else: no headers, no
`libssl.so` link, no pkg-config file, no `openssl` program and no manual pages. Ports build
against `openssl`, which is 4.x and whose sonames end in `.4`. The slot exists for code that
cannot:

- A binary built elsewhere against OpenSSL 3 (an AppImage, a vendor tool, a `.so` a program
  loads), which the loader otherwise refuses for want of `libssl.so.3`.
- `qt5-qtbase`, whose QtNetwork does not compile against OpenSSL 4's const-corrected accessors.
  That port generates the OpenSSL 3.5 headers itself, from the same release and with the slot's
  own configuration, and links `libssl.so.3` and `libcrypto.so.3` by path.

Nothing else a Qt 5 process loads may bring OpenSSL 4 into it. musl's loader has one symbol
namespace, so with both `libcrypto` sonames loaded each resolves the other's calls. Two rules
follow for every Qt 5 port:

- A Qt 5 port that links OpenSSL itself builds against the slot the same way, with the release
  pinned in its own `_openssl` helper beside `qt5-qtbase`'s. `qca-qt5`'s `ossl` provider and
  `mumble` pass the generated headers and the two `.so.3` paths to CMake as
  `OPENSSL_INCLUDE_DIR`, `OPENSSL_SSL_LIBRARY` and `OPENSSL_CRYPTO_LIBRARY`, and fail their builds
  if what they install NEEDs anything else. `mumble` also hides OpenSSL 4's CMake package with
  `CMAKE_IGNORE_PATH`, which its search would otherwise prefer.
- A library that links OpenSSL 4 stays out of a Qt 5 port's `depends` the same way: `quassel`
  builds without LDAP, because `libldap` links OpenSSL 4.

The slot follows the 3.5 long-term line (`series = 3.5`), so a binary that needs a symbol added in
3.6 still fails to load. It is built `no-module`, so the legacy provider is inside
`libcrypto.so.3` and the slot never loads OpenSSL 4's `ossl-modules/legacy.so`. It reads the same
`/etc/ssl/openssl.cnf` and certificate store as `openssl`.

### A private prefix

`llvm21`, `clang21` and `lld21` install everything under `/usr/lib/llvm21`: `bin`, `lib`,
`include` and `lib/cmake`. LLVM needs this, because its sonames already carry the version, but its
headers (`include/llvm`), its CMake package (`lib/cmake/llvm`) and its tools (`llvm-config`,
`clang`) do not. Nothing under the prefix is on `PATH` or on the linker's search path, so every
consumer that does not ask for the slot still finds the system LLVM. The prefix is the recipe
helper `_prefix`, derived from `version` as `/usr/lib/llvm${version%%.*}`.

The slot is built the way the system LLVM is: `llvm21` and `clang21` as one shared object per
component, `lld21` as static archives, all under the prefix. The programs and shared libraries
find each other through their `$ORIGIN/../lib` run path, the list of directories a binary records
for the loader to search. zig links `libclang-cpp.so`, which clang builds in either shape.

A consumer asks for the slot with build flags and a `depends` line naming the slot ports instead
of `llvm`. `zig` passes `CMAKE_PREFIX_PATH=/usr/lib/llvm21`, which makes its `llvm-config` search
look in the prefix before `PATH`. The zig binary it produces records `/usr/lib/llvm21/lib` as its
run path, because zig adds the directory of every shared library it links to the run path when it
builds for the host.

### Where the LLVM ports take their sources

The LLVM ports take their sources in two ways.

**The current series.** From LLVM 22 on, upstream publishes only the whole
`llvm-project-<version>.src.tar.xz`. Each port of the current series (`llvm`, `clang`, `lld`,
`lldb`, `libclc`, `libunwind`, `openmp`, `compiler-rt`) carries that one tarball and configures
its own directory with `cmake -S <dir>`. Some of them differ in a detail:

- The runtimes (`libunwind`, `openmp`, `compiler-rt`) configure `runtimes` and name themselves in
  `LLVM_ENABLE_RUNTIMES`, which is the build upstream supports for them: `openmp`'s own directory
  refuses to configure on its own.
- `compiler-rt` installs into clang's resource directory, `/usr/lib/clang/<major>`, where the
  driver looks for `libclang_rt.*`.
- `openmp` installs `libomp` without its `libgomp.so` alias, which is gcc's.
- `llvm` installs its test utilities (`FileCheck`, `not`, `count`, `split-file`, `yaml-bench` and
  the rest of `LLVM_INSTALL_UTILS`) in `/usr/lib/llvm/utils`, not `/usr/bin`, where generic names
  such as `not` and `count` could collide with another port's. They stay installed because LLVM's
  CMake package exports them, and `find_package(LLVM)` fails when an exported file is missing. A
  consumer that runs one names its path: `rust` passes
  `llvm-filecheck = "/usr/lib/llvm/utils/FileCheck"`, because its bootstrap refuses to start when
  an external LLVM has no `FileCheck`.

**The 21 slot.** The 21 slot uses the per-component tarballs that upstream published for 21.x.
`lld21` carries `libunwind-<version>.src.tar.xz` as a third source and names its `include`
directory in the C++ flags, because the Mach-O linker includes `mach-o/compact_unwind_encoding.h`
and the header must come from the same release as the linker. The linker's own include path is
`$LLVM_MAIN_SRC_DIR/../libunwind/include`, which does not resolve in a standalone build: there is
no LLVM source tree beside it, and a path through a missing directory fails even when its target
exists. The `libunwind` port installs that header only under its private prefix, which is not on a
default include path, and it is the current series, not 21.

**LLVM's libunwind.** LLVM's `libunwind` is the one current-series port under a private prefix,
`/usr/lib/llvm-libunwind`. `/usr/include/libunwind.h`, `libunwind.so` and the `libunwind*.pc`
files belong to `libunwind-nongnu`, the library that unwinds another process through
`libunwind-ptrace` and that `htop`, GStreamer, `libcamera` and `samba` link. Both own the same
file names, so the LLVM one stays out of every default search path, and no port depends on it.

## A second build of the same source

A port builds once. That is a problem when the full build of a package needs something that itself
depends on the package. Such a package is split into two ports. The first builds without the
feature. The second builds the same source again, once the missing piece is installed, and packages
only the files the feature adds. The first case below shows the rules the second port keeps.

**glib and its introspection data.** Introspection data describes a library's functions in a form
that other programming languages can read. It comes as GIR files, which are XML, and typelib
files, their compiled form. `glib` builds with introspection off, because `gobject-introspection`
depends on `glib`. `glib-introspection` builds the same glib tarball again with
`-D introspection=enabled`, against the installed `glib` and `gobject-introspection`. It packages
only the GIR and typelib files that build writes: `GLib-2.0`, `GLibUnix-2.0`, `GObject-2.0`,
`GModule-2.0`, `Gio-2.0`, `GioUnix-2.0` and `GIRepository-3.0`, under `/usr/share/gir-1.0` and
`/usr/lib/girepository-1.0`. The recipe installs the build into a staging directory inside the
source tree and copies only those two sets into `$PKG`. Packaging anything else would give two
packages the same path.

The second port keeps four rules:

- **It carries the first port's tarball under the first port's file name**, through
  `glib-$version.tar.xz::<url>`, with the same checksum. The source archive then holds one asset
  and the cache one file for both paths.
- **Its `version` equals the first port's.** The typelib describes the library installed beside
  it, so the two have to come from one release.
- **Both recipes carry `group = glib`**, so the version checker offers the two only as one bump.
  A forge is a code-hosting site such as GitHub or GitLab. `download.gnome.org` is no forge, and
  without the key each would be offered alone.
- **Its meson options are the first port's**, except the one being turned on.

A port that builds introspection data from a glib library names both `gobject-introspection` and
`glib-introspection` in `depends`. `g-ir-scanner` comes from the first, and every GIR it writes
includes `GLib-2.0`, `GObject-2.0` or `Gio-2.0` from the second. `libqrtr-glib`, `libmbim`,
`libqmi`, `modemmanager` and `poppler` do.

**python3 and Tk.** `python3` is split the same way for Tk. It is built before `tk`, so `_tkinter`
is off and the Tk-only standard library is removed from its package. `python3-tkinter` configures
the same tarball again once `tk` is installed and builds only `_tkinter` and the `idle` launcher.
It packages them with the Tk-only standard library: `tkinter`, `turtle`, `turtledemo` and
`idlelib`. It carries `python3-$version.tar.xz` with `python3`'s checksum. Its `version` must equal
`python3`'s because the module is compiled for that interpreter's ABI, the binary interface
compiled code has to agree on. Both recipes carry `group = python3`.

**util-linux and PAM.** `util-linux` is split the same way for PAM, the library a program calls
to check who is logging in. It is a `30_foundation` port,
built before `pam` exists, and its `login` needs PAM's headers. `util-linux-login` configures the
same tarball again in `41_system`, once `pam` is installed, with
`--disable-all-programs --enable-login`. It packages only `login`, its manual page and the
`/etc/pam.d/login` stack. It carries `util-linux-$version.tar.xz` with `util-linux`'s checksum, and
both recipes carry `group = util-linux`.

This port is also the example of `replaces`. `shadow` installs no `login`, and the recipe names
`shadow` in `replaces` and `depends`. On a tree whose installed `shadow` package still holds
`/usr/bin/login`, the path then moves to the new package instead of the install being refused.

**tlp and its power-profiles daemon.** `tlp` is split the same way. `tlp` is shell over `/sys` and
stays in `41_system`. `tlp-pd` is the daemon that answers `org.freedesktop.UPower.PowerProfiles`
for PowerDevil. It is Python on GLib's bindings and needs `python3-gobject`, which `42_graphics`
builds. `tlp-pd` builds `tlp`'s tarball under `tlp`'s file name and checksum with `tlp`'s own
`make` variables, and installs only the `install-pd` and `install-man-pd` targets. Both recipes
carry `group = tlp`.

**The bare-metal C++ runtimes.** A bare-metal compiler builds code for a chip that runs no
operating system. Two terms recur here: a sysroot is the directory a cross compiler searches for
the target's headers and libraries, and a multilib is one build of a library for one variant of
the target processor. These runtimes are split the same way, in three steps:

1. `gcc-arm-none-eabi` is built with no C library and installs only the compiler and `libgcc`.
2. `picolibc-arm-none-eabi` is compiled with that compiler.
3. `libstdcxx-arm-none-eabi` configures the same gcc tarball again with the compiler's prefix,
   sysroot and `rmprofile` multilib set, plus `--with-picolibc`.

The third port installs only what `make install` in its `libstdc++-v3` directory writes:
`libstdc++.a`, `libsupc++.a` and `libstdc++exp.a` for every multilib, and the headers under
`/usr/arm-none-eabi/include/c++`. Two things are left out of the package. The top-level
`install-target-libstdc++-v3` would install `libgcc` again, and the pretty-printers under
`/usr/share/gcc-<version>` are the host `gcc`'s path. The port carries
`gcc-arm-none-eabi-$version.tar.xz` with that port's checksum, and both recipes carry
`group = gcc-arm-none-eabi`. `picotool` depends on it: the RP2350 stubs it embeds are pico-sdk
projects, and the SDK compiles C++ into every one linked against `pico_stdlib`.

`libstdcxx-riscv64-unknown-elf` is the same build for `gcc-riscv64-unknown-elf`, with that
compiler's sysroot and its default multilib set (`rv64gc`/`lp64d` and the `rv32` variants), the
tarball `gcc-riscv64-unknown-elf-$version.tar.xz` and `group = gcc-riscv64-unknown-elf`.

Every libstdc++ built against picolibc applies `picolibc-long-double-math.patch`. libstdc++'s
picolibc branch of `configure` defines the `float` maths functions picolibc has and none of the
`long double` ones, which picolibc also has. Without the `HAVE_*L` definitions `<cmath>` declares
no `std::acosl`, the C++23 `std` module compiles empty, and `libstdc++.modules.json` still
advertises it. make reports that failure as `stamp-modules-bits] Error 1 (ignored)` and carries on,
so the recipe fails its own build when that line appears in the output.

**A graphical front end.** A front end whose toolkit is built in a later phase than its program is
split the same way. The program's port stays in `41_system`, where its dependants find it, and
builds without the front end. A second port in `44_apps` builds the same tarball once the toolkit
is installed and packages only the front end's files:

| Port | Front end | Built from | Packages |
|---|---|---|---|
| `limesuite-gui` | `LimeSuiteGUI` (wxWidgets) | `limesuite`'s tarball, configured with the library and the GUI on and everything else off, building the `LimeSuiteGUI` target alone | the program, its desktop entry and its icons; the program links the `libLimeSuite.so.23.11-1` the `limesuite` package installs, and the build fails if a copy of that library reaches the package |
| `zenmap` | Zenmap (GTK 3, PyGObject) | `nmap`'s tarball, its `zenmap/` directory installed by `pip` | the Python package, `zenmap(1)`, its desktop entry and icon; the `ndiff` script Zenmap's own project also declares is `nmap`'s and is removed |
| `qv4l2` | `qv4l2` and `qvidcap` (Qt 6) | `v4l-utils`' tarball, configured with both front ends on and the BPF decoders, the tracer and libdvbv5 off, installed into a staging directory | the two programs, their manual pages, desktop entries and icons |
| `stlink-gui` | `stlink-gui` (GTK 3) | `stlink`'s tarball, building the `stlink-gui` target alone | the program, its interface file under `/usr/share/stlink`, its desktop entry and its scalable SVG icon; the program links the `libstlink.so.1` the `stlink` package installs |

Each carries the first port's tarball under that port's file name and checksum, its `version` equals
the first port's, and both recipes carry `group = <first port>`.

The first port turns the front end off by its build flag: `limesuite`'s `ENABLE_GUI=OFF`, `nmap`'s
`--without-zenmap`, `v4l-utils`' `-Dqv4l2=disabled -Dqvidcap=disabled`. `stlink` has no such flag
and builds its GUI whenever GTK 3 is installed, so its recipe deletes the GUI's files from `$PKG`
after the install. Without that, a rebuild on a system that has GTK 3 would package files
`stlink-gui` owns.

**perf and the kernel.** Preflight has a related check for ports that build one upstream tarball
under two recipes. `perf` is `tools/perf/` inside the kernel tree and carries its own copy of
`linux`'s version and hash, and preflight fails the tree when the two disagree. Both recipes carry
`group = linux`, so the version checker offers the two only as one bump, and `perf` sits on
`linux`'s shelf, `boot`.

`linux` is also the one port that builds kernel modules from outside the kernel tree, and it
builds two. Its second
source is v4l2loopback's tarball, at the version in its `_v4l2loopback` helper, and `build.sh`
builds the module with `make M=` against the tree it has just built, so the module is signed with
the kernel's key and installed with its modules. `v4l2loopback-utils` builds `v4l2loopback-ctl`
from the same tarball, under the same file name and checksum, at that version as its own
`version`. The version checker reads only a recipe's first source, so a v4l2loopback release
reaches the tree as a bump of `v4l2loopback-utils`, and preflight fails until `linux`'s helper and
its `sha256` line name the same release.

Its third source is `wl`, Broadcom's Wi-Fi driver, whose version is the helper `_wl`. Broadcom has
made no release since 2015, so no version checker watches it. What moves is
`wl-linux-7.patch`, which follows the kernel's interfaces: when `wl` does not compile
after a kernel bump, that patch needs the next change (see [linux's note](../../../ports/core/boot/linux/kfs.md)).

## Checking a recipe change

When you change a recipe, you usually want to know what the change did to the package. `kpkg verify`
answers that. It builds a port twice and reports how the two packages differ, on a KDOS system or
in the build [chroot](../06-reference/glossary.md#chroot).

Write the changed recipe as `kpkgbuild.new` beside the current one. If the build changes too, write
`build.sh.new` as well; without it the current `build.sh` is used. Then run one of these:

```sh
kpkg verify <port>            # build with kpkgbuild and with kpkgbuild.new, compare the two
kpkg verify --repro <port>    # build the SAME recipe twice; require byte-identical results
```

Neither build happens in the ports tree. A scratch directory under `/tmp` is filled with symlinks
to everything the port carries, and only the recipe and build script being tested are real copies.
An interrupted verify leaves the tree untouched.

The comparison is over payload, meaning the contents of the files, not the file list. A file list
shows whether the same paths exist and says nothing about the same paths with different contents,
which is the difference a recipe change is most likely to make. The comparison is a per-member
fingerprint including modes and link targets, a member being one entry in the package archive, and
it prints the first differing lines.

`--repro` is the acceptance test for reproducible packaging: the same recipe, built twice, has to
give the same bytes. It is the same code path because it is the same question asked of two
archives.

## Checking for new versions

Upstream projects keep releasing, and a port stays at the version its recipe names until someone
moves it. That version is called the port's pin. The version checker reports which ports have an
upstream release newer than their pin, and can apply the bump, the move to the newer version, for
you.

The checker is `kdos-portup` (source in `src/devtools/kdos-portup`), and you run it through
`ports/update`. That script compiles the checker into `ports/.portup` the first time. It compiles
it again whenever a `.c` or `.h` file under `src/devtools/kdos-portup`, or under one of the three
libraries it links (`libkbase`, `libkpkg` and `libkbuild` under `src/libs`), is newer than the
binary. The checker needs network access, `curl` and `git`. It never commits anything, and it
runs version control on your tree only for `--revert` (see [Reverting a bump](#reverting-a-bump)).

```sh
make updates                                   # the whole tree, interactively
make updates PORTUP_ARGS="--check curl"        # one port, report only
make updates PORTUP_ARGS=--cve                 # also ask repology which pins are vulnerable
make updates PORTUP_ARGS="--jobs 1 --refresh"  # one check at a time, ignoring the cache
ports/update zlib openssl                      # the same tool, called directly
```

| Option | Does |
|---|---|
| *(none)* | Check every named port, or every port, then review each available bump interactively |
| `--check` | Report only: no prompts, nothing rewritten. Exit 1 when any update exists |
| `--json` | Print the results as JSON instead of the review |
| `--no-fetch` | When a bump is accepted, rewrite the `version =` line only; fetch nothing and leave the `sha256 =` lines alone |
| `--refresh` | Ignore the day-long result cache |
| `--cve` | After the review, ask repology's vulnerability flag about every pinned version, one request a second |
| `--jobs <n>` | Run `n` checks at once, 1 to 32. Default 8 |
| `--selftest` | Replay the recorded responses under `testing/fixtures/portup` and check the tool's own logic, offline |
| `--fixture <dir>` | Answer every request from a recorded corpus instead of the network |
| `--revdeps` | Report only, as `--check`, then list for every offered bump how many installed packages link a shared library its package provides. With `--json`, each port carries `consumers` instead |
| `--root <path>` | The root whose package database `--revdeps` reads (`<path>/var/lib/kpkg/db`); without it, `/var/lib/kpkg/db` or `$KPKG_ROOT`'s |
| `--revert` | Put the named ports back to a released recipe and hold them; see [Reverting a bump](#reverting-a-bump). Checks nothing |
| `--reason <text>` | Why `--revert` holds the port, one line, written into the holds file. Required with `--revert` |
| `--from <ref>` | The git ref `--revert` restores from. Default `v0.2` |

Repology is a public service that tracks which version of each package the distributions carry.

In the review, each offered bump (or [group](#outcomes) of bumps offered together) waits for one
letter:

- `y` accepts it;
- `n` skips it;
- `d` shows the proved URL and the recipe diff;
- `a` accepts this and every later one;
- `q` stops.

### Accepting a bump

Accepting a bump for one port does three things in order:

1. It rewrites the port's `version =` line.
2. It runs `ports/fetch <port>`, which downloads the new source.
3. It rewrites each `sha256 =` line whose file name carries the old version to the new file's
   hash. That covers the vendor bundle as well as the source.

If the fetch fails, or a new file it names is empty, the old version is put back and no `sha256 =`
line is written.

The checker then prints two notes. The first says the old tarball is still in the port directory;
delete it when nothing needs it. The second says `ports/publish <port>` is the next step, because
the recipe names a hash the source archive does not hold yet. Publishing and committing stay your
decisions.

A group bump is accepted for every member or none. Each member's `version =` line is rewritten and
each is fetched, and a failed fetch for any member puts every member back. The `sha256 =` lines of
a group bump are not rewritten, so record each member's new hashes by hand, as after `--no-fetch`.
One group bump carries at most 512 members (`GROUP_MAX` in `src/devtools/kdos-portup/main.c`). A
run in which a larger group is ready to bump stops before the review and names it, because
offering part of it would bump the set by halves.

The exit code says how the run ended:

- 0 means every named port is current, or every bump was applied.
- 1 means `--check` or `--revdeps` found at least one update.
- 2 means a fetch failed and putting the old version back failed too. That leaves a recipe that
  names a version with no archive on disk. The tool prints the port and both versions; edit the
  recipe back by hand before building.

`make updates` passes 0 and 1 and fails on 2 or anything else.

### Installed consumers of a bump

Before you accept a library bump, it helps to know how much else it will make you rebuild. A
library bump that changes a soname has to rebuild every installed package that links it, and a
bump that nothing links can be built on its own. `--revdeps` measures which is which:

```sh
ports/update --revdeps --root build/fs zlib mesa tokei
```

```
installed consumers of each offered bump (build/fs/var/lib/kpkg/db)
  zlib                     1.4 -> 1.4.1               330  libz.so.1
  mesa                     26.3.1 -> 26.3.2            17  libgbm.so.1
  tokei                    15.0.0 -> 15.1.0             0
  2446 packages installed, 0 with no needs record and in no count
```

The review lines for each port come first, as under `--check`. The table after them reads like
this:

- **The count** is of installed packages whose run-time needs record (`<db>/.needs/<name>`, see
  [Packaging](../03-architecture/packaging.md)) names a soname the port's package provides. A
  soname is resolved the way `kpkg needs --resolve` resolves it: through the loader's directories
  to the file, and the file to the package that claims it.
- **The sonames after the count** are the ones linked.
- **A port not installed in that database** reads `not installed here`, never 0.
- **A package with no needs record** is in no count. The last line says how many there are, so a
  0 beside a non-zero figure there is a floor.

A soname bump also raises `release` in every consumer whose version stays. A machine with one slot
updates from the binhost package by package, and it takes a package only when its version or its
release differs from the installed one. A consumer left at the same version and release keeps its
old build, which links a soname the update removed, and fails to start. A Qt bump, even a patch
release, raises `release` in every consumer whose version stays that binds Qt's private API (a
`Qt_6_PRIVATE_API` version reference in its ELF files): that API carries no compatibility promise
between two Qt releases and nothing checks it when the program loads.
`testing/updatecompat.sh` fails a release candidate on either.

Only shared libraries are counted. A Python module, a QML module or an interpreter another package
needs is not.

### Reverting a bump

A bump that does not build in time goes back to the recipe a release shipped, and is held there.
The hold is a line in a holds file that records the port, its version and the reason, and the next
release retries every port listed. The version check does not consult the file. Only a `series`
key in the recipe keeps the checker from offering a later release (see [Filtering](#filtering)).
One command reverts a port and writes its hold:

```sh
ports/update --revert goxel --reason "fails against ICU 79"
ports/update --revert --from <pass-1-commit> --reason "..." kdenlive
```

`--revert` works in these steps:

1. It restores the port's directory from the git ref (`v0.2` unless `--from` names another) with
   `git restore --source=<ref> --worktree`. Every file the ref holds comes back byte for byte, and
   a file the bump added and the ref lacks is removed.
2. It checks, against an index read from the ref alone, that the directory is the ref's.
3. It appends `<port> <version> <reason>` to `ports/holds-v0.3`, replacing any earlier line for
   the port. When the file is missing it is created, with its `# <port> <version> <reason>`
   header.
4. Unless `--no-fetch` is given, `ports/fetch` then fetches the restored source.

Several ports may be named at once; a port refused is named and the rest still go.

The line in `ports/holds-v0.3` holds while the recipe stays at that version.
`testing/updatecompat.sh` (`make updatecompat`, part of `make check`) fails on a hold whose recipe
names another version or that names no port, so a bump of a held port removes its line in the
same change.

Nothing is changed in three cases:

- The ref names no commit.
- The ref holds no recipe for the port. A port new since then is removed, not reverted.
- The port's directory holds a file git neither tracks nor ignores and the ref does not hold. Such
  a file would survive the restore and be hashed into the recipe.

Git's index is never written, so the reverted directory shows as a change to commit. The reverted
port is then rebuilt from that recipe against the current libraries, with `KDOS_MAKE_BINHOST=1` so
its package reaches the [binhost](../06-reference/glossary.md#binhost), the store of built
packages:

```sh
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--phases <phase>,70_image --rebuild goxel"
```

A package the ref's release built is never put back in its place, because it links the libraries
of that release. Exit status 0 means every named port was reverted and held, 1 that one was
refused.

### Steering the checker from a recipe

Most ports need nothing: the checker works from the recipe's first `source` URL and its
`homepage`. Four helper keys in the recipe correct it when its answer is wrong for a port.

| Key | Use it when |
|---|---|
| `watch` | Upstream lists its releases somewhere nothing reached from the source URL leads: a forge repository, or a page, listing, JSON index or manifest naming the release files. See [Discovery](#discovery) |
| `series` | The port stays on one line (`21` for `llvm21`, `5.4` for `lua54`), so a release past it is never offered. See [Filtering](#filtering) |
| `devseries` | Upstream marks development releases by number: `odd-minor`, `preview-minor`, or both. See [Filtering](#filtering) |
| `group` | Ports the derived grouping would not join must be bumped together: the pairs in [A second build of the same source](#a-second-build-of-the-same-source), the Qt modules, the Plasma modules whose source is not Plasma's release directory (`group = plasma`), and the other pairs built from one release (`linux`, `qca`, `qwt`, `qscintilla`, `mgba`, `supertuxkart`, `webkitgtk`, `texlive`). See [Outcomes](#outcomes) |

### Outcomes

The checker gives each port one of three outcomes:

- *newer*: upstream has a release later than the pin;
- *current*: the pin is the latest release;
- *unknown*: the checker could not tell.

*Unknown* is never folded into *current*, because that would be a confident wrong answer, the one
kind this tool must not give. Each of these is unknown, with a reason that names the newest version
upstream when one was seen:

- a listing that could not be reached, or whose tail was cut off by a cap or a failed transfer
  (archive indexes sort ascending, so the dropped entries are the newest);
- a later series directory that could not be listed;
- a tag list naming a later release under another prefix;
- a port whose candidates all failed to resolve, naming upstream's own copy of the newest when its
  site links one;
- a source URL with no version in it, a source that is no URL, and a recipe whose version is not
  written in its source URL (a bundle numbered apart from its sources);
- a pinned commit no release branch is at;
- a SourceForge feed ending at the pin, for a project whose new repository tags later or cannot be
  read, or that repology knows a later release of.

A *current* answer carries a reason too when there is more to it: a series held, or a pinned commit
at a branch tip. A *newer* one may name a GitHub tag with no release, marked low-confidence.

**Speed and the cache.** Checks run eight at a time (`--jobs`), each in its own process. A
whole-tree run takes minutes rather than an hour, and a check that dies before reporting leaves
its port unknown. Results are cached for a day in `ports/.update-cache.json`. Each entry is
stamped with the checker logic that reached it and the recipe's `version`, `series` and
`devseries`, and an entry from other logic, or written under other values of those keys, is
checked again. A changed checker therefore never serves its predecessor's answers, and a hold added
to a recipe is never offered the release it refuses. `--refresh` ignores the cache, and a
`--fixture` run neither reads nor writes it.

**Groups.** Ports are grouped so that a release family is offered as one bump. The group a port
falls in is decided in this order:

1. **A KDE release set comes first.** A port is in Plasma, the Frameworks (`kf6`, or `kf5` for
   another major) or Gear by `testing/preflight.sh`'s own rule: its release directory on
   `download.kde.org`, the `kf6` shelf or `group = plasma` / `group = gear` (see
   [KDE Frameworks, Plasma and Gear](#kde-frameworks-plasma-and-gear)). The checker therefore
   offers a set whole exactly when preflight would refuse it split.
2. **Otherwise a `group` key names the group.** The pairs in
   [A second build of the same source](#a-second-build-of-the-same-source) set the key, and so
   does a family released from a host the derivation does not read, such as the Qt modules from
   `download.qt.io`.
3. **Without a key, the grouping key is the forge organisation plus the current version**, not a
   name prefix. A name rule misses the member of a family whose repository is named differently,
   while all of them resolve to the same organisation and version.

The reasons behind each outcome are under [How the checker decides](#how-the-checker-decides).

### How the checker decides

A recipe author needs this only when the checker's answer for a port is wrong. The checker asks one
question per port, whether upstream has a release newer than the pin, and answers it in five
steps.

1. **Discover.** Ask upstream what it has released, through the first adapter below that finds
   anything. An adapter is the part of the checker that knows how to ask one kind of host.
2. **Read.** Take a version out of every name the adapter returned, through the recipe's own URL.
3. **Filter.** Drop what is not a later release of this numbering: another scheme, a pre-release, a
   development series.
4. **Compare**, walking from the highest candidate down.
5. **Prove.** Render the candidate through the real recipe parser and request the result. The
   recipe is copied to a temporary directory, the version substituted, and the metadata expanded by
   the same parser the build uses. A chain of helpers therefore expands exactly as it would in a
   build, and no probe ever touches the real tree. A not-found drops that candidate and tries the
   next-highest.

Correctness comes from the last request, not from discovery. A listing can name a version whose
archive lives somewhere the recipe's template does not expect. The tool then moves to the next
candidate rather than report a version whose archive has not answered a request.

The four sub-sections below take the steps in order; comparing needs none of its own.

#### Discovery

Discovery finds out what upstream has released. The URL a recipe's first `source` names decides
which adapters apply. Any `filename::` prefix is removed first, because that half is where the
archive lands, not where it comes from. The adapters are tried in this order:

| Adapter | Applies to | Asks |
|---|---|---|
| Watch | A recipe with a `watch` key | That forge repository's tags, or that page read through the file name, one hop further as the homepage is |
| Registry | `files.pythonhosted.org`, `static.crates.io`, a CPAN `authors/id/` path | PyPI's JSON (withdrawn and empty releases skipped), the crates.io API (yanked versions skipped), MetaCPAN's latest release |
| Forge | GitHub (and `raw.githubusercontent.com`), Codeberg, sr.ht, Bitbucket, GitLab on any host whose URL carries `/-/`, a cgit `/snapshot/` URL | `git ls-remote --tags`. When git cannot answer: GitHub's tag and release feeds, Codeberg's and sr.ht's feeds, GitLab's tags API, cgit's tag page. When nothing answers and the URL names a commit, the branch heads (below) |
| SourceForge | `downloads.sourceforge.net`, `sourceforge.net/projects/…/files/`, a project web host | The project's file feed, narrowed to the path above the first directory named for the version |
| Directory | Anything else | The listing of the archive's directory (or, when a directory in the path is named for the version, of its parent; see below) and the download page one hop from either |
| Homepage | A recipe with a `homepage`, whose source is on no forge or registry and names its version in the file name | The homepage's forge's tags, or the page's links read through the file name, and one hop further |
| Repology | Every port, last | The package-tracking service, rate-limited to one request a second across the whole run and marked low-confidence; it is never upstream itself |

The rest of this sub-section explains the choices behind those adapters, one kind of source at a
time.

**Why tags come from git.** A tag is the name a project gives one commit, usually a release. Tags
come from git rather than a forge's feed because git names every tag, unauthenticated and
unmetered. A feed carries the newest ten, which a project that tags each of its crates, or
maintains two majors at once, fills with the wrong ones. git runs with these restrictions:

- without the user's own configuration and over https only, so a `url.*.insteadOf` rewrite to ssh
  cannot ask for a key from every worker at once;
- with terminal prompts off, so a repository that has moved or gone private answers "no" instead
  of asking for credentials.

**Tags that are mistakes.** Git also names the commit behind every tag. A tag on the commit of a
lower release, with a release of other code between the two, is a mistake rather than a release
and is dropped. thermald's `v2.15.10` sits on `v2.5.10`'s commit, and offering it would downgrade
2.5.13 under a higher number. Two look-alikes stay:

- a tag on the commit of the release just before it (sby tags every yosys version, changed or
  not);
- a release sharing its commit with a series tag that follows it (corrosion's `v0.6` on
  `v0.6.1`).

**GitHub tags without a release.** A GitHub project that publishes a release for some of its tags
and not for others leaves the tags past its newest release in doubt. They may be engineering drops:
intel/media-driver tags `26.2.1` to `26.2.4` and publishes `26.2.4`, and its `26.3.x` tags are the
next quarter's. Or they may be releases whose release object is late: bindgen's `0.73.x` were on
crates.io before GitHub had a release for them. Nothing in the tags tells the two apart, so they
stay candidates.

When a tag later than the pin exists, the releases API is asked. If a tag of the pin's numbering
between its oldest and newest release has none, and the pin is no later than the newest, the
answer is marked low-confidence and names the newest tag without a release. The API allows sixty
unauthenticated requests an hour and is asked only for a port that already has a later tag. When
it refuses, the tags stand unmarked, so the verdict is the same either way.

**A change of tag prefix.** When the recipe's tag prefix names nothing later than the pin, the same
list is read again with a `v` or no prefix. What is found there is read in one of two ways:

- A family that starts after the recipe's own ends is a change of scheme (sby's tags include both
  `yosys-0.47` and `v0.48`). Its newest release makes the answer unknown, naming it, since the
  recipe's template cannot fetch it and *current* would be wrong.
- A family whose numbers run alongside the recipe's is another project in the same repository
  (golang/tools' `v0.50.0` beside `gopls/v0.23.0`) and says nothing.

**Directory listings.** A listing is not always where the archive is. The directory adapter reads
it through the rules below, each of them general to a kind of host rather than to a port:

- **A stand-in page is followed.** A meta refresh (`curl.se/ca/` sends a browser to
  `/docs/caextract.html`), or an iframe that is the whole of a page with no versioned link of its
  own (`nethack.org/download/`), is replaced by the page it names.
- **An S3 bucket is listed at its root.** `s3.amazonaws.com/<bucket>/<prefix>/` answers 403, and
  the bucket's `?prefix=<prefix>/` lists the keys. A listing S3 marks as cut leaves the answer
  unknown.
- **A page that names none of the port's files leads one hop further.** Links on the same host
  whose last segment names a download (`download.html`, `downloads.html`, `download.php`,
  `download/`, `TestDisk_Download`), releases (`releases.html`), or the current or latest release
  (`mpfr-current/`) are read the same way, those below the page's own directory first, three at
  most. A directory that cannot be read at all (403, 404) is replaced by its parent, which is
  usually the project's page, as netfilter's `files/` sits beside `downloads.html`.

Only a name matched through the recipe's file name counts on any of these pages, because a version
number in running text is not evidence of a release file.

**SourceForge.** SourceForge's mirrors keep every file a project uploaded after the project
leaves, so a file feed whose newest file is the pin is not proof of *current*. libjpeg-turbo
releases on its own site, while its SourceForge feed ends at `3.0.1`. When the feed ends at the
pin, the project's own SourceForge record is asked, and the answer depends on what it says:

- **A `moved` status** sends the check to the repository it names. Tags there that name the pin
  and nothing later mean the project still uploads its releases to SourceForge (procps-ng, psmisc)
  and the answer is *current*. Anything else (a later tag, no tag of the pin, a repository git
  cannot list) makes it unknown, naming where it went. The tags are read through `v`, no prefix and
  the file's own, and failing those as a word followed by nothing but numbers and separators
  (smartmontools' `RELEASE_7_5`).
- **Without a move** repology is asked. A version it calls upstream's newest that is later than the
  pin, of the pin's line and no pre-release, makes the answer unknown too. A project repology
  cannot answer for stays current.

**A pinned commit.** A source that names a commit, in a repository that tags no release, has one
question left: whether the commit is still the tip of the default branch or of a branch named for
releases (`master`, `main`, `stable`, `trunk`, `release…`). At the tip, the port is current, and
says so; anywhere else it is unknown. A version from any other adapter cannot be rendered into such
a URL, so none is asked.

**The `watch` key.** `watch` is for the host no general rule reaches:

- a release index served as JSON to a script
  (`downloads.unidata.ucar.edu/<project>/release_info.json`);
- a channel manifest (`static.rust-lang.org/dist/channel-rust-stable.toml`);
- a browsable mirror of a host that serves no index (`build.openvpn.net/downloads/releases/`);
- a forge's release API where the tags hold more than releases;
- a forge repository nothing on the project's site links.

It is tried first and still read through the recipe's own file name. `chromium` watches the GitHub
API's `releases/latest` for its tarball repository. That repository tags every channel (dev, beta,
extended, LTS) and marks all but stable as pre-releases. `releases/latest` names only the newest
release that is not a pre-release, so the checker offers only the stable channel. Six ports set the
key: `chromium`, `fontconfig`, `netcdf-c`, `openvpn`, `rust` and `udunits`.

**A version in the directory name.** A version written into a directory (`gnu/gcc/gcc-15.2.0/`,
`ftp/python/3.14.2/`, `sources/pango/1.57/`, `dist/v8/`, `kernel/v7.x/`) means the archive's own
directory never holds a newer release. The checker lists the parent of the outermost such directory
and reads its siblings through that directory's own name, keeping those at or after the current
one.

- **Siblings named for a whole version** (`gcc-16.2.0/`): the three newest are read, so a `3.15.0/`
  holding only `3.15.0a1` is not taken for a 3.15.0 release. A newer one past those three stays a
  candidate unread, for the proof step to settle, and so does one whose files the recipe's archive
  name cannot read (no version in it, only its directory's), since nothing in it can be judged a
  pre-release.
- **Siblings named for a series** (`1.58/`, `v9/`): the three newest are read, and the current
  series as well, since only a series' files say which releases it holds. A later series that could
  not be listed leaves the answer unknown, never current.

A sibling is a link below the listed directory, resolved against the page it was read from. Three
consequences follow:

- A link in the page's chrome, the menus and footers around its content, is no later series (a
  footer's `linkedin.com/company/29561/`).
- A page whose versioned links all lead elsewhere is not a listing, and its text is not read for
  siblings either; launchpad's series page names "Ubuntu RTM 14.09".
- A walk whose parent names no sibling at all, not even the current one, reads that page's
  download links instead (`mpfr.org` links only `mpfr-current/`).

A walk makes at most eight requests.

#### Reading a version

Reading takes a version number out of each name discovery returned. The recipe's URL says where its
version sits: `gcc-15.2.0.tar.xz` is `gcc-` then the version then an archive suffix, and a tag
`llvmorg-21.1.8` is `llvmorg-` then the version. A name is read only when it has the same text on
either side, any archive suffix standing in for the recipe's. A directory holding every X library,
every suckless tool or every GNU pretest then yields this port's versions and nobody else's.

Upstreams spell versions in several ways, and each reads back in the recipe's form:

- The version may be spelled with `_` or `-` for its dots (`boost_1_89_0`, `R_2_7_3`), with a mix
  of them (`ImageMagick-7.1.2-33` for `7.1.2.33`) or with none at all (`gs10071`, `unzip60`), and
  reads back dotted.
- A pin of digits alone may be written in groups (`2026-08-13` for `20260813`) and reads back with
  the separators dropped, at the same group widths only.

Only a URL with no version in it at all falls back to extracting every version-shaped run and
keeping those shaped like the pin.

#### Filtering

Filtering drops every version that is not a later release of the pin's own numbering. Five tests
apply:

- **Class.** A class is one way of numbering releases, and a candidate of another class than the
  pin's is dropped.
  - Dotted numbers of any length are one numbering (binutils 2.45.1 and 2.47 are one numbering),
    with a pre- or post-release marker (`1.4rc5`, `10.2p1`, `1.5.8.pl02`) or a trailing commit id
    set aside.
  - A leading year and a zero-padded part the pin does not pad (`600.0132` beside `26.2.4`) are
    each another.
  - So is any word that is not a pre- or post-release marker, a lone letter straight after a digit
    (`3.6a`, `1.1.1w`), or a word the pin itself carries (`1.9.0.jumbo1`). A platform build
    (`3.8.13-w64`), a patch beside a release (`1.8.1.3.patch`), a variant (`5.1.22_dict`) and an
    archive's own suffix (`56.7z`) are files, not releases.
  - Repology's strings are distributions' spellings and must match the pin's exact shape.
- **Pre-release.** A version carrying one of these words is a pre-release: `rc`, `alpha`, `beta`,
  `pre`, `preview`, `dev`, `snapshot`, `wip`, `test`, `nightly`, `unstable`, `trunk`, `cr`; and
  PEP 440's `a1`/`b2`, though never inside a trailing commit id (passt's `2025_02_17.a1e48a0`). A
  port that pins a pre-release follows that line.
- **Pretest.** A pretest is a trial release published before the real one. It shows as 90–99 in
  the third place or later (`1.25.91`, `4.4.0.90`, `26.0.99.902`) where the pin has
  less there. The exception is when the listing or the pin has 80–89 in that place with the same
  leading numbers: a counter walks up through the eighties (`1.0.89`, then `1.0.92`), a pretest
  jumps there. 100 and up is always a counter. A registry's answer is exempt, since the registry
  marks its own pre-releases.
- **Development series.** Declared by the recipe's `devseries` key, space-separated:
  - `odd-minor`: an odd second number is a development series, as in GLib and Perl;
  - `preview-minor`: a second number of 90 or more previews the next major (Pango 1.90 is
    Pango 2).

  `gstreamer.freedesktop.org` is `odd-minor` without asking. `download.gnome.org` is not: libxml2
  2.15 and librsvg 2.63 are stable there, so its odd-minor projects carry the key. 29 ports set it.
- **Series.** A port that stays on one line declares it with the `series` key. The value is a
  version prefix, matched on whole components, so `21` holds `21.1.8` and not `210.1`, and `5.4`
  holds `5.4.9` and not `5.5.0`. A release past it is never a candidate, and a directory walk skips
  a sibling that holds none of the line. The newest such release is remembered: a port with nothing
  newer in its line is *current*, and the answer names what is past it, as in
  `held to series 21; newest upstream 23.1.6`. The ports that carry the key include:
  - the slots (`llvm21`, `clang21`, `lld21`, `lua54`, `openssl3`);
  - ports held to an upstream major line (`docbook-xml` and `opencv` on 4, `opencascade` on 7,
    `openldap` on 2.6, `pngquant` and `zxing-cpp` on 2);
  - `qt6-qtwebengine` on 6.140, the Qt WebEngine line made for the Qt set's minor release, and
    `python3-pyqt6-webengine` with it;
  - a hold a consumer forces: `python3-pydantic-core`, at the one version the pydantic vendored in
    `ocrmypdf` names; `openvdb` on 13.0, the line Blender pins; `uranium` on 5.13, the line `cura`
    stays on; `wine-mono` at the one version Wine's `MONO_VERSION` names, so it moves only with
    Wine;
  - a tag numbered past the releases (`ardopcf` on 1: its `2.0.3.2.1` tag is older than them).

#### Proving

Proving is the last step: the checker asks upstream for the candidate's archive at the URL the
recipe would use, and only an answer counts. These rules govern the requests:

- A rendered URL identical to the recipe's own proves nothing (the version is not in it) and is
  never requested.
- A host that answers HEAD 403, 405 or 501 is asked again with a one-byte ranged GET, since
  refusing a method is not the same as having no such file.
- Three misses in a row within a major newer than the pin's skips the rest of that major. A
  template that cannot fetch its three newest releases cannot fetch any of them
  (`SDL2-<v>.tar.gz` under SDL 3's tags).
- At most twenty candidates are requested per port.
- A proved candidate that is not the newest upstream names comes with the newest in its line, so
  the review shows what the template cannot fetch. A series directory written `${version%.*}`, for
  example, turns `0.21.8.2` into a `0.21.8/` upstream never made.

When every candidate misses, the newest one's file (the name the template gives that version) is
looked for on upstream's own site: the recipe's homepage, and the download pages one hop from it
that the directory adapter would follow. A link to exactly that file, answering a request of its
own, leaves the answer unknown, since the template still cannot fetch it. The answer does carry the
file's URL and names its host. chafa tags on GitHub and uploads to its own site, so a GitHub
template reads `newest 1.18.3 is at hpjansson.org, not at the recipe's URL`, and the recipe's
`source` is what changes. A page that merely mentions the file proves nothing; only the request
does.

Requests that fail for a passing reason are tried again:

- An HTTP request is tried three times, pausing two and then five seconds, when the answer is one
  a busy host gives and a missing file does not: no response at all, 429, or 5xx.
- A 200 whose body stopped part-way counts as no response, since a cut listing is missing its
  newest entries, and so does a redirect whose next hop never answered.
- A git tag listing has no status to read and is tried once more, after two seconds, on any
  failure.
- Repology's retries wait for their turn under its one-a-second limit like any other request, and
  a 429 from it waits ten seconds first.

## Publishing sources

Upstream archives are not committed to git. Git carries the recipe, and the archive the recipe
names is kept in the KDOS source archive, where every other checkout's `make fetch` looks for it
first (see [Where sources come from](developing.md#where-sources-come-from)). Publishing is the
step that puts a new source there. This section explains when you need it, what `ports/publish`
does, and what the pre-push hook checks before a push leaves your machine.

The archive is a set of release assets, files attached to a release on GitHub, in the
`kunaldawn/kdos` repository. It is laid out like this:

- Numbered pre-releases, the volumes `sources-1`, `sources-2` and on, hold the files of the
  shelves `ports/shelves` maps to each, as `<shelf>--<file>`.
- The committed file `ports/sources.idx` says which volume and which asset hold each hash.

A new or bumped source therefore has to reach the archive before the commit naming it is pushed,
or the commit builds on the machine that wrote it and nowhere else. The same holds for the index
line saying where it went, which is why `ports/sources.idx` is committed with the recipe. Patches,
configuration files and anything else git tracks are not archived, even when a recipe hashes them.

The `sha256 =` line is a source's identity, and its URL and its asset name are only addresses.
With a hash, the local cache, the archive and upstream are interchangeable, and the nearest is
used. `ports/fetch` keeps no copy that fails its hash, and `ports/publish` uploads none.
Immediately after a version bump, before the new hash is recorded, upstream is the only possible
source. The archive cannot hold a file that has never been hashed here, and another copy of a file
with no recorded hash cannot be verified.

Uploading needs a token, a secret string GitHub accepts in place of a password, with write access
to `kunaldawn/kdos`, so publishing is a maintainer's step. If you are contributing without that
access, say in your pull request which ports carry new or changed sources.
`ports/publish --check <port>` shows which of their hashes the archive lacks.

A file git tracks is never archived and never fetched. `ports/fetch` skips every path in the git
index, the list of files git tracks. A source tarball that is still in the index (as a Git LFS
pointer, for instance) is therefore neither downloaded nor checked by `ports/fetch` or
`make fetch-check`. Git LFS is a git extension that keeps a large file outside the repository and
commits a small pointer file in its place. `ports/publish` and the pre-push hook do treat an LFS
pointer as not carried and publish or check the real file. Preflight fails every recipe-hashed
archive git tracks; take such a file out of the index with `git rm --cached <file>` so the fetch
path handles it.

A version bump, end to end:

```sh
ports/update <port>                 # accept the bump: version and sha256 lines are rewritten, the source fetched
make build BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"   # the phase whose list names it
ports/publish <port>                # upload what the archive lacks and write its lines into ports/sources.idx
                                    # (maintainer token; else --check and say so in the PR)
make book-data                      # the book's recipe stamp and package data; make book-stamp without a built tree
git commit ports/core/<shelf>/<port> ports/sources.idx docs/kfs/data   # the archive itself is gitignored
git push                            # the pre-push hook checks the layout, patches, books and archive
```

The `make book-data` step is there because the recipe edit makes *KDOS from Scratch*'s recipe stamp
stale. The stamp is a committed file that goes stale whenever a recipe changes. `kfscheck.py` and
the pre-push hook refuse the push until `make book-data` or `make book-stamp` has rewritten it (see
[kfscheck.py](testing.md#kfscheckpy)).

After `ports/update --no-fetch`, or after a group bump, the `sha256 =` lines still name the old
files, and you record the new hashes yourself:

1. Run `ports/fetch <port>` to bring the new files down from upstream. It warns that each has no
   hash.
2. Replace the old lines with the new hashes from `sha256sum`, the command that prints a file's
   SHA-256 checksum.

Until you do, `kpkg` refuses the unhashed archive and `ports/publish` has nothing to publish.

### `ports/publish`

```text
ports/publish [--dry-run | --check] [--history] [--all | port…]
ports/publish --plan [--dry-run]
ports/publish --describe [--dry-run]
ports/publish --rehome [--dry-run] [port…]
ports/publish --retire [--dry-run]
ports/publish --orphans [--prune=yes-delete]
ports/publish --freeze <kdos-tag> [--dry-run | --check]
ports/publish --release <kdos-tag> [--iso <path>] [--key <path> | --unsigned] [--binhost <dir> | --no-binhost]
              [--image <dir> | --no-image] [--sdk <path>] [--publish] [--dry-run]
ports/publish --withdraw <kdos-tag> [--dry-run]
```

`ports/publish` uploads every file a `sha256 =` line names that git does not carry and the archive
does not hold yet. That is the first line of the synopsis above. Each other line is a mode of its
own, and one run takes one mode. The flag table below describes them, except `--withdraw`, which
deletes a system release and is covered in
[Withdrawing a release](developing.md#withdrawing-a-release).

**Which recipes it reads.** That depends on what you give it:

- **Named ports**: those ports' recipes. A port is named by its bare name, on whatever shelf it
  sits. A named port that does not exist fails the run, with `--check` as without it.
- **`--all`**: every recipe under `ports/core`.
- **Neither**: every hash a recipe under `ports/core` names that the upstream's recipes do not, or
  that `ports/sources.idx` does not. The upstream here is the branch's `@{upstream}`, the remote
  branch yours follows, or every `refs/remotes/*` tip when it has none. Without a remote every hash
  is wanted.

A hash the upstream already names was let through by its pre-push hook only once archived. A plain
run therefore checks only the handful a change adds, in seconds. `--all` is the full sweep, about
two and a half minutes over some 2,900 files.

**Where the bytes come from.** A path git tracks as a Git LFS pointer is not carried: the pointer
names the file and is not the file. The bytes come from the port directory, the cache, or the local
LFS store. They are hashed again immediately before each upload, because an asset whose bytes are
not the hash its index line names would poison every checkout that asks for it.

**What counts as present.** A file is present when `ports/sources.idx` names its hash and an
anonymous `HEAD` on the asset's download URL (on every part's, for a file in parts) answers 200. A
`HEAD` is an HTTP request that asks whether a file is there without downloading it. It costs no API
quota, and `KDOS_PUBLISH_JOBS` (16) of them run at once, since each spends most of a second waiting
on GitHub's redirect. A hash the index does not name is missing without asking. A rerun therefore
uploads only what is still missing, and an interrupted run is resumed by running it again.

Only a 404 counts as missing. A 5xx or a dropped connection is asked again after 10, 30 and 60
seconds, since GitHub's download host fails a few of thousands of requests. One that persists, or
any other status, stops the run with `archive unreachable` and the URL, because an outage proves
nothing about what the archive holds.

**One writer at a time.** One run writes the index at a time. A run that is about to change
`ports/sources.idx` takes a lock on `ports/sources.idx.lock` for the rest of the run, and a second
writer stops at once with `another ports/publish is writing ports/sources.idx`. Each rewrite of the
index is checked to hold exactly the lines it should, every other hash's plus the one written,
before it replaces the file. One that does not stops the run and leaves the index as it was.

**Which volume.** Recipes are read shelf by shelf and port by port, both in C-locale order, which
sorts by byte value. The placing follows these rules:

- A hash belongs to the shelf of the first port that names it. It goes into that shelf's volume,
  the number the second field of its `ports/shelves` line gives, and takes its label
  `<port>/<file>` from that port.
- A file only old history names (`--history`) is shelved as `attic` and goes into the highest
  volume.
- A missing volume is created as a pre-release with `make_latest` off, titled
  `Sources N: <first shelf> … <last shelf>` after the shelves mapped to it. A volume found to be a
  full release is changed into a pre-release, so the repository's latest release is always a KDOS
  system release.
- A release holds at most 1,000 assets, parts counted one by one. A file its volume has no room
  for goes to the lowest-numbered volume with room, or else opens the next volume, and the run
  prints a `spilled` line. The index records the volume it went to, so `make fetch` finds it
  there, and `--rehome` moves it home once its own volume has room.
- A file the index names in a volume but GitHub lacks goes back to the volume and the asset name
  its line records.

**Which name.** A file is stored as `<shelf>--<file>`, as GitHub will store it: every character
outside `[A-Za-z0-9._-]` becomes `.` and a run of dots one. So `libsigc++2-2.12.1.tar.xz` on the
`gtk` shelf is stored as `gtk--libsigc.2-2.12.1.tar.xz`. That name can already be taken in the
volume, by another hash's index line (compared ignoring case) or by an asset of other bytes. Then
the next of `<shelf>--<port>--<file>` and
`<shelf>--<port>--<first 12 hex digits of the hash>--<file>` is tried.

The upload carries the label `<port>/<file>`, which the release page shows in place of the stored
name. The index records the name GitHub returned, and prints a note when it differs from the name
asked for. A run that stops after such an upload and before its index line finds it again by
digest and label, since the name asked for is not in the release, and adopts it.

**Files in parts.** A file larger than 1900 MiB (`KDOS_PART_SIZE`) is cut into parts of that size
under `ports/.srccache/.parts/<hash>/`, never under `/tmp`, and each part is uploaded as
`<asset>.part01` … `<asset>.partNN`. Its index line, carrying every part's hash, is written only
after every part is stored with a verified digest, and the staging directory is removed when the
run ends. A run that stops midway leaves the parts it stored. The next run finds them in the
release listing with the right digests and adopts them without sending them again.

**The index.** An upload is accepted only when GitHub reports its digest as the expected hash. Its
line is `<hash> <tag> <asset> <port>/<file>`, with `parts=<N>:<h1>,…,<hN>` after it for a file in
parts. The line replaces any line for that hash at once and the file is sorted. The result is
checked against every rule preflight holds the index to before it replaces the index, and a run
that dies keeps every line it earned. `ports/publish` refuses to write an index that is not
format 2, or one that already breaks those rules. **Commit `ports/sources.idx`**: `make fetch` and
the pre-push hook read it from the tree, and a file no committed line names cannot be found.

**Release notes.** Every release a run touches has its notes rewritten from the index, and a
volume its title. The notes hold one section per shelf, headed by the shelf's name and its
description from `ports/shelves`, then a table of port, version, file (linked to its asset, or to
each part), size and SHA-256. A file sits under the shelf its asset name starts with, and
`attic--` files under `attic`, last. Past 120,000 characters the tables drop their links and show
16 hex digits of each hash. Past that again they are cut short with a pointer to
`ports/sources.idx`, which is complete.

| Flag | Does |
|---|---|
| `--dry-run` | List what would be uploaded: the target volume, the predicted asset name (resolved against the index and the rest of the plan, not against GitHub), the part count and the size. Makes no network call and needs no token, takes every indexed file as present, and takes the index's count of each volume for its assets, so a spill is predicted as it would happen. With `--plan`, `--rehome` or `--retire`, lists what that mode would do |
| `--check` | Presence only: list what is missing from the archive, as `not in ports/sources.idx` or `indexed in <tag> as <asset> but absent`; exit 1 if anything is |
| `--all` | Want every recipe hash under `ports/core`, not only those new against the upstream or unindexed. Not with named ports |
| `--history` | Add every LFS object under `ports/core` that any ref's history names (`git lfs ls-files --all`), to seed the archive with what old commits' recipes point at. Each is labelled `<port>/<file>` from its old path and goes to its port's shelf today, or, when no port of that name exists today, to the highest volume as `attic--<file>`. Objects the local LFS store and the cache do not hold are counted on one line and skipped without failing the run. Without git-lfs no object can be labelled, so none is uploaded, and the count says to install it |
| `--plan` | Give every shelf `ports/shelves` lists without a volume one, and rewrite those lines; see below. No network, no token |
| `--describe` | Rewrite the title and notes of every release the index names, uploading nothing. Needs the token |
| `--rehome` | Move archived files into the volume and name of the shelf that owns them now, then delete old copies; see below |
| `--retire` | Delete every emptied `src-<shelf>` release of the older layout, and its tag; see below |
| `--orphans` | List index lines no current recipe names; see below |
| `--freeze <tag>` | Write `build/freeze/sources-<tag>.sha256` for the tag's recipes, found one shelf down or directly under `ports/core`, require every hash in it to be archived, and attach it as `sources.sha256` to release `<tag>` on `$KDOS_REPO`, creating a draft release when there is none. With `--dry-run`, only the list is written. See [Cutting a release](developing.md#cutting-a-release) |
| `--release <tag>` | Build and attach the system release of `<tag>`, and publish its updates the way sources are published: the binhost in releases `binhost-<tag>-NN` of at most 1,000 flat assets, the slot image in `image-<tag>`, and the signed `kdos-update.idx` that maps every path to its release, asset, hash and size. See [Cutting a release](developing.md#cutting-a-release) and [Publishing a release](../03-architecture/packaging.md#publishing-a-release) |

The exit status says how the run ended:

- 0 when everything wanted is archived;
- 1 when something is missing or an upload failed;
- 2 when every name for a file is held by other bytes, or an asset's digest disagrees with its
  index line and could not be repaired.

`--freeze` also exits 2 when the release already carries a different `sources.sha256`. Replace
that asset by hand, and only while the release is still a draft.

**Volumes and shelves.** The second field of every `ports/shelves` line is the shelf's volume. A
new shelf is written with `-` in that field, or with none, and `ports/publish --plan` (`make
publish-plan`) gives it one, with no network. Planning works like this:

1. It counts the files each shelf owns: every recipe hash whose first port is on it, a file in
   parts counted once per part.
2. It takes the shelves without a volume in C order.
3. It adds each to the highest volume while that volume's count stays within `KDOS_VOLUME_FILL`
   (650). When it would not, it opens the next volume, numbered past any the index names.

A shelf larger than the fill gets a volume of its own. A shelf that already has a volume keeps it,
so planning never moves a file. `--plan --dry-run` prints each volume's count, shelves and title
and writes nothing. Preflight fails a shelf whose volume is not a positive integer.

**Moving files between volumes.** Moving a port to another shelf leaves its files where they were
archived, and `make fetch` still finds them through the index. `ports/publish --rehome [port…]`
tidies that. A file is at home when it sits in the volume of a shelf `S` whose port names it, under
a name starting `S--`, so a hash two shelves name is never moved back and forth. Files that are not
at home are treated as follows:

- A file in a `src-<shelf>` release of the older layout, one release per shelf, or under a name no
  current shelf of its ports gives it, is placed as a new file is, spilling when its volume is
  full.
- A file no current recipe names goes from such a release to the highest volume as
  `attic--<file>`, and one already in a volume stays where it is.
- A file that spilled moves home only when its own volume has room.

The work happens in two phases. In the first, each move uploads the file (from the local copy, or
downloaded from the archive and verified when there is none) and rewrites its index line. A run
that stops therefore keeps every move it made and is resumed by running it again.

In the second phase, an asset in a `sources-*` or `src-*` release is deleted only when all of
these hold:

- its digest is an indexed file's (or one of its parts');
- the working index **and** the pushed one (`@{upstream}:ports/sources.idx`, as this clone last
  fetched or pushed it) both place that file somewhere else;
- GitHub lists that other place with the right digest.

So the first run after a move uploads and rewrites the index; commit and push it, and a second run
deletes the old copies. Without an upstream branch the second phase deletes nothing. An asset whose
digest no index line names is reported as a `stray` and never deleted.

**Retiring the older layout.** `ports/publish --retire` deletes every `src-<shelf>` release that
holds no asset, then its tag, which deleting a release leaves behind, and any `src-*` tag whose
release is already gone. A `src-*` release that still holds any asset is refused and listed with
its count, and the run exits 1; `--rehome`, before and after the push, is what empties it.
`--retire` never touches a `sources-<N>` volume or a `v*` release. `--retire --dry-run` reads the
archive with the token and deletes nothing.

A clone that fetched the old tags keeps them until they are deleted locally
(`git tag -l 'src-*' | xargs -r git tag -d`), and a `git push --tags` from it would create them
again on GitHub.

**Orphans.** An orphan is an index line no current recipe names. `ports/publish --orphans` prints
every one, with no network, as `<sha256> <tag> <asset> <port>/<file>`. It marks a line `protected`
when a recipe at any `v*` tag names its hash or a `build/freeze/*.sha256` lists it, then counts
both.

`--orphans --prune=yes-delete` deletes the assets of every unprotected orphan, all its parts
included, each checked against its index hash first, then removes the lines and rewrites the
notes. Any other `--prune` value, and `--prune` without `--orphans`, is refused. A checkout older
than the pruning that still names a pruned file goes upstream for it.

**What else is deleted.** The archive is otherwise append-only. Beyond `--rehome` and
`--prune=yes-delete`, and `--retire` deleting emptied releases, `ports/publish` deletes an asset
only in these cases:

- it is an upload GitHub never completed (a `starter`);
- it holds other bytes at a name the index gives this hash;
- it was just uploaded by this run and GitHub reports other bytes.

An asset that holds other bytes, in either of the last two cases, is corrupt. It is deleted and
uploaded once more, and a second disagreement fails the file. An asset of other bytes at any other
name is someone else's, and the next name is tried instead. GitHub may report a completed asset's
digest as null; such an asset is asked for again and, if it still has none, downloaded and hashed.
An unknown digest is never a reason to delete.

**The token.** The token is read from `$KDOS_SOURCES_TOKEN`, or from
`~/.config/kdos/sources-token`, which is refused when its group or others can read it. It needs
write access to the contents of `kunaldawn/kdos`. It reaches curl only through a mode-600 header
file, never an argument, so no process list shows it, and it is removed from the environment
before any child starts.

**Rate limits.** GitHub throttles content creation separately from its hourly quota, so at least
`KDOS_PUBLISH_DELAY` seconds pass between creating, changing and deleting calls. The default is
eight, which holds a long run under 75 a minute and 480 an hour. A 403 or 429 waits for
`retry-after` or `x-ratelimit-reset`, or 60 seconds for a bare 429 or a 403 naming a secondary
rate limit, and retries. An upload that meets a 5xx or a dropped connection is retried twice; the
partial `starter` asset it may leave is deleted and replaced.

A read of the API that meets a 5xx or a dropped connection is tried six times. The wait before
each new try is `KDOS_LINK_WAIT` seconds longer than the last. GitHub's listing of releases names
every asset of every release, tens of megabytes, and GitHub cuts some of those answers short. A
call that creates or changes something is never sent twice this way, because its release may exist
although the answer was lost. Run the command again instead: it finds what is already there.

The environment variables below change the defaults `ports/publish` works with:

| Variable | Default | Effect |
|---|---|---|
| `KDOS_SOURCES_TOKEN` | `~/.config/kdos/sources-token` | The upload token |
| `KDOS_PUBLISH_DELAY` | `8` | Seconds between creating, changing and deleting calls |
| `KDOS_LINK_WAIT` | `5` | Seconds between tries of a release's public download, and the step by which the wait grows between tries of an API read |
| `KDOS_PUBLISH_JOBS` | `16` | Presence `HEAD`s run at once |
| `KDOS_SOURCES_INDEX` | `ports/sources.idx` | The index read and written |
| `KDOS_RELEASE_CAP` | `1000` | Assets per archive release, parts counted; a file whose volume would pass it spills into another volume, and `--release` cuts a binhost into releases of at most this many. GitHub's limit is 1000 |
| `KDOS_VOLUME_FILL` | `650` | The planned assets per volume that `--plan` packs shelves to |
| `KDOS_PART_SIZE` | `1992294400` (1900 MiB) | A file larger than this is uploaded in parts of this size |
| `KDOS_LFS_STORE` | `<git dir>/lfs/objects` | The LFS store read for bytes and by `--history` |
| `KDOS_REPO` | `kunaldawn/kdos` | The repository whose release `--freeze` and `--release` attach to |
| `KDOS_GITHUB_API`, `KDOS_GITHUB_UPLOADS`, `KDOS_GITHUB_WEB` | `https://api.github.com`, `https://uploads.github.com`, `https://github.com` | The three endpoints, replaced to run against a local stand-in; `--publish` reads Latest from the web one |
| `KDOS_RELEASE_PKGDB` | `build/fs/var/lib/kpkg/db` | The package database of the build `--release`'s binhost gate holds the binhost to |

`KDOS_SOURCES_REPO` and `KDOS_SOURCES_BASE` name the archive as they do for `ports/fetch`. An empty
`KDOS_SOURCES_BASE`, or one naming a local directory, stops every mode but `--plan` and a plain
`--orphans` at once, since there is nothing to publish to.

### The pre-push hook

A git hook is a script git runs at a set moment, and a pre-push hook runs before `git push` sends
anything. The KDOS one stops you pushing any of these:

- a tree whose ports layout is broken;
- a new or changed patch that does not say what it changes;
- books that disagree with the tree;
- an SDK pin no release holds;
- a recipe whose source is not in the archive yet.

It is `script/hooks/pre-push`, and it is off until you enable it in your clone:

```sh
git config core.hooksPath script/hooks
```

That setting replaces `.git/hooks` entirely, git-lfs's own hooks included. Preflight reminds you
when the hook is not enabled.

The paragraphs below take the checks one at a time, and name the variable that bypasses each for
one push.

**The layout check** runs first and needs no network. For each pushed ref's commit that the remotes
do not already hold, it reads the commit's tree, not the working copy, and requires:

- every `kpkgbuild` under `ports/core` at exactly `ports/core/<shelf>/<name>/kpkgbuild`;
- every `<shelf>` listed in that commit's `ports/shelves`;
- every bare port name held by one port across `ports/core` and the `src/<area>/` directories;
- no listed shelf named `libs` or `core`, named after a port, or with an id outside lowercase
  letters, digits and `-`.

A breach refuses the push with `pre-push: the ports layout is broken at <sha>:` and one line per
problem, in the words preflight uses for the same fault. `KDOS_SKIP_LAYOUT_CHECK=1 git push …`
bypasses it.

**The patch check** reads git's tree too. It looks at every `.patch` or `.diff` under `ports/` or
`src/` that a pushed commit the remotes do not hold adds or modifies. Each must have a `Subject:`
line in its mail header, before its first `diff `, `--- ` or `Index: ` line, saying in one line
what it changes; a bare `[PATCH]` tag is not a subject. *KDOS from Scratch* prints that line on
the port's page. A move that keeps the file's content whole is not a change, so the patches that
predate the rule pass until one is edited.

A refusal reads `pre-push: a new or changed patch has no Subject: header at <sha>:` with one line
per patch, and `KDOS_SKIP_PATCH_CHECK=1 git push …` bypasses it. A patch in `git format-patch`
form already has the header; for a hand-made one, put the two lines on top:

```
Subject: keep the default LDFLAGS when the build sets its own

--- a/Makefile
+++ b/Makefile
```

**The book check** runs `testing/docscheck.sh` and `testing/kfscheck.py` over the working copy,
not the pushed commit, so push from a checkout of what you push. Its refusal prints both checks'
reports and `pre-push: the books or README.md do not match the tree (testing/docscheck.sh, testing/kfscheck.py, script/site/mksite.py --check)`.
A change to a recipe, a `kfs.md`, a phase list or a file the book includes needs `make book-stamp`
(or `make book-data` after a build) first, because `kfscheck.py` fails while
`docs/kfs/data/recipes.stamp` is stale (see [kfscheck.py](testing.md#kfscheckpy)).
`KDOS_SKIP_BOOK_CHECK=1 git push …` bypasses it.

**The archive check** follows. It works out which hashes the push adds and asks the archive for
each:

1. For every ref pushed, the hook takes the hashes the pushed commit's recipes name that the
   remote side's recipes do not. The remote side is the remote's current commit for that ref, or
   every `refs/remotes/*` tip for a new branch.
2. It drops any whose file git carries at that commit.
3. It reads `ports/sources.idx` as it stands in the pushed commit. A hash that index does not name
   is missing without asking, and the rest are `HEAD`-checked against the archive.

Any missing hash refuses the push. The refusal lists each as `port/file`, why it is missing
(`not in ports/sources.idx`, or indexed but absent) and its hash, and names the command to run,
`ports/publish <ports> && git commit ports/sources.idx`. Deleting a ref passes.

Only a 404 counts as missing. The hook also refuses the push in three other cases:

- when it cannot reach the archive (`cannot reach the source archive at <base> (curl exit N)`);
- when the archive answers any status but 200 or 404
  (`source archive unreachable at <base> (HTTP N)`);
- when `KDOS_SOURCES_BASE` is empty or names a local directory, which holds a copy of the archive
  rather than the published one.

Offline or during an outage, absence cannot be ruled out, and passing silently would let through
exactly the push the hook exists to stop.

**The SDK pin** is checked before the sources, the same way. `ports/sdk.idx` pins the KDOS SDK,
the container image `make build` runs in by default. Each of its lines is
`<sha256> <size> <release> <asset> <image>` in `ports/releaselib.sh`'s entry form. A line at a
pushed commit that the remote side's `ports/sdk.idx` does not hold must name an asset its release
has. An anonymous `HEAD` of
`https://github.com/kunaldawn/kdos/releases/download/<release>/<asset>` (`KDOS_SDK_BASE` replaces
the download root) must answer 200, or every fresh clone's pull of the SDK fails.

A 404 refuses the push with
`pre-push: ports/sdk.idx pins <asset> in release <release>, which does not hold it`, naming
`ports/publish --release <release> --sdk <path>`. A line of another shape, an unreachable host and
any other status refuse it too. A commit without `ports/sdk.idx` is not checked.
`KDOS_SKIP_PUBLISH_CHECK=1 git push …` bypasses the SDK and archive checks and not the layout
check.

## See also

- [How KDOS is built](how-kdos-is-built.md): where ports, shelves and phases sit in the whole build
- [Packaging](../03-architecture/packaging.md): what a package is and how it is verified
- [Build troubleshooting](build-troubleshooting.md): the recurring failures, by symptom
- [The build system](build-system.md): how phases install what you wrote
- [Developing](developing.md): the narrow rebuild loops and where sources come from
- [Testing](testing.md): `preflight.sh` and what it checks about recipes
- [The ports catalogue](../06-reference/ports-catalogue.md): every port, by shelf
- [KDOS from Scratch](../../kfs/README.md): the book that prints every recipe, its patches and its
  `kfs.md` as a page
- [Decisions](../01-philosophy/decisions.md#the-build-shell-lives-beside-the-recipe): why a recipe is two files
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#packages-and-recipes): this recipe format
  beside Debian's, Arch's, Gentoo's and Nix's
- [Why KDOS](../01-philosophy/why-kdos.md#what-is-not-built-from-source): every payload not built
  from source, port by port

<!-- book-nav -->
---

*Part V — Building and developing, chapter 33.* Previous: [32. The build system](build-system.md) · [Contents](../README.md) · Next: [34. Build troubleshooting](build-troubleshooting.md)
