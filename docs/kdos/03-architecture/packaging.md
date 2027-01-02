# Packaging

This chapter describes how software on the KDOS [host](../06-reference/glossary.md#host) is
organised, built, installed, checked and updated. Read the
[Architecture overview](overview.md) first.

If you run a KDOS machine and do not build it, start at
[Updating a machine](#updating-a-machine), [Installing more software](#installing-more-software),
[Checking an installed root](#checking-an-installed-root) and
[Vulnerability tracking](#vulnerability-tracking). To add or change a port, read
[Writing ports](../05-developer/writing-ports.md) beside this chapter.

The whole host is packaged this way, the Plasma desktop and the native applications included.
Applications that run in boxes are not: they are images, described in
[Packs and boxes](packs-and-boxes.md).

## The ports tree

- A **port** is a directory that describes how to build one piece of software.
- A **recipe** is the pair of files in it that say how.
- A **package** is what building a port produces: an archive that `kpkg` installs and records.

Every program on the host is built from a port, the compiler and the kernel included. The bootstrap
phases build the first few by hand, `kpkg` among them, and a later phase builds the same ports again
as packages.

### What a port holds

| File | What it is |
|---|---|
| `kpkgbuild` | Name, version, release, sources, hashes and dependencies. It is parsed and never run |
| `build.sh` | The build, in ordinary bash, started in the unpacked source |

A port may also hold a `postinstall.sh` hook, `.patch` files, small files of its own and a
`kfs.md` note for the *KDOS from Scratch* book. `make fetch` puts the upstream archives beside them,
where git does not track them.

The two files are separate because reading a recipe must run no shell. See
[Decisions](../01-philosophy/decisions.md#the-build-shell-lives-beside-the-recipe).

`depends =` is the one dependency list. It names everything the port needs to build and to run. What
only a build needs is said once for the whole tree, in `ports/buildonly`.

### Repositories and shelves

A repository is a directory of ports. There are five, and `kpkg` searches them in this order:

| Repository in the build chroot | In the tree | Recipes | Holds |
|---|---|---|---|
| `/ports/core` | `ports/core/` | 2,511 | Upstream software, filed on 102 shelves |
| `/kdos/src/system` | `src/system/` | 11 | The package manager, the files of `fs/`, the `kdos` command, packs and boxes, the installer and the two books |
| `/kdos/src/art` | `src/art/` | 8 | Themes, icons, wallpapers, sounds, the login screen, the boot splash and the demo |
| `/kdos/src/desktop` | `src/desktop/` | 25 | KDOS's Plasma code: settings pages, widgets, KWin effects, the Discover backend, the graphical installer |
| `/kdos/src/daemons` | `src/daemons/` | 7 | The root daemons, and `kdos-mdnsd` |

That is 2,562 recipes in all.

In `ports/core` every port sits on a **shelf**, a directory named for a subject:
`ports/core/kde/kwin/`, `ports/core/fonts/noto-fonts/`. The file `ports/shelves` is the closed list
of shelves, and [Choosing a shelf](../05-developer/writing-ports.md#choosing-a-shelf) says which to
use.

A shelf is only a place. A port is known by its bare name everywhere else: `depends =`, the package
lists, the package database and the binary host all say `kwin`, never `kde/kwin`. So a name must be
unique. `kpkg` stops on a name filed twice in one repository. Across repositories the first in the
search order wins.

`PORT_REPO` is the search path, of at most eight repositories. Its default is in `/etc/kpkg.conf`.
The build phases that need KDOS's own ports widen it in `script/phases/<phase>/phase.env`:

| Phases | `PORT_REPO` |
|---|---|
| `40_lang` to `44_apps`, `60_kernel` | `/ports/core /kdos/src/system /kdos/src/art` |
| `50_desktop` | the same, and `/kdos/src/desktop /kdos/src/daemons` |
| `20_selfhost`, `30_foundation`, `31_compilers`, `70_image` | `/ports/core` |

Beside `ports/core`, the `ports/` directory holds the files that describe the tree as a whole:

| File | What it is |
|---|---|
| `shelves` | The list of shelves |
| `base`, `buildonly` | What the installation medium carries, and the ports only a build needs ([The base image](#the-base-image)) |
| `groups` | Named sets of applications ([Groups](#groups)) |
| `buildheaders` | The build-only ports whose headers other packages' headers include ([Building here](#building-here)) |
| `accounts` | The number of every system account ([Account numbers](../05-developer/build-system.md#account-numbers)) |
| `unbuilt` | Recipes that no phase builds on purpose, and that the image never carries |
| `noncommercial` | Packages whose licence forbids selling them |
| `RELEASE` | The release notes, which the image carries as `/ports/RELEASE` |
| `sources.idx` | Where each source file is archived |
| `sdk`, `sdk.idx` | What the SDK image holds, and which published SDK the build runs in |
| `fetch`, `publish` | Fetch sources; publish sources and releases |
| `update` | The upstream version checker |

[Repository layout](../06-reference/repository-layout.md) lists the helper files there too.

### The recipes under src/

KDOS's own programs are ports too, at `src/<area>/<name>/`. Their recipes name no `source =`, because
the code is in the port directory, which `build.sh` reads as `$PORT_SRC`.

The table above says what each of the four areas holds. Two more directories beside them have no recipes:

- `src/libs` holds the `libk*` libraries that the programs share
  ([The C libraries](../05-developer/c-libraries.md)). Recipes find it at `$PORT_SRC/../../libs`, so a
  port has to sit exactly two levels below `src/`.
- `src/devtools` holds the build orchestrator `kdosbuild` and the version checker, which run on the
  build machine.

Only code under `src/desktop` may link Qt, KDE Frameworks and the Plasma libraries. The other areas,
and every program that runs before the login, link no toolkit
([Principles](../01-philosophy/principles.md#the-desktop-is-kde-plasma)).

`kpkg` and the installer are each compiled twice from the same sources: by a `10_bootstrap` script,
which installs files no package owns, and by `41_system` as the packages `kdos-kpkg` and
`kdos-installer`, which [take those files over](#who-owns-a-file).

### Phases, package lists and shelves

The build runs in numbered **phases**. Each phase that builds packages has a list of the ports it
installs: one `packages.txt`, or a directory `packages.d/` whose `*.txt` files are read in byte order
as one list. A recipe that no list names is not built, so adding a port means editing a list.
`testing/bookcounts.py` refuses a recipe no list reaches unless `ports/unbuilt` names it.

| Phase | List | Holds | Names | Installs |
|---|---|---|---|---|
| `20_selfhost` | `packages.txt` | The C library, the compilers and their tools, rebuilt inside the chroot | 9 | 15 |
| `30_foundation` | `packages.txt` | Build systems, Perl, Python and the base libraries | 138 | 127 |
| `31_compilers` | `packages.txt` | LLVM, Rust, Go, GHC, Zig, Node.js, Ruby, and what needs them | 22 | 22 |
| `40_lang` | `packages.d/` | Language modules and developer tools | 191 | 191 |
| `41_system` | `packages.d/` | Everything that reaches no graphics: services, networking, storage, codecs, science libraries | 1,087 | 1,087 |
| `42_graphics` | `packages.d/` | What reaches Wayland, X11, Mesa, GStreamer, FFmpeg or PipeWire, and no toolkit | 199 | 199 |
| `43_toolkits` | `packages.d/` | GTK, Qt, KDE Frameworks, and the libraries over them | 356 | 356 |
| `44_apps` | `packages.d/` | Applications, which nothing else depends on | 459 | 459 |
| `50_desktop` | `packages.txt` | KWin, the Plasma shell, SDDM, and KDOS's Plasma code and daemons | 104 | 104 |
| `60_kernel` | `packages.txt` | The kernel | 2 | 2 |

"Installs" leaves out the ports an earlier phase installed. Between them the lists name 2,558
distinct ports and install 2,562: 2,511 of the 2,511 in `ports/core`, and every recipe under `src/`.

A port belongs to a phase by what its dependencies reach, not by its subject.
[Which phase lists a port](../05-developer/writing-ports.md#which-phase-lists-a-port) gives the rule.
From `30_foundation` on, a list names exactly what its phase installs: every dependency is either in
an earlier phase or in the same list. `testing/phaseclosure.py` checks this and names the phase when
a port is in the wrong one.

A list is one port name per line, with `#` comments, grouped by shelf. In a `packages.d/` each shelf
has its own file, `<shelf>.txt`, and each `src/` area its own, `src-<area>.txt`. Only the order
within `00-order.txt`, or at the head of a `packages.txt`, is there for a reason; `kpkgdepends` works
out the rest from `depends =`.

`30_foundation` starts by naming the toolchain and build tools again. That rebuilds a changed one
before anything uses it.

[The build system](../05-developer/build-system.md#phases) describes how a phase runs, and
[The ports catalogue](../06-reference/ports-catalogue.md) lists every port with its phase.

### The group key

A recipe's `group =` key names ports that must move to a new upstream version together. Only
`ports/update`, the version checker, and preflight read it. The checker offers a group's bumps as one,
and only when every member has the same new version.

Most ports need no key. Without one, ports whose first source is in the same organisation on GitHub,
Codeberg, sr.ht or GitLab, at the same version, form a group by themselves. The key is for the rest:

- two ports built from one upstream release, such as `mesa` and `mesa-opencl`;
- the firmware ports cut from one `linux-firmware` release, `group = linux-firmware`;
- families from a host the checker cannot read: `qt5`, `qt6` and `plasma`.

All members of a group sit on one shelf, and preflight refuses a group that does not. `plasma` and
`gear` are the exceptions, because their members are shelved by what they do.

### KDE release sets

KDE releases three families, each built and tested as a set: Plasma, KDE Frameworks and KDE Gear. The
tree holds exactly one release of each: Plasma 6.8.4, Frameworks 6.32 and Gear 26.12.0. Bump a whole
family in one change, since its members do not build against another release.

Preflight refuses a tree with two releases of one family and names the ports on each. It knows a
member by its source directory on `download.kde.org`, by `group = plasma` or `group = gear`, or by
the `kf6` shelf. A fourth version component, as in 6.8.2.1, is still the same release.

### Meta ports

A **meta port** gives one name to a set of ports. It installs no files of its own; installing it
installs what it depends on.

| Meta | Installs |
|---|---|
| `kde-all` | `kde-plasma` and `kde-gear` |
| `kde-plasma` | The Plasma session, with Discover and KDOS's own Plasma code |
| `kde-gear` | The eight metas below |
| `kde-gear-core` | Dolphin, Konsole, Kate, Okular, Gwenview, Ark, Spectacle and KDE Connect, with their plugins |
| `kde-gear-devtools`, `-education`, `-games`, `-graphics`, `-multimedia`, `-pim`, `-utilities` | The rest of KDE Gear, by subject |

A recipe may name at most 128 dependencies. One with more is refused:
`<port>: depends names N ports; the limit is 128`.

### The base image

The build makes every port. The ISO carries a part of them, the **base**. Everything else is in the
release's [binary host](#the-binary-host), and a machine
[installs it from there](#installing-more-software).

The base is the ports that `ports/base` names, and everything they depend on. Dependencies listed in
`ports/buildonly` are not followed.

| File | What it says |
|---|---|
| `ports/base` | The ports to start from, any number to a line; `phase <dir>` for a phase's whole list; `src <area>` for a whole area |
| `ports/buildonly` | Compilers, build systems, headers and generators that nothing on a running system loads |
| `script/lib/imageset.py` | Works the set out |

```sh
python3 script/lib/imageset.py --root build/fs --why <port>   # why a port is in the base
python3 script/lib/imageset.py --root build/fs --sizes        # how many packages and bytes
python3 script/lib/imageset.py --check                        # every name in the files is a port
```

`--keep` and `--drop` list what stays and goes, `--ledger` lists every package with its size and its
reason, and `--seeds FILE` reads another seed file. `ports/sdk` is one: it lists what the
[SDK image](../05-developer/build-system.md#the-sdk-image) holds.

When the ISO outgrows its [size gate](../05-developer/build-system.md#the-image-ledger-and-the-size-gate),
take lines out of `ports/base` from the last of the live session's applications upwards: the file
lists them in the order they were admitted. Only `70_image` has to run again.

**A port in `ports/buildonly` must be nothing that a program on the image runs or loads.** Three of
the gates in `70_image/087_gates.sh` stop the build when that is broken: a library or `#!`
interpreter that went missing, and a [run-time need](#run-time-needs) met only by a package the image
drops. That is why `llvm` is not listed (Mesa loads it), nor `gcc` (it carries `libstdc++`).

The main things the base leaves out, and how to install them:

| Left out | Install with |
|---|---|
| Compilers and build tools | `sudo kdos update install build-tools` |
| Chinese, Japanese and Korean input, and the full Noto CJK fonts | the `lang-zh`, `lang-ja` and `lang-ko` groups |
| The rest of KDE Gear | the `kde-*` groups |
| OpenCL | `sudo kdos update install mesa-opencl` |
| Firmware for less common hardware and newer NVIDIA cards | `sudo kdos firmware sync` for what this machine asks for, `--all` for all of it |
| *KDOS from Scratch* | `sudo kdos update install kdos-kfs` |

The base is trimmed on a working copy, never in `build/fs`. `70_image` runs in an
[overlay](../06-reference/glossary.md#overlay) over `build/fs`, removes the packages outside the base
there, and strips the development and documentation [facets](#facets).
`make build KDOS_IMAGE=full` skips the trim and puts every package on the ISO. See
[The image stage](../05-developer/build-system.md#the-image-stage).

A release's ISO and its binary host belong together: the packages were built against exactly the base
that ISO carries.

## Where sources come from

A recipe names every upstream file by a `sha256 =` line. That hash is the file's identity: any copy
that matches it is the right one, wherever it came from.

```sh
make fetch          # fetch and check every source
make fetch-check    # offline: list what is missing or corrupt
ports/fetch zlib    # one port
```

`make fetch` is the only step that uses the network. After it, `make build` runs offline. For each
file, `ports/fetch` takes the first copy that verifies:

1. the port directory;
2. the local cache, `ports/.srccache/sha256-XX/<hash>`;
3. the KDOS source archive, where `ports/sources.idx` says the file is;
4. the recipe's `source =` URL;
5. for a port's own vendor bundle, generating it again.

An empty file or a wrong hash is refused. A file with no hash yet, as after a version bump, can only
come from upstream.

| Variable | Does |
|---|---|
| `KDOS_SOURCES_BASE` | Empty skips the archive; a directory laid out as `<tag>/<asset>` is used in its place, with no network |
| `KDOS_SOURCES_REPO` | The archive's repository, `kunaldawn/kdos` |
| `KDOS_SOURCES_INDEX` | The index, `ports/sources.idx` |
| `KDOS_SRCCACHE` | Another place for the cache, to share it between checkouts |
| `FETCH_JOBS` | Ports fetched at once: 8 for `make fetch`, 1 for `ports/fetch` |
| `KDOS_FETCH_HOST=1` | Generate vendor bundles with this machine's toolchains and not a container's |

`ports/fetch --tree <dir>` fetches for another checkout, so an old one can use today's index.

### Vendor bundles

A **vendor bundle** holds a port's language dependencies, such as its Rust crates or Go modules, as
`<name>-vendor-<version>.tar.xz`. It has a `sha256 =` line and no `source =` URL. When no copy exists,
`ports/fetch` generates it in a container that has the tree's own toolchains. Four bundles are made
by hand: pdfium's, LibreOffice's, LibrePCB's and Surfer's. The fetch fails when no copy of one of
those exists. See [Vendoring](../05-developer/writing-ports.md#vendoring).

### The source archive

The archive keeps every source after its upstream host has gone. It is a run of GitHub pre-releases on
`kunaldawn/kdos`, named `sources-1`, `sources-2` and on, and `ports/shelves` says which one holds each
shelf's files.

- `ports/sources.idx` has one line for each file, `<hash> <tag> <asset> <port>/<file>`. Its first line
  must be `# kdos-sources-index 2`; without it the index is ignored and everything comes from
  upstream.
- A file over 1,900 MiB is stored in parts and joined on your disk, so it needs about twice its size
  free. TeX Live needs 10 GB.
- Nothing in the archive is replaced. Only `ports/publish --rehome` and
  `ports/publish --orphans --prune=yes-delete` delete anything.

When a recipe names a new hash, upload the file with `ports/publish <port>` and commit its index
line with the recipe. The pre-push hook refuses the push otherwise. Enable the hook once per clone with
`git config core.hooksPath script/hooks`. See
[Publishing sources](../05-developer/writing-ports.md#publishing-sources).

### Fetching sources on a machine

An installed machine has the recipes at `/ports` and no sources. `kpkg` fetches what a build needs:

```sh
kpkg fetch <pkg>...          # from the archive, then upstream; each file checked
kpkg fetch --size <pkg>...   # download nothing; print "<file> <bytes>", or "<file> ?"
```

| Exit | Means |
|---|---|
| 0 | Every source is present (with `--size`: every size is known) |
| 1 | A source could not be had, or a size is not known |
| 3 | No copy could be reached: the network is down |

Files go to `SOURCE_DIR`, and are kept only when they match their hash. `KDOS_SOURCES_BASE` works as
above.

A build does not download by itself unless `KPKG_FETCH=1` is set. `kdos update` sets it. The tree's
own build never does, so that it stays a build of the fetched tree.

## kpkg

`kpkg` is the KDOS package manager. It builds ports, installs and removes packages, checks them,
signs them and verifies them. One program answers to five names:

| Name | Does |
|---|---|
| `kpkg` | The commands below |
| `kpkgadd [-f] [--root <path>] <file>` | Install a package file. `-f` skips the [conflict check](#who-owns-a-file) |
| `kpkgdel [--root <path>] <package>…` | Remove packages |
| `kpkgbuild` | Build the port in the current directory into a package, without installing it |
| `kpkgdepends [--root <path>] <package>…` | Print the install order on one line, and nothing else |

On a running system, use [`kdos update`](#updating-a-machine) to install, update and remove software.
It uses `kpkg`, and also keeps the lists an update reads.

| Command | Does |
|---|---|
| `install <pkg>…` (`i`) | Build and install packages with their dependencies |
| `remove <pkg>…` (`r`) | Remove packages |
| `list [--json [--long]]` (`l`) | List installed packages. `--long` adds each recipe's licence, homepage and description, `null` where the ports tree has none |
| `info [--json] <pkg>` | An installed package's version, release, licence and file count; for one that is not installed, the recipe's description, licence and dependencies |
| `check <pkg>…`, `check --all` | Compare the files with what was installed ([Checking an installed root](#checking-an-installed-root)) |
| `facets --strip [<pkg>…]`, `facets --list <pkg>` | Remove development and documentation files, or list what was left out ([Facets](#facets)) |
| `needs [--resolve \| --scan] <pkg>` | What a package needs to run ([Run-time needs](#run-time-needs)) |
| `fetch [--size] <pkg>…` | Download sources ([Fetching sources on a machine](#fetching-sources-on-a-machine)) |
| `meta <pkg>` | The recipe's metadata as shell assignments |
| `recipe-hash <pkg>…` | The [recipe hash](#e--the-recipe-hash) of each port; exit 1 when one is not a recipe |
| `verify <pkg>` | Build `kpkgbuild` and the `kpkgbuild.new` beside it (and `build.sh.new`) and compare the packages; exit 1 when they differ |
| `verify --repro <pkg>` | Build the same recipe twice; exit 0 only when the packages are byte-identical. Both are left in `/tmp/kpkg-verify-0.tar.xz` and `/tmp/kpkg-verify-1.tar.xz` |
| `keygen <name>` | Make a signing key pair |
| `sign <file> <key>` | Write `<file>.sig` |
| `index <dir> [--sign <key>] [--buildonly <file>]` | Write the index of a [binary host](#the-binary-host), and sign it and its packages |
| `verify-index <dir>`, `verify-pkg <file>` | Check an index or a package against the trusted keys |
| `binhost <dir> <pkg> [--dry-run] [--insecure]` | Install a prebuilt package if it matches this machine |
| `delta <old> <new> [-o <file>]` | Write the difference between two packages ([Deltas](#deltas)) |
| `apply-delta <old> <delta> -o <new> [--expect <sha256>]` | Rebuild the new package. With `--expect`, a result with another hash is deleted and the exit is 1 |
| `store gc <dir> <max-size>` | Shrink a [package store](#the-package-store) |
| `help` | Print the usage |

`--root <path>` makes `install`, `remove`, `list`, `info`, `check`, `facets`, `needs` and `binhost`
work on another root. It moves the install and the database only: a build still runs on this system,
with its compiler and libraries.

### Help, errors and exit codes

`kpkg` follows the [exit codes of every KDOS command](../04-programs/kdos-command.md#synopsis): 0, 1
for a failure, 2 for wrong usage. `install`, `remove`, `fetch` and `binhost` exit 1 when the package
name is missing.

An option may come before the command word. These mistakes there exit 2:

| Mistake | Message |
|---|---|
| A word with `-` that is no option | `kpkg: unknown option '<word>' — try: kpkg help` |
| A `--root` with no path after it | `kpkg: option '--root' needs a path — try: kpkg help` |
| An install option before another command | `kpkg: option '<word>' is for install only — try: kpkg help` |
| A `--root` before a command that reads no root | `kpkg: option '--root' is not for '<command>' — try: kpkg help` |

`kpkg` does not ask whether you are root; it asks whether the target is writable. When it is not, it
prints `no such directory: <path>`, `<path> is read-only` or `cannot write to <path> — run as root`.

### Options and environment variables

| Option or variable | Effect |
|---|---|
| `--root <path>`, `KPKG_ROOT` | The root to work on |
| `-f`, `--force` | Rebuild the named packages. Their installed dependencies are left alone |
| `--keep-cache`, `KPKG_KEEP_CACHE=1` | Keep each built package in `PACKAGE_DIR`; otherwise it is deleted once installed |
| `--build-only`, `--commit` | The two halves of an install ([Building apart from installing](#building-apart-from-installing)) |
| `KPKG_CONF` | The configuration file, `/etc/kpkg.conf` |
| `KPKG_KEYRING` | The trusted keys, `/etc/kdos/keys` |
| `KPKG_REQUIRE_SIG=1` | Refuse a package with no valid signature |
| `KPKG_FACETS` | `all` or `run`, over `FACETS` in `kpkg.conf` ([Facets](#facets)) |
| `KPKG_FETCH=1` | Download missing sources before a build |
| `KPKG_STRICT_RECIPE=1` | Rebuild an installed package whose recipe changed ([Deciding what to rebuild](#deciding-what-to-rebuild)) |
| `KPKG_CC_ID` | The compiler name and version for the [build-config hash](#b--the-build-config-hash), on a machine with no compiler |
| `KPKG_STORE` | The directory of [the package store](#the-package-store); empty turns it off |
| `KPKG_STORE_CHECK=1` | [Check mode](#check-mode) |
| `KPKG_STORE_SALT`, `KPKG_STORE_BASE` | Parts of the store's key, which the build sets: a hash of the bootstrap phases, and the ports every package depends on. With no salt, nothing is stored |
| `KPKG_SKIP_INDEX` | [Shared indexes](../05-developer/writing-ports.md#shared-indexes) not to rebuild, separated by spaces |
| `KPKG_CLEAN_FAILED=1` | Delete the work directory of a failed build; otherwise it stays for you to read |
| `KDOS_ALLOW_UNVERIFIED=1` | Build from a source with no hash, while you write a new port |

`/etc/kpkg.conf` sets where things are. An environment variable of the same name wins over it.

| Setting | Default |
|---|---|
| `PORT_REPO` | `/ports/core /ports/src/system /ports/src/art /ports/src/desktop /ports/src/daemons` |
| `SOURCE_DIR` | `/var/cache/kpkg/sources` |
| `PACKAGE_DIR` | `/var/cache/kpkg/packages` |
| `WORK_DIR` | `/var/cache/kpkg/work` |
| `PKGDB_DIR` | `/var/lib/kpkg/db` |
| `FACETS` | `all`; `run` on the image |

`kpkg` works out the install order by following `depends =`, each dependency before the port that
names it. A port is visited once, so a dependency cycle ends. A package that is installed and current
is left out.

### Building apart from installing

An install can be split in two, so that ports which do not depend on each other build side by side and
install one at a time:

```sh
kpkg install --build-only <pkg>...   # build into PACKAGE_DIR only
kpkg install --commit <pkg>...       # install those, in this order
```

`--build-only` resolves nothing: every dependency must already be installed and current, or it stops
at that port. It records each finished build in `PACKAGE_DIR/<name>.pending`. Run it again after an
interruption and it prints `already built` for what is done. `--commit` installs from those records,
deletes them, and stops at a name that has none.

## Packages

A package is a compressed tar archive, and a set of records in `/var/lib/kpkg/db` once it is
installed.

| | |
|---|---|
| The file | `<name>-<version>-<release>.tar.xz`, read from the right, because a name may contain hyphens |
| The entry, `<name>` | The version and release, then every path the package owns, one to a line; a directory ends in a slash |
| `.recipe/<name>` | The [recipe hash](#e--the-recipe-hash) it was built from |
| `.pkgsha/<name>` | The SHA-256 of the package file |
| `.files/<name>` | The SHA-256, mode and path of each file, for [`kpkg check`](#checking-an-installed-root) |
| `.facets/<name>` | The files left out of this install ([Facets](#facets)) |
| `.needs/<name>` | What its programs need to run ([Run-time needs](#run-time-needs)) |
| `.lock` | Held while an install or a removal changes the root |

A package holds what the build put in its staging directory, less the manuals, translations and debug
data that the [size and language policy](../05-developer/writing-ports.md#size-and-language-policy)
removes. There are no debug packages.

`kpkgadd` checks for conflicts, puts the files in place, writes the records, then rebuilds the
[shared indexes](../05-developer/writing-ports.md#shared-indexes) the package feeds, such as the font
and icon caches and the manual index. If a file cannot be placed, the install stops before the
package is recorded.

A package may carry a `postinstall.sh` hook, which runs after its files are in place, with `PKG_ROOT`
and `PKG_OLD_VERSION` set (empty on a first install). A hook that fails is a warning. Two rules for
writing one: directories are always created with mode 0755, so a hook sets any other mode; and a hook
must not call `kpkg`, which would wait for its own installer for ever.

### What a power cut leaves

The database is never half-written. Records are replaced whole, and the filesystems are flushed before
a new entry appears and again before the install ends.

Packages installed earlier in the same run are complete. The one that was being installed still has its
old entry, or none. Run the same install again to finish it; until then `kpkg check` reports its files
as changed or unowned.

### Who owns a file

Two packages may not own the same file. `kpkgadd` checks every path before it places any, and refuses
the whole package when another one owns a path:

```text
ERROR: File conflict detected:
  usr/bin/foo (owned by bar)
  baz may take a path from a package only when its recipe names that package in `replaces =`
```

- A file that exists and that no package owns is **adopted**. That is how packages take over what the
  bootstrap installed by hand.
- A path counts as owned even when its file was deleted from the disk.
- `/bin`, `/sbin`, `/lib` and `/lib64` are links into `/usr`, and both spellings are one path.
- `kpkg install -f` does not skip the check. Only `kpkgadd -f` does, and it leaves the path claimed by
  both packages, so removing either deletes the file.

#### Taking a path from another package

A recipe line `replaces = <package>…` names the packages this one may take paths from. The path then
moves to the new owner, and `kpkgadd` prints `Taking <n> path(s) from <package>`. The recipe has to be
in the ports tree at install time.

Name the same package in `depends =` too when it still ships the path. Installing it again after the
taker is refused.

**Move a path only to a package that every root holding its old owner also has.** A machine with one
root is updated package by package. The old owner's upgrade deletes the path, and nothing installs it
again unless the old owner's new version depends on the new owner. `testing/updatecompat.sh` fails a
release with such a move ([Testing](../05-developer/testing.md#updatecompatsh)).

### The base userland

The command line is GNU's, with one binary for each program. Nothing on the image is a multi-call
userland.

| Package | Supplies |
|---|---|
| `coreutils`, `grep`, `sed`, `gawk`, `findutils`, `diffutils`, `patch`, `tar`, `gzip`, `cpio`, `which` | The GNU tools; `awk` is `gawk` |
| `musl-utils` | `getconf`, `getent` and `iconv` |
| `util-linux`, `procps-ng`, `iproute2`, `iputils` | The system tools |
| `sysvinit` | PID 1 and the commands that talk to it ([Boot and init](boot-and-init.md#rcs-and-the-service-scripts)) |
| `whois` | `mkpasswd`, which hashes a password for `/etc/shadow` or `useradd -p` |

Everything that reads or writes login records, `who`, `uptime`, `login` and `shadow`'s tools among
them, is built against utmps and not musl, whose own functions report nobody. Keep that when you
change one of those ports ([Login records](boot-and-init.md#login-records)). What each tool's flags are
for is in the `kfs.md` beside its recipe.

### Upgrades and removals

An upgrade deletes the files the old version had and the new one does not. A file another package owns
stays, and so does a directory that is not empty or that another package lists.

Installing the version that is already installed replaces only the files that differ. An unchanged file
is left alone, because replacing it would make every running program that uses it look out of date.

A removal deletes the package's files and then its directories, by the same rules. Nothing checks
whether another package needs what you remove: `kpkg remove bash` removes bash.
[`kdos update remove`](#updating-a-machine) does check. A name that is not installed is reported, the
others are still removed, and the exit is 1.

#### What a removal does to the world set

`kdos update` installs back the packages named in `/var/lib/kdos/world`, the world set, by the route
recorded in `/var/lib/kdos/origin`. A removal takes the package out of both files, so the next update
does not bring it back.

It changes this root only. If an update has already filled the other
[slot](../06-reference/glossary.md#root-slot), the package is still there. Remove it again once that
slot is running.

### Checking an installed root

```sh
kpkg check --all               # every package, and files nobody owns
kpkg check <package>...
kpkg check --all --root <path> # another root, such as the other slot
```

| Line | Means |
|---|---|
| `<package>: missing <path>` | The file or directory is gone |
| `<package>: changed <path>` | The file is not the one that was installed |
| `<package>: mode <path> <now>, installed <then>` | Its permissions differ |
| `<package>: config <path>`, `config mode …` | The same under `/etc`, where you are meant to make changes |
| `<package>: unreadable <path>` | The check may not read it; run it as root |
| `unowned <path>` | With `--all`: a file under `/usr` or `/opt` that no package owns |

The exit is 1 when anything is missing, changed, unreadable or has another mode, 2 for wrong usage or a
package that is not installed, and 0 otherwise. Edited files under `/etc`, files there that only root may
read, and unowned files do not fail the check. A file deleted from `/etc` does.

`--brief` leaves out the `config` and unowned lines, `--log <file>` keeps every line, and `--jobs <n>`
sets the number of processes, at most eight by default. Links, device nodes and generated indexes are
checked only for being there.

`kdos update apply` runs the same check on a slot before it lets the machine try it, and keeps the whole
list in `/var/log/kdos-update-check.log`.

### Facets

A machine that never compiles has no use for headers, static libraries and programmers' manuals. A
**facet** is a class of a package's files, and a machine can leave facets out. There are no separate
development packages: the package file is the same for everyone.

| Facet | Files |
|---|---|
| `dev` | `/usr/include`, static libraries (`.a`) and `lib<x>.so` links in `/usr/lib`, CMake, pkg-config and aclocal files, GIR and Vala files, and manual sections 0, 2 and 3 |
| `doc` | `/usr/share/doc`, `/usr/share/info` and gtk-doc's HTML. KDE's handbooks and the KDOS books stay |
| `run` | Everything else |

A link goes with the file it points at. A recipe can add files to `dev` with a `facet_dev =` line of
globs. `gcc` does so for the compiler itself, which leaves only its run-time libraries on the image.

`FACETS` in `/etc/kpkg.conf` decides what an install places:

- `all` places every file. It is the default, and what the build uses.
- `run` leaves out `dev` and `doc`. The image sets it, and so does every machine installed from it.

What was left out is not damage: `kpkg check` passes the package, and an upgrade keeps it as it was
installed, whole or not.

```sh
kpkg facets --list <package>                  # what was left out
sudo kdos update install --dev <package>      # put those files back, and keep them
sudo kpkg facets --strip [<package>...]       # take them out; every package when none is named
```

`kpkg` refuses to build a port while something it compiles against lacks its `dev` files, and names the
`--dev` command that brings them. `kdos update install --source` does it by itself.

A program that opens a library by its plain `lib<x>.so` name at run time does not find it under
`FACETS=run`, and no check sees that. It needs the library's package whole.

### Run-time needs

`depends =` mixes what a port needs to build and to run. So `kpkgadd` also reads the installed files
and records what they need to run, in `/var/lib/kpkg/db/.needs/<name>`:

| Kind | Found in |
|---|---|
| `so <soname>` | The shared libraries each program and library asks for |
| `exe /<path>` | The `#!` interpreter of each script |
| `qml <module>` | The `import` lines of QML files |
| `py <name>` | The unindented imports of Python programs and of each package's top module |
| `need <port>` | The recipe's [`runtime =`](../05-developer/writing-ports.md#keys-the-package-manager-reads) line |

```sh
kpkg needs <package>             # the record
kpkg needs --resolve <package>   # who provides each; exit 1 when nothing does
kpkg needs --scan <package>      # measure now, and write nothing
```

An empty record means the package needs nothing. No record means it was never measured.

The record decides two things. The [base image](#the-base-image) fails its gate when a package it
keeps needs one it drops. A prebuilt install takes a port of `ports/buildonly` only when the record
names it. So when a program loads something the scan cannot see (an optional Python import, a library
it opens by name), put that port in the recipe's `runtime =`. `testing/pyimports.py` lists the Python
imports an install would miss.

### Files kpkg keeps to itself

Python's `site-packages` belongs to `kpkg`, and `pip install` into it is refused. For Python software
that is not a port, make a virtual environment with `python3 -m venv DIR`.

`/etc/localtime` is in no package, because you choose it and an upgrade would change it back.

## What a build verifies

`kpkgbuild` builds one port in these steps:

1. It reads the `kpkgbuild` file.
2. It checks the hash of every source that is present, and stops on a mismatch.
3. It unpacks the sources under `WORK_DIR`.
4. It runs `build.sh`, which stops at the first command that fails.
5. It cleans and checks the files the build installed.
6. It packs them into `PACKAGE_DIR`.

`build.sh` starts with these variables, and with `name`, `version`, `release` and the recipe's own
helper keys:

| Variable | Value |
|---|---|
| `PORT_SRC` | The port directory |
| `SRC_ROOT` | `$WORK_DIR/<name>` |
| `SRC` | `$SRC_ROOT/<name>-<version>`, where the script starts |
| `PKG` | `$SRC_ROOT/pkg`, where it installs |
| `PKGNAME` | The package's file name |

**Sources.** The first is unpacked into `$SRC` without its top directory. Later tarballs are unpacked
beside it in `$SRC_ROOT`, and any other file is copied into `$SRC`. A `.zip` or `.tar.zst` is copied
too, so the recipe unpacks it. A source with no `sha256 =` line stops the build. A vendor bundle is
named by a `sha256 =` line alone, and is checked like the rest.

**Old configure scripts.** A `config.guess` or `config.sub` older than automake's is replaced with
automake's, because an old one takes a musl system for a glibc one. Vendored Rust crates are left as
they are.

**The installed files.** Before packing, `kpkgbuild`:

- deletes libtool `.la` files;
- copies the licence files at the top of the source to `/usr/share/licenses/<name>/`. A licence kept
  anywhere else is for `build.sh` to install;
- applies the [size and language policy](../05-developer/writing-ports.md#size-and-language-policy);
- compiles the package's Python modules, because `/usr` is read-only to the programs that use them;
- runs the lint below.

[What kpkg does around build.sh](../05-developer/writing-ports.md#what-kpkg-does-around-buildsh) has
the details a recipe writer needs.

### The package lint

The lint reads the staged files just before they are packed. A broken rule stops the build, with
`ERROR: lint:`, the reason and the first 20 paths.

| Rule | Fails | Allowed |
|---|---|---|
| Layout | A path outside `bin`, `boot`, `etc`, `lib`, `sbin`, `usr` and `var`; anything under `usr/lib64`, `lib64`, `usr/etc`, `usr/var`, `usr/doc`, `usr/com`, `usr/lib/systemd`, `lib/systemd`, `etc/X11`, `etc/grub.d` or `etc/bash_completion.d` | `usr/local`, `run` and `var/run` in a `kdos-*` package |
| Readable | A file others cannot read | Set-id files, and a list of files that hold secrets, such as `etc/shadow` and `etc/sudoers` |
| Executable | A file in `usr/bin` or `usr/sbin` with no `x` bit | A few data files upstream installs there |
| World-writable | A path others can write, without the sticky bit | Nothing |
| Patch leftovers | `*.orig` and `*.rej` | `Cargo.toml.orig`, `package.json.orig` |
| pkg-config | A `.pc` file with no `Version`, with `/usr/local` or the build directory in it, with the tree's own link flags in `Libs`, or that `pkgconf` cannot resolve | |
| ELF | An executable stack, a text relocation, a library path into the build directory, `/tmp` or `/workspace`, or a relative one; a program that names `/usr/etc` or `/usr/var` | A short list of programs, flatpak's and OSTree's among them, that mean another directory by the name |

It also warns, without failing, about group-writable paths, objects without `BIND_NOW`, a plain
`/usr/lib` library path and an empty one. The exact lists of exceptions are in
`src/system/kdos-kpkg/lint.c`.
[Writing ports](../05-developer/writing-ports.md#what-the-package-lint-refuses) says how to fix each
finding in a recipe.

## Deciding what to rebuild

A build asks of every port whether anything changed since its package was built. Two hashes answer it,
and the [binary host](#the-binary-host) uses the same two.

### `E:` — the recipe hash

The recipe hash says what a package was built from.

- For a port with a `source =`, it covers every file in the port directory except the sources
  themselves, whose hashes are in the recipe already.
- For a port without one, KDOS's own programs, it covers the whole directory, and a port under `src/`
  adds all of `src/libs`. So an edit to one library rebuilds every port under `src/`
  ([Decisions](../01-philosophy/decisions.md#a-library-edit-rebuilds-every-in-tree-port)).
- `kfs.md` beside the recipe is never counted, nor is a `__pycache__` directory. Editing a note
  rebuilds nothing, though it does need `make book-stamp`.

A stray file counts. An editor's backup or a forgotten `kpkgbuild.new` in a port directory rebuilds the
port.

### `B:` — the build-config hash

The build-config hash says how a package was built: the architecture, the C library, the target
(`KDOS_TARGET`), the compiler and its version, and `CFLAGS`, `CXXFLAGS` and `LDFLAGS`. Packages are
interchangeable between machines only when it is the same.

It is read from the environment, not from a file. A plain shell sets none of these variables, so the
same compiler gives another hash there than in the build. The image therefore carries the build's
values in `/etc/kdos/chroot.env`, with the Rust, Go and CMake settings a build depends on, and
`kdos update` loads that file before every `kpkg` it runs. What it builds here matches the release's
packages.

### The three states

| Installed package | With `KPKG_STRICT_RECIPE=1` |
|---|---|
| Its recorded hash matches the recipe | Skipped |
| Its recorded hash differs | Rebuilt |
| It has no record | Skipped |

Every build phase sets the variable. Without it, as at a prompt, an installed package is always
skipped.

Only a direct `kpkgadd` leaves a package with no record. Rebuild such a package with
`kpkg install -f`.

The hash is taken when the build starts and recorded after the install. Edit a port while it builds
and the next run builds it again. The check covers dependencies as well as the ports you name.

## The package store

The package store keeps finished packages in `build/pkgstore`, and installs one again when nothing that
went into it has changed. It is off by default:

```sh
make build KDOS_PKG_STORE=1       # use the store
make build KDOS_PKG_STORE=check   # build anyway, and compare
```

A package is found by a key. The key covers the recipe hash, the build environment, what the bootstrap
phases built, and the exact package file of every dependency, direct or not. So a dependency that is
rebuilt into different bytes makes everything above it build again. So does switching
`KDOS_MAKE_BINHOST=1` on or off, which changes how packages are compressed. `kpkg install -f` never
reads the store.

`Reusing <pkg> from the store` marks a hit. `<pkg> links <owner> without declaring it` means the
package links a library its `depends =` does not reach: add the dependency. What the key cannot see is
in [Known gaps](../06-reference/known-gaps.md#the-package-store-keys-only-what-a-port-declares).

`70_image` deletes the least recently used packages until the store is within `KDOS_PKG_STORE_MAX`,
60 GB by default. On a KDOS machine you can also run `kpkg store gc build/pkgstore 40G` yourself.

### Check mode

`KDOS_PKG_STORE=check` builds every package the store could have given and compares the two. A
difference is written to `build/logs/pkgstore-check.log`, and the new package replaces the stored one.
It means the port is not reproducible, or reads something the key does not cover. `linux`, `python3`
and `libcamera` always differ.

## Reproducible packages

A package built twice from the same tree is byte-identical. That makes a signed binary host
meaningful, lets a [delta](#deltas) rebuild a package that still matches its hash, and lets you check a
package against its recipe:

```sh
kpkg verify --repro <pkg>
```

`kpkg` packs every archive itself, so no recipe has to take care of it:

| Setting | What would differ without it |
|---|---|
| `--sort=name` | The order of the files |
| `--mtime=@$SOURCE_DATE_EPOCH` | The time of each install; 0 when the variable is unset |
| `--owner=0 --group=0 --numeric-owner` | The builder's user id and name |
| `--format=gnu` | Access times in extended headers |
| `xz -9 -T0 --block-size=32MiB --no-adjust`, without `XZ_OPT` and `XZ_DEFAULTS` | The compressed bytes. The number of threads does not change them |
| `umask 022` | The modes of files created without one |

A package that is deleted right after its install is packed with `xz -0` to save time. Every package
that is kept, published or compared uses the setting above. Changing it changes every package's hash.

`script/env/common.env` fixes the rest for every build: `SOURCE_DATE_EPOCH=1735689600`, `TZ=UTC`,
`LC_ALL=C`, `-ffile-prefix-map` so that no build path gets into a program, and
`-Wl,--build-id=sha1`. Do not derive any of them from the clock, the machine or git. ccache is set up so
that a cached object is the one a compile would write
([The compiler cache](../05-developer/how-kdos-is-built.md#the-compiler-cache)).

Four packages are not reproducible. `linux` signs its modules, and each signature uses a fresh random
number. `python3` is optimised from a training run that is never quite the same twice. `libcamera`
makes a new signing key in each build. `emacs` stores two times of its own build in its preloaded Lisp image. See
[Known gaps](../06-reference/known-gaps.md#the-kernel-package-differs-between-two-builds-of-the-same-tree).

## The binary host

A **binary host** (binhost) is a directory of prebuilt packages with a signed index. Every release has
one that holds every port, and `kdos update` installs from it. You can also make your own:

```sh
kpkg keygen builder                      # once, on the machine that builds
kpkg index /repo --sign builder.key      # writes PACKAGES, PACKAGES.sig and a .sig per package
sudo cp builder.pub /etc/kdos/keys/      # on every machine that should trust it
sudo kpkg binhost /repo zlib             # install one package, or say why not
```

A prebuilt package is used only when three things equal this machine's: the architecture, the
[build-config hash](#b--the-build-config-hash) and the [recipe hash](#e--the-recipe-hash). There is no
"close enough". `kpkg binhost` says which one failed.

| Exit | Means |
|---|---|
| 0 | The package was installed, or with `--dry-run` would be |
| 1 | No match, so build it from source; also a failed install or wrong usage |
| 2 | Refused: no index, no trusted key, or a failed check |

At an ordinary prompt, every package of a release's binhost answers `different build config`, because
the shell lacks the build's flags. Use `kdos update`, which loads them.

**The index**, `PACKAGES`, is a text file with one block of lines for each package:

| Key | Value |
|---|---|
| `P:` `V:` `R:` `A:` | Name, version, release, architecture |
| `F:` `S:` `C:` | The file, its size and its SHA-256 |
| `I:` | The bytes it takes once installed |
| `B:` `E:` | The build-config hash and the recipe hash |
| `T:` | The description |
| `N:` | The ports of `ports/buildonly` it needs to run. Empty means none; no line means not measured |
| `O:` | On a [delta](#deltas): the package file it applies to |

### The binhost a build writes

```sh
make build KDOS_MAKE_BINHOST=1
```

keeps every package the build makes, puts them in `build/binhost/`, and signs the index with
`build/binhost-key/kdos-binhost.key`. The key is made on the first run and never replaced; keep it. The
directory also gets the public key, the catalogue Discover reads, and a
[release index](#the-release-index). You can serve it or copy it to a stick as it is, and name it with
`binhost =` in a machine's `/etc/kdos/update.conf`.

**Pass the flag on every build, a narrow one included.** On a `release/*` branch or a release tag,
`make build` refuses to start without it. A port rebuilt without it is not put in the
binhost, and the next image build then stops with `FATAL: /kdos/build/binhost is not this tree's build`.
It names each port that is *missing* (built without the flag) or *stale* (the file is not the package
that is installed). Rebuild those ports with the flag. For a port the tree does not install, move its
file and `.sig` out of `build/binhost`.

Packages of older recipes are moved to `build/binhost-superseded/`. `--fresh` removes nothing from the
binhost. A package file over 1,900 MiB fails the step, because a release cannot carry it.

### Signing

Signatures are Ed25519. One signature over the index covers every package, since the index holds each
package's hash. The separate `<file>.sig` is for a package that travels without its index
([Decisions](../01-philosophy/decisions.md#signing-the-index-not-every-package)).

Trust is a directory. Every `*.pub` file in it is a trusted key, up to 16. Copy a key in to trust it
and delete it to stop. There is no revocation list and no online check. Each kind of content has its
own directory:

| Directory | Trusted for |
|---|---|
| `/etc/kdos/keys` | Host packages, slot images and release indexes |
| `/etc/kdos/keys/packs` | Application packs |
| `/etc/kdos/keys/tree` | The ports tree `kdos update fetch` takes |

- A package with a bad signature is refused. One with no signature is installed, because packages you
  build yourself have none. `KPKG_REQUIRE_SIG=1` refuses both.
- `--insecure` skips the check and warns each time.
- A file may carry several signatures, one to a line, and one trusted line is enough. To change keys,
  sign with both for a while. `kpkg sign` replaces the file, so append the second line yourself.
- `kpkg keygen` writes the private key with mode 0600 and never overwrites one. A private key that others
  can read is refused.

A port built from source needs no signature: its sources are checked by hash.
[Signing and trust](security-model.md#signing-and-trust) covers the other keys of the system.

## Deltas

A delta is the difference between two packages. A machine that still has the old package downloads only
that:

```sh
kpkg delta zlib-1.3.2-1.tar.xz zlib-1.4-1.tar.xz
kpkg apply-delta zlib-1.3.2-1.tar.xz <delta> -o zlib-1.4-1.tar.xz
```

Keep the default name, `<new>--from--<old>.kdelta`: `kpkg index` recognises deltas by it.

A delta needs no signature. The rebuilt package must have the hash the signed index gives, and is thrown
away when it does not. `kpkg binhost` and `kdos update` use a delta only while the old package file is
still in their cache, and take the whole package when anything goes wrong.

## Slot images

A **slot image** is a whole root filesystem as a release built and tested it, in a form a machine can
write into its spare [root slot](../06-reference/glossary.md#root-slot). It is the first way an update
reaches a machine. It holds the [base](#the-base-image) alone; the applications you added are installed
over it.

[`kdos image`](../04-programs/kdos-command.md#kdos-image) makes, checks and writes images. An image is:

- a **manifest**, `kdos-image.manifest`, signed with the release key. It lists every file, link and
  directory with its mode, owner, time and SHA-256;
- **bundles** of file contents. `kdos-image-<V>.full.NNN` holds every file once, in parts under 2 GiB.
  `kdos-image-<V>.from-<P>.delta` holds what release `<P>` lacks, and every file under `etc/` and
  `var/`.

Only the manifest is trusted. Each file is hashed after it is written and kept only when the manifest
gives that hash, so a bundle needs no signature.

`kdos image unpack` does not format the slot. It keeps the files that are already right, copies what
the running system has, takes the delta for the running release, and reads the full bundle only for the
rest. **Then it deletes everything in the slot that the manifest does not name**, except `lost+found`
and other filesystems. It refuses first, with exit 3, when the slot holds
[data that is nowhere else](#what-the-arm-carries-into-the-slot).

A download that is cut off continues where it stopped. One that stays under 1,024 bytes a second for 60
seconds is started again, and three attempts that bring nothing end the run. What was written stays in
the slot, so the next run goes on from there.

An image leaves out `/home`, the pack store, `/dev`, `/proc`, `/sys`, `/run`, `/tmp`, `/mnt` and
`/media`, and the files under `/var/log`, `/var/cache` and `/var/tmp`. `kdos image` refuses a file that
has a file capability or an ACL, and a root in which the system's directories do not belong to root.

`script/release-image.sh` makes the image from the same root as the ISO and verifies it before it ends.
It leaves the live account `kdos` out, and adds an empty `/boot/efi`, without which an updated slot
would boot with no EFI partition mounted. See
[Cutting a release](../05-developer/developing.md#cutting-a-release).

## The release index

A release's updates are spread over several GitHub releases. The **release index**, `kdos-update.idx`,
says where each file is, and `kdos update` takes no file it does not name:

```text
# kdos-update-index 1
version v0.5
releases https://github.com/kunaldawn/kdos/releases/download
<sha256> <size> binhost-v0.5-01 zlib-1.4-1.tar.xz binhost/zlib-1.4-1.tar.xz
<sha256> <size> image-v0.5 kdos-image.manifest image/kdos-image.manifest
```

Each line gives the hash, the size, the GitHub release, the name there, and the path a machine asks for.
A release of `-` means the file lies beside the index, as in `build/binhost` or on a stick.

The index is signed, and is checked against `/etc/kdos/keys` before a line of it is read. Each file is
kept only with the size and hash its line gives. The binhost index and the image manifest must then pass
by their own signatures too. An index for another release than the one it is used for is refused.

## Publishing a release

This section is for whoever cuts a KDOS release. The steps, from the build to the upload, are in
[Cutting a release](../05-developer/developing.md#cutting-a-release).

`ports/publish --release <tag>` uploads a release as drafts and pre-releases, and
`ports/publish --release <tag> --publish` makes it public:

| GitHub release | Holds |
|---|---|
| `<tag>` | The ISO, `sources.sha256`, the signed recipe tree `kdos-ports.tar.xz`, the release index, `SHA256SUMS` with its signature, `kdos-release.pub`, and what the options below add |
| `binhost-<tag>-01`, `-02` … | The binhost, at most 1,000 files to a release, which is GitHub's limit |
| `image-<tag>` | The slot image |

| Option | Does |
|---|---|
| `--dry-run` | Hash and print everything, upload nothing, and write the notes to `build/release/<tag>/notes.md` |
| `--binhost <dir>`, `--image <dir>` | Where the two are; `build/binhost` and `build/release/<tag>/image` by default |
| `--no-binhost`, `--no-image` | Publish without one. Otherwise a release that lacks either is refused |
| `--sdk <path>` | Add the SDK image, which must carry the tag's version and commit |
| `--volumes <dir>`, `--full-iso <path>` | Add [the offline media](#the-offline-media) |
| `--withdraw <tag>` | Take a release back ([Withdrawing a release](../05-developer/developing.md#withdrawing-a-release)) |

**The `binhost-` and `image-` releases are public as soon as they are uploaded**, while the release
itself is still a draft. Uploads only add files, so an interrupted run can be started again.

These checks run before anything is uploaded:

- **The ISO must be the tag's.** Its `/ports/TREE` has to name the tag and its commit, and it must carry
  `/ports/RELEASE`, of at most 16 KiB. Only a build from a clean checkout of the tag, with no untracked
  files, gets that name. When the commit has several release tags, pick one with
  `make build KDOS_GIT_TAG=<tag>`.
- **The binhost must be the tag's.** Every port at the tag needs a package with its recipe hash, and
  every package must be the very file the build installed. Otherwise machines would compile from
  source, or run programs that were never tested together. `make release-check` runs the same test.

`--publish` then checks that the release is the one GitHub calls Latest, and that no second copy or
nameless draft of it exists.

The release notes are written from `ports/RELEASE` and the tag's own figures. The disk sizes in them are
worked out from the image, and are left out with a `FAILED` line when that is not possible.

## The offline media

The live ISO carries only the [base](#the-base-image). For a machine with no network, a release can
carry every package in two more forms. `make build KDOS_ISO_OFFLINE=1` makes them from the finished ISO
and binhost ([Developing](../05-developer/developing.md#the-offline-media)).

| Form | Use it |
|---|---|
| Application volumes, `kdos-apps-<tag>-NN-of-MM.tar` | Copy them as they are to a second stick of any format, FAT32 included. Do not join or unpack them |
| Full offline ISO, `kdos-full-<tag>.iso` | Write it to one stick, which starts KDOS and holds every package |

`kdos update` and the installer find them by themselves, unless `binhost =` in `update.conf` or
`$KDOS_UPDATE_BINHOST` names another place. They look on the stick the session started from, then on
each mounted disk: for `sources/binhost`, or for volumes at the top or in a folder named `kdos-apps`.
Mount the stick first, for example by opening it in Dolphin. A medium must be of the same release as the
machine; any other is passed over.

Every package is checked against the signed index, as it is from the network, so a changed volume
installs nothing.

- A missing volume costs only the packages in it, and an install that needs one names it. On a machine
  with a network, an incomplete set is passed over for the release's binhost.
- Games are in volumes of their own, at the end, so you can leave them out.
- `LICENCES.txt` says where the sources are, and which packages may not be sold.
- A volume is at most 2,040 MiB, which fits GitHub's and FAT32's limits. `KDOS_VOLUME_MAX` changes that.

GitHub holds no file of 2 GiB, so the full ISO is published in parts. To download and join them:

```sh
sh kdos-get-full.sh <tag>      # Linux; checks the signature and each part, and resumes
```

On macOS and Windows, join the parts by hand with the commands in the release notes, and compare the
result with `SHA256SUMS`.

## Updating a machine

```sh
kdos update                        # what is out of date, and what is on offer
sudo kdos update fetch             # take the newest recipes and indexes
sudo kdos update apply --mount     # write the new version into the other slot
```

`--mount` mounts the other slot for the run. Restart to use the new version. A version that does not
start is given up by itself, and
[Going back to the other slot](../02-user-guide/administration.md#going-back-to-the-other-slot) says how
to return to the old one yourself. Discover's Updates page updates in the same way, through
`kdos-sysupdated`.

[`kdos update`](../04-programs/kdos-command.md#kdos-update) lists every option and message;
[Updating](../../kfs/16-wiki/updating.md) goes through an update step by step. This section says what
happens underneath.

**`fetch`** downloads the signed recipe tree of the latest release and replaces `/ports` with it. It
then takes the release's [index](#the-release-index), and through that the binhost index and the image
manifest. Everything is verified before it replaces what was there, and a tree older than the installed
one is refused.

`/ports/TREE` names the release the tree belongs to, and that is how a machine finds its binhost. An
image built from no release tag names only a commit. Until it takes a published tree, it says
`no binhost is named`, and needs `binhost =` in `/etc/kdos/update.conf` to install anything prebuilt.
`tree =`, `image =` and `binhost =` there name other places for the three downloads.

**A package is out of date** when its version, or its release at the same version, is lower than its
recipe's. So a recipe whose package changes must raise `release =`, or machines that are updated package
by package never get the change. `testing/updatecompat.sh` checks that before a release; `ports/kept-v0.5`
lists the upstream ports whose old build still serves, each with the reason.

Nothing is downloaded until somebody asks, in Discover or with `fetch`. A nightly job rewrites
`/var/lib/kdos/update.json` from what is already there, for Discover to show. The last problem is kept
in `/var/lib/kdos/update.state`, and `kdos update check` prints it.

No installed machine has been updated from a published release yet
([Known gaps](../06-reference/known-gaps.md#the-update-path-has-not-been-run-against-a-published-tree)).

### The three lanes

`apply` writes the new version in one of three ways, and takes the first that can do it:

| Lane | Option | Writes |
|---|---|---|
| Image | `--image` | The [slot image](#slot-images) of a newer release, then the packages you installed, from that release's binhost |
| Binhost | `--binhost` | Each package that is behind, from the binhost |
| Source | `--source`, and only then | Each package that is behind, built on this machine |

A machine with one root slot has no spare slot, so it takes no image. It is updated in place, package by
package, and has no slot to go back to. `--in-place` does the same on a machine with two.

**Each package keeps the route it came by.** `/var/lib/kdos/origin` records `prebuilt` or `source` for
what you installed. An update builds the `source` ones here again and takes the others from the binhost.
It does not quietly compile a package you took prebuilt: it refuses, and says how many packages need a
source build.

**What you installed is carried over.** `/var/lib/kdos/world` lists it. The image lane checks, before it
writes anything, that the new release's binhost has all of it, and refuses when it does not. A package
the new release has no recipe for is the exception. The slot is written without it, it is named before
the write, and `kdos update check` goes on naming it under `dropped:`. It is installed again when a
later release brings it back.

Packages you keep [whole](#facets), with their development files, are kept whole.

In the binhost lane and the source lane, `musl`, `kdos-kpkg` and `kdos-base-files` go in first, so that
the new release's `kpkg` installs the rest. The source lane needs the network and can take many hours.

### Acquire, then arm

`apply` does two things, and can do one at a time:

- **`--acquire`** downloads, fills the spare slot and runs `kpkg check` on it. The slot is marked
  incomplete until it is finished, so a half-written one is never started. A slot that fails the check
  is not used.
- **`--arm`** copies your configuration into the slot, puts its kernel on the
  [ESP](../06-reference/glossary.md#esp), and has the next start try it.

The new version is kept once it has reached the login screen for a minute, or, with automatic login, a
desktop session that stayed up
([Counting and confirming](boot-and-init.md#counting-and-confirming)). Until then, `--acquire` refuses
to write to the other slot, which is the way back.

### Files KDOS ships from `fs/`

The files of the repository's `fs/`, such as `/etc/inittab`, the service scripts and KDOS's desktop
defaults, are in the package `kdos-base-files`. An upgrade replaces its files under `/usr`. Files under
`/etc` may be yours, so it treats them one by one:

| On the machine | What an upgrade does |
|---|---|
| You have not changed the file | Puts the new one in place |
| You changed it, and the default changed too | Leaves yours, and puts the new one beside it as `<file>.kdos-new` |
| You changed it, and the default did not change | Nothing |
| You deleted it | Leaves it deleted |
| The file is new in this release | Puts it in place |

In a directory whose name ends in `.d` the new file is the hidden `.<file>.kdos-new`, so that no program
reads both. `kdos update notes` lists the files that were kept.

The account files, `fstab`, `hostname`, `resolv.conf` and the parts of `/etc/skel` that hold the accent
are never touched. So a program that needs a new system account creates it in its own `postinstall.sh`.

Another package can ship `/etc` defaults in the same way: install them under
`/usr/share/kdos/etc-default/<package>/etc/`, depend on `kdos-kpkg`, and run
`/usr/lib/kdos/etc-defaults` from `postinstall.sh`. `kdos-kpkg` does that for `/etc/kpkg.conf`.

### What the arm carries into the slot

Each slot is a whole root. `/home` is shared, and so are the packs, which live in it. What the machine
keeps elsewhere reaches the new slot like this:

| What | How |
|---|---|
| A file under `/etc` you never changed | The new version's |
| A file under `/etc` you changed or added | Yours, with the new version's beside it as `<file>.kdos-new` when they differ |
| `passwd`, `group`, `shadow`, `gshadow`, `subuid`, `subgid` | Merged ([Account lists](#account-lists)) |
| `fstab` | Yours, with the slot's own root line; missing mount points are created |
| A service you switched on that ships switched off | Stays on |
| The world set, the package routes, and the state of Bluetooth, NetworkManager, accounts, SDDM, ALSA, cron, fingerprints, Thunderbolt, paired phones and the system's TPM keys; `/root`; `carry =` paths of `/etc/kdos/update.conf` | Copied |
| Files in `/usr/local` that no package owns | Copied. Where the new version has a file of that name, yours is beside it as `<file>.kdos-kept` |
| `/opt`, `/srv`, and the data of servers, virtual machines and root's containers | Shared by both slots |
| Anything else | **Stays in the old slot, and the update after the next erases it** |

A file you changed is recognised by its hash: `/usr/share/kdos/etc-pristine/` lists the files of each
release as it shipped them. The configuration is copied when the slot is armed, not when it is filled,
so a password you change in between is in it.

The shared directories are listed in `/usr/share/kdos/shared-data`: `/opt`, `/srv`, `/var/krb5kdc`, and
the directories of the servers and virtual machines under `/var/lib`, such as `libvirt`, `postgres`,
`samba` and `containers`. They live in `/home/.kdos/data`, and `kdos-bootctl carry-data` binds them in
place at each start. A directory that has its own `fstab` line, or that is a link, is left alone, and on
a machine with one slot they all stay where they are. Going back to the old version
does not take their contents back.

The first start of a new version copies there what only the other slot holds. Until everything is safe,
an update that would erase such a file is refused, and names the directory. So is one while the copy
runs, or before the restart that puts a directory copied in the background in use.
`kdos-bootctl carry-data --rescue` copies the files out, and
`sudo kdos update apply --drop-data` **erases them**.

### Account lists

The accounts of both sides are merged by name: every account of the machine, and every system account
only the new version has. An account you removed stays removed. The update can tell because each release
lists the accounts of its image in `/usr/share/kdos/accounts-pristine/`.

Your numbers are kept, and the new slot's files have the image's, so an account must have the same number
in every release. `ports/accounts` fixes them
([Account numbers](../05-developer/build-system.md#account-numbers)).

You join every new group the desktop needs. A new group names the live account `kdos`, and the first
start of the new version gives that membership to the account numbered 1000, except in `wheel`.

## Installing more software

```sh
sudo kdos update install [--prebuilt | --source] <port|group>
sudo kdos update remove <port>      # and what it brought that nothing else needs
kdos update groups                  # the groups, and what each would add
```

Add `--dry-run` to see what an install would do; that needs no root. Discover offers the same.

| Route | What it does |
|---|---|
| `--prebuilt` | Takes the port and everything it lacks from the release's [binary host](#the-binary-host). It is the default |
| `--source` | Builds the port here, and takes what it lacks from the binary host, or builds what that does not have. `--build-deps=source` builds all of it |

`install =` and `build-deps =` in `/etc/kdos/update.conf` change the defaults. In a source install the
recipe's `build.sh` runs as root
([The security model](security-model.md#software-a-person-installs)).

Every install keeps these rules:

- A package that is installed is not rebuilt. To change a port's route, install it again by the other
  one.
- When something it needs is out of date, the install refuses with `apply the system update first`.
- A prebuilt install takes only what the signed index covers. When something is missing from it, nothing
  is installed, and the message names the `--source` command. With no index on the machine, run
  `sudo kdos update fetch --binhost-only` first.
- Everything is downloaded and checked before anything is installed. Before the download, the install
  checks that it fits on the disk: the installed sizes from the index (`I:`), 128 MiB to spare, and the
  downloads too when they go to the same disk.
- A download that is cut off or stalls continues when you run the same command again. An install that was
  stopped keeps what it finished.
- On the live medium, packages go into memory and are gone at the restart. The downloaded files are
  deleted as soon as they are installed.

A prebuilt install brings what a package needs to run, not what it was built with. Ports of
`ports/buildonly` come only when the package's `N:` line in the index names them.

`--root DIR` installs into another root, prebuilt only. Options and messages are in
[`kdos update`](../04-programs/kdos-command.md#install-routes-and-groups).

### Building here

A machine installed from the image has no compiler and no headers. The first source install therefore
brings them, prebuilt:

1. the members of the `build-tools` group;
2. the ports of `ports/buildheaders` whose headers the port's dependencies include, such as
   `xorgproto`;
3. the development files of every package the port compiles against, by installing those packages again
   whole.

The third step sets the size of the download. Even a small port brings the whole kernel package, for its
headers: about 190 MiB, and 80 MiB for the compiler. The first KDE application brings about 600 MiB and
takes about 1.5 GB of the root. Later builds reuse all of it.

Before a build starts, its room is estimated as six times the largest source archive, plus the other
archives and 512 MiB, and a build that does not fit in `/var/cache/kpkg/work` is refused. It is an
estimate, and a build can outgrow it. A build that fails cleans up after itself; one that is killed
leaves its directory there.

To prepare a machine for compiling your own programs:

```sh
sudo kdos update install build-tools              # a compiler, and the C library's headers
sudo kdos update install --dev --deps qt6-qtbase  # and what a program against Qt needs
```

`--dev` alone restores the development files of the named packages only. Both stay across updates.

`kdos update remove` keeps what a source-built package's recipe names, because the next update builds it
again. `kdos update removable` lists what can go.

### Groups

A group is a named set of applications that you install in one step. `kdos update groups` lists them with
what each would add and its download size;
[Applications](../02-user-guide/applications.md#groups) says what is in each.

A group is not a package. Its members are installed as the ports they are, so a later change to the
group removes nothing from your machine. Groups are defined in `ports/groups`: a line
`group <id> <title>`, then the ports. An id must not be the name of a port.

The installer offers the groups too. What it could not install is listed in
`/var/lib/kdos/groups-pending`, and `sudo kdos update install --pending` installs it later.

## Vulnerability tracking

```sh
kdos cve              # every package
kdos cve openssl      # one package
kdos cve --json       # for a program
```

`kdos cve` reports each package that is older than the version in which a known security problem was
fixed. It compares version numbers, and does not look into the files. It needs no network, because the
data comes with KDOS in `/usr/share/kdos/secdb.txt`. `KDOS_SECDB` names another file.

The data is Alpine Linux's security database
([why Alpine's](../01-philosophy/decisions.md#alpines-security-database-not-nvd-or-osv)). The kernel's
comes from the Linux project's own CVE records, for the one series KDOS builds. Its count includes drivers
that KDOS's kernel leaves out.

Read a report with these limits in mind:

- **UNKNOWN is not clean.** The database does not carry a large part of the packages, nor a kernel of
  another series.
- A problem Alpine has not fixed does not appear.
- A fix that Alpine applied as its own patch is credited to the version it patched, so an unpatched
  package of that version looks clean. Check the upstream release when it matters.
- The report prints the age of the data, and warns after 180 days. New data comes with a new release.

A recipe whose name differs from Alpine's says so with a `secdb =` key. The table is written by
`src/system/kdos-tools/secdb/vendor.py`, with corrections for rows Alpine got wrong in
`corrections.txt` beside it. `ports/update --cve` asks repology.org about each port instead, one request
at a time.

### Bundled copies

Some programs carry a library inside them, which no package version shows. KDOS has two such cases:
AWS-LC in `iamb`, `termusic`, `chess-tui`, `mqttui`, `surfer`, `sniffnet` and `fractal`, and hidapi in
`kdeplasma-addons`. `src/system/kdos-tools/secdb/bundled.txt` lists them with their versions, and
`kdos cve` reports them under *bundled copies*. Alpine's database has neither library, so the report can
only say that they are not in it.

When a version bump changes a port's vendor bundle, update its line in that file in the same change.

## See also

- [How KDOS is built](../05-developer/how-kdos-is-built.md) — the build from clone to ISO
- [Writing ports](../05-developer/writing-ports.md) — the recipe format, and how to add a port
- [The build system](../05-developer/build-system.md) — how the phases run
- [Developing](../05-developer/developing.md) — build commands and releases
- [The ports catalogue](../06-reference/ports-catalogue.md) — every port, with its phase
- [The kdos command](../04-programs/kdos-command.md) — `kdos update` and `kdos cve` in full
- [Packs and boxes](packs-and-boxes.md) — the packaging of boxed applications
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#packages-and-recipes) — other distributions' ways

<!-- book-nav -->
---

*Part III — Architecture, chapter 15.* Previous: [14. The session](session.md) · [Contents](../README.md) · Next: [16. Packs and boxes](packs-and-boxes.md)
