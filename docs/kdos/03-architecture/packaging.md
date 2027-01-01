# Packaging

This chapter describes how software on the KDOS [host](../06-reference/glossary.md#host) is
organised, fetched, built, installed, verified and updated. It is written for two kinds of reader:

- administrators who want to know what `kpkg`, the KDOS package manager, does to their machine;
- contributors who are about to add or change a port, the directory that describes how to build
  one piece of software, and want to understand the machinery around the recipe.

If you administer a KDOS machine and do not build it, the sections you need most are
[Updating a machine](#updating-a-machine), [Installing more software](#installing-more-software),
[Groups](#groups), [Checking an installed root](#checking-an-installed-root) and
[Vulnerability tracking](#vulnerability-tracking). The rest explains the machinery behind them.

The chapter covers its subjects in this order:

1. the ports tree, and how its recipes are grouped into build phases;
2. the path of a source archive from the network to the port directory, through the package
   manager `kpkg`, into an installed package;
3. what a build checks, how the build decides what to rebuild, and how packages are made
   reproducible;
4. the signed binary host, binary deltas, and the signed images of a whole root slot;
5. updating a running machine, installing more software on it, and vulnerability tracking.

The chapter assumes the overview in [Architecture overview](overview.md). Three other pages cover
the ground next to it:

- [Writing ports](../05-developer/writing-ports.md) has the recipe format itself, key by key.
- [How KDOS is built](../05-developer/how-kdos-is-built.md) tells the end-to-end story of a build,
  from a fresh clone to a bootable image.
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#packages-and-recipes) compares this
  packaging with other distributions'.

Two kinds of application reach a KDOS machine, and this chapter is about the first. The natively
ported graphical applications, Chromium and LibreOffice among them, are ports like any other and
are packaged this way. So is the whole desktop: KDE Frameworks, Plasma and every KDE Gear
application are ports built from KDE's release tarballs. The applications in the box catalogue are
not packaged this way. They ship as read-only images run in a sandbox, a separate system described
in [Packs and boxes](packs-and-boxes.md).

## The ports tree

The ports tree is where KDOS keeps the instructions for building every piece of its software. You
need to know your way around it to add a program, change how one is built, or work out why a
package holds what it holds. Three words come up throughout:

- A **port** is a directory that describes how to build one piece of software.
- A **recipe** is the pair of files that make up that description.
- A **package** is what building a port produces: an archive that `kpkg` installs and records.

Every program on the KDOS host, the compiler and the kernel included, is built from a port. The
one exception is `kpkg` itself, which the bootstrap compiles before any recipe can be read (see
[The recipes under src/](#the-recipes-under-src)).

The build that turns ports into a system runs in numbered **phases**, from `00_cross` to
`70_image`. From `20_selfhost` onwards each phase runs inside the build
[chroot](../06-reference/glossary.md#chroot): the directory tree holding the system built so far,
which the build enters as its root. The phases are introduced under
[Phases, package lists and shelves](#phases-package-lists-and-shelves), and run as described in
[The build system](../05-developer/build-system.md#phases).

### What a port holds

A port holds two files:

| File | What it is |
|---|---|
| `kpkgbuild` | Declarative metadata: name, version, release, sources, hashes, dependencies. Parsed, never run as a script |
| `build.sh` | The build. Ordinary bash, run with the working directory set to the unpacked source |

A port may also carry:

- a `postinstall.sh` hook;
- `.patch` files;
- small files committed beside the recipe: upstream patch-level files such as `bash53-001`, data
  files such as the IANA registries, and local files such as the kernel configuration
  `linux/kdos.config`.

The upstream archives and vendor bundles a recipe names sit beside it once `make fetch` has run,
but git does not track them. [Where sources come from](#where-sources-come-from) explains how they
arrive.

The split into two files is deliberate, and each half has its own reason:

- The metadata is parsed, not executed, so reading a recipe runs no shell. Querying a thousand
  recipes is as cheap and as safe as reading a thousand configuration files.
- The build is a real script, so syntax checking, `shellcheck`, highlighting and diffing all work
  on it. No parser has to tell a heredoc (a block of text written inline in a shell script) in the
  build apart from the metadata's own syntax.

[Decisions](../01-philosophy/decisions.md#the-build-shell-lives-beside-the-recipe) gives the
reasoning in full.

A recipe's `depends =` line is the only dependency list. It names every port that must be
installed before this one builds, and it serves as the runtime dependency list as well. A recipe
has no separate list of build-only dependencies. What is build-only is said once for the whole
tree, by the file `ports/buildonly`. It lists the ports a build needs and a running system does
not. The base image's closure, the set of ports reached by following `depends =` lines outwards
from its starting ports, does not follow a dependency into one of them (see
[The base image](#the-base-image)).

### Repositories and shelves

A port repository is a directory that holds ports. There are five, all in the same format, and
`kpkg` searches them in this order:

| Repository (inside the build chroot) | In the tree | Recipes | What it holds |
|---|---|---|---|
| `/ports/core` | `ports/core/` | 2,471 | Upstream software, filed on 102 shelves |
| `/kdos/src/system` | `src/system/` | 10 | The package manager, the files of `fs/`, KDOS's own `kdos` command and tools, the packer, the box runtime, its init and its Wayland socket holder, the installer, and the two books: `kdos-doc`, the KDOS book on the image, and `kdos-kfs`, *KDOS from Scratch*, which is not on the image and installs with `sudo kdos update install kdos-kfs` |
| `/kdos/src/art` | `src/art/` | 8 | KDOS's own theme generator, icon themes, wallpapers, sounds, login screen, boot splash, offline add-ons and demo |
| `/kdos/src/desktop` | `src/desktop/` | 23 | KDOS's own Plasma code and data: the global themes and Plasma style, the settings pages, widgets, KWin effects and scripts, the KRunner runner, the Discover backend, the welcome pages, the kded module and the graphical installer |
| `/kdos/src/daemons` | `src/daemons/` | 7 | KDOS's own root daemons, and `kdos-mdnsd` |

That is 2,519 recipes in all (counted as directories holding a `kpkgbuild`).

A repository holds a port in one of two places: directly, as `<repo>/<name>/`, or one level down,
as `<repo>/<shelf>/<name>/`. The `src/` areas hold theirs directly. `ports/core` holds none
directly: every upstream port sits on a **shelf**, a directory named for its subject, such as
`ports/core/kde/kwin/`, `ports/core/fonts/noto-fonts/` or
`ports/core/python-net/python3-requests/`.

The shelves are a closed list, kept in the file `ports/shelves`. It has one line per shelf, which
gives the shelf's id, the source-archive volume that keeps its files, and what belongs on it.
[Writing
ports](../05-developer/writing-ports.md#choosing-a-shelf) gives the rules for choosing one.

A shelf is only where a recipe is filed. A port's identity is its bare name. `depends =` lines,
package lists, the package database, the binary host and the source index all name `kwin`, never
`kde/kwin`, and there is no recipe key for the shelf. Moving a port to another shelf therefore
changes nothing but its path (and the `.gitignore` line of the few ports ignored by path, which
spells the shelf).

Because the name is the identity, a name must be unique across the whole tree. `kpkg` resolves a
name by these rules:

- It looks the name up in each repository, first as `<repo>/<name>/` and then on every shelf.
- A name found at two paths inside one repository is an error that names both. It is never a
  choice between them. `kpkg`, `kdos update`, `kdos cve` and the version checker all stop on it.
- A port nested below its shelf is an error too.
- Across repositories, the first in the search order wins a name.

Two checks keep the tree in this shape. `testing/preflight.sh` refuses a tree in which any port
sits anywhere but `ports/core/<shelf>/<name>/` or `src/<area>/<name>/`, a shelf is missing from
`ports/shelves`, or a name is filed twice. The pre-push hook, a script git runs before it pushes,
makes the same checks of `ports/core` at the tip of every ref it pushes.

#### The search path, PORT_REPO

`PORT_REPO` lists the repositories `kpkg` may resolve against, in order. It holds at most eight;
an entry past the eighth is dropped with a warning. Shelves are never listed on it, because `kpkg`
finds them itself.

Its default comes from `/etc/kpkg.conf` and is the recipe tree a shipped image carries:
`/ports/core` and the four areas of `/ports/src` that hold ports. Which phases use that default,
and which change it, is as follows:

- `20_selfhost`, `30_foundation`, `31_compilers` and `70_image` use the default. Inside the
  build's chroot only `/ports/core` of those directories exists, so these phases resolve against
  `/ports/core` alone.
- `00_cross` and `10_bootstrap` do not use `PORT_REPO`. Their step scripts read recipes through
  `script/lib/port.sh`, which finds a name one shelf down in `ports/core` itself.
- The package-building phases from `40_lang` to `60_kernel` widen it in their environment files,
  `script/phases/<phase>/phase.env`:

| Phases | `PORT_REPO` |
|---|---|
| `40_lang` to `44_apps`, `60_kernel` | `/ports/core /kdos/src/system /kdos/src/art` |
| `50_desktop` | `/ports/core /kdos/src/system /kdos/src/art /kdos/src/desktop /kdos/src/daemons` |

Building KDOS's own programs is therefore not a special case anywhere in the build system. They
are ports like any other, found on a longer search path.

#### The files beside ports/core

Beside `ports/core`, the `ports/` directory holds files that describe the tree as a whole, and the
tools that work on the whole tree and not on one recipe:

| File | What it is |
|---|---|
| `shelves` | The closed list of shelves |
| `base`, `buildonly`, `groups` | What the installation medium carries, which ports only a build needs, and the named sets of applications a machine installs in one step (see [The base image](#the-base-image)) |
| `buildheaders` | The build-only ports whose headers other packages' headers include, which a build on an installed machine installs first (see [Building here](#building-here)) |
| `accounts` | The number every account of the image keeps, and every account a port makes, which the image carries as `/ports/accounts` for the installer's user-name check (see [Account numbers](../05-developer/build-system.md#account-numbers)) |
| `unbuilt` | The recipes no phase builds on purpose (see [Phases, package lists and shelves](#phases-package-lists-and-shelves)) |
| `RELEASE` | The release notes the image carries as `/ports/RELEASE` (see [Updating a machine](#updating-a-machine)) |
| `sources.idx` | The source index (see [Where sources come from](#where-sources-come-from)) |
| `fetch`, `publish` | Fetching sources, and publishing them and releases |
| `srclib.sh` | The library `fetch` and `publish` share |
| `releaselib.sh` | The [release index](#the-release-index)'s writer, shared by `publish` and the image phase |
| `update` | The upstream version checker |
| `hackage-vendor` | Writes Haskell vendor bundles |
| `fwupd-snapshot` | Packs a signature-checked snapshot of the LVFS firmware metadata as the `fwupd-snapshot` port's source |
| `Containerfile.fetch` | The Debian container that generates vendor bundles when the KDOS SDK's toolchains are not the tree's |
| `sdk.idx` | The pin of the KDOS SDK image `make build` and `make fetch` run in: `<sha256> <size> <release> <asset> <ref>` |

Each of these tools names a port by its bare name and finds it on any shelf.

### The recipes under src/

KDOS's own software is built from ports too, and this section says where they are and how they
differ from a port of upstream software. They live in the four `src/` areas that hold recipes.
Each directory there is a port whose recipe names no `source =`, because there is nothing to
download: the code lives in the port directory itself. Its `build.sh` compiles the code from
`$PORT_SRC` (the port directory; see [What a build verifies](#what-a-build-verifies)), usually
together with some of the shared libraries under `src/libs` (see
[The C libraries](../05-developer/c-libraries.md)).

Every port there sits exactly two levels below `src/`, at `src/<area>/<name>/`. The builds rely
on that depth: a recipe finds the libraries at `$PORT_SRC/../../libs`, and `kdos-installer`
compiles a file of its sibling `kdos-appbox`. The areas divide the programs by what they are:

| Area | Holds |
|---|---|
| `src/desktop` | KDOS's Qt, QML and KDE code and data for the Plasma session: settings pages, widgets, KWin effects and scripts, the Discover backend, theme packages and the graphical installer |
| `src/daemons` | Root daemons whose client is the desktop account |
| `src/system` | The package manager, the `kdos` command and its services, packs and boxes, and the installer |
| `src/art` | Themes, pictures and the programs that generate them |
| `src/libs` | The shared `libk*` C libraries; no recipes |
| `src/devtools` | The build orchestrator `kdosbuild` and the version checker `kdos-portup` behind `ports/update`; no recipes. They run on the build machine and are compiled on demand |

Four directories under `src/system` are special:

- `kdos-kpkg` is the package manager, and is compiled twice from the same sources. The bootstrap
  step `script/phases/10_bootstrap/120_kpkg.sh` cross-compiles it, because nothing can read a
  recipe before `kpkg` exists. `41_system` then builds it as a package, which adopts the
  `/usr/bin/kpkg` the step left unowned, so an update can replace it.
- `kdos-installer` is compiled twice from the same sources. The bootstrap step `130_kinstall.sh`
  compiles it first, for the trees before any package phase. `41_system` then builds it as a
  package; that phase's `src-system.txt` names it last. The package adopts the
  `/usr/bin/kinstall` the step left unowned (see [Who owns a file](#who-owns-a-file)), so the
  image and the binhost carry the package.
- `kdos-base-files` has no source of its own: its `fs` is a link to the repository's `fs/`, which
  it packages (see [Files KDOS ships from `fs/`](#files-kdos-ships-from-fs)).
- `kinstall-core` is the installer's one backend, and has no recipe of its own. `kdos-installer`
  compiles it into the terminal installer. The graphical installer in `src/desktop` runs that
  same binary headless, with no interface of its own, and reads its event stream. The two
  front ends therefore cannot disagree about what an install does.

When the build decides whether a port is current, it hashes a source-less port differently from
an upstream one: the port's whole directory, and all of `src/libs`, count as its recipe. The two
source-less ports in `ports/core`, `containers-common` and `musl-ldd`, hash their whole directory
but not `src/libs`. See
[`E:` — the recipe hash](#e--the-recipe-hash).

### Phases, package lists and shelves

The ports tree says how to build each piece of software. It does not say which pieces make up the
system, or in what order they are built. That is the job of the **phase package lists**. You edit
one whenever you add a port, because a recipe that no list reaches is never built.

There is one list per package-building phase directory under `script/phases/`. A list is either
one file, `packages.txt`, or a directory of files, `packages.d/`, whose `*.txt` files are read in
byte order as one list. A phase has one or the other, never both.

| Phase | List | Names | Installs |
|---|---|---|---|
| `20_selfhost` | `packages.txt` | 9 | 15 |
| `30_foundation` | `packages.txt` | 138 | 127 |
| `31_compilers` | `packages.txt` | 22 | 22 |
| `40_lang` | `packages.d/`, 13 files | 191 | 191 |
| `41_system` | `packages.d/`, 98 files | 1,080 | 1,080 |
| `42_graphics` | `packages.d/`, 53 files | 197 | 197 |
| `43_toolkits` | `packages.d/`, 55 files | 350 | 350 |
| `44_apps` | `packages.d/`, 62 files | 434 | 434 |
| `50_desktop` | `packages.txt` | 101 | 101 |
| `60_kernel` | `packages.txt` | 2 | 2 |

"Names" counts the port names a list writes. "Installs" counts the packages the phase installs
that no earlier phase did. Between them the lists name 2,515 distinct ports and install 2,519:
2,471 of the 2,471 in `ports/core`, and every recipe under `src/`.

Two things account for every recipe, so that none is left unbuilt by oversight:

- `ports/unbuilt` is where a recipe kept for `kpkg install` and built by no phase would be named.
  The orphan sweep removes such a port from the image if an earlier build left it installed. The
  file names none.
- `testing/bookcounts.py`, run by `testing/docscheck.sh`, refuses any other recipe that no list
  reaches. It also refuses a name in `ports/unbuilt` that a phase does install.

#### Names a list repeats

Where a list names more ports than it installs, the extra names are ports an earlier phase already
installed. They are named again so that one whose recipe changed is rebuilt at that point in the
order. A name may be written again only in the list's *order run*: `packages.d/00-order.txt`, or
the names a `packages.txt` gives ahead of its first shelf heading.

`30_foundation`'s order run has three parts, in this order, so that a changed recipe among them is
rebuilt before anything uses it (see [The base userland](#the-base-userland)):

1. the toolchain `20_selfhost` built (`fortify-headers`, `musl`, `gcc`, `binutils`);
2. the build tools recipes use without naming them in `depends =` (`make`, `file`, `muon`,
   `pkgconf`, the autotools, `bison`, `flex`, `cmake`, `meson`, `ninja`, `python3`, `perl`,
   `bash`, and the userland a `build.sh` runs in: `coreutils`, `grep`, `which` and `musl-utils`);
3. the rest of `20_selfhost`'s ports.

#### What a list may name

**From `30_foundation` on, a list names exactly the ports its phase installs.** Each port's
`depends =` still pulls in its dependencies, but every dependency the phase needs is either
installed by an earlier phase or named in the list itself. A phase therefore means what it says.
A port cannot drift into an earlier phase because something there started to depend on it, and a
list cannot reach forward into a later one.

`testing/phaseclosure.py`, which preflight runs, checks this for every phase. It names each port
that breaks the rule, with the phase that installs it and the phase that names it. It also refuses
a name that is not a port on the phase's `PORT_REPO`, a name listed twice, and a dependency that
only a later phase's `PORT_REPO` can resolve.

#### What each phase holds

The phases split the system by what a port's dependency closure reaches, not by subject. A port's
dependency closure is everything it depends on, directly or through its dependencies:

| Phase | Holds |
|---|---|
| `20_selfhost` | The C library, the compilers and the tools their builds run, rebuilt inside the chroot |
| `30_foundation` | Build systems, the Perl and Python interpreters, and the base libraries every later recipe builds with |
| `31_compilers` | LLVM and clang with their runtimes, Rust, Go, GHC, Zig, Node.js and Ruby, and the ports whose closure reaches one of them, such as `cargo-c`, `bindgen` and `pandoc`. They take most of the hours before `40_lang`, so `30_foundation` is a restore point in front of them |
| `40_lang` | Language modules and developer tools whose closure needs nothing past `31_compilers` |
| `41_system` | Everything whose closure reaches no graphics and no toolkit: services, networking, storage, the command line, codecs, and the science and hardware libraries |
| `42_graphics` | Ports whose closure reaches Wayland, X11, Mesa, cairo, pango, GStreamer, FFmpeg or PipeWire but no toolkit, other than ports nothing depends on that sit on an application shelf |
| `43_toolkits` | GTK, Qt, KDE Frameworks, wxWidgets, FLTK and Motif, and every library over them that something else depends on, the Plasma libraries KDE Gear applications link (`libplasma`, `kpipewire`, `plasma-activities`, `union` and the rest) among them |
| `44_apps` | Ports nothing depends on whose closure reaches a toolkit, and those on an application shelf whose closure reaches the graphics stack, the KDE Gear applications among them. The application shelves are listed in [Which phase lists a port](../05-developer/writing-ports.md#which-phase-lists-a-port) |
| `50_desktop` | Everything the desktop session is and no application needs to build: KWin, the Plasma shell and its daemons, SDDM, the desktop portal, the input method, KDOS's own Plasma code and daemons, and the meta ports. No port of `41_system` to `44_apps` names one of them in `depends =` |
| `60_kernel` | The kernel, `linux`, and `dwarves` for its BTF |

#### How a list is written

A list is a plain file: one port name per line, with `#` comments. The file opens with a banner,
which holds the KDOS name, the phase directory and its title, such as "41_system: System". After
the banner, comments do two jobs.

The first job is grouping, and **the lists are grouped by shelf**. The grouping exists for the
reader, and the build ignores it. How it is written depends on the kind of list:

- In a `packages.d/` directory each file is one shelf's ports and is named after it,
  `<shelf>.txt`, such as `41_system/packages.d/network.txt`, or one `src/` area's,
  `src-<area>.txt`. A file's banner repeats the shelf's line from `ports/shelves`.
- In a single `packages.txt` a heading between two rules, `# <shelf> — <description>`, opens each
  shelf's ports, in the order `ports/shelves` lists them. After the shelves a
  `# src-<area> — <description>` heading opens the ports of KDOS's own from that `src/` area, as
  `50_desktop`'s list does for `src-desktop` and `src-daemons`.
- The two shortest lists, `20_selfhost`'s and `60_kernel`'s, have no headings.

Two checks hold the grouping to the tree. Preflight refuses a `packages.d/` file that names a
port filed on another shelf, and `testing/phaseclosure.py` refuses a shelf's ports naming one an
earlier phase installs.

The second job is stating the constraint that pins a port's position, such as the build tools at
the head of `30_foundation`. A run of ports whose order a comment pins cannot be split across
shelf files. In a `packages.d/` directory it therefore lives in `00-order.txt`, which sorts ahead
of every shelf file and installs first, in the order written. `41_system` is the only phase with
that file, and it names no port: none of that phase's ports needs a pinned position.

#### Where the toolkits and the desktop build

The toolkits and the natively ported graphical applications build last among the userland phases,
in `43_toolkits` and `44_apps`. The desktop builds after them in `50_desktop`, because Plasma
links Qt and KDE Frameworks like any KDE application does.

Which KDOS code may link which toolkit is decided by its `src/` area:

- The code under `src/desktop` may link Qt 6, KDE Frameworks 6 and the Plasma libraries built on
  them, and nothing else from a toolkit.
- The code under `src/system`, `src/daemons`, `src/art` and `src/devtools`, every set-id file and
  every program `rcS` starts link no toolkit at all, so the login never depends on a GUI stack.

`testing/preflight.sh` reads the dynamic dependencies of every binary those ports install, and of
each library they name, in the built tree
(see [Principles](../01-philosophy/principles.md#the-desktop-is-kde-plasma)).

#### Order within a list

Order within a list matters. The orchestrator, the program that runs the build, hands the whole
list to `kpkgdepends`. That walks each name in turn and emits its dependencies before it, so a
name written earlier is installed earlier unless a dependency says otherwise. Each port in the
resulting order is then installed with `kpkg install`, which skips a package whose recipe has not
changed; see [Deciding what to rebuild](#deciding-what-to-rebuild).

How phases are discovered, entered and snapshotted is in
[The build system](../05-developer/build-system.md#phases), and
[The ports catalogue](../06-reference/ports-catalogue.md) lists every port by shelf, with the
phase that installs it.

### The group key

A recipe may also carry a `group =` key. It exists for version bumps: it tells the upstream
version checker which ports are released together and should move to a new version together. It
is a different kind of group from a shelf's grouping in a package list.

`kpkg` and the build never read the key. Two programs do: the upstream version checker,
`ports/update`, and `testing/preflight.sh`, which uses it for the shelf rule and the KDE release
sets below.

The checker offers related version bumps together. Two ports in the same group are offered as one
bump, and only when every member has the same newer version available upstream. Anything short of
that is not offered as a group. Each member that has a newer version is then reviewed on its own,
like a port with no group, and keeping a set of ports that must move in step together is left to
the reviewer.

Most ports need no key. The checker settles a port's group in this order:

1. A port in a KDE release set (below) is grouped by its set, by the rule preflight applies, ahead
   of any key.
2. Otherwise, a port with a key is in the group the key names.
3. Without a key, the checker derives a group from the first `source =` URL: two ports whose
   sources come from the same organisation on GitHub, Codeberg, sr.ht or a GitLab instance, at the
   same version, fall into one group.

In `ports/core`, 154 recipes carry the key, naming 23 groups between them.

- **Nineteen are pairs** taken from one upstream release: `glib` and `glib-introspection` carry
  `group = glib`, `python3` and `python3-tkinter` carry `group = python3`, `mesa` and
  `mesa-opencl` carry `group = mesa`, `webkitgtk` and `webkitgtk6` carry `group = webkitgtk`, and
  the same holds for `gcc-arm-none-eabi`, `gcc-riscv64-unknown-elf`, `limesuite`, `linux`, `mgba`,
  `nmap`, `qca`, `qscintilla`, `qwt`, `stlink`, `supertuxkart`, `texlive`, `tlp`, `util-linux` and
  `v4l-utils`.
- **`group = linux-firmware`** joins the ten firmware ports cut from one `linux-firmware`
  release: the `linux-firmware` meta, the eight vendor ports that split it and `firmware-map`.
- **Three are families** released together mostly from a host the derivation does not read: the
  Qt modules and PySide, fetched from `download.qt.io` except `qt6-qtmqtt`, which comes from
  GitHub, carry `group = qt6` (32 recipes) or `group = qt5` (11), and 60 Plasma modules carry
  `group = plasma`.

[Writing ports](../05-developer/writing-ports.md#steering-the-checker-from-a-recipe) covers the key
and the review it feeds.

A `group =` family is not a shelf either, but it usually lives on one. Every member of a group is
filed on the same shelf, so a bump offered as one group touches one directory. Preflight refuses a
group whose members sit on different shelves, with one exception, the KDE release sets below:

- `group = plasma` joins modules filed by what each one does (Spectacle on `graphics`, KWin on
  `kde`) into the one bump their release needs.
- `group = gear` is allowed across shelves in the same way. No Gear recipe carries a key: Konsole,
  filed with the shells, and the other Gear applications are one family by their source directory
  alone.

### KDE release sets

This section explains why every KDE port of one family sits at the same release, and what refuses
a tree where they do not. It matters whenever you change a KDE port's version.

KDE releases three families, each as one set built and tested together:

- KDE Frameworks, monthly;
- Plasma, in feature and bug-fix releases;
- the KDE Gear applications, three times a year with bug-fix releases between.

The members of a set depend on each other closely. Plasma's modules require each other at their
own version. Every Gear application is tested against the Gear libraries of its release. A
Framework from another month's release breaks the ABI the rest were built against. (The ABI, or
application binary interface, is the compiled-code interface a library presents to programs built
against it.) The tree therefore holds exactly one release of each family: Plasma 6.8.4, Frameworks
6.32 and Gear 26.12.0. A bump of a family is one change that moves every member and rebuilds them.

`testing/preflight.sh` enforces it. A port belongs to a family in one of three ways:

- by the release directory its source comes from on `download.kde.org` (`stable/plasma`,
  `stable/frameworks` or `stable/release-service`);
- by `group = plasma` or `group = gear`, for a member whose source is elsewhere;
- for the Frameworks, by sitting on the `kf6` shelf whatever its source.

The release a port belongs to is read from its version:

- A Plasma or Gear release is the first three components of the version and a Frameworks release
  the first two, so a respin such as 6.8.2.1 belongs to the release it fixes.
- Frameworks of another major version are a family of their own.
- Plasma's side releases (`plasma-wayland-protocols`, `kirigami-addons`) belong to none.

A tree that holds two releases of one family is refused, naming the ports on each. The check
proves itself first on `testing/fixtures/releaseset`.

KDOS is English only. The KDE ports that carry translation catalogues are built with
`-DKF_SKIP_PO_PROCESSING=ON`, so their catalogues are never compiled, and the
[size and language policy](../05-developer/writing-ports.md#size-and-language-policy) removes
every non-English catalogue and handbook a build installs anyway. The Region & Language settings
page sets the formats of dates, numbers, currency and paper, not the language; see
[Known gaps](../06-reference/known-gaps.md#every-program-speaks-english).

### Meta ports

A **meta port** gives one name to a set of ports. It installs nothing of its own: its recipe is a
`depends =` line and its `build.sh` the banner alone, so its package is empty and installing it
installs what it names. The KDE metas are KDE as `kpkg install` gives it to a machine:

| Meta | Names |
|---|---|
| `kde-all` | `kde-plasma` and `kde-gear` |
| `kde-plasma` | The Plasma session: KWin, the shell and its daemons, SDDM, the desktop portal, the input method, Discover, and KDOS's own Plasma code, art and daemons |
| `kde-gear` | The eight metas below |
| `kde-gear-core` | The applications every desktop starts with: Dolphin, Konsole, Kate, Okular, Gwenview, Ark, Spectacle, KDE Connect, their KIO workers, plugins and thumbnailers |
| `kde-gear-devtools`, `kde-gear-education`, `kde-gear-games`, `kde-gear-graphics`, `kde-gear-multimedia`, `kde-gear-pim`, `kde-gear-utilities` | The rest of KDE Gear, by subject |

Three things in the tree each answer a different question. The metas say what a machine gets. The
phase lists say what the build makes. `ports/base` says what the installation medium carries (see
[The base image](#the-base-image)). Every Gear application is named by exactly one `kde-gear-*`
meta, which preflight checks, so `kpkg install kde-gear` leaves none out and two metas never
fight over one.

A recipe's `depends =` line holds at most 128 ports (`KP_MAX_DEPS` in `libkpkg`). A recipe naming
more is refused, never read short: `kpkg` stops with `<port>: depends names N ports;
the limit is 128`, and preflight fails the same recipe before a build reads it. A dependency list
cut at the limit would leave its tail out of the install order with nothing to say so. That is why
all of Gear is eight metas under one and not one meta of some two hundred names.

### The base image

The base is the set of packages the installation ISO carries. This section says what is in it,
what is left out and how to install that, and how the build works the set out.

The build installs every port the phase lists name into `build/fs`. The ISO carries a subset of
them, the **base**. Every other package is built all the same, kept in the release's
[binary host](#the-binary-host) and installed from there on a machine that wants it (see
[Installing more software](#installing-more-software)). Three files in `ports/` and one script
decide the set:

| File | What it says |
|---|---|
| `ports/base` | The seeds of the set, listed below |
| `ports/buildonly` | The ports a build needs and a running system does not; the closure does not follow a `depends =` edge into one unless `ports/base` names it |
| `ports/groups` | Not part of the set: the named sets of applications a machine installs in one step (see [Groups](#groups)) |
| `script/lib/imageset.py` | Works the set out from the three files, and reports on it |

#### The seeds in ports/base

**`ports/base`** names the seeds: the ports the set starts from, before their dependencies are
added. Each line names ports (any number to a line), `phase <dir>` (every port that phase's list
names) or `src <area>` (every recipe under `src/<area>`). It names:

- the run time the system's scripts need: `musl`, `gcc` (for `libstdc++` and `libgcc_s`),
  `python3` and `perl`;
- KDOS's own ports: those of `src/system` by name, all but `kdos-kfs`, and the `art`, `desktop`
  and `daemons` areas whole;
- the Plasma session, which is `kde-plasma`'s list without the KDE wallpaper and Oxygen
  collections, the Chinese, Japanese and Korean input engines and `fcitx5-gtk`;
- the applications every desk pins, with the KIO workers, Dolphin plugins and thumbnailers they
  use, and ISO Image Writer (`isoimagewriter`), which opening an `.iso` file or the menu's burn
  route starts;
- the everyday programs beside them: `haruna` (the default video player), `kolourpaint`,
  `skanpage`, `filelight`, `kfind`, `kcharselect`, `kclock` and `kwalletmanager`, and
  `firefox-esr`, which the desks pin;
- the applications the live session works and plays with, one line each in admission order:
  `kwave`; eight KDE games (`kpat`, `kmines`, `ksudoku`, `kmahjongg`, `kblocks`, `kbreakout`,
  `knetwalk`, `kapman`); `gimp`; `calligra`; `kdenlive`; the retro set (`retroarch` with
  `libretro-core-info`, five cores and `retroarch-joypad-autoconfig`, `stella`,
  `dosbox-staging`); `kamoso` and `ktorrent`; `luanti`. When the image outgrows `KDOS_ISO_MAX`
  ([the size gate](../05-developer/build-system.md#the-image-ledger-and-the-size-gate)), the
  last line leaves first. Taking a line out changes no recipe hash, so it needs only `70_image`
  again;
- the accessibility ports: the Orca screen reader, BRLTTY and `liblouis`'s braille tables, which
  Meta+Alt+S and the welcome tour start (BRLTTY's service does nothing until `/etc/brltty.conf`
  names a display);
- the kernel and firmware, and the base userland with `plocate`, whose `locate` index
  `kdos-updatedb` rebuilds at every login and nightly;
- the login, networking, disks and filesystems, and the box stack;
- the hardware plumbing, with `adwaita-icon-theme`: Adwaita is in both KDOS icon themes'
  `Inherits`, and it is seeded here rather than by a `depends =` of `kdos-icons`, because
  `kdos-icons` builds in `41_system`, a phase before the `44_apps` that GTK puts Adwaita in;
- PipeWire, printing and scanning, and the archivers;
- the tools `70_image` runs on the stage: `squashfs-tools`, `erofs-utils`, `libisoburn`, and
  `tk`, whose `wish` runs `libisoburn`'s `xorriso-tcltk`;
- the fonts.

Ports reach the base through `depends =` too. For example, `kdos-tools` depends on
`wl-clipboard`, whose `wl-copy` and `wl-paste` are how `kdos-shot` and `kdos-share` reach the
clipboard.

#### The build-only ports

**`ports/buildonly`** lists:

- the compilers and their bootstraps, among them `clang`, `libclc` and `spirv-llvm-translator`,
  which Mesa compiles its Intel and NVIDIA kernels with and does not load; `compiler-rt`,
  `crubit`, `esbuild` and `typescript-go`, which Chromium builds with and does not run; and
  `binutils`;
- the build systems and generators: `cmake`, `meson`, `ninja`, `make`, `autoconf`, `automake`,
  `pkgconf`, `bison`, `flex` and the rest;
- the headers, protocol files and shader compilers a build reads: `vulkan-headers`,
  `spirv-tools`, `shaderc`, `boost` and others;
- the Python build backends, the font builders, and the documentation generators (`doxygen`,
  `python3-sphinx`, `asciidoctor` with `ruby`, `pandoc`, `typst`).

What it leaves out matters as much. These four are not listed:

- `llvm`, because Mesa loads `libLLVM`;
- `gcc`, whose package carries `libstdc++` and `libgcc_s`;
- `libtool`, which carries `libltdl`;
- `glslang`, whose library `libplacebo` links.

#### The script that works the set out

**`script/lib/imageset.py`** computes the closure of the seeds over each recipe's first
`depends =` line, not followed into `ports/buildonly`. Its modes:

| Mode | Prints or does |
|---|---|
| `--keep`, `--drop` | The installed packages a root's database holds inside and outside the set |
| `--sizes` | Their counts and bytes |
| `--why <port>` | The shortest dependency path from a seed to a port, or "not in the base" |
| `--ledger` | Every installed package with its bytes and that path, largest first; `70_image/088_ledger.sh` writes it to `build/image-ledger`, and `110_iso.sh`'s size gate prints it |
| `--check` | Refuses a name in any of the three files that is not a port, a phase or area that does not exist, and a group id that is a port's name; preflight runs it as "the installation medium's base names ports that exist" |
| `--verify` | Fails a kept package whose [run-time needs](#run-time-needs) only a package outside the base provides; `087_gates.sh` runs it on the stage |

`--seeds FILE` makes every mode read another seed file in `ports/base`'s syntax in place of
`ports/base`; `--why` then says "not in FILE". `ports/sdk` is one such file. It holds the seeds
of the KDOS SDK container image: the build's own tools and the toolchains `ports/fetch` vendors
with. `70_image/115_sdk.sh` writes their closure out of `build/fs` (see
[The SDK image](../05-developer/build-system.md#the-sdk-image)). Preflight runs
`--seeds ports/sdk --check` as well.

#### Proving that nothing needed was trimmed

`depends =` names a port's build and run-time needs alike (see
[What a port holds](#what-a-port-holds)), so without `ports/buildonly` the closure would follow
every recipe into the compiler it was built with. **A port listed there must be nothing a program
on the image runs or loads.** If one were, the image would carry a program whose library or
interpreter is missing. The image gates prove the rule after the trim:

- `087_gates.sh`'s linkcheck and entrycheck fail the image when a `DT_NEEDED` or a `#!` in it
  resolves to a package that went. A `DT_NEEDED` is the entry in a program or library file that
  names a shared library it loads, and a `#!` line is the first line of a script, naming the
  interpreter that runs it.
- `imageset.py --verify --full /kdos/build/fs` fails the image when a kept package's recorded
  [run-time needs](#run-time-needs) (its sonames, interpreters, QML and Python imports and
  `runtime =` words) are met only by a package of `build/fs` the stage dropped. That is the one
  check that sees a QML module or a Python import.

A package installed before needs were recorded has no record and is reported as unmeasured, not
failed. For such a tree the proof is `kpkg needs --scan` over `build/fs` followed by
`--verify --needs` (the commands are under [Run-time needs](#run-time-needs)). Measured that way
on the build tree, every recorded need of the base's packages, every QML and Python import among
them, is met inside the base or by nothing at all (the modules a host program registers
in-process).

This is why `glslang` is not on the list, since `libplacebo` links `libglslang`, and why
`ports/base` names `tk`, since `xorriso-tcltk` in `libisoburn` starts with `#!/usr/bin/wish`.

#### How big the base is

Measured on the build tree (`imageset.py --sizes` and `--ledger`), the base is 906 of 2,446
packages and 5.5 GB of their 49.5 GB of files. It is about 4.6 GB once the development and
documentation facets are left out, which is what the ISO's root holds before compression. (A
[facet](#facets) is a class of a package's files, such as its headers and static libraries.)

With every facet counted, the largest are `gcc`, `llvm`, Firefox ESR, Qt WebEngine, the kernel,
Qt Declarative, `firmware-intel` and Mesa. `gcc` is 0.34 GB, of which the run-time libraries every
C++ program loads are about 10 MB and the compiler, its drivers and its static libraries the
rest.

The base takes six of `linux-firmware`'s eight ports: `firmware-intel`, `firmware-amd`,
`firmware-mediatek`, which holds the Marvell and Texas Instruments Wi-Fi firmware too,
`firmware-realtek`, and `firmware-qualcomm` and `firmware-broadcom` for the
Wi-Fi and Bluetooth of most other laptops. They are about 0.36 GB between them. Beside them it takes
`firmware-nvidia-live`, 42 MB of `firmware-nvidia`'s files. It leaves the
rest to `kdos firmware sync` (the bytes of each are in
[linux-firmware's note](../../../ports/core/boot/linux-firmware/kfs.md)).

#### What the base leaves out

What the base leaves out is one install away, prebuilt from the binhost:

| Left out | Installed with |
|---|---|
| The compilers and build tools | `kdos update install build-tools` (a group, below), which also restores the development files of `gcc`, `musl` and `linux`: a working `cc` with the C library's and kernel's headers |
| Chinese, Japanese and Korean input and fonts | the `lang-zh`, `lang-ja` and `lang-ko` groups |
| The rest of KDE Gear: torrents, remote desktop, Samba sharing, online accounts, Sweeper, KSystemLog, the Help Center and the others | the `kde-network`, `kde-system` and `kde-*` subject groups |
| The KDE wallpaper collection and Oxygen | the `kde-artwork` group |
| *KDOS from Scratch*, the build book | `sudo kdos update install kdos-kfs` |
| OpenCL | `kdos update install mesa-opencl`, Mesa's rusticl with clang |
| Firmware for NVIDIA GPUs, the Cirrus Logic and TI speaker amplifiers of some laptops and the less common hardware | `sudo kdos firmware sync`, which installs the vendor ports this machine's devices and kernel log ask for; `--all` installs all of them, and `kdos update install linux-firmware` is the same |

Qt WebEngine is in the base because Skanpage, the scanning application, depends on it. The Help
Center, which also needs it, is left to the `kde-system` group, and `kdeplasma-addons` is built
without the two widgets that would need it, the dictionary and the web browser. The base keeps
Samba's client libraries, because `kio-extras`' `smb:` worker links `libsmbclient`.

#### How the build trims to the base

**The base is made from a stage, never from `build/fs`.** The stage is a working copy that the
trim can change while `build/fs` stays whole. Under `KDOS_IMAGE=base`, the default, every
`70_image` step from `017_stage.sh` on runs chrooted in an
[overlay](../06-reference/glossary.md#overlay) whose lower layer is `build/fs`, read and never
written; the changes go to `build/image-upper`.

`017_stage.sh` does the trim:

1. It starts from an empty upper layer, and refuses to run unless `/` is that overlay.
2. It `kpkg remove`s every installed package outside the closure in one run, so the index
   triggers rebuild the caches once for the trimmed tree.
3. Once the set is the base, it runs `kpkg facets --strip` over the stage, so the ISO carries the
   run-time [facet](#facets) of each package, about 0.95 GB fewer bytes.
4. It writes `FACETS=run` into the stage's `/etc/kpkg.conf`, so every later install on the medium
   or on a machine installed from it leaves the same files out. `build/fs` keeps `FACETS=all` and
   every file.

The cleanup, the orphan sweep, the caches, the gates, the initramfs and the ISO all run on the
stage, and `build/fs` keeps every package for the next build and the binhost. The mechanics are
in [The build system](../05-developer/build-system.md#the-image-stage).

`make build KDOS_IMAGE=full` skips the trim and makes the ISO from `build/fs` whole: the medium
for a machine that installs with no network, and for the rig.

A machine installed from the base installs anything else from the binhost of its own release, so
**a release's base ISO and its binhost are one unit**: the binhost's packages were built against
exactly the base that ISO carries.

## Where sources come from

A recipe says how to build a program, but the source code of an upstream program is not in the
KDOS repository. This section explains where that source is kept, how it reaches your checkout, and
how the build knows each file is the right one. It matters the first time you build, and whenever
a recipe starts to use a new file.

Every upstream file a recipe uses is named by a `sha256 =` line in its `kpkgbuild`. A SHA-256
hash is a checksum: a short value computed from a file's contents, which changes if any byte of
the file changes. That hash is the file's identity: any copy that hashes to it is the right file,
wherever it came from. Git carries the recipes and a few small hashed files committed beside them,
such as bash's patch-level files. Every other hashed file, the upstream archives and the vendor
bundles, is fetched.

`make fetch`, which runs `ports/fetch`, puts every hashed file that git does not track into its
port directory. It is the only step that uses the network. `make build` reads nothing but port
directories, so a tree fetched once builds offline indefinitely. For each file, `ports/fetch`
stops at the first copy that verifies, looking in this order:

1. the port directory itself;
2. the local cache, `ports/.srccache/sha256-XX/<hash>` (`XX` is the hash's first two hex digits),
   hard-linked into the port directory;
3. the KDOS source archive,
   `https://github.com/kunaldawn/kdos/releases/download/sources-<N>/<asset>`, where
   `ports/sources.idx` gives the release tag and the asset name for each hash; a hash the index
   does not name skips this step;
4. the recipe's own `source =` URL upstream;
5. for a port's own vendor bundle only, generating it again.

Whatever verifies is entered into the cache, so switching branches downloads nothing twice.

### Vendor bundles

A **vendor bundle** is a port's language dependencies (Go modules, Rust crates, Python or Haskell
packages) packed as `<name>-vendor-<version>.tar.xz`; 179 ports carry one. It has a `sha256 =`
line but no `source =` URL. When no copy exists anywhere, it is therefore generated, not
downloaded. The generation runs inside a container whose toolchains are the tree's: the KDOS SDK
when its labels say so, else the `kdos-fetch` container that `ports/Containerfile.fetch`
describes.

Four of them, pdfium's, LibreOffice's, LibrePCB's and Surfer's, `ports/fetch` cannot generate.
They are made by hand, and when no copy exists the fetch fails.
[Vendoring](../05-developer/writing-ports.md#vendoring) covers both kinds, the hand-made ones
under [A bundle no tool writes](../05-developer/writing-ports.md#a-bundle-no-tool-writes).

### The source archive

The source archive is the project's own store of the upstream source files the recipes name. It
is the third place the fetch looks, ahead of the upstream URL. It is a run of numbered GitHub
pre-releases on `kunaldawn/kdos`, the volumes `sources-1`, `sources-2` and on, titled by the first
and last shelf they hold. `ports/shelves` gives each shelf its volume, and a volume holds the files
of a run of shelves in sorted order. Each is a pre-release and never "latest", so the repository's
latest release is always a KDOS system release.

A file stored in a volume is an asset. Its name and place follow these rules:

- An asset carries its shelf and the file's own name, such as `archiver--zstd-1.5.7.tar.gz`. When
  that name is already taken in the volume by other bytes it is `<shelf>--<port>--<file>`, and
  then `<shelf>--<port>--<hash12>--<file>`.
- A file only old history names is `attic--<file>` in the highest volume.
- A volume holds at most 1,000 assets. A file whose volume is full goes to the lowest-numbered
  volume with room, or opens a new one, and the index records where.
- GitHub turns every character outside `[A-Za-z0-9._-]` into a dot and a run of dots into one, so
  `libsigc++2` is stored as `libsigc.2`, and the index records the name GitHub stored.
- A file larger than 1,900 MiB, near GitHub's 2 GiB limit per asset, is stored in parts
  `<asset>.part01` onwards. `ports/fetch` downloads each part, checks it against its own hash,
  joins them and checks the whole. For a moment the parts and the joined file are on disk
  together, so a split file needs about twice its size free: 10 GB for the 4.96 GB TeX Live tree.

#### The index, sources.idx

The committed index `ports/sources.idx` tells the fetch where in the archive each file is. It
starts with the line `# kdos-sources-index 2` and has one line per file,
`<hash> <tag> <asset> <port>/<file>`, with `parts=<N>:<h1>,…` after it for a split file.

A `<tag>` is `sources-<N>`, or `src-<shelf>` for a file in the archive's older layout of one
release per shelf. Such a file fetches the same way until `ports/publish --rehome` moves it into a
volume; the committed index holds no such line.

An index without that first line is not read at all, and every file then comes from upstream.
Whatever the name or the release, a file is used only once it hashes to the recipe's `sha256 =`.

#### What the archive keeps

Nothing in the archive is replaced, and an asset is removed only by two explicit maintainer
commands:

- `ports/publish --rehome` moves a file to the volume and name of the shelf its port now sits on.
  It deletes the old copy only after the new one is verified and the index is pushed.
- `ports/publish --orphans --prune=yes-delete` deletes files no current recipe, no recipe at any
  `v*` tag and no freeze list names.

A checkout years old therefore finds the exact bytes it was written against even after the
upstream host has gone, fetched with the newest index through `ports/fetch --tree`.

The current `ports/core` recipes name 2,903 distinct hashed files over 102 shelves, the largest
shelf, `python-libs`, naming 88. Git tracks 45 of them, small files beside their recipes, and the
other 2,858, about 39.7 GiB, are fetched. The index names those 2,858 and five of the tracked
files, in five volumes. Stored by hash, a file several ports use is one asset, in the volume of
the first shelf that names it; the LLVM monorepo tarball, for example, is shared by eight ports.

### Fetch commands and settings

The commands and settings:

| Command or variable | Does |
|---|---|
| `make fetch` | Fetch and verify everything; generate missing vendor bundles in the `kdos-fetch` container |
| `make fetch-check` | Offline (`ports/fetch --check`): list each archived source that is missing or corrupt, download nothing, exit 1 if any is |
| `ports/fetch [port…]` | Fetch only the named ports |
| `ports/fetch --tree <dir> [port…]` | Fetch for another checkout's `ports/core`; never generates a vendor bundle |
| `KDOS_SOURCES_BASE=` (empty) | Skip the archive and go straight to upstream |
| `KDOS_SOURCES_BASE=<dir>` | Read the archive from a directory laid out as `<tag>/<asset>`, such as an archive disk, with no network |
| `FETCH_JOBS=N` | Fetch up to N ports at once: 1 by default for `ports/fetch`, 8 for `make fetch` and `make fetch-check`, which pass it through |
| `KDOS_SOURCES_REPO` | The archive repository (default `kunaldawn/kdos`) |
| `KDOS_SOURCES_INDEX` | The index to read (default `ports/sources.idx`); only format 2 is read |
| `KDOS_SRCCACHE` | Move the cache, for example to share one between checkouts |
| `KDOS_FETCH_HOST=1` | Do everything in one pass on this host, generating bundles with its own toolchains |

An empty file or a hash mismatch is always refused, and a corrupt cache entry is deleted. A file
whose recipe carries no hash yet, as after a `version =` bump, can only come from upstream, and a
vendor bundle with no hash is generated.

### Adding a source to the archive

The contributor's side of this is adding a new source to the archive. Two things are involved:

- `ports/publish` uploads the file and writes its index line.
- An opt-in pre-push hook (`script/hooks/pre-push`, enabled with
  `git config core.hooksPath script/hooks`) refuses a push whose recipes name a hash that the
  pushed `ports/sources.idx` does not, or whose file, or any of whose parts, the archive does not
  answer for.

Both are described in [Writing ports](../05-developer/writing-ports.md#publishing-sources); the
fetch flow, step by step, is in [Developing](../05-developer/developing.md#where-sources-come-from).

### Fetching sources on a machine

The sections above are about a checkout of the repository. This one is about an installed KDOS
machine that builds a package for itself.

An installed machine has the recipe-only tree at `/ports` and no source, except the hashed files
a bare `source =` entry names that are not archives, such as fastfetch's `config.jsonc`: no URL
and no archive serves those, so the image keeps them beside their recipes. It builds an update with
`kpkg`, which fetches what it needs itself. `kpkg fetch <pkg>…` takes every `sha256 =` file the
port directory and `SOURCE_DIR` do not hold, in the order `ports/fetch` uses:

1. the archive, at the release and asset the tree's own `sources.idx` names;
2. the `source =` URL that names the file upstream.

A few rules govern what it keeps and where:

- A file split into parts is fetched part by part, each part checked against its own hash.
- A copy is kept in `SOURCE_DIR` only once it hashes to the recipe's `sha256 =`; any other copy is
  deleted.
- A file no `source =` entry names, such as a vendor bundle, is also linked into the port
  directory. The port's `build.sh` opens it there as `$PORT_SRC/<file>`, and only the extraction of
  a `source =` entry looks in `SOURCE_DIR`.
- `KDOS_SOURCES_BASE` means what it means to `ports/fetch`: unset is the published archive, empty
  skips the archive, and a directory is an archive disk laid out as `<tag>/<asset>`.

`kpkg fetch` ends with one of these exit codes:

| Exit | Meaning |
|---|---|
| 0 | Every source is present |
| 1 | A source could not be had: no copy verified, or neither the archive nor a `source =` URL names it (a vendor bundle the archive lacks) |
| 3 | No copy could be reached at all: the network is down |

`kpkg fetch --size <pkg>…` downloads nothing. It reports how many bytes a fetch would download.
For each file the fetch would download, it asks the same URLs in the same order for the
`Content-Length` of their final response (`curl -sIL`, 15 seconds a request; a file in parts is
the sum of its parts). It prints `<file> <bytes>`, or `<file>
?` when no copy answered with one; a file two of the ports share is printed once. The size is a
server's word, not a verified one. It is what `kdos update` reckons a build's space from before
its sources are here. Its exit status is the table's, 1 meaning a size is not known.

A build fetches on its own only with `KPKG_FETCH=1`.
[`kdos update apply`](#updating-a-machine) sets it, so that a dependency a new tree adds has its
sources fetched as `kpkg install` reaches it. Without it a missing source fails the build. That is
deliberate: `make build` runs with no network, and a build that downloaded on its own would stop
being a build of the fetched tree.

## kpkg

`kpkg` is the KDOS package manager. You meet it whenever software is built, installed, removed or
checked, whether you type the command yourself or `kdos update` runs it for you. This section is
the reference for its names, commands, options and settings.

`kpkg` is one C program that does several jobs:

- it builds ports;
- it installs and removes packages;
- it resolves dependencies, which means working out what else a package needs and in what order
  to install it;
- it signs and verifies binary packages (packages that are already built);
- it makes deltas, files that hold only the difference between two versions of a package.

It is one binary that answers to five names. The `kdos-kpkg` package installs it as
`/usr/bin/kpkg`, with the other four names as symbolic links: small files that point at another file. What the
program does depends on the name it was run as:

| Name | Does |
|---|---|
| `kpkg` | The front end, with the commands below |
| `kpkgadd` | Install a prebuilt package file: `kpkgadd [-f] [--root <path>] <file>`; `-f` skips the [conflict scan](#who-owns-a-file) and leaves a contested path claimed by both packages |
| `kpkgbuild` | Build the port in the current directory into a package without installing it |
| `kpkgdel` | Remove packages: `kpkgdel [--root <path>] <package>…`; it also drops each removed package's line from the root's world set and origin record (see [Upgrades and removals](#upgrades-and-removals)) |
| `kpkgdepends` | Print the resolved install order, and nothing else: `kpkgdepends [--root <path>] <package>…` |

The `kpkgbuild` command shares its name with the recipe file it reads. This chapter says "the
`kpkgbuild` file" where the file is meant.

The front end, `kpkg` itself, takes these commands. The letter in brackets after `install`,
`remove` and `list` is a short form of the command:

| Command | Does |
|---|---|
| `install <pkg>…` (`i`) | Build and install packages with their dependencies |
| `remove <pkg>…` (`r`) | Remove packages |
| `list [--root <path>] [--json]` (`l`) | List installed packages |
| `info [--root <path>] [--json] <pkg>` | For an installed package, its version, release, licence (the recipe's `license =`) and file count; for one that is not installed, the recipe's description, licence and `depends =` list |
| `check [--root <path>] [--brief] [--log <file>] <pkg>…` or `check … --all` | Compare the root with what was installed; see [Checking an installed root](#checking-an-installed-root) |
| `facets --strip [--root <path>] [<pkg>…]` | Remove installed packages' development and documentation files, every package's when none is named; see [Facets](#facets) |
| `facets --list [--root <path>] <pkg>` | Print what a package was installed without, or `<pkg>: every facet installed` |
| `needs [--resolve \| --scan] [--root <path>] <pkg>` | Print what a package needs at run time as its install recorded it; `--resolve` names the installed package providing each edge and exits 1 when nothing provides one, `--scan` measures it from the installed files without writing; see [Run-time needs](#run-time-needs) |
| `meta <pkg or portdir>` | Print the recipe's metadata as shell assignments, which `ports/fetch` reads |
| `recipe-hash <pkg or portdir>…` | Print `<hash> <argument>` for each, the recipe hash a binhost stanza carries as `E:`; exits 1 when any is not a recipe. `ports/publish --release` hashes the tag's tree with it; see [Publishing a release](#publishing-a-release) |
| `fetch [--size] <pkg>…` | Download each source the port directory and `SOURCE_DIR` lack, or with `--size` print the size each would download; see [Fetching sources on a machine](#fetching-sources-on-a-machine) |
| `verify <pkg>` | Build the current recipe and a candidate written beside it as `kpkgbuild.new` (with an optional `build.sh.new`), then compare the two packages; exits 0 when their payloads match, 1 when they differ, a build fails or there is no `kpkgbuild.new` |
| `verify --repro <pkg>` | Build the same recipe twice; exits 0 only when the two packages are byte-identical. Either form leaves the two packages at `/tmp/kpkg-verify-0.tar.xz` and `/tmp/kpkg-verify-1.tar.xz` |
| `keygen <name>` | Make an Ed25519 signing key pair |
| `sign <file> <key>` | Write `<file>.sig`, one signature over any file, which `verify-pkg` checks; a release's `SHA256SUMS` is signed this way |
| `index <dir> [--sign <key>] [--buildonly <file>]` | Write `PACKAGES` for a directory of packages, optionally signing it and every package; with `--buildonly`, each measured package's `N:` line |
| `verify-index <dir>` | Check `PACKAGES` against the trusted keys |
| `verify-pkg <file>` | Check `<file>.sig` against the trusted keys |
| `delta <old> <new> [-o <file>]` | Write the difference between two packages |
| `apply-delta <old> <delta> -o <new> [--expect <sha256>]` | Rebuild a package from a delta; with `--expect`, delete the result and exit 1 unless it hashes to the given SHA-256 |
| `binhost [--root <path>] <dir> <pkg> [--dry-run] [--insecure]` | Install a prebuilt package if it matches this machine exactly; `--dry-run` checks and installs nothing. An unknown option, a second port or a missing operand is refused with exit 1 |
| `store gc <dir> <max-size>` | Shrink a [package store](#the-package-store) to a size such as `60G`; see [Eviction](#eviction) |
| `help` | Print usage |

### Help, errors and exit codes

`kpkg` keeps the command-line convention of every KDOS program
([The kdos command](../04-programs/kdos-command.md#synopsis)). An exit code is the number a
program hands back when it ends, which a script reads to learn whether it worked.

- `kpkg help`, `--help` and `-h` print the usage on standard output and exit 0.
- `-V` and `--version` print `kpkg <version>` and exit 0.
- A usage error prints on standard error and exits 2. A bare `kpkg` prints the usage there.
- An unknown command prints `kpkg: unknown command '<word>' — try: kpkg help`, with no usage text.

The options may also come before the command word, as `kpkg [--root <path>] [-f] <command> …`.
Each of these mistakes in that position prints one line and exits 2:

| Mistake | Message |
|---|---|
| A `-` word that the usage does not list under Options | `kpkg: unknown option '<word>' — try: kpkg help` |
| A `--root` with no path after it | `kpkg: option '--root' needs a path — try: kpkg help` |
| An install-only option before any command but `install` | `kpkg: option '<word>' is for install only — try: kpkg help` |
| A leading `--root` before a command that reads no root | `kpkg: option '--root' is not for '<command>' — try: kpkg help` |

A command missing its operand prints its own usage line on standard error and exits 2. The
exceptions are `install`, `remove`, `fetch` and `binhost`, which exit 1. Those four are what an
installed machine's `kdos update` runs, and the statuses it reads stay what that release knows.

`list` reports a `--root` it cannot use, and exits 1:

- A `--root` that is not a directory prints `no such directory: <path>`.
- One it cannot reach for another reason, such as a parent it may not search, prints
  `cannot read <path>: <reason>`.

A directory with no package database lists nothing and exits 0, as a fresh sysroot does. A
sysroot is a directory standing in for a target's root filesystem.

The commands that write are `install`, `remove` and `facets --strip`. They test whether the root
is a writable directory, not whether they run as uid 0 (the user id of root, the administrator
account). When they cannot write, they name the reason:

- `no such directory: <path>` for a root that is missing or not a directory (a regular file
  included, as for `list`);
- `<path> is read-only`;
- `cannot write to <path> — run as root` when permission is what is missing.

### Options and environment variables

Some behaviour is set by an option on the command line, some by an environment variable, and some
by either:

| Option or variable | Effect |
|---|---|
| `--root <path>`, `KPKG_ROOT` | Install into, remove from or read another root directory, such as an installer's target. Only the install and the package database move: a build still runs on this system, with its compiler, headers and libraries. `install`, `remove`, `list`, `info`, `check`, `facets`, `needs`, `binhost`, `kpkgadd`, `kpkgdel` and `kpkgdepends` take `--root`, and the `kpkg` commands among them take it before the command word too |
| `--keep-cache`, `KPKG_KEEP_CACHE=1` | Keep each built package in `PACKAGE_DIR` after installing it, compressed with the kept `xz -9` setting; by default it is compressed with `xz -0` and deleted once installed |
| `-f`, `--force` | Rebuild the named packages; a dependency is built only when it is not installed, and the walk stops at an installed package. The rebuilt package is installed through the same [conflict scan](#who-owns-a-file) as any other |
| `install --build-only <pkg>…` | Build exactly the named ports into `PACKAGE_DIR` and install nothing; see [Building apart from installing](#building-apart-from-installing) |
| `install --commit <pkg>…` | Install what `--build-only` built for each named port, in the order named |
| `KPKG_CONF` | Configuration file (default `/etc/kpkg.conf`) |
| `KPKG_KEYRING` | Trusted-key directory (default `/etc/kdos/keys`) |
| `KPKG_REQUIRE_SIG=1` | Refuse any package without a valid signature |
| `KPKG_SKIP_INDEX` | Space-separated [shared indexes](../05-developer/writing-ports.md#shared-indexes) not to rebuild after an install or removal (`man`, `schemas`, `gio`, `pixbuf`, `mime`, `fonts`, `info`, `hwdb`, `xfonts`, `texmf`, `desktop`, `icons`, `vlc`). The build's chroot phases set `man`; nothing sets it on a running system |
| `KPKG_FACETS` | `all` or `run`, over `kpkg.conf`'s `FACETS`: which [facets](#facets) of a package an install places. `kdos update install` sets `all` for a restore and for every install of a run that builds |
| `KPKG_CC_ID=<cc> <version>` | The compiler field of the [build-config hash](#b--the-build-config-hash), used instead of asking `$CC -dumpversion`; `/etc/kdos/chroot.env` sets it on an installed machine |
| `KPKG_STRICT_RECIPE=1` | Rebuild an installed package whose recipe hash differs; without it, every installed package is skipped. See [Deciding what to rebuild](#deciding-what-to-rebuild) |
| `KPKG_STORE=<dir>` | Install a port from the [package store](#the-package-store) in `<dir>` when its key is there, and store every package it builds; empty or unset, the store is off |
| `KPKG_STORE_CHECK=1` | Build every store hit anyway and log a difference; see [Check mode](#check-mode) |
| `KPKG_STORE_SALT`, `KPKG_STORE_BASE` | Two terms of the store key: the hash of what the bootstrap phases built, and the ports every key depends on whether declared or not |
| `KDOS_ALLOW_UNVERIFIED=1` | Extract a source the recipe gives no hash for; see [What a build verifies](#what-a-build-verifies) |
| `KPKG_FETCH=1` | Have every build fetch its missing sources before it verifies them, as `kpkg fetch` does; `kdos update apply` sets it, and the build never does |

`install`, `remove`, `check` and `kpkgadd` refuse an unknown option rather than read it as a package
name.

### The configuration file, kpkg.conf

`/etc/kpkg.conf` tells `kpkg` where things are. It sets five locations:

| Setting | Default |
|---|---|
| `PORT_REPO` | `/ports/core /ports/src/system /ports/src/art /ports/src/desktop /ports/src/daemons` |
| `SOURCE_DIR` | `/var/cache/kpkg/sources` |
| `PACKAGE_DIR` | `/var/cache/kpkg/packages` |
| `WORK_DIR` | `/var/cache/kpkg/work` |
| `PKGDB_DIR` | `/var/lib/kpkg/db` |

Each of these lines has the form `NAME="${NAME:-default}"`. `kpkg` reads it as key and value
without running a shell. An environment variable of the same name always wins over the file, which
is how each phase's environment file points `kpkg` at its own repositories.

The file has one more line, `FACETS="${KPKG_FACETS:-all}"`, which says which [facets](#facets) of
a package an install places. The variable that wins over it is `KPKG_FACETS`.

### How the install order is worked out

The solver is the part of `kpkg` that turns the packages you name into an install order. It is a
depth-first walk of `depends =` lines, the recipe lines that list what a port needs:

- each port's dependencies are emitted before the port itself;
- a port is visited once;
- a dependency cycle, where ports need each other in a loop, terminates rather than recursing
  without end.

A package that is installed and current is dropped from the order before any build starts.

`kpkgdepends` writes one bare, space-separated line to standard output and nothing else, because
the build orchestrator parses it. The orchestrator checks every token against the pattern
`^[A-Za-z0-9][A-Za-z0-9._+-]*$` and treats empty output as an error. Diagnostics from anything
running inside the build chroot go to a log. Together these mean stray output fails loudly instead
of being installed as a package.

### What kpkg is built from

`kpkg` links three of this tree's libraries, `libkbase`, `libkpkg` and `libksig`, and nothing else
but the C library. That is why it is cross-compiled early and exists on every tree from the first
bootable image onwards.

### Building apart from installing

`kpkg install --build-only` and `kpkg install --commit` split one install in two. The split lets
ports that do not depend on each other build side by side, while their installs still happen one
at a time.

#### The build half, --build-only

`--build-only <pkg>…` builds each named port in the order named and resolves nothing. Three rules
apply:

- Every `depends =` entry of a named port must already be installed and current. One that is not
  is an error that names it and stops the run at that port. The ports named before it keep their
  builds and records, and it and the ports after it are not built.
- A port that is itself installed and current is skipped as in an ordinary install, unless `-f`
  names it.
- The recipe hash is taken before the build. The recipe hash is a fingerprint of the port's
  recipe, described under [Deciding what to rebuild](#deciding-what-to-rebuild).

The package is compressed as a normal install would compress it: the cheap preset unless the
cache is kept. On success the build writes a small record, `PACKAGE_DIR/<name>.pending`. The
record is replaced whole through a temporary file, so it is either absent or complete:

```text
/var/cache/kpkg/packages/foo-1.0-1.tar.xz
<the recipe hash taken at build start>
transient
<the package-store key taken before the build, or an empty line>
```

The first line is the package file and the second is the recipe hash. The third line is `kept` or
`transient`, the xz preset the package was packed with. The fourth is the
[package store](#the-package-store) key, empty when the store is off or the key is unknown;
`--commit` stores the package under it once it is installed. Lines after the fourth are ignored.

A `--build-only` that finds a record naming an existing package built from the same recipe hash
prints `already built` and builds nothing, so a run that was interrupted resumes at no cost. Under
a kept cache the record must also say `kept`. A transient package is not the bytes `kpkgbuild`
makes, so it is built again rather than left in the cache the binhost publishes. The binhost is
the directory of prebuilt packages with a signed index, described under
[The binary host](#the-binary-host).

#### The install half, --commit

`--commit <pkg>…` handles the names in the order given. For each name it does these things in
turn:

1. reads the record;
2. installs the package the record names, through the same conflict scan as `kpkg install`;
3. records the recipe hash from the record, under the database's writer lock;
4. deletes the package, unless the cache is kept and the record says `kept`;
5. deletes the record;
6. prints `kpkg: committed <name>`.

A name with no record is an error that stops the run. `kpkgadd` holds the writer lock for the
install itself, so installs from any number of callers into one root never overlap.

The image phase deletes leftover `.pending` records together with the package cache.

## Packages

A package is what `kpkg` installs. This section says what one is made of, how it reaches the
disk, and what `kpkg` writes down about it. The subsections after it cover file ownership,
upgrades and removals, checking a root, and the parts of a package a machine can leave out.

A package is a compressed tar archive plus a database entry. A tar archive is one file that holds
many files and directories; the database entry is `kpkg`'s own note of what it installed. The
table lists every part. Its rows mention SHA-256, a checksum: a short fingerprint computed from a
file's bytes, which changes when the bytes do.

| | |
|---|---|
| File name | `<name>-<version>-<release>.tar.xz`, parsed from the right because a name may contain hyphens |
| Compression | `xz -9 -T0 --block-size=32MiB --no-adjust` for every package that outlives its install; `xz -0 -T0 --block-size=8MiB --no-adjust` for one `kpkg install` deletes straight after installing it. See [Reproducible packages](#reproducible-packages) |
| Decompression | One xz thread, whatever the core count: `kpkgadd` extracts with `tar --use-compress-program="xz -T1"`, the compressor split into its words by tar and not by a shell. A `-9` package with 32 MiB blocks needs about 100 MB a decoding thread, so the default of one thread per core can be killed for memory on a 4 GB machine; one thread peaks at about 65 to 70 MB |
| Database entry | `/var/lib/kpkg/db/<name>`: the version and release on the first line, then the manifest |
| Manifest | Every path the package owns, one per line, `./`-prefixed, directories with a trailing slash. Each line is the name's own bytes, as `tar --quoting-style=literal` lists it, so a name outside ASCII is stored as the UTF-8 the package holds rather than as tar's octal escapes; a name holding a newline cannot be stored |
| Recipe hash | `/var/lib/kpkg/db/.recipe/<name>`, one line, written by `kpkg install`, `--commit` and `kpkg binhost`, which records the matched stanza's `E:`. `kpkgadd` removes any existing record before it writes the entry, so a direct `kpkgadd` leaves the package with no record. See [Deciding what to rebuild](#deciding-what-to-rebuild) |
| Package-file hash | `/var/lib/kpkg/db/.pkgsha/<name>`, one line: the SHA-256 of the `.tar.xz` it was installed from, written by `kpkgadd` after the entry; see [The package store](#the-package-store) |
| File record | `/var/lib/kpkg/db/.files/<name>`, one line per regular file the install placed: `<sha256> <mode> <path>`, the mode as four octal digits and the path as the manifest spells it; written by `kpkgadd` after the entry, once the install hook has run, and read by [`kpkg check`](#checking-an-installed-root) |
| Facet record | `/var/lib/kpkg/db/.facets/<name>`, one `<facet> <path>` line per file an install under `FACETS=run` or `kpkg facets --strip` left out; present, even empty, on a package installed with its run-time facet only. See [Facets](#facets) |
| Needs record | `/var/lib/kpkg/db/.needs/<name>`, one `<kind> <value>` line per run-time edge found in the installed files, written by `kpkgadd` after the file record; present, even empty, on every package installed since needs were recorded. See [Run-time needs](#run-time-needs) |
| Writer lock | `/var/lib/kpkg/db/.lock`, empty; held by `kpkgadd` and `kpkgdel` while they change the tree and the database |
| Install hook | `.POSTINSTALL` at the root of the archive, when the port has a `postinstall.sh` |

### What goes into a package

A package holds what the port's build installed into `$PKG`, the staging directory a build
installs into. The tree's size and language policy then removes three things (see
[Writing ports](../05-developer/writing-ports.md#size-and-language-policy)):

- HTML and PDF manuals;
- every non-English translation;
- the symbol table of an executable or shared object over 32 MiB.

`kpkg` strips no other binary and splits off no debug package, so the compile and link flags
decide a package's size.

No port ships debug information, the extra data a debugger uses to map a program back to its
source. Three things hold that in place:

- Each recipe overrides, by flag, the upstream defaults that add `-g`: meson's
  `--buildtype=release`, Go's `-ldflags "-s -w"`, GCC's `CXXFLAGS_FOR_TARGET`, CPython's `OPT`.
- Preflight enforces the meson and Go flags.
- `testing/debuginfo.py` fails a built tree that carries more than 1 MiB of debug sections outside
  ghc's `-debug` runtimes.

See [Writing ports](../05-developer/writing-ports.md#what-kpkg-does-around-buildsh).

### The install hook

The file name is the only metadata a package carries. The install hook is a script a package may
bring with it, for work that has to happen after its files are in place. It is a standalone bash
script: a shebang (the `#!` first line that names the interpreter), the recipe's metadata, then
`postinstall.sh` byte for byte.

`kpkgadd` lifts the hook out before placing any file, so it is never installed and never in the
manifest. It runs the hook after the install with two variables set:

- `PKG_ROOT` is the root;
- `PKG_OLD_VERSION` is the `<version>-<release>` the install replaced, empty on a first install.

A hook that fails produces a warning, not a failed install.

### How kpkgadd places the files

`kpkgadd` extracts into a staging directory on the target filesystem, so placing a file is a
rename.

The archive is decompressed once. The extraction runs with `--quoting-style=literal`, its
verbose listing is byte for byte what `tar -tf --quoting-style=literal` prints, and it becomes the
manifest, less `./.POSTINSTALL`. The literal style matters because GNU tar's default quoting
writes every byte outside printable ASCII as an octal escape. A manifest line in that form names
no file on disk, so removal and every ownership question would miss it.

A file that cannot be placed aborts the install before any database entry is written. An entry
written past a failure would claim a complete install of a package that is half on disk.

Writing to the root is permitted whenever the root is writable. That is what lets a build install
into a sysroot (a directory standing in for a target's root filesystem) it owns without being
root.

`kpkgadd` creates every directory 0755, whatever mode it was packaged with. The package is rolled
root:root, and a mode that leaned on a daemon's group would lock that daemon out. A hook that
needs a directory's mode sets it.

### One writer at a time

The database has one writer at a time. `kpkgadd` and `kpkgdel` take an exclusive lock on
`.lock` in the database directory before they read who owns what, and release it after the
shared indexes are rebuilt. This has two consequences:

- Two installs into one root run their conflict scans, placement and database edits one after the
  other, and neither decides against a table the other is rewriting. Extraction happens before
  the lock and overlaps.
- The install hook runs inside the lock, so a hook that calls `kpkg` waits on its own installer
  for ever.

Every command that lists the database skips its dot-names: `.lock`, `.recipe/`, `.pkgsha/`,
`.files/`, `.facets/` and `.needs/` are not packages, and neither is the `.<name>.XXXXXX`
temporary file a power cut can leave beside an entry.

### What a power cut leaves

An install, a removal and `kpkg facets --strip` each end on a committed database. A package's
entry, its sidecars and any other package's entry it takes a path from are replaced, never
rewritten in place. Each is written to a dot-named temporary file in the same directory, flushed
to the disk with `fsync` and renamed over the old name. The filesystems are settled with `syncfs` at two points while the lock
is held:

- once the files are placed, before the new entry is renamed in;
- after the hook, the file record and the shared indexes, before the lock is released.

`syncfs` runs once for each filesystem the root's `/`, `/usr`, `/etc` and `/var` and the database
directory are on. After a cut, then:

- No entry is empty or half-written.
- An entry that names the new version names files whose bytes are on disk.
- A package cut before its entry was renamed in still has its old entry, or none on a first
  install. It is the package in flight: `kpkg check` reports its files as changed, or as unowned
  on a first install, and running the same install again replaces them.
- Every package installed before it in the same run is complete.

A failing `syncfs` prints `Warning: a filesystem under <root> reported a write error`, and the exit
status does not change.

### Who owns a file

Two packages may not own the same file, and `kpkgadd` checks that before it places any file. You
meet this check as a "File conflict" error when two packages try to install the same path.
The check is called the conflict scan in this chapter.

A file conflict is between *packages*. A path that exists but that no installed package claims is
**adopted**, not refused. This is what makes the bootstrap work: the earliest build phases install
a toolchain by hand, leaving files no database entry owns, and the bootstrap then rebuilds those
packages with `kpkg`.

#### What the conflict scan asks

The scan asks the database about every staged path that is not a directory. It asks on a first
install and on an upgrade alike, whether or not the path exists under the root. Two cases follow
from that:

- A path another package claims is a conflict even when its file was deleted from the root.
- An upgrade that adds a path another package owns is a conflict too.

If the scan asked only about paths on disk, or only on a first install, either case would be
taken without a word and left claimed by two packages.

The package's own claims, an upgrade's old version, are never a conflict. An upgrade's orphan
sweep and a removal read ownership the same way, for the files they are about to delete.

To answer, `kpkg` streams every manifest and keeps only the claims on the staged paths. The
alternative would be sorting, on every install, the million-odd paths a desktop tree holds.

#### Taking a path from another package

A path another package owns is taken only when the recipe declares it. The recipe line
`replaces = <package>…` names the packages this one may take paths from (see
[Writing ports](../05-developer/writing-ports.md#keys-the-package-manager-reads)). `kpkgadd` reads
the line from the recipe of the same name in the ports tree, so a package installed with no
recipe beside it declares nothing.

A declared path changes hands: the file is placed, the path is removed from the previous owner's
manifest, and `kpkgadd` prints `Taking <n> path(s) from <package>`. Without that, removing the
older package would delete a file the newer one installed.

The declaration runs one way. If the package a path was taken from is installed again while its
taker holds the path, it is refused like any other conflict. A taker therefore names that package
in `depends` too and installs after it. A package whose current recipe installs none of the taken
paths cannot conflict, and its takers leave it out of `depends`. The `firmware-*` ports take the
firmware files from a root's `linux-firmware` package where it still owns them, and the current
`linux-firmware` is a meta that installs no file and depends on them.

**A path moves only to a package every root holding its owner keeps.** A root with no second slot
is updated in place, package by package. `kdos update apply` installs there the newer version of
each package the root holds, each world package it lacks, and each dependency of either that the
root lacks. So a path moved from a package the root holds into one it lacks is deleted by the
first package's upgrade, and nothing installs it again unless the first package's new version
depends on the second. `testing/updatecompat.sh` fails a release candidate with such a move (see
[Testing](../05-developer/testing.md#updatecompatsh)). This is why `linux-firmware`'s Qualcomm and
Broadcom ports stay whole, and why the small makers' network firmware is in `firmware-mediatek`
(see
[linux-firmware's note](../../../ports/core/boot/linux-firmware/kfs.md)).

Any other claim refuses the install before a file is placed:

```text
ERROR: File conflict detected:
  usr/bin/foo (owned by bar)
  baz may take a path from a package only when its recipe names that package in `replaces =`
```

The refusal holds for `kpkg install -f` and for the build, which installs every package through
this scan. `kpkgadd -f` alone skips it. It places the files over whatever claims them and leaves
each contested path claimed by both packages; nothing in the build passes it.

When several packages claim one path, every ownership question names the same one of them: the
conflict scan, `kdos why` and `kpkg check`'s unowned walk all do. It is the first by package name
in byte order. That holds whichever C library `kpkg` was built against, and whether the whole
table was read or only the claims on the staged paths.

#### One file, two spellings

Ownership is compared on the canonical path, the one spelling a file's path is reduced to. The
root's `bin`, `sbin`, `lib` and `lib64` are links into `/usr`, so a package built with
`--exec-prefix=` records `./bin/free` for the same file another records as `./usr/bin/free`.

Compared as strings, the two never collide: the scan passes, the file is claimed twice, and
removing or upgrading either package deletes the other's file. To prevent that, `kpkg` reads
which top-level names are such links from the root it installs into, and folds each path through
them before comparing.

### The base userland

The base userland is the set of everyday command-line programs: the ones that list, copy, search
and compress files, and the ones that manage the system. This section says which package supplies
each of them, and why `coreutils` is built with the flags it has.

The command line is GNU's, and every name has one owner. Nothing on the image is a multi-call
userland. A multi-call binary is one program file that acts as many commands, depending on the
name it is run as. The packages are these:

- `coreutils` installs each of its programs as a binary of its own, with no multi-call binary.
- `grep`, `sed`, `gawk` (which `/usr/bin/awk` names), `findutils`, `diffutils`, `patch`, `tar`,
  `gzip`, `cpio` and `which` are the GNU packages of those names.
- `musl-utils` builds the `getconf`, `getent` and `iconv` programs musl's own source does not
  carry, from Alpine's musl package. [musl](../06-reference/glossary.md#musl) is the C library
  KDOS uses.
- `util-linux`, `procps-ng`, `iproute2` and `iputils` supply the system tools.
- `sysvinit` supplies PID 1, the first process the kernel starts, and the commands that talk to
  it (see [Boot and init](boot-and-init.md#rcs-and-the-service-scripts)).
- `mkpasswd`, which hashes a password for `/etc/shadow` or `useradd -p`, comes from the `whois`
  port, whose source carries it.

#### The flags coreutils is built with

A configure line is the command that prepares a source tree for building, with flags that choose
what is built and how. `coreutils`' configure line carries four constraints:

- `fu_cv_sys_stat_statvfs=n` makes `stat -f` and `df` read `statfs` instead of `statvfs`. musl's
  `statvfs` keeps only 32 bits of `f_fsid`. Without the setting, `stat -f -c %i` prints a
  filesystem id whose high half is zero, which matches no other tool's id for the same filesystem.
- `--without-openssl` keeps libcrypto out of the base set. Whenever configure finds OpenSSL 3 or
  later, it links the checksum programs and `sort` against it. With the flag they use gnulib's own
  digest code.
- `--enable-xattr` is what lets `cp -a`, `cp --preserve=xattr` and `mv` across filesystems carry
  extended attributes. Without it they copy the data and drop the attributes with no message.
  `--enable-acl` and `--enable-libcap` do the same for ACLs and for `ls`'s view of file
  capabilities.
- `CPPFLAGS=-I/usr/include/utmps` and `LIBS="-lutmps -lskarnet"` build `who`, `users` and `pinky`
  against utmps, so they read the login records `utmpd` keeps. musl's own utmp functions are stubs
  that report no one.

The utmps constraint reaches beyond `coreutils`. `util-linux`, `procps-ng`, `shadow` and
`sysvinit` are built against utmps the same way. Every reader and writer must be, because utmps'
record layout is not musl's (see [Login records](boot-and-init.md#login-records)). `procps-ng`
also links with `-Wl,--no-as-needed`. `uptime` and `top` count users through `libproc2`, and a
program that does not name `libutmps` itself loads musl ahead of it, so the user count would come
from musl's stubs.

The recipe carries three more settings:

- `--enable-install-program=arch,hostname` adds the two programs coreutils leaves out by default.
- `--with-libgmp` stops configure when gmp is missing instead of building `expr` and `factor`
  against gnulib's smaller copy.
- `FORCE_UNSAFE_CONFIGURE=1` is there because `kpkg` builds as root, which coreutils' configure
  otherwise refuses.

### Upgrades and removals

This section says what happens to the files already on disk when a package is upgraded, installed
again or removed. It also lists what `kpkgadd` prints while it works, and the shared indexes it
rebuilds at the end.

#### What an upgrade does with old files

An upgrade removes orphans. An orphan is a file present in the old version and absent from the new
one. It is removed rather than left on disk owned by nothing. The exception is a file another
package claims: it is that package's file and stays. An orphan directory goes only once it is
empty and no other package lists it, as on removal: `hicolor-icon-theme` lists every icon size, and
an icon set that stops shipping one leaves that size empty, not gone. "Absent" is judged on the
canonical path, so `./bin/x` in the old version and `./usr/bin/x` in the new are one file.

#### Installing the same version again

An install of the version and release already installed (a `--dev` restore, a forced reinstall)
leaves in place every regular file whose size, mode, owner and bytes match the staged copy, and
prints `Keeping <n> unchanged files in place`. Only a file that differs is replaced.

The reason is what a replacement does to running programs. A file renamed over gets a new inode
with the same contents; an inode is the filesystem's own record of a file, apart from its name.
Every running program that maps the file then maps a deleted file, which the restarts check behind
`kdos-notice` reports as a desktop update.

An install of any other version replaces every file.

#### A directory where the root holds a file

A path the new version ships as a directory where the root holds a file, such as a zipped Python
egg the new version ships unpacked, is asked about like a staged file:

- claimed by another package, it is a conflict;
- otherwise the file is unlinked and `kpkgadd` prints `Replacing file <path> with a directory`.

Left in place, every path beneath it fails with `Not a directory` and the install aborts
half-written.

#### What a removal deletes

A removal walks the manifest in reverse, so a directory is reached only after everything inside
it. These rules decide what goes and what stays:

- A directory that still holds another package's files survives.
- So does an empty directory another installed package still lists, because a package may ship an
  empty directory something else fills or reads (`hicolor-icon-theme`'s icon sizes, a plugin
  directory).
- A run counts each directory's claims once and takes each removed package's off as it goes, so a
  directory goes when the last package listing it does.
- A file another installed package claims is left in place.
- The entry's sidecars in `.recipe/`, `.pkgsha/`, `.files/`, `.facets/` and `.needs/` go with it.

One run takes any number of names. A name that is not installed is reported
(`ERROR: Package '<name>' not installed`) and skipped, the rest of the command line is still
processed, and the command exits 1.

`kpkgdel` does not check reverse dependencies, the packages that depend on the one being removed:
`kpkgdel bash` removes bash.

#### What a removal does to the world set

A removal also takes the package out of what `kdos update` installs back. Two files under the root
hold that: `<root>/var/lib/kdos/world`, the world set, and `<root>/var/lib/kdos/origin`, the
origin record. Every line whose first word is a removed package is dropped from both, so the next
update does not reinstall it. The first word is read as `kdos update` reads it: leading blanks
skipped, cut at a blank, a carriage return or `#`.

The rewrite follows these rules:

- Each file is rewritten whole through a temporary file and a rename, mode 0644, and only when it
  exists and a line was dropped.
- A missing file is not created.
- Other packages' lines are kept.
- A name that was not installed stays in both.
- A rewrite that fails prints `ERROR: cannot rewrite <path>: <reason>` and exits 1.

The removal reaches this root only. The other A/B slot is a separate root. (A machine keeps two
copies of its root filesystem, the A/B slots, and an update fills the one that is not running;
see [root slot](../06-reference/glossary.md#root-slot).) Two cases leave the package in the other
slot:

- A slot an update has already filled has the package installed.
- A slot an update has armed, that is, set to be tried at the next boot, was also given a copy of
  this root's world set and origin record at the arm. It boots with the package installed and
  listed, and its updates keep it.

Removing it there means running `kpkg remove` again once that slot is running.

#### What kpkgadd prints

`kpkgadd` prints no line per file. It prints, in this order:

1. `==> Installing <name>-<version>-<release>`, or `==> Upgrading <name> (<old> => <new>)`;
2. the facets line;
3. any `Skipping`, `Keeping <n> unchanged files in place`, `Removing orphan`, `Keeping` and
   `Taking` lines and warnings;
4. `==> Package '<name>' installed successfully`.

When the extraction fails, tar's and xz's own messages (`xz: (stdin): Unexpected end of input`,
`Cannot allocate memory`, a full disk) are printed between the `Installing` line and
`ERROR: Failed to extract <file>`, in that order in a log that collects both streams, and it exits
1.

#### The shared indexes an install rebuilds

A shared index is a file that many packages feed and no single package owns, such as a font cache.
An install or removal ends by rebuilding the shared indexes its manifest fed, from everything then
on disk:

- the GSettings schemas;
- the GIO module and pixbuf loader caches;
- the MIME database;
- the desktop entries' `mimeinfo.cache` and `intent.cache`;
- the font cache and the X core fonts' `fonts.dir`;
- the info directory;
- the TeX `ls-R` files;
- the udev hardware database;
- the `icon-theme.cache` of each icon theme it touched, or of every theme when the package carries
  `gtk-update-icon-cache` itself;
- VLC's plugin cache, `plugins.dat`.

The manual index is merged instead. An install that only adds pages adds them to `mandoc.db`. The
index is rebuilt from the whole tree only when a page was removed (by a removal, or as an
upgrade's orphan) or when there is no `mandoc.db` yet.

A tool that is not installed yet is skipped, and a tool that fails produces a warning, because the
package is already on disk.

`KPKG_SKIP_INDEX` names indexes not to rebuild, space-separated (`man`, `schemas`, `fonts`, and so
on). Each one skipped prints `index skipped: <name>`. The build's chroot phases set it to `man`,
because `70_image` writes every `mandoc.db` from scratch over the finished tree. A running system
never sets it.

No package owns these files, so no package ships them. For that reason `kpkgbuild` deletes the
info `dir` file, the desktop entries' `mimeinfo.cache` and each `fonts.dir` from the staged tree.
The list is in [Writing ports](../05-developer/writing-ports.md#shared-indexes).

### Checking an installed root

`kpkg check` tells you whether the files on a machine are still the ones its packages installed.
Use it when you suspect a file was deleted, damaged or changed by hand.

- `kpkg check <package>…` compares the root with what was installed.
- `kpkg check --all` does so for every installed package.
- `--root <path>` checks another root, such as an A/B slot.

Each package's manifest is walked against the root and against its file record in
`.files/<name>`, the SHA-256 and mode `kpkgadd` took from every regular file it placed. Each
finding is one line:

| Line | Means |
|---|---|
| `<package>: missing <path>` | Nothing is at a path the manifest lists, or a directory entry is not a directory |
| `<package>: changed <path>` | A recorded file outside `/etc` whose bytes do not hash to its record, or that is not a regular file |
| `<package>: mode <path> <now>, installed <then>` | A recorded file outside `/etc` whose permission bits differ |
| `<package>: config <path>` | A recorded file under `/etc` that is changed in the same sense: configuration someone edited |
| `<package>: config mode <path> <now>, installed <then>` | A recorded file under `/etc` whose permission bits differ |
| `<package>: unreadable <path>` | A path the check may not look at, or a recorded file it may not read, such as a `0700` file checked without root: nothing is known of it |
| `unowned <path>` | With `--all`: a file or link under `/usr` or `/opt` that no package claims |

A summary line follows, counting each kind; `, N unreadable` is added to it only when something
was.

#### Output options and the exit status

Two options change what is printed, and neither changes the exit status:

- `--brief` prints only the `missing`, `changed`, `mode` and `unreadable` lines and the summary,
  which still counts `config` and unowned files.
- `--log <file>` writes every line to `<file>`.

The exit status is:

- 1 when anything is missing, changed, has a changed mode or is unreadable;
- 0 otherwise;
- 2 for a usage error or a name that is not installed.

#### What counts as a failure

A `config` line and an unowned file do not change the status. Each has its reason:

- A package's file under `/etc` is a default the machine is meant to edit, so a check that failed
  on it would fail every configured machine.
- What the image steps write under `/usr` and anything installed by hand under `/usr/local` belong
  to no package by design.

A file under `/etc` that is gone is still `missing`, and still fails.

Unreadable files divide the same way:

- A file under `/etc` that is there but cannot be read is reported like a `config` line, left off
  by `--brief` and no failure, since a check run without root cannot read `/etc/sudoers` on any
  machine.
- A path the check cannot even look at fails wherever it is, as the `missing` it would otherwise
  be.

Some files are not reported at all, or only for being there:

- The indexes `kpkg` writes itself (listed under
  [Shared indexes](../05-developer/writing-ports.md#shared-indexes)) and Python's `__pycache__`
  bytecode are not reported.
- An index a package ships that a trigger (the index rebuild that ends an install) then rewrites,
  as `mktexlsr` does `texlive`'s `ls-R` files, is checked for presence only.

#### How the check walks the files

The packages are hashed by several worker processes, `--jobs <n>` of them, by default one per
online processor and at most eight. Each takes the next package, and the lines are printed in the
order one process would print them, so the output, the log and the exit status are the same for
any `<n>`. `--jobs 1` is one process. A worker that dies leaves its packages to the main process,
which checks them itself.

A few rules decide what a path is checked against:

- A path is checked as the manifest spells it, so `./bin/x` on a merged-`/usr` root is checked
  through the root's own `bin` link, and a file claimed under either spelling is owned.
- A path another package took leaves the old owner's manifest, so it is checked only against its
  new owner's record.
- A symbolic link, device node or FIFO is checked for presence only, and so is every file of a
  package installed with no file record.
- The record is taken once the install hook has run, so a mode or a file the hook sets is what is
  checked.

#### The check on an image and on an update

A freshly built image checks with no `missing`, `changed` or `mode` line and exits 0. The image
leaves out the build tree's logs and caches, but recreates every directory a package claims under
`/var/log` and `/var/cache`, empty and with the tree's mode and owner
([the live medium](boot-and-init.md#the-live-medium-and-persistence)). A package that installed a
file there, rather than a directory, would be `missing` on the image.

`kdos update apply` runs `kpkg check --all --brief --log /var/log/kdos-update-check.log` on an A/B
slot it installed into. It does so before it puts the slot's kernel on the
[ESP](../06-reference/glossary.md#esp), the partition the firmware boots from, and marks the slot
to be tried. An apply therefore prints the faults and the summary, and the slot's whole file list
is in that log. A slot that fails the check is not tried, and one whose only findings are `config`
lines is. See [Updating a machine](#updating-a-machine).

### Facets

Facets let a machine that never compiles leave out the files only a compile needs, without a
second set of packages. You meet them when a build asks for a package's headers, or when you wonder
why a manual or a header is not on an installed machine.

A package holds every file its build installed. A machine that never compiles uses about a sixth
of the base's bytes for nothing: headers, static libraries, the files a build finds a library by,
and manuals. (Headers are the files a compiler reads to learn what a library offers; a static
library is one copied into a program when the program is built.)

A **facet** is a class of a package's files, decided by the path (and, for the few files a recipe
names, by the recipe). One recipe, one build and one signed package file therefore serve a machine
that builds and one that does not. There are no development packages: the package names, the
signatures, the recipe hash and the binhost index are the same either way.

There are three facets, `dev`, `doc` and `run`. The table lists the rules that sort a file into
one:

| Facet | Files | Bytes in the base |
|---|---|---|
| `dev` | everything under `usr/include/` | 252 MB |
| `dev` | a `.a` archive under `usr/lib/` (static libraries, gcc's `libgcc.a` among them); one elsewhere is run time, as libclc's bitcode under `usr/share/clc/` is for Mesa's OpenCL | 254 MB |
| `dev` | `usr/lib/cmake/`, and `usr/share/cmake/` except CMake's own `Help/`, `Modules/`, `Templates/` and `include/`, which `cmake` reads every time it runs | 17 MB |
| `dev` | `usr/lib/pkgconfig/`, `usr/share/pkgconfig/` and `usr/share/aclocal/` | 1 MB |
| `dev` | `usr/share/gir-1.0/` (GObject introspection's XML; the compiled typelibs under `usr/lib` are run time) and `usr/share/vala*/vapi/` | 73 MB |
| `dev` | man sections 0, 2 and 3: the POSIX headers, the system calls and the library functions | 45 MB |
| `dev` | a symbolic link `usr/lib/lib<x>.so` whose target is that name plus a version (`libz.so -> libz.so.1.3.1`), the link `-lz` resolves through. A real file named `lib<x>.so` is run time, since most plugins and every library built without a version are one, and so is a link to anything else, unless it points into its own package's `dev` facet (below) | 0 |
| `doc` | `usr/share/doc/` except `HTML/` (KDE's handbooks, which `help:/` and every Help menu open) and `kdos/` and `kfs/` (the KDOS book, and *KDOS from Scratch* once `kdos-kfs` is installed, which the desktop links into) | 20 MB |
| `doc` | `usr/share/info/`, and `usr/share/gtk-doc/html/`, the generated API references; the rest of `usr/share/gtk-doc/` is gtk-doc's own `python/` and `data/` (the stylesheets `gtkdoc-mkhtml` reads and the `gtk-doc.make` files `gtkdocize` copies), which are run time | 35 MB |
| `run` | everything else, man sections 1 and 4 to 8 among it | |

The figures are measured over the packages of the [base](#the-base-image) on a full build tree,
hard links counted once: about 0.7 GB of its 5.5 GB by these rules, and about 0.95 GB with gcc's
`facet_dev =` line below.

#### Two rules beyond the path

**A link goes with its target.** A symbolic link the rules call run time whose target is a path of
the same package in `dev` or `doc` takes that facet: once the target is left out it would point at
nothing. Three cases follow:

- Chains settle, so `libcurses.so -> libncurses.so -> libncursesw.so -> libncursesw.so.6` leaves
  with its `-l` link and only `libncursesw.so.6` stays.
- A compatibility name such as glslang's `libglslang.so.0 -> libglslang.so` leaves with the link
  it names.
- A link into another package keeps its own facet.

**A recipe may only add to the `dev` facet.** Its `facet_dev =` line moves a file the rules call
run time into `dev`; nothing moves a file out of `dev` or `doc`. The line holds
whitespace-separated globs, matched against each of its own package's paths without the `./`
(`*` crosses `/`). A glob is a pattern with wildcards, such as `*`, that stands for many names.
Two ports use the line:

- `gcc` uses it for its compiler: the drivers in `/usr/bin`, everything under `/usr/lib/gcc/`, the
  sanitizer runtimes and its manual pages, 270 MB of its 339 MB beyond the rules' 59 MB. The base
  therefore keeps gcc's 10 MB of run-time libraries (`libstdc++`, `libgcc_s`, `libgfortran`,
  `libgomp`) and nothing of the compiler.
- `python3-pyside6` uses it for its `shiboken6` binding generator, which links `libclang`, so the
  package's run-time needs name no `clang` (see [The binary host](#the-binary-host)).

The rules are `kp_facet_of` in `libkpkg`, and both spellings of a merged-`/usr` path match, so
`./lib/libz.a` is a static library.

#### Choosing which facets an install places

`FACETS` in `/etc/kpkg.conf`, with `KPKG_FACETS` over it, says which facets an install places:

- **`all`** places every file. It is the default, and what `build/fs` and the build chroot use:
  a build compiles against the headers and libraries it installed.
- **`run`** leaves the `dev` and `doc` files out. `017_stage.sh` writes it into the image's
  `kpkg.conf`, so the medium and every machine installed from it have it.

Under `run`, `kpkgadd` takes the left-out files out of the staged tree before the conflict scan.
They are therefore never placed, scanned for conflicts, put in the manifest or the file record, or
swept as an upgrade's orphans. `kpkgadd` lists each as `dev <path>` or `doc <path>` in
`.facets/<name>`, the package's facet record.

A directory leaves the manifest with them when it held a file that was left out and holds none
that was kept. `kpkg facets --strip` deletes such a directory from the tree only when it is empty
and no other installed package lists it.

What a package was installed without is neither behind nor damage. `kpkg check` therefore passes
such a package, a removal never asks about the files, and `kdos update check` counts it current.

#### An upgrade keeps a package as it was installed

The record says how the package is installed, and **an upgrade keeps it that way**. Under `run`:

- an upgrade of a package that has a record leaves the same facets out;
- an upgrade of a package installed whole, which has none, stays whole.

That is what keeps a package `kdos update install --dev` restored whole across later updates.

The record itself is written and removed like this:

- A first install under `run` writes a record, empty when nothing was left out.
- Any install under `all` removes it.

So on a machine under `run`, a package with no record and a `dev` or `doc` file in its manifest is
one the machine **keeps whole**: restored by `--dev`, built here, or installed as a build tool.
The running root's database is the only list of them. A slot `kdos update apply` fills, which
holds its own database, has each installed whole again ([Updating a
machine](#updating-a-machine)).

#### The facets commands

Two commands work on the facets of what is already installed. The first applies `FACETS=run`, and
the second prints a package's record:

```sh
kpkg facets --strip [--root R] [<package>...]   # apply FACETS=run to what is installed; every package when none is named
kpkg facets --list [--root R] <package>         # the record, or "<package>: every facet installed"
```

`--strip` does this to each package:

- it removes the package's `dev` and `doc` files from the root;
- it rewrites the manifest and file record without them;
- it appends them to the package's record;
- it writes an empty record for a package with nothing to leave out.

It prints `<package>: N files left out, <size>` per package it changed and
`facets: N packages stripped, B bytes (<size>) freed` at the end. A file another installed
package also claims stays on disk. It is how [the base image](#the-base-image) drops the facets.

#### Building on a machine without the dev facet

**A port is not built against a package without its headers.** Before `kpkg install` or
`--build-only` builds a port, it asks whether anything the port compiles against has its `dev`
facet left out. That means the port's declared closure, and `musl`, `linux` and `gcc`, whose
headers and `libgcc.a` every compile reads. If something does, `kpkg` refuses, naming
`sudo kdos update install --dev <pkg>...`, rather than failing deep in a configure script.

A database with no record anywhere, as in every build chroot, is answered without walking the
closure. `kdos update install --source` restores those facets itself before it builds; see
[Building here](#building-here).

#### What the facet rules cannot see

What the rules cannot see is a program that opens a library by an unversioned name at run time.
One that `dlopen()`s `libfoo.so` finds nothing on a machine without the `dev` facet, and no image
gate sees a `dlopen()`. (`dlopen()` is the C library call a running program uses to load a
library by name.) No program in the base links a `lib<x>.so` development link by `DT_NEEDED`,
measured on the full build tree. `DT_NEEDED` is the entry in a program file that names a library
it must be loaded with.

### Run-time needs

A package's run-time needs are the other things that must be installed for its programs to run.
`kpkg` measures them from the installed files and writes them down. The base image uses the
record to prove that nothing a kept package needs was trimmed away.

`depends =` is what a recipe declares, and it names build and run-time needs alike. What a
package needs at run time is also **found**. Once its files and file record are in place,
`kpkgadd` reads the package's run-time files (the [facet](#facets) rules and `facet_dev =` decide
which) and writes `/var/lib/kpkg/db/.needs/<name>`, one line per edge, sorted. An edge is one
need: a library, an interpreter, a module or a port. The table uses two terms from ELF, the
format of Linux programs and libraries: a `DT_NEEDED` entry names a library a file must be loaded
with, and a soname is the name a library is asked for by.

| Edge | Found in | Provided by |
|---|---|---|
| `so <soname>` | each `DT_NEEDED` of an ELF file, read from its dynamic section with no process; `so /<path>` when the library is found only on the file's own `RUNPATH` | `<dir>/<soname>` in a directory of `etc/ld-musl-x86_64.path` (musl's `lib`, `usr/local/lib`, `usr/lib` without one); a path as itself |
| `exe /<path>` | the `#!` interpreter of each executable script; `#!/usr/bin/env X` adds X as the first `PATH` directory of the root holding it, `/usr/bin/X` when none does | the path |
| `qml <module>` | each line of an installed `.qml` file whose first word, after leading whitespace, is `import` and which names a module (`import org.kde.kirigami 2.20 as Kirigami`); a quoted directory or script is not one. Comments are not skipped: an `import` line inside a `/* */` block is recorded like any other | `usr/lib/qt6/qml/<module path>/qmldir`, then `usr/lib/qt5/qml/...`; a `QtQml`, `QtQuick` or `QML` module with neither is `qt6-qtdeclarative`'s built-in types |
| `py <name>` | the top-level name of each column-0 `import x` or `from x import`, outside a triple-quoted string, in an executable script whose `#!` names a Python and in a top-level package's `__init__.py` or top-level module directly under `site-packages`; recorded only when a `site-packages` directory of the root holds the name | `usr/lib/python3.<minor>/site-packages/<name>/__init__.py`, `<name>.py`, `<name>.so` or `<name>.*.so`; for a namespace package, a file directly in `<name>/` |
| `need <port>` | each word of the recipe's [`runtime =`](../05-developer/writing-ports.md#keys-the-package-manager-reads) line: what is loaded by name, which no file shows | the installed package of that name |

The record leaves out what the package provides itself: a soname that is the name of one of its
own files, an interpreter, a `qmldir` or a Python module (any `.py` or package directory, a
vendored copy too) in its own manifest.

#### What the Python rules leave out

The Python rules are conservative on purpose. They leave these out:

- An import inside `try:` or `if TYPE_CHECKING:`. It is indented, and that is what makes it
  optional.
- An import in a submodule. It runs only when a program asks for that submodule, and read, it
  would name every optional feature as a need (`lxml.html.html5parser` imports `html5lib`,
  `urllib3.contrib` imports `cryptography`).
- A test module and a file of the documentation facet, which are not read.
- A module of the standard library, or one a program carries beside itself. It is in no
  `site-packages`, so an edge to it is not recorded at all.
- A module that reaches a program through a `.pth` file from a private prefix.
- A `py` edge to a module installed after the package, which is not seen either.

What the record misses costs nothing for a port reached by an ordinary `depends =` edge, which a
prebuilt install always follows. A port of `ports/buildonly` is different. It is followed only
where the record names it (the binhost's `N:` line, below). So a build-only port that a submodule
imports at run time is named in the recipe's `runtime =`, or a prebuilt install leaves it out
(`gnuradio`'s `python3-mako`, `spyder`'s `python3-sphinx`, `matplotlib`'s `fonttools`).

`testing/pyimports.py` reads every import of a built tree, guarded ones aside, and lists those,
with the imports whose module is outside the importer's `depends` closure; see
[Testing](../05-developer/testing.md#python-imports-a-prebuilt-install-leaves-unmet).

#### Reading the record

Three forms of `kpkg needs` read or measure the record:

| Command | What it prints |
|---|---|
| `kpkg needs [--root R] <pkg>` | The record |
| `kpkg needs --resolve [--root R] <pkg>` | Each edge with the installed package providing it, `(unowned)` when a file no package claims does, `(nothing)` when nothing does; exit 1 when one is provided by nothing |
| `kpkg needs --scan [--root R] <pkg>` | What the record would hold, measured from the installed files now; writes nothing |

**Present, even empty, means measured; absent means installed before needs were recorded.** Every
reader reports a package with no record as unmeasured, never as needing nothing. `kpkg check`,
`kpkg facets` and an upgrade leave the record alone; every install replaces it and a removal
deletes it.

#### How the record proves the base image

The record is what proves [the base image](#the-base-image). `script/lib/imageset.py --verify`
reads the records of the kept packages in a root and resolves each edge the way `kpkg needs
--resolve` does:

- An edge met by the package itself, a kept package or a file no package owns passes.
- An edge met only by a package outside the base fails, naming it.
- An edge nothing provides is counted, and listed with `--all`. It is not a failure, because a
  module a host program registers in-process (KWin's `org.kde.kwin`), Qt's Design Studio files
  under `designer/` (`HelperWidgets`, `StudioTheme`), Qt Quick 3D's lightmap viewer
  (`LightmapFile`) and an `import` inside a comment (`qt6-qtmultimedia`'s `Video.qml` names
  `QtSystemInfo` in its documentation comment) import what no package installs. `kpkg needs
  --resolve` on such a package prints the edge as `(nothing)` and exits 1; the base's list is in
  [Known gaps](../06-reference/known-gaps.md#the-bases-run-time-needs-are-proved-only-for-packages-installed-since-they-were-recorded).

On the image stage the dropped packages are gone, so `087_gates.sh` passes `--full /kdos/build/fs`
and an edge met only there fails as one "the image drops".

`--needs DIR` reads records from DIR, which is how a tree whose packages predate the records is
measured. The loop below writes one scan per installed package into `/tmp/needs`, and the last
line verifies the tree against them:

```sh
for p in $(ls build/fs/var/lib/kpkg/db | grep -v '^\.'); do
    kpkg needs --scan --root build/fs "$p" > /tmp/needs/"$p"
done
python3 script/lib/imageset.py --root build/fs --verify --needs /tmp/needs --all
```

### Files kpkg keeps to itself

Two places on the system have a single owner, so that an upgrade and the machine's owner never
write the same file.

The system Python's `site-packages`, the directory Python loads installed modules from, belongs to
`kpkg`. `python3` ships the PEP 668 `EXTERNALLY-MANAGED` marker, so `pip install` outside a
virtual environment is refused. Allowed, it could replace a port's files, which the next upgrade
or removal of that port would delete or conflict with.

To install Python software that is not a port, create a virtual environment, a private directory
of Python packages, with `python3 -m venv DIR`. `python3-pip` ships the pip wheel that `ensurepip`
installs into it.

`/etc/localtime` is kept out of every package for the same reason: a file the machine's owner
changes cannot also be a file an upgrade rewrites.

## What a build verifies

Building a port is more than running its `build.sh`. The `kpkgbuild` command checks the sources
before it uses them, and it cleans and checks the result before that becomes a package. This
section follows one build from start to finish.

The `kpkgbuild` command runs in the port directory and takes these steps in order:

1. It parses the `kpkgbuild` file.
2. It checks every declared hash.
3. It unpacks the sources under `WORK_DIR`.
4. It sources `build.sh` in a subshell under `set -e`, the shell setting that stops a script at
   the first command that fails.
5. It rolls whatever the build staged into a package in `PACKAGE_DIR`.

The build sees these shell variables:

| Variable | Value |
|---|---|
| `PKGNAME` | `<name>-<version>-<release>.tar.xz` |
| `PORT_SRC` | The port directory |
| `SRC_ROOT` | `$WORK_DIR/<name>` |
| `SRC` | `$WORK_DIR/<name>/<name>-<version>`, the working directory when `build.sh` starts |
| `PKG` | `$WORK_DIR/<name>/pkg`, where the build installs its files |

`name`, `version`, `release` and every recipe-local helper key are defined too. A recipe is never
sourced, meaning the shell never runs it as a script, so it cannot define them itself.

#### How the sources are unpacked

Each kind of source has its own place:

- The first source is unpacked into `$SRC` with its top-level directory stripped.
- Later tarballs are unpacked unstripped beside it in `$SRC_ROOT`.
- Any other file is copied into `$SRC`.
- A `.zip` or `.tar.zst` is copied, not unpacked, and the recipe unpacks it itself.

Extraction runs as root with `--no-same-permissions` under a umask of 022, so no mode in an archive
survives with group or world write. A umask is the set of permission bits a process takes away
from every file it creates, and 022 takes away write permission for the group and for everyone
else. Root's `tar` otherwise restores every mode an archive carries. A tarball of `-rw-rw-rw-`
files (gimp-help's is one) then becomes a tree of them, and `make install` copies those modes into
the package. A tarball a recipe unpacks itself is outside this rule; the
[package lint](#the-package-lint) still refuses what it would ship.

Extraction also passes `--warning=no-unknown-keyword`. A tarball made by `git archive` or bsdtar
carries pax keywords GNU tar does not know, and each would otherwise be a line in the build log
about nothing that changes a file.

#### Refreshing config.guess and config.sub

`config.guess` and `config.sub` are two scripts shipped in a source that uses the GNU build tools
(autoconf and automake, together called autotools). The first guesses the name of the kind of
system the build runs on, and the second puts such a name into its standard form. Between
extraction and `build.sh`, every `config.guess` and `config.sub` under `$SRC_ROOT` whose
`timestamp='YYYY-MM-DD'` line is older than the copy automake installs (`/usr/share/automake-*/`)
is overwritten with automake's, keeping its mode and adding the execute bits.

The reason is musl, the C library KDOS is built on. An autotools release cut before musl was known
to these scripts guesses the host as `x86_64-pc-linux-gnu`, and a configure that trusts the guess
builds for a C library the tree does not have.

Some copies are left as they are:

- A copy newer than automake's, or one with no `timestamp=` line.
- Every file inside a vendored Rust crate. A directory holding `.cargo-checksum.json` records each
  file's hash there, and cargo refuses the build when one differs.

Before automake is installed, nothing is replaced. The refresh happens before `build.sh`, so a
recipe that regenerates its build system with `autoreconf -fi` gets automake's copies either way.

#### What kpkgbuild does to the staged files

Before rolling the package, `kpkgbuild` works through the files the build staged in `$PKG`. The
steps below are in the order it takes them.

**Libtool files.** `kpkgbuild` deletes every libtool `.la` file, because each names build-time
paths that do not exist on the target.

**Licence texts.** It copies the licence texts into the package:

- Every regular file at the top of `$SRC` whose name starts, in any case, with `LICENSE`,
  `LICENCE`, `COPYING`, `COPYRIGHT` or `NOTICE` goes to `usr/share/licenses/<name>/`.
- The files of a directory of such a name (REUSE's `LICENSES/`) go to a subdirectory there.
- Source files named like a licence (`license.c`, `COPYING.in`) are skipped.
- A symlink is followed only into the source tree or `/usr/share`.
- Whatever `build.sh` already put at a target name, file or symlink, is kept and never written
  through.

A text the source keeps anywhere else (`doc/COPYING`, a README section, the comment in a header)
is installed by `build.sh`. When the source only names a licence, `build.sh` copies its text from
a package already in the tree. A public-domain or CC0 source holds no licence text and installs
none. 70_image's `087_gates.sh` reports every package left with no `usr/share/licenses/<name>`.

The ports of our own carry no copy of KDOS's MIT text. 10_bootstrap's `000_file_system.sh` installs
the repository's `LICENSE` as `/usr/share/licenses/kdos/LICENSE`, which no package owns. For a
recipe with no `source` whose `license =` names `MIT`, kpkg makes the package's
`usr/share/licenses/<name>/LICENSE` a link to it, so a package of ours carries the link from the
[binhost](#the-binary-host) as on the image.

The recipe's `license =` key states the SPDX expression the texts belong to, and `kpkg info`
prints it. SPDX is a standard list of short names for licences.

**Size and language.** It then applies the
[size and language policy](../05-developer/writing-ports.md#size-and-language-policy). These are
removed:

- HTML and PDF manuals under `usr/share/doc` and `usr/share/texmf-dist/doc`, except the HTML a
  program opens itself: mednafen's manual, the book, R's help index and style sheet, and the in-app
  manuals and About pages of geany, gimagereader, texstudio, wsjtx, Wireshark, hatari, FreeCAD and
  SMPlayer.
- Every non-English message catalog, Qt translation, KDE handbook and manual-page directory.
- The section-8 manual pages of systemd units (`*.service.8` and the other unit types; section 5
  stays).
- Every directory that leaves empty.

`objcopy --strip-all --keep-section=.debug_*` then takes `.symtab` and `.strtab` out of each ELF
executable or shared object over 32 MiB that carries nothing after its sections. ELF is the file
format of Linux programs and libraries. `usr/share/licenses` is never pruned.

These steps run on `$PKG` before the archive and its manifest exist, so a removed path is never
owned by the package.

**Python files.** It then deletes two kinds of file:

- every `*.dist-info/direct_url.json`, which records the work directory pip installed from;
- the `__pycache__` directories under the bin directories, whose scripts are run and never
  imported.

It compiles every `.py` the package ships outside the bin directories, `etc` and `var` into
checked-hash bytecode in the package (`python3 -m compileall -f --invalidation-mode checked-hash`,
recording the installed path rather than the work directory). Bytecode is the compiled form of a
module, which Python keeps so that it does not compile the module again on the next import. The
bytecode is then in the package and its manifest. This matters because `/usr` is read-only to a
running program, so a module without it is compiled on every import and the cache is never
written. A package that ships an interpreter's own library (`python3`) is left as its install
compiled it, and before `python3` is installed nothing is compiled.

**The lint.** Last, the [package lint](#the-package-lint) reads the staged tree.

**The package file.** The package is written as `<name>-<version>-<release>.tar.xz.part` and
renamed to its final name only when the archive is complete, so a failed or interrupted roll
leaves no file under a package name. `kpkg install` and `kpkg verify` install or compare the exact
file that build reports having written, never a file found in `PACKAGE_DIR` by name. With the
cache kept, a search for `foo-` also matches `foo-bar-1.0-1.tar.xz`.

#### Checking the source hashes

A hash here is the SHA-256 checksum of a file's bytes. Before it touches the work directory,
`kpkgbuild` hashes every file a `sha256 =` entry names that is present beside the recipe or in
`kpkg`'s source directory (`SOURCE_DIR`, default `/var/cache/kpkg/sources`), and refuses on any
mismatch. This is the only time a source's bytes are read to be hashed. Extraction looks in the
same two places in the same order, so the file it unpacks is the file that was checked.

The check covers more than the `source =` list on purpose, because of vendor bundles (see [Where
sources come from](#where-sources-come-from)). A vendor bundle is declared with a hash but named by
no `source =` line. 179 ports carry a vendor bundle, most of them Go, Rust, Python or Haskell
programs, with pdfium among the rest, and each unpacks it in `build.sh` itself. A check that walked
`source =` alone would compile those ports from bytes nothing had looked at.

A declared file that is in neither place is skipped rather than refused. A source the build needs
is caught when extraction cannot find it. Failing on a declared file the build never opens would
refuse a port over a hash that cannot affect it.

Extraction then checks that every source it unpacks is declared. A source the recipe names with no
`sha256 =` for it is a hard failure, not a warning. `KDOS_ALLOW_UNVERIFIED=1` is the escape hatch
for bringing up a new port before its hash is known, and `testing/preflight.sh` checks that no
recipe in the tree needs it.

The first `source =` entry is looked for under the standard name `<name>-<version>.<ext>` (for
example `zlib-1.4.tar.gz`), which is the name `ports/fetch` saves it under. Later entries keep
their URL's basename, and `file::url` names a file explicitly.

### The package lint

A lint is an automatic check for known mistakes. The package lint is the last step before the
roll, and it reads the staged tree (`src/system/kdos-kpkg/lint.c`). Every rule below is a fact
about the files a user's machine receives, so a failure refuses the package. The build prints the
first 20 failing paths with `ERROR: lint:` and a reason, then a count of the rest, and writes no
package file. Paths are read with the merged-`/usr` aliases folded, so `bin/x` is checked as
`usr/bin/x`.

| Rule | Fails | Allowed |
|---|---|---|
| Layout | A payload path outside `bin`, `boot`, `etc`, `lib`, `sbin`, `usr` and `var`; or under `usr/lib64`, `lib64`, `usr/etc`, `usr/var`, `usr/doc`, `usr/com`, `usr/lib/systemd`, `lib/systemd`, `etc/X11`, `etc/grub.d` or `etc/bash_completion.d` | `usr/local`, `run` and `var/run` in a `kdos-*` package only |
| Readable | A regular file without `o+r` that is neither setuid nor setgid | `etc/shadow*`, `etc/gshadow*`, `etc/sudoers`, `etc/sudoers.dist`, `etc/sudoers.d/*`, `etc/ppp/*-secrets`, `etc/cups/*.conf*`, `usr/lib/cups/backend/*`, `etc/freeipmi/*.conf`, `etc/fwupd/fwupd.conf`, `etc/mumble/mumble-server.ini`, `etc/skel/.msmtprc`, `etc/skel/.mbsyncrc` |
| Executable | A regular file under `usr/bin` or `usr/sbin` with no `x` bit | Modules and data upstream installs beside its programs: icestorm's `icebox.py` and `iceboxdb.py`, gmsh's `onelab.py`, brltty's `brltty-prologue.*` and `brltty-config.sh`, sdcc's `sdcdb*.el`, wsjtx's `ALLCALL7.TXT` and `sounds/` |
| World-writable | A path with `o+w` and no sticky bit | Nothing |
| Patch leftovers | A `*.orig` or `*.rej` file | `Cargo.toml.orig` and `package.json.orig`, which are upstream content; Cargo lists the first in each vendored crate's checksum file |
| pkg-config | A `.pc` with no or an empty `Version`; `/usr/local` or `/var/cache/kpkg` anywhere in it; `--sort-common`, `-z,now` or `pack-relative-relocs` (the tree's `LDFLAGS`) in a `Libs` line; a module `pkgconf --cflags --libs` cannot resolve | A `-f*prefix-map=/var/cache/kpkg/work=` flag, which maps the work directory away |
| ELF | An x86-64 executable or shared object with an executable stack, a `TEXTREL`, or an `RPATH`/`RUNPATH` entry under `/var/cache`, `/workspace` or `/tmp`, or neither absolute nor `$ORIGIN`-based; any ELF file naming `/usr/etc` or `/usr/var` as a path | Objects under a `testdata/` directory; `whereis` (a search-list entry), `useradd` (the `--usr-skel` default) and `orca-slicer` (a path on the printer) for the `/usr/etc` string |

`usr/lib64` and `lib64` are refused because the database folds only top-level aliases
(`kp_canon_load`, [Who owns a file](#who-owns-a-file)). With `/usr/lib64` a link to `lib`,
`./usr/lib64/x` and `./usr/lib/x` would be two ownership keys for one file, and neither install
would see the other's claim.

The pkg-config rule resolves every module the package ships, with the package's own `pkgconfig`
directories searched first. When `kpkg` runs as root it does this as uid 65534, an unprivileged
user id, so a module whose file or whose `Requires` is unreadable to an ordinary user fails here
rather than in that user's build. A work directory uid 65534 cannot reach is resolved as root
instead. Before `pkgconf` is installed, no module is resolved.

Four findings warn and do not fail. Each is printed once per build with a count and the first five
paths:

- a group-writable path outside setgid paths and `/var/games`;
- an object without `BIND_NOW`;
- a plain `/usr/lib` `RPATH` entry;
- an empty `RPATH` component, which musl's loader skips.

[Writing ports](../05-developer/writing-ports.md#what-the-package-lint-refuses) says what a recipe
does about each.

## Deciding what to rebuild

A build has to answer one question for every port: has anything changed since the package was
built? The build must not recompile some 2,000 ports on every run, and must not skip one whose
recipe changed. Two hashes decide, and they are the same two the binary host uses. Two equal
hashes mean the inputs were the same.

### `E:` — the recipe hash

The recipe hash is SHA-256 over the `kpkgbuild` file, `build.sh`, `postinstall.sh` and every
`.patch` file, sorted by name, each contributing its name, its length *and* its bytes. The length
stops two files from hashing the same as one by moving the boundary between them. The result is an
exact statement of what a package was built from.

#### A port with a source

For a port that names a `source =`, every other file in the directory, subdirectories included, is
hashed after the recipe files, in the same sorted name-length-bytes form. The exception is the
files a `sha256 =` line names. A tarball or a vendor bundle is covered by its own `sha256 =` line,
which `kpkgbuild` checks before it builds anything (see
[What a build verifies](#what-a-build-verifies)), so hashing it here as well would only change the
key for nothing. A port holding only its recipe files and its named sources hashes exactly as its
recipe files alone.

The files this reaches are the ones `build.sh` reads from `$PORT_SRC` and nothing else vouches
for. `linux` starts its kernel configuration from `kdos.config`, signs modules under the identity
in `x509.genkey` and copies in its panic-screen logo this way, and `epy` installs a `.desktop`
file; editing one rebuilds the port.

A stray file beside a recipe also changes the hash and rebuilds the port. Examples are an editor
backup, a `kpkgbuild.new` or a fetched tarball no `sha256 =` line names any more. `make fetch`
removes the last kind when it is a hard link into `ports/.srccache` (see
[Archives preflight accepts](../05-developer/writing-ports.md#archives-preflight-accepts)).

A directory named `__pycache__` is skipped at every depth. It is bytecode Python writes beside a
module it imports, and a port that links in a tree of scripts, as `kdos-kfs` links `script/book`,
would otherwise hash whatever a host run happened to import.

#### The one file never hashed

The one file never hashed is `kfs.md`, the port's note in the KDOS from Scratch book under
`docs/kfs`. The port's own build never reads it, so adding, editing or removing it leaves the
hash, and the installed package, as they were. This holds for a port with or without a
`source =`. It is skipped only directly beside the recipe: a file of that name in a subdirectory,
such as a fork's `src/`, is hashed like any other.

The note still changes the book's text, so the book keeps a stamp of its own,
`docs/kfs/data/recipes.stamp`. `script/book/kfsgen.py` takes every port's recipe hash by this
rule, which must change with `kp_hash.c`'s, and then hashes every `kfs.md`, the phase lists and
every other file the book reads that no recipe hash covers. The chain that follows a changed note
is:

1. The changed note stales the stamp.
2. `testing/kfscheck.py` fails until `make book-stamp` rewrites it.
3. The rewritten stamp under `docs/kfs` changes the recipe hash of `kdos-kfs`, the port that ships
   the book, and of no other.

#### A port without a source

A port with no `source =` is different, and this is what keeps the rule true for this tree's own
code. Such a port builds out of its own directory: nothing names those files and no checksum covers
them. If only the four recipe files were hashed, editing a `.c` file would change nothing the build
can see. The port would report as installed and current, and the tree would keep the binary it
already had. The symptom would never be a build error; it would be a shipped program behaving like
an older one.

So a source-less port hashes its whole directory, sorted at every level. A port under `src/`
hashes all of `src/libs` with it. The library directory is found at `../../libs` from the port,
which from `src/<area>/<name>/` is `src/libs`. Each `build.sh` names which libraries it compiles,
and working that out would need a shell parser inside the package manager, so every library is
included.

The two source-less ports in `ports/core`, `containers-common` and `musl-ldd`, compile none of
those libraries. From `ports/core/<shelf>/<name>/`, `../../libs` is `ports/core/libs`, which does
not exist, so their hash covers their own directory alone. This is why no shelf may be named
`libs`: a shelf by that name would be hashed whole into both recipes, and preflight and the
pre-push hook refuse it.

The cost is that editing one library rebuilds every port of KDOS's own, not only the ones that use
it. Upstream ports' hashes are unaffected.
[Decisions](../01-philosophy/decisions.md#a-library-edit-rebuilds-every-in-tree-port) weighs that
cost.

### `B:` — the build-config hash

The build-config hash says how a package was built: with which compiler, for which machine, under
which flags. It is SHA-256 over these terms:

- the architecture;
- the C library (always musl);
- the target triple (`KDOS_TARGET`, or `native`);
- the compiler as `$CC` names it (`cc` when unset) with the version its `-dumpversion` prints;
- the `CFLAGS`, `CXXFLAGS` and `LDFLAGS`.

Two machines with the same `B:` produce comparable binaries; two with different `B:` do not,
whatever the recipe says.

Every term but the architecture and the C library is read from the environment of the process
running `kpkg`, not from any file. The build's chroot phases set `CC`, `CFLAGS`, `CXXFLAGS` and
`LDFLAGS` in `script/env/chroot.env` and `script/env/common.env` (`CC=gcc`, and flags that carry
`-ffile-prefix-map` and `-Wl,--build-id=sha1`) and leave `KDOS_TARGET` unset. A shell on an
installed machine sets none of them. The same compiler therefore hashes to a different `B:` at a
login prompt than inside the build.

`KPKG_CC_ID`, when set, is the compiler field itself, and no compiler is run. The image's stage step
writes the build's `CC`, `CXX`, flags and `KDOS_TARGET` into `/etc/kdos/chroot.env` with
`KPKG_CC_ID=<CC> <version>`, asked of the compiler before the strip leaves gcc's driver out, and
`kdos update` loads that file before every `kpkg` it runs. A machine installed from the image has
no compiler to ask, and without the record it would hash `cc=unknown` and match no prebuilt
package.

The same file carries what else a recipe's result depends on and the hash does not name:

- the Rust `-sys` crate switches that link the system library instead of a crate's own copy;
- `CMAKE_BUILD_TYPE`, the Cargo and Go settings and `SOURCE_DATE_EPOCH`;
- `CONFIG_SITE` and `KDOS_BUILD_PATH`, naming the build's autoconf site file and its `ninja` and
  `meson` wrappers, copied to `/usr/share/kdos/build`.

`kdos update` sets every line, and puts `KDOS_BUILD_PATH` first on `PATH`, so a port built on the
machine is built as the binhost's was.

Both hashes include their field names, because a hash over values alone collides the moment
two fields swap.

### The three states

This is where the recipe hash is put to use. With `KPKG_STRICT_RECIPE=1`, which
`script/env/common.env` sets for every build phase, `kpkg` compares an installed package's recorded
recipe hash with the port as it stands. Without it, as in an interactive `kpkg install`, an
installed package is skipped whatever its recipe says. With the check on:

| State | Result |
|---|---|
| Hashes match | Skip |
| Hashes differ | Rebuild |
| No recorded hash, or a corrupt one | Skip |

The third row makes the check safe on a tree that has packages without a record. Absent reads as
*unknown*, never as *changed*, so no package is rebuilt merely for lacking a record. A record that
is not exactly 64 lowercase hex digits is treated the same way; reading it as a mismatch would
rebuild that one package on every run, with nothing saying why.

The price is that a package with no record is never rebuilt for a recipe change. Only a direct
`kpkgadd` leaves a package without one. It does so even over a package that had a record, since it
removes the old record before it writes the entry. Such a package stays as it is until
`kpkg install -f` builds it again.

#### When the hash is taken and recorded

The hash is taken from the port directory when the build starts, and recorded in
`/var/lib/kpkg/db/.recipe/<name>` after a successful install, never before. A record written ahead
of a build that then fails would claim a recipe is installed that is not.

Because the hash is of the recipe the build started from, an edit made to the port while it builds
leaves a record that does not match the edited port, and the next strict run rebuilds it.

The record is a separate file rather than a field of the database entry, so the entry keeps the
fixed shape given under [Packages](#packages): the version and release on the first line, then the
manifest.

#### Where the check runs

The dependency solver applies the check, not the install loop. An installed and current package is
dropped before the loop runs, so a check placed later would reach only packages named on the
command line and miss every *dependency* whose recipe changed.

The build orchestrator, kdosbuild, asks the same question on the host before it enters the chroot,
the directory tree the build runs inside as if it were the root of the system. A package phase's
order is resolved against an empty database, so it names every port in the phase's closure.
kdosbuild calls the same `kp_installed_current()` for each, over `build/fs/var/lib/kpkg/db` and the
phase's repositories as the host sees them. It does so twice: once when the phase's order is
resolved and again when the run reaches the port. A port that is still installed and current then
never becomes a `kpkg install` step. A port the build plan forces, and one the host cannot find,
still run, and `kpkg` applies the check again to every step that does. See
[How a phase runs](../05-developer/build-system.md#how-a-phase-runs).

## The package store

The package store saves build time by keeping finished packages and reusing them. A port whose
recipe, environment and dependencies are exactly those of a package built before is installed from
that package instead of being built.

- The store is `build/pkgstore`.
- It is off by default, and `make build KDOS_PKG_STORE=1` turns it on (`check` builds anyway and
  compares; see below).
- Inside `kpkg` it is `KPKG_STORE=<dir>`, and it applies to `kpkg install` and to `--build-only`,
  after the installed-and-current skip and before the build.
- `-f` never reads it.

Each entry is a directory named by its key, holding the package file and a `META` file:

```text
build/pkgstore/<key[0:2]>/<key>/
    <name>-<version>-<release>.tar.xz
    META        P: V: R: F: C:<sha256 of the file>, one X:<name> <pkgsha> per undeclared link
```

**The key** decides whether a stored package may stand in for a build. It is SHA-256 over
`field=value` lines:

| Field | Value |
|---|---|
| `format` | `KP_STORE_FORMAT` in `kpkg.h`, raised whenever `build.c`, `prune.c` or `lint.c` changes what a package holds |
| `recipe` | The port's recipe hash, as `.recipe/` records it |
| `pack` | `kept` or `transient`, the xz setting the package carries |
| `salt` | `KPKG_STORE_SALT`: kdosbuild hashes `script/phases/00_cross`, `script/phases/10_bootstrap`, `script/lib`, `script/env`, the recipe hash of every port those scripts build, and `fs/etc/passwd`, `group` and `ld-musl-x86_64.path`. With no salt the key is unknown, and every port builds without storing |
| `env` | The sorted environment, less job counts (`MAKEFLAGS`, `NINJAFLAGS`, `KDOS_JOBS`, `CMAKE_BUILD_PARALLEL_LEVEL`, `CARGO_BUILD_JOBS`), the compiler cache (`KDOS_CCACHE`, `CCACHE_*`, the CMake launchers), every `KPKG_*`, the packaging and store switches, `KDOS_PHASE_*`, `KDOS_SNAPSHOT_*`, `MARK`, `CHROOT`, `PORT_REPO`, `TERM`, `PWD`, `OLDPWD`, `SHLVL` and `_` |
| `dep` | `<name> <pkgsha>` for every port in the declared transitive closure and in `KPKG_STORE_BASE` (set in `script/env/chroot.env`: the toolchain and base userland), sorted; `-` for one not installed |

`<pkgsha>` is the `.pkgsha/` record: the hash of the package *file*, so a dependency rebuilt into
different bytes changes the key of everything above it. An installed member with no `.pkgsha` makes
the key unknown: the port builds and nothing is stored.

The file hash depends on the xz setting. A build that keeps its packages (`KDOS_MAKE_BINHOST=1`)
and one that does not therefore key every dependent port differently. That costs misses, never a
wrong hit.

A lookup ends in a hit or a miss:

- **A hit** prints `Reusing <pkg> from the store (<key12>)`, installs the stored file, records the
  recipe hash, and marks the entry used.
- **A miss** builds, and once the package is installed it is stored under the key computed *before*
  the build.

Each file is written under `.tmp.<pid>` and renamed, `META` last; a directory without `META` is not
an entry. A stored file whose hash differs from its `C:` is a miss. No store failure fails an
install.

**`X:` lines** cover what the key cannot see. After the install `kpkg` reads each ELF file the
package owns (its `DT_NEEDED`, the list of shared libraries the file asks for, with no process per
file), resolves each library in `usr/lib`, `lib` and `usr/local/lib`, and looks up the owner. An
owner that is not the port and not in its closure is an undeclared link:
`<pkg> links <owner> without declaring it` is printed and the entry gets `X:<owner> <pkgsha>`,
which a lookup requires to match what is installed.

`X:` lines have limits of their own. They cannot see a library opened with `dlopen`, a header-only
or static dependency, a tool the build ran, or a feature a configure script switched on because it
found something; see
[Known gaps](../06-reference/known-gaps.md#the-package-store-keys-only-what-a-port-declares).

### Check mode

Check mode tests the store against a real build. `KDOS_PKG_STORE=check` (`KPKG_STORE_CHECK=1`)
builds every hit anyway and compares the result with the stored file. A difference appends
`<pkg> <key12> stored=<sha> built=<sha>` and the first members that differ to
`build/logs/pkgstore-check.log`, and the entry is replaced; the install never fails. A port that
shows up there is not reproducible, or reads an input the key does not cover.

`linux`, `python3` and `libcamera` show up there whenever they are rebuilt over a stored entry
(see [Reproducible packages](#reproducible-packages)). Every port above `python3` then builds
under a new key, with nothing stored to compare.

### Why the binhost's identity is not reused

A binhost entry is matched on architecture, build-config hash and recipe hash
([The binary host](#the-binary-host)). That is enough for a finished system installing a finished
package. It has no dependency term, though, so during a build it would install a package linked
against a library that has since changed. The store key names every dependency's exact bytes
instead.

### Eviction

Eviction keeps the store from growing without limit. `kpkg store gc <dir> <max-size>` deletes
entries, least recently used first by `META`'s modification time, until the store fits. `70_image`'s
`015_pkgstore.sh` runs it when the store is on, with `KDOS_PKG_STORE_MAX` (default `60G`).

## Reproducible packages

A package built twice from the same tree is byte-identical: the two files are the same, byte for
byte. The end of this section says what that makes possible.

That is a property of one function, the archive roller inside `kpkg`, rather than of some 2,000
recipes, which is why `kpkg` rolls the archive itself instead of letting each `build.sh` do it.

Each setting removes one source of difference between two builds:

| Setting | Without it |
|---|---|
| `--sort=name` | Directory order is filesystem order, which is not stable even between two copies of the same tree |
| `--mtime=@$SOURCE_DATE_EPOCH` | Every file carries the second it was installed; with the variable unset, `kpkg` uses 0 |
| `--owner=0 --group=0 --numeric-owner` | The builder's user id, and its *name* as text in the header |
| `--format=gnu` | Extended (pax) headers carry access and change times, which are wall clock; plain ustar cannot hold a path over 255 bytes, which some ports have |
| `--use-compress-program=xz -9 -T0 --block-size=32MiB --no-adjust` | The compressed bytes depend on the preset and the block size, which are pinned; the thread count does not reach them |
| `XZ_OPT` and `XZ_DEFAULTS` held out of the environment while `xz` runs | `-e` or `--check` in the environment changes the bytes, and a memory limit would lower the dictionary; every port's `build.sh`, including the next one in the same `kpkg install`, still sees both |
| `umask(022)` before the build | A file created without an explicit mode takes the builder's umask: the one source of drift that is not in the archive call |

#### How xz is kept deterministic

`xz` is the compressor a package is packed with. Multi-threaded `xz` is deterministic, meaning the
same input always gives the same output: any `-T` of one or more in its multi-threaded mode writes
the same bytes on one core or sixteen. The self-test checks this by recompressing a package with
`xz -9 -T+1 --block-size=32MiB` and comparing.

`-T1` is a different encoder, the single-threaded mode, with different output, and is never used to
compress a package. Decoding takes `-T1` (`kpkgadd`'s extraction), which bounds an install's memory
and changes no bytes.

`--no-adjust` turns a memory limit that would lower the dictionary into a failure instead of a
different package. Both `xz` builds in the tree are built with threads, which the multi-threaded
mode needs.

#### Which packages get the kept setting

The `xz -9` line of the table above is the kept setting. Only a package that nothing reads after
its install gets the cheap `-0` preset instead. That is `kpkg install` without a kept cache, which
deletes the file once `kpkgadd` has read it.

These all use the kept setting, so every package that can be published, compared or rebuilt from a
delta has the same bytes:

- `kpkgbuild` on its own;
- `kpkg install --keep-cache` (so every package of `make build KDOS_MAKE_BINHOST=1`);
- `kpkg verify --repro`;
- `kpkg apply-delta`.

A change to the kept setting changes every package's hash, so a published binhost and its deltas
are regenerated together.

`kpkgbuild` reports the time each package took to roll as `Packaged <name>: <N> MB in <s> s`, the
size being the staged tree before compression.

#### The build environment

The archive settings are one half of reproducibility. The other half is five settings in
`script/env/common.env`, which every phase's environment sources:

| Line | Purpose |
|---|---|
| `SOURCE_DATE_EPOCH=1735689600` | A pinned epoch, not the current date and not derived from git: the build container mounts `build`, `src`, `fs`, `script`, `ports`, `docs`, `testing`, the `Makefile`, the `Dockerfile` and `LICENSE`, never the repository's `.git` |
| `TZ=UTC` | Dates formatted during the build do not depend on the builder's zone |
| `LC_ALL=C` | Sorting and formatting do not depend on the builder's locale. The chroot phases replace it with `C.UTF-8` in `script/env/chroot.env`; musl collates every locale byte by byte and formats dates in `C.UTF-8` as in `C`, so the output is the same |
| `-ffile-prefix-map=/var/cache/kpkg/work=/build`, on `CFLAGS` and `CXXFLAGS`, and on `FFLAGS` and `FCFLAGS` where the phase sets them | Rewrites the build directory out of `__FILE__` and debug paths |
| `-Wl,--build-id=sha1` | The build identifier is a function of the contents, not random |

#### The compiler cache

The compiler cache never changes a byte. CMake ports in the chroot compile through ccache, a
program that keeps the result of a compile and hands it back when the same compile is asked for
again (see [The compiler cache](../05-developer/how-kdos-is-built.md#the-compiler-cache)). Three
settings in `script/env/chroot.env` make a cached object the one a compile would write:

- No `base_dir`, which would rewrite paths past `-ffile-prefix-map`.
- A compiler check that is a string of the compiler ports' recipe hashes, gcc's version and the
  epoch, never a modification time kpkg has pinned.
- The compiler launched through CMake's launcher variables rather than a masquerade directory,
  whose path CMake would record in shipped files.

`testing/preflight.sh` fails when any of them changes.

#### Vendor bundles and the kernel

`ports/fetch` rolls vendor bundles with the same tar settings and its own pinned `xz -9 -T1`, so
regenerating a bundle reproduces the file its `sha256 =` names. That compressor is part of every
vendor bundle's hash and is not the package compressor.

The kernel takes four more values from the builder unless told otherwise, and `linux`'s
`build.sh` pins them:

- `KBUILD_BUILD_TIMESTAMP` (`SOURCE_DATE_EPOCH` written as a date);
- `KBUILD_BUILD_USER` and `KBUILD_BUILD_HOST` (both `kdos`);
- `KBUILD_BUILD_VERSION` (`1`).

Left unset, `uname -v` and the boot banner carry the build container's hostname and the second the
build ran. Its module-signing key is pinned too, in `build/keys/` (see
[Module signing](security-model.md#module-signing)).

The `linux` package is still not byte-identical. An ECDSA signature uses a fresh random number
each time it is made, so every module's appended signature differs between two builds of the same
tree (see
[Known gaps](../06-reference/known-gaps.md#the-kernel-package-differs-between-two-builds-of-the-same-tree)).

#### Python and libcamera

`python3` differs between two builds of the same tree as well. It is built with profile-guided
optimisation: its compiled code follows the execution counts of a training run of CPython's test
suite. Those counts move from run to run with the string hash seed, the address-space layout,
threads, subprocesses, random temporary file names and the clock. So `libpython` and the extension
modules under `lib-dynload` differ. A store key names each dependency's package hash, so every port
whose closure reaches `python3` gets a new key whenever `python3` is rebuilt (see
[Known gaps](../06-reference/known-gaps.md#python3-differs-between-two-builds-of-the-same-tree)).

`libcamera` differs too. It signs its IPA modules with a key its build generates afresh, and
compiles the public half of that key into its library (see
[Known gaps](../06-reference/known-gaps.md#libcamera-differs-between-two-builds-of-the-same-tree)).

#### What reproducibility is for

Reproducibility has three uses here:

- It makes a signed binary host meaningful.
- It lets a delta rebuild a package that still verifies against the *original* signature.
- It lets a rebuild be checked against what it was built from (`kpkg verify --repro`).

## The binary host

A **binary host** (binhost) is a directory of prebuilt packages with a signed index. Its purpose is
to save compiling: everything in it can also be built from source on the machine. `kpkg binhost`
reads a directory: a USB stick, an NFS mount, or the cache `kdos update` downloads a release's
binhost into (see [Updating a machine](#updating-a-machine)).

The four commands below make a signing key, index and sign a directory of packages, trust the key
on a machine, and install one package from the directory:

```sh
kpkg keygen builder                      # once, on the machine that builds
kpkg index /repo --sign builder.key      # PACKAGES + PACKAGES.sig + a sidecar per package
cp builder.pub /etc/kdos/keys/           # on every machine that should trust it
kpkg binhost /repo zlib                  # install it, or say why it will not
```

#### The index

The index, `PACKAGES`, lists every package in the directory. `kpkg index` replaces it whole,
through a dot-named temporary file renamed over it. A hard link to the old file, such as a release
candidate lane `testing/rclanes.sh` staged, keeps the old bytes that `PACKAGES.sig` signed, and a
client reading it during an index never sees half of either. It is a flat text file in the shape
Alpine uses: single-character keys, one stanza (a block of lines) per package, a blank line
between stanzas. It parses in a few dozen lines of C and reads well in a pager. A header stanza
(`K:kdos-index-1`, then the indexing machine's `A:` and `B:`) opens the file. Each package stanza
carries:

| Key | Value |
|---|---|
| `P:` `V:` `R:` | Name, version, release |
| `A:` | Architecture |
| `F:` | The package file name |
| `S:` `C:` | Its size and SHA-256 |
| `I:` | The bytes the package takes once installed: the larger of its tar's unpacked size, read from the `.xz` file's own stream index with nothing decompressed, and the disk its installed files take on the indexing machine when that machine holds the same version and release with a file record. The tar's size alone undercounts a package of many small files, each taking a whole block on disk, and the measure alone undercounts on a filesystem that compresses. Absent when neither can be read; `kpkg index` says how many packages carry none. `kdos update install` sums it to refuse an install that would not fit on the root ([`kdos update install`](../04-programs/kdos-command.md#install-routes-and-groups)), and reads a stanza without it as unsized |
| `B:` | The build-config hash of the machine that wrote the index |
| `E:` | The recipe hash, taken from the ports tree on that machine; empty for a package whose port that tree does not have, or for a file whose version and release are not the ones its recipe there declares |
| `T:` | The recipe's description |
| `N:` | Written by `kpkg index --buildonly <file>` only: the ports of that list the package needs at run time, space-separated, from its run-time needs record in the indexing machine's database (empty: measured, none needed). Absent for a file whose version and release are not the installed ones or a package with no record, which a client reads as unmeasured |

#### When a prebuilt package is used

Three equality tests decide whether a prebuilt package is usable, and there is no "close enough":

- the architecture;
- the build-config hash `B:`;
- the recipe hash `E:`.

Anything else builds from source. `kpkg binhost` says which test failed, and its exit status says
what happened:

| Exit | Meaning |
|---|---|
| 0 | The prebuilt package was used, or under `--dry-run` would be |
| 1 | No match, so build it from source; also a usage error (its usage on standard error), or a matching package whose install failed |
| 2 | Refused: no index, no trusted key, or verification failed |

`B:` is read from the environment (see [`B:` — the build-config hash](#b--the-build-config-hash)).
For the hashes to match, the client has to run `kpkg binhost` with the `CC`, `CFLAGS`, `CXXFLAGS`,
`LDFLAGS` and `KDOS_TARGET` the indexing machine had. A binhost the build wrote was indexed under
the chroot's environment, so `kpkg binhost` typed at an ordinary shell reports
`different build config` for every package in it.

The package goes in through `kpkgadd`, into `--root` or `KPKG_ROOT` when either is set. After a
successful install `kpkg binhost` records the stanza's `E:` as the package's recipe hash, the way
`kpkg install` records its own, since that `E:` equals this tree's recipe hash (see
[The three states](#the-three-states)).

#### The binhost a build writes

`make build KDOS_MAKE_BINHOST=1` writes such a directory at `build/binhost/`. Every `kpkg install`
of the build keeps the package it made, and the image phase, `70_image`, moves them there and
indexes them with the key `build/binhost-key/kdos-binhost.key`. The key is made on the first such
run and never replaced; its public half is copied beside the index as `kdos-binhost.pub`.

Beside them the phase writes `swcatalog--xml--kdos-binhost.xml`, signed with the same key. This is
the AppStream catalogue of the applications those packages install, from which Discover offers
ports to install. Its writer, `kdos-discover-catalog`, has a rule for a metainfo component that
names no `desktop-id` launchable. It takes the component to launch `usr/share/applications/<id>`
(or `<id>.desktop`) when the same package owns that entry. The component is written with that
launchable and, when it names no icon, the entry's `Icon=`, and the entry is not written again as
a component of its own.

Every name in the directory is flat, because a release asset cannot sit in a directory. The last
thing the phase writes is the directory's [release index](#the-release-index), `kdos-update.idx`,
signed with the binhost key. It names each file at the path a client asks for (`binhost/PACKAGES`,
`binhost/<package>`, `binhost/swcatalog/xml/kdos-binhost.xml`) with its size and SHA-256. The
directory, copied to a stick or served as it is, is a place `binhost =` in `update.conf` can name.

The directory accumulates: each run adds the packages it built and keeps the current ones earlier
runs left, and `--fresh` removes nothing from it.

`kpkg index` takes each package's `E:` from the ports tree it runs on, looked up by package name,
and writes it only for the file whose version and release are the ones that recipe declares. The
step indexes with `PORT_REPO` set to every repository the build installs from, `/ports/core` and
the four `src/` areas, so a package of KDOS's own carries its recipe hash like any other. A machine
finds the same recipes under `/ports/src/<area>` and computes the same hash.

A superseded file an earlier run left, or a file of a port the tree has no recipe for, gets an
empty `E:`. The step moves each such file and its `.sig` to `build/binhost-superseded/`, outside
the directory, and indexes again. `PACKAGES`, the catalogue and the release index then name the
same files, and a client is only ever handed the current recipe's build. A delta (a stanza with
`O:`) stays.

**The binhost holds every port of the tree, as the build installed it.** After the second index
the step runs `ports/binhostcheck` over the directory, the build tree's database and the same
repositories. It stops the build with `FATAL: /kdos/build/binhost is not this tree's build` on
either of two findings, each a `FAIL` line naming the ports:

- *missing*: a port of the tree, other than those `ports/unbuilt` lists, with no current stanza
  (one with an `E:` and no `O:`). The build never kept a package of its recipe, because the port
  was installed without `KDOS_MAKE_BINHOST=1`, and a machine holding the port would find nothing
  to update it to.
- *stale*: a current stanza whose package is not installed, is installed as another version or
  release, from other bytes (the database's `.pkgsha/<name>` is not the stanza's `C:`), or from
  another recipe (`.recipe/<name>` is not its `E:`), or with either record absent; or a port with
  two current stanzas. Nothing then proves the file is the build of the recipe its `E:` names. A
  rebuild without the flag replaces the installed package and leaves the directory's older file
  of the same name, which `kpkg index` stamps with the current recipe's hash; a machine would then
  take an old build as current.

There are two cures. Rebuild the named ports with the flag set, or, for a package the tree does
not install, move its file and `.sig` out of `build/binhost`. A binhost that is to hold only this
tree's builds starts from an empty `build/binhost` and a build that installs every port with the
flag.

**Each package's `N:` line names the build-only ports it needs at run time.** The step runs
`kpkg index --buildonly /ports/buildonly` over the build tree's database. For a file of the
version and release installed there, `kpkg index` reads the package's
[run-time needs](#run-time-needs) record, resolves each edge to the installed package that
provides it, and writes the ones `ports/buildonly` lists, in that file's order, as `N:<port> …`.

An empty `N:` says the package was measured and needs none of them. A stanza with no `N:` (a
package installed with no needs record) is unmeasured. Two examples: `kcharselect`'s line is
empty, so a prebuilt install of it takes no `cmake`; `wesnoth`'s names `boost`.

The record reads the run-time facet alone, so a program only a build runs, linked against a
build-only port, belongs in the recipe's [`facet_dev =`](#facets). `python3-pyside6` puts its
`shiboken6` binding generator there, the one file of the package that links `libclang`. Its `N:`
line then names no `clang`, so a prebuilt Falkon or FreeCAD installs the bindings without the
compiler.

`chromium`'s line is empty, and `ports/buildonly` lists the `compiler-rt`, `crubit`, `esbuild` and
`typescript-go` its build runs, so a prebuilt Chromium takes none of them, nor `crubit`'s `rust`.

`70_image/087_gates.sh` fails a `KDOS_MAKE_BINHOST=1` build that leaves a current stanza (one with
an `E:` and no `O:`) without an `N:` line.

**The release index names what `PACKAGES` names.** Both are written over the directory once the
superseded files are out of it, so a release carries exactly its own tree's packages and a
client is never pointed by `PACKAGES` at a file no release holds. A package file larger than one
release asset (`KDOS_PART_SIZE`, 1,900 MiB) fails the step, because `kdos update install` takes a
package whole and the release could not carry it.

**The binhost is the release's package repository.** It holds every port the release built, the
ones its [base image](#the-base-image) leaves out included, and a machine takes the binhost of
the release its `/ports/TREE` names, so its packages are always the ones built against the base
it runs. `ports/publish --release` publishes the directory with a release; see
[Publishing a release](#publishing-a-release).

Gentoo solves the same problem by matching USE flags between the builder and the client. KDOS has
no USE flags, so the whole question reduces to these equality tests. `kdos update` takes a release's
binhost as one of its lanes, and `kpkg binhost` is also a tool to run by hand.
[How KDOS differs](../01-philosophy/how-kdos-differs.md#updates) sets this against other
distributions' update models.

### Signing

A signature lets a machine check that a file came from the holder of a key and has not been
changed since. A key is a pair: a private half that signs, and a public half that checks.

Signatures are Ed25519, through Monocypher, a vendored implementation dual-licensed BSD-2-Clause and
CC0, under `src/libs/libksig/monocypher`. See [The C libraries](../05-developer/c-libraries.md).

One signature over the index covers every package, because the index carries each package's hash.
A per-package sidecar signature, `<file>.sig`, exists for the separate case of a package travelling
on a stick with no index beside it. [Signing the index, not every package](../01-philosophy/decisions.md#signing-the-index-not-every-package)
gives the reasoning, and [Signing and trust](security-model.md#signing-and-trust) sets these keys
beside the system's other keyrings.

The scheme keeps these rules:

- A key id is a label, not a selector. Every signature line is tried against every key in the
  trusted directory, and against nothing outside it. Tools report the key that verified, not the id
  the line claimed, and a line naming an unknown id still verifies if a trusted key signed it. A
  signature that could supply its own key would verify nothing.
- A bad signature is treated differently from a missing one. Installing a package whose sidecar
  fails is refused. One with no sidecar is allowed, because locally built packages are the majority
  and are never signed, and so is one whose sidecar cannot be checked because the machine trusts no
  key at all. `KPKG_REQUIRE_SIG=1` is the stricter policy for a machine that installs only from a
  binhost: it refuses both.
- `--insecure` prints a warning every time it is used, so it is never left quietly in a script.
- Everything is verified before use: the index before it is believed, and a package's hash before
  it is unpacked.
- Several signatures are allowed. A signature file is one line per signature, and any line a
  trusted key verifies is enough, so a file signed by both keys during a rollover keeps working for
  a client trusting either. `kpkg index --sign` and `kpkg sign` replace the file with one line from
  the one key they are given; a second signature is added by appending the line another key wrote.
- The private key is written with mode 0600 and exclusive creation, so an existing key is never
  replaced, and reading it back is refused if its mode has loosened.

The trusted directory is the policy. Every readable `*.pub` key file in it is a trusted key, up to
16, taken in name order. A seventeenth and any after it are not loaded, and the loader names each
one on stderr (`<dir>: a keyring holds at most 16 keys; <name> is not trusted`).

There is no revocation list and no online check: trusting a key is copying a file in, and removing
trust is deleting it. The loader does not descend into subdirectories, which keeps three
directories as separate policies:

- `/etc/kdos/keys` (host packages);
- `/etc/kdos/keys/packs` (application packs);
- `/etc/kdos/keys/tree` (the signed ports tree `kdos update fetch` takes).

Ports built from source are not signed and need no signature. A port is compiled on the machine
that installs it, and its integrity rests on the `sha256 =` lines in its recipe. A signature
identifies who built a binary, which for a locally built package is the machine itself, so it adds
nothing.

## Deltas

A delta is a binary difference between two packages, so a machine that already has the old
version downloads kilobytes instead of the whole package. The first command below makes a delta
from an old and a new package; the second applies it to the old package to rebuild the new one:

```sh
kpkg delta zlib-1.3.2-1.tar.xz zlib-1.4-1.tar.xz
kpkg apply-delta zlib-1.3.2-1.tar.xz <delta> -o zlib-1.4-1.tar.xz
```

Without `-o`, `kpkg delta` names the file `<new>--from--<old>.kdelta`, which is the name
`kpkg index` recognises. The engine is `zstd --patch-from`, with two design decisions around it.

The first is that the delta is taken over the uncompressed archives. Two compressed files built
from nearly identical trees share almost no bytes, since removing repetition is what a compressor
does, so a delta between them is as large as the package.

The second is that a delta is never trusted, and never needs to be. It is applied, and the result is
hashed against the entry the signed index already carries. A tampered delta produces a package whose
hash does not match, which is discarded; it cannot make a client install anything the index did not
already name. So there is no delta signature and no second trust path.

#### How a delta is listed and used

A delta appears in the index as its own stanza:

- the `P:`, `V:`, `R:` and `A:` of the package it rebuilds;
- the `F:`, `S:` and `C:` of the delta file;
- `O:` naming the package file it applies to.

It has no `B:`, `E:` or `T:`. `kpkg binhost` uses one only when that old package file is still in
`PACKAGE_DIR`; `kpkg install` deletes each package it builds unless given `--keep-cache`.

`kdos update`'s binhost lane does the same against its own cache. The signed index may name a
delta from a package file the cache still holds (the previous release's, which the cache keeps
while a delta names it). When it does, the lane downloads the delta from where the
[release index](#the-release-index) says it is, checks it against its own hash in both indexes,
and rebuilds the package with `kpkg apply-delta --expect`. Any failure along the way, a delta that
does not match the index, does not apply, or rebuilds the wrong bytes, falls back to the full
package.

## Slot images

A **slot image** is a whole root filesystem as a release built and tested it, signed, in a form a
machine can write into the inactive one of its two A/B root slots. The root filesystem is the
directory tree that starts at `/` and holds the system. The slots are two copies of it, one running
and one spare, so an update is written to the spare. A slot image is the first way a release
reaches a machine (see [Updating a machine](#updating-a-machine)).

`kdos image` is the one program that both makes and reads one, so the format has one reader and
one writer:

```sh
kdos image make ROOT OUTDIR --version V [--key FILE] [--prev DIR [--prev-root DIR]]... [--exclude PATH]...
kdos image verify DIR|URL [--keys DIR]
kdos image unpack DIR|URL TARGET [--seed ROOT] [--keys DIR]
kdos image carry RUNNING SLOT
kdos image settle ROOT
```

An image is a **manifest** and the **objects** it names.

The manifest, `kdos-image.manifest`, is text, signed with the release key like a binhost index. It
lists every directory, regular file, symbolic link and hard link of the root with its mode, owner,
modification time and, for a file, its size and SHA-256. The entries are in a strict order with
every entry's parent before it, and a path outside printable ASCII is escaped as `%XX`.

An object is the content of a regular file, named by its hash. The objects travel in **bundles**,
each one zstd stream of records:

| Bundle | Holds |
|---|---|
| `kdos-image-<V>.full.NNN` | Every object once, cut into parts under 2 GiB, the limit of one release asset |
| `kdos-image-<V>.from-<P>.delta` | One per earlier release `P` a machine may still run: the objects `P` lacks, each whole or as a `zstd --patch-from` patch against the file the same path held in `P`, and every object under `etc/` and `var/`, which a running machine has usually edited |

**Nothing in a bundle is trusted.** Every object, whole or patched, is hashed after it is written
and kept only when the hash is the one the signed manifest gives, so a bundle carries no signature
of its own and a tampered one costs a download, never a file. The manifest is verified against the
host keyring, `/etc/kdos/keys`, before a byte of it is read.

**The patches are per file.** `zstd --patch-from` needs a window covering the whole reference, and
its window stops at 2 GiB; a slot holding Plasma and all of KDE Gear is several times that. A patch
per file stays inside the window, and the manifest says which files changed at all, so most of a
slot is copied from the root the machine is running and only what changed is downloaded. A base
too large for the window is shipped whole.

**A slot is synchronised, not formatted.** `kdos image unpack` fills the slot in this order:

1. It keeps a file the target already holds with the right hash.
2. It copies one the running root (the **seed**) holds.
3. It takes the delta for the release the running root was written from.
4. It reads the full bundle only for what is still missing.

Entries the manifest does not name are removed, except `lost+found` and anything on another
filesystem. The slot keeps its filesystem and its UUID, whichever filesystem the installer gave
it.

A root written from an image records the manifest it was written from at
`/var/lib/kdos/image/MANIFEST`, which is how the next update picks its delta. The ISO of a release
carries the same record, the release's signed manifest with its signature, so a machine installed
from it takes the next release's delta too. `110_iso.sh` writes it with
`script/lib/imagerecord.sh` (see [Cutting a release](../05-developer/developing.md#cutting-a-release)).

**A bundle cut off is continued, not read again.** A bundle is fed to `zstd` by a child of the
fill that downloads each of its files with `curl`, passing the bytes on as they arrive. A download
that stops early is handled like this:

- Every download ends when fewer than 1,024 bytes a second arrive for 60 seconds.
- A download that ends short, by that or by a cut connection, is followed by one asking for the
  rest with a Range request (`curl -C <bytes given>`). `zstd` therefore reads one unbroken stream
  and no file already written is fetched again.
- A server that cannot serve a range (curl exit 33) sends the file whole and the bytes already
  given are read past.
- Each download that brings something allows another. Three in a row that bring nothing end the
  fill with `the image's bundle could not be read from <origin>`, saying whether it stalled or was
  cut off.

curl's own `--retry` is not used: it starts a transfer again from its first byte, and on a pipe
that passes the bytes already given a second time. What a fill wrote stays in the slot, so a later
run copies it in place and reads the bundle from its start only past what is missing.

**What an image leaves out.** An image does not carry these:

- the kernel's filesystems and what exists only at run time (`dev`, `proc`, `sys`, `run`, `tmp`,
  `mnt`, `media`);
- the shared `home` and the pack store (packs and boxes are never in a slot image);
- the image record itself.

Under `var/log`, `var/cache` and `var/tmp` it keeps the directories, which packages own, and none
of the files. A file carrying a file capability or an ACL is refused rather than carried without
it.

**The system's trees have one owner.** A slot is written with the owners its manifest gives, so a
builder's uid recorded on `/` or `/ports` would hand the root directory and the recipe tree to the
machine's first account. Two refusals prevent that:

- `kdos image make` and `kdos image verify` (exit 3) refuse a manifest in which `.`, a top-level
  entry, or anything under `etc/`, `usr/`, `boot/` or `ports/` has an owner other than the root
  directory's.
- `make` run as root, and a root slot fill, refuse one where that owner is not root.

Elsewhere (`var`, root's home) other owners are the system's own.

**Every file is found through the release index.** `kdos image make` writes `kdos-update.idx`
beside the manifest, signed with the same key, naming the manifest, its signature, every part and
every delta at `image/<name>` with its size and SHA-256 (see [The release index](#the-release-index)).
`kdos image unpack` and `kdos update` read that index first, take the manifest only when it hashes
as the index says and names the index's version, and read each bundle from the URL the index gives.

#### The release step that makes the image

`script/release-image.sh` is the release step that runs `kdos image make` over the root the ISO is
squashed from, with this checkout's own `kdos-tools`, and verifies the result against the key's
public half before it ends.

It always works in a mount namespace of its own, over a read-only overlay whose top layer is the
run's own. That top layer holds:

- `/mnt` and `/media` (0755, root's), as `110_iso.sh` adds them;
- an empty `/boot/efi` (0755, root's);
- the account files, `/etc/passwd`, `group`, `shadow`, `gshadow`, `subuid` and `subgid`, less
  every person's account `/usr/share/kdos/accounts-pristine/v0.2` names, a user or group the
  root numbers in its `login.defs` range from `UID_MIN` (or `GID_MIN`) to `UID_MAX` (or
  `GID_MAX`), which is the live account `kdos` and its group (`script/lib/accounts.py slot`),
  each with the mode and owner of the file it is made from;
- whiteouts over `/kdos` and `/build`, which the ISO excludes.

0.2's arm merges the machine's account files into the slot by name, adding every entry only the
slot has (see [Account lists](#account-lists)), so the image leaves out the live account and the
machine gives the slot its owner's. The system accounts stay in the image's files: both update
clients install the world set's packages into the slot before the arm, and a `postinstall.sh`
reads the slot's own files. Without `messagebus` there, dbus's would leave its launch helper
unusable, and without `prosody` prosody's would make the account again at a number the table
gives another. The ISO keeps its own files: a fresh install and the live system have the live
account `kdos`. The run stops on a root with no 0.2 list.

The image has to name `/boot/efi` because a machine running KDOS 0.2 applies it with that
release's `kdos update`, which deletes every path the manifest does not name and creates no fstab
mount points. Without the entry the slot would boot with no EFI system partition mounted and roll
back.

With `--upper` the layers below are the image stage's upper layer and `build/fs`, and the top
layer also holds a copy of the recipe tree `105_ports.sh` staged (`build/image-ports`, or
`--ports`). The copy is owned by root as the ISO's `/ports` is, since `build/image-ports` belongs
to the builder. That is what the ISO carries: its `/ports` is appended to the squashfs after the
stage. An image of the stage alone would boot a slot with no recipes, and would carry no `TREE`
time for a machine to judge it newer by.

`ports/publish --release` publishes the directory it wrote; see
[Publishing a release](#publishing-a-release).

## The release index

The **release index**, `kdos-update.idx`, is the signed list that tells an updating machine where
every file of a release is. It is needed because a published release's updates are flat files
spread over several GitHub releases, so no client can spell a file's URL from its name. The index
says where each one is, and `kdos update` takes no file it does not name:

```text
# kdos-update-index 1
version 0.3.1
releases https://github.com/kunaldawn/kdos/releases/download
<sha256> <size> binhost-0.3.1-01 zlib-1.4-1-x86_64.tar.xz binhost/zlib-1.4-1-x86_64.tar.xz
<sha256> <size> image-0.3.1 kdos-image.manifest image/kdos-image.manifest
```

There is one line per file, and the lines are sorted by path. After the file's SHA-256 (a
checksum of its content) and its size, a line names three things:

- The **release** is the GitHub release that holds the file. It is joined to the `releases` root
  to make the URL.
- The **asset** is the flat name the file is stored under: the path below its lane with every `/`
  written `--`.
- The **path** is the name a client asks for:
  - `binhost/<file>` for the binhost's index, packages, sidecars and deltas;
  - `binhost/swcatalog/xml/kdos-binhost.xml` for its catalogue;
  - `image/<file>` for a slot image's manifest, parts and deltas.

A release of `-` is a file beside the index. That is how a producer lays out its own directory
(`build/binhost`, a slot image's output directory, a stick), and such an index has no `releases`
line.

**The index is verified before a line of it is read.** Its signature is checked against the host
keyring (`/etc/kdos/keys`), the same ring the binhost index and the image manifest are verified
against. After that:

- Every file the index names is downloaded to a temporary name. It is kept only when its size and
  SHA-256 are the ones its line gives.
- The binhost index and the image manifest are then verified by their own signatures as well.
- A cached binhost index or manifest is believed only beside the cached index that names it,
  which is the one an apply downloads by.
- An index whose `version` is not the release of the tree in place (for the binhost) or of the
  image it names is refused.

Each refusal is recorded as `unverified`.

The writer is `ports/releaselib.sh`, shared by `010_binhost.sh` and `ports/publish`.
`kdos image make` writes the same format, and `src/system/kdos-tools/relidx.c` reads it.

## Publishing a release

This section is for whoever cuts a KDOS release. It describes what goes on GitHub, and the checks
that stop a release that machines could not update from.

`ports/publish --release <tag>` puts a system release on GitHub. The ISO, the sources list, the
signed recipe tree and `SHA256SUMS` (the list of checksums) go in the release `<tag>`; see
[Writing ports](../05-developer/writing-ports.md#publishing-sources) for the sources side. The
release's updates go beside them, published the way the source archive is:

| Release | Holds |
|---|---|
| `<tag>` | The ISO, `sources.sha256`, `kdos-ports.tar.xz` and its signature, `SHA256SUMS` and its signature, `kdos-release.pub`, `kdos-update.idx` with `kdos-update.idx.sig`, with `--sdk` the SDK image `kdos-sdk-<tag>.tar.xz`, with `--volumes` the [application volumes](#the-offline-media), and with `--full-iso` the [full offline ISO](#the-offline-media)'s parts and `kdos-get-full.sh` |
| `binhost-<tag>-01`, `-02`, … | The binhost (`--binhost`, default `build/binhost`): every file its release index names, sorted by path and split into releases of at most 1,000 assets, GitHub's limit |
| `image-<tag>` | The slot image (`--image`, default `build/release/<tag>/image`), which `script/release-image.sh` makes for version `<tag>` |

The binhost and the slot image are the release's two **lanes**. How each one is uploaded:

- **Each lane is taken from its directory's own `kdos-update.idx`**, and every file is hashed
  against it before anything is sent. A directory without one is a missing lane. A release
  missing either lane is refused before anything is uploaded, unless `--no-binhost` or
  `--no-image` says it carries none.
- **The update releases are created as public pre-releases, never Latest** (the run prints
  `created prerelease <name>`). Their assets therefore download without a token while the system
  release is still a draft.
- **Every upload is append-only and resumable**, as for sources. A lane directory that changed
  between two runs for one tag shards differently, and a run that would then leave a release
  holding more than 1,000 assets stops before uploading to it.
- **The release's own `kdos-update.idx` is written from the names GitHub reported storing**, with
  a `releases` line naming the repository's download root. It is signed with the release key and,
  when `build/binhost-key/kdos-binhost.key` is there, with the binhost key as a second line, so a
  machine trusting either verifies it.
- **The recipe tree `kdos-ports.tar.xz` carries what an updating machine reads.** It holds the
  tag's `ports/RELEASE` as `/ports/RELEASE` beside its `TREE`, and the tag's `ports/buildonly` and
  `ports/buildheaders` beside them. `kdos update` reads those two to cut a prebuilt plan and to
  install the header ports a build needs. The tree's `TREE` carries `version <tag>`, which is how
  a machine holding the tree finds the release's index again.

`--dry-run` prints every release, its asset count and size, and the index, hashing every file and
touching no network.

**The binhost must be the tag's.** Two rules on the machine make this matter:

- A machine takes a prebuilt package only when its stanza's `E:` equals the recipe hash of the
  port in its tree. A stanza is a package's entry in the binhost index, and `E:` is the
  [recipe hash](#e--the-recipe-hash) the package was built from.
- An image-lane update refuses a port whose package the binhost cannot give.

So a binhost built from another state of the tree, or holding a package other than the one the
image was built with, ships a release whose machines build from source or run binaries that never
booted together.

`--release` therefore runs `ports/releaselib.sh`'s `rel_binhost_gate` over the binhost before
anything is uploaded. The gate is given two things:

- The recipe hash of every port at the tag. It comes from `kpkg recipe-hash` over a `git archive`
  of the tag's `ports/core` and `src`, so an edit in the checkout cannot pass. The archive also
  holds `docs`, `script/book` and `fs`, which `kdos-doc`, `kdos-kfs` and `kdos-base-files` hash
  through links. The ports `ports/unbuilt` names are left out.
- The package database of the build that made the binhost, `build/fs/var/lib/kpkg/db` unless
  `KDOS_RELEASE_PKGDB` names another.

It refuses:

| Rule | Refused |
|---|---|
| Stale | A package the build installed whose version and release the binhost holds as other bytes than the build's `.pkgsha/<name>` records, or for which the build recorded no hash |
| Incomplete | A port with no package stanza (a delta's does not count) whose `E:` is its recipe hash, and an installed package the binhost has no file of |

Each problem is one line under a `FAILED` line naming the binhost, and the first forty are
printed. The same test is the `binhost` item of `make release-check`; see
[Cutting a release](../05-developer/developing.md#cutting-a-release).

**The SDK goes beside the ISO.** The SDK is the image that `70_image/115_sdk.sh` writes as
`build/sdk/kdos-sdk-<tag>.tar.xz`. With `--sdk <path>` it is uploaded as `kdos-sdk-<tag>.tar.xz`
and named in `SHA256SUMS`, so `SHA256SUMS.sig` vouches for it as for the ISO. It must be the
tag's, which means:

- The image config its `manifest.json` names must carry `org.opencontainers.image.version=<tag>`
  and `org.opencontainers.image.revision=<the tag's commit>`. The label must be at least seven hex
  digits, and either it or the commit must be the other's prefix.
- It must be smaller than one asset.

The notes gain a section naming it and the command that loads it,
`xz -dc kdos-sdk-<tag>.tar.xz | docker load` (`podman load` the same). A `ports/sdk.idx` line
pinning it is held by the pre-push hook to an asset its release holds; see
[Writing ports](../05-developer/writing-ports.md#the-pre-push-hook).

**Publishing is checked, not assumed.** `--publish` makes the release public and Latest, and then
checks the result in two ways:

1. It reads Latest as a visitor does, from the `Location` that an anonymous `HEAD` of
   `github.com/kunaldawn/kdos/releases/latest` answers. That spends none of the anonymous API's
   per-address quota.
2. It lists every release of the repository with the token, page by page. It refuses a draft
   still named `untagged-<hex>`, which is a release GitHub detached from its tag: a rerun cannot
   find it, and it would publish with no tag. It also refuses a second release titled
   `KDOS <tag>`, with or without its edition.

A release that must go is removed with `ports/publish --withdraw <tag>`; see
[Withdrawing a release](../05-developer/developing.md#withdrawing-a-release).

**A release image must name its release.** Before it hashes or uploads anything, `--release`
reads the ISO's `/ports/TREE` and `/ports/RELEASE` out of its `system.sfs` (with `xorriso` and
`unsquashfs`, which it needs with `xxd`). It refuses:

- an ISO whose `TREE` names another commit, has no `version <tag>` or names another release;
- an ISO that carries no `/ports/RELEASE`;
- a tag that has no `ports/RELEASE`, or one over 16 KiB, the most `kdos update notes` reads.

A real run then stops with `<iso> is not a release image of <tag>; build the ISO from a clean
checkout of the tag, then run again`. A dry run prints each as a `FAILED` line and exits 1. A
machine installed from a released image therefore always finds its release's binhost.

#### The release notes

The release's notes are written from the tag. They hold:

- About this release: the tag's `ports/RELEASE`, each of its headings moved one level down so its
  sections sit inside that one;
- the live ISO and its `kdos` account, password `kdos`, also root's;
- what it needs (x86-64, UEFI or BIOS firmware, 4 GB of memory, Secure Boot off), what the image
  carries and the medium to write it to;
- the disk sentence, described below;
- at the end, links to the tag's Getting started and Installation pages, and how to check
  `SHA256SUMS` and, with OpenSSL 3 and `xxd` on a system that is not KDOS, its signature.

Each fact is stated once, so the notes leave out what `ports/RELEASE` already says:

- The tag's `ports/RELEASE` says what the image carries, so its notes leave that sentence out.
- A `ports/RELEASE` with a `What it needs` section of its own names the live account and the
  requirements. Its notes keep only the medium line under Download and leave out the account, the
  machine and the disk sentences.

The disk sentence gives the disk two system slots need, with and without the default swap, and
the smallest disk one slot takes. It is worked out from the ISO's `system.sfs` and the tag's
`kinstall-core` figures: `kinstall-core.h`'s limits, `KI_DISK_MARGIN` and `KI_ROOT_FREE_MB`, and
`conf.c`'s `KI_VOLUME_META_MB` and default `cfg.swap_mb`. A figure the tag's sources do not give,
or give twice, leaves the disk sentence out with a `FAILED` line rather than a guess.

`--dry-run` writes the notes to `build/release/<tag>/notes.md`.

## The offline media

This section is about installing on a machine with no network. The live ISO carries the
[base](#the-base-image) and every other package installs from the release's binhost, so such a
machine gets the base and nothing else. A release can carry the rest in two more forms, each made
from the finished live ISO and `build/binhost` by `70_image/112_offline.sh`
(`KDOS_ISO_OFFLINE=1`). The build and publishing steps are in
[Developing](../05-developer/developing.md#the-offline-media).

| Form | Is | For |
|---|---|---|
| Application volumes, `kdos-apps-<tag>-NN-of-MM.tar` | The binhost in tar archives of at most 2,040 MiB | A second stick or disk of any format, FAT32 among them, beside the live ISO's |
| The full offline ISO, `kdos-full-<tag>.iso` | The live ISO with the binhost at `/sources/binhost` | One stick that starts KDOS and holds every package |

Neither carries sources. `LICENCES.txt`, on both, says where the sources of the packages are and
names the packages of `ports/noncommercial`, whose terms forbid selling them.

**How a machine finds them.** `kdos update` and the installer look for the release that
`/ports/TREE` names, when nothing names another binary host (no `binhost =` in `update.conf`, no
`$KDOS_UPDATE_BINHOST`). They take the first of these whose `kdos-update.idx` names that release:

1. `/mnt/iso/sources/binhost`, the [medium](../06-reference/glossary.md#medium) the session
   started from. The [initramfs](../06-reference/glossary.md#initramfs), the small archive the
   kernel unpacks and runs first, mounts it at `/mnt/iso`.
2. On each mounted stick or disk: `sources/binhost`, or a volume set at the top or in a folder
   named `kdos-apps`.

A medium of another release is passed over for the release's own binhost, since its index would be
refused for naming another version. A volume set with volumes left out counts only on a machine
with no default route: with one, the release's binhost has every package.

`src/system/kdos-tools/medium.c` is the one reader, which the installer compiles through a link, so
the two never disagree about what a machine can install from. Nothing mounts a stick for it: the
stick is opened in the file manager, or mounted by hand, first.

**Nothing on a medium is trusted before its signature verifies.** Finding a medium reads one line of
its index, the version. The index is then copied to the machine, checked against the keys in
`/etc/kdos/keys`, and every package is checked against the SHA-256 the verified index gives it. A
volume whose index was edited, was signed by another key, or whose package was changed or cut short
is refused, and nothing from it is installed. A symbolic link in place of a volume is not followed.

**The index is the build's own.** It names every file as lying beside it and has no `releases` line.
The published index names GitHub releases, so a copy of that one on a stick would send the machine
to the network for each package the stick holds. The packages are the published ones byte for byte.

**The volumes.** `script/app-volumes.sh` writes them, and a person copies them as they are, with
nothing joined, unpacked or mounted.

- Each volume opens with the signed index, `PACKAGES`, the catalogue, `LICENCES.txt` and
  `kdos-apps.list`, which says which volume holds which file. Whole packages follow, each with its
  signature.
- A missing volume costs only its own packages, and an install that needs one names the volume.
- The ports on a `games-*` shelf come last, in volumes of their own, so a stick can leave them out.
- 2,040 MiB is under GitHub's 2 GiB for one asset and FAT32's 4 GiB for one file, and over the
  largest package a build accepts. `KDOS_VOLUME_MAX` sets another size.
- The same binhost gives the same bytes.

**The full offline ISO.** `xorriso` adds the binhost to a copy of the live ISO, so its `system.sfs`,
its medium id and its boot entries are the live ISO's. The step reads the packages where they lie
and keeps no second copy of them. It refuses a binhost that lacks a package the live ISO was
installed from, or that names another release.

**After the install.** A machine keeps the medium's index in its cache, and `kdos update check`
names where that index came from. When that place is gone, or when a medium of the release turns up
on a machine whose index came from elsewhere, the next `kdos update install` fetches the index again
from the place found now.

**The ISO goes up in parts.** GitHub holds no file of 2 GiB or more, and the image is many times
that. So `ports/publish --release <tag> --full-iso <path>` uploads it as
`kdos-full-<tag>.iso.part01` onwards, 1,900 MiB each, with `kdos-get-full.sh`, the script that
fetches and joins them. `--volumes <dir>` uploads the volumes as they are.

The live ISO is cut only from that limit, `KDOS_ASSET_MAX` (2 GiB): under its 2,040 MiB size gate
it is one asset, though larger than one 1,900 MiB part.

`SHA256SUMS` names each volume, the whole image, each part and the script, so the release key
vouches for all of them.

There are two ways to join the parts:

- `sh kdos-get-full.sh <tag>` on Linux, which checks the signature and each part, resumes a stopped
  download, fetches a part that arrives corrupt once more, and checks the joined image.
- By hand, into one file that must match its line in `SHA256SUMS`: `cat` and `sha256sum` on Linux,
  `cat` and `shasum` on macOS, `copy /b` and `certutil` on Windows. The release notes give the
  commands with the parts' names.

## Updating a machine

`kdos update` brings an installed machine to a newer release, and installs and removes software
on it. It is the command a person types, and the one Discover drives through `kdos-sysupdated`.

It fetches a signed recipe tree and the release that goes with it. It then drives `kpkg`,
`kdos image` and the tool that manages the A/B root slots. The slots are an installed disk's two
root filesystems, one running and one receiving updates; see
[Boot and init](boot-and-init.md#ab-slot-selection).

| Command | Does |
|---|---|
| `kdos update check` | Compare what is installed with what the tree on this machine pins and what the fetched release offers, and report the last problem; exit 1 when something is behind. `--fetch` fetches first; `--json` and `--out FILE` write the update document |
| `kdos update fetch` | Replace `/ports` with the newest signed tree, and fetch the release's signed [release index](#the-release-index) and, through it, the binhost index and slot-image manifest; `--binhost-only` fetches only the release index and binhost index of the tree in place |
| `kdos update apply` | Write the newer release into the inactive slot, as its slot image or from its binhost, and arm the slot to be tried; `--source` builds it on the machine instead |
| `kdos update install <port\|group>` | Install one port or [group](#groups), and every package it lacks, into the running root, prebuilt from the release binhost or built here; see [Installing more software](#installing-more-software) |
| `kdos update remove <port>` | Remove one port somebody installed and nothing installed needs, with what it brought that nothing else needs, and their cached packages; `--dry-run` lists what it would remove |
| `kdos update removable` | List the installed ports `remove` takes, and those left behind by earlier removals; `--json` for a program |
| `kdos update groups` | List every group, whether it is installed, and what installing it would add |
| `kdos update notes` | Print the release notes of the running slot, from the `/ports/RELEASE` its tree carries; `--json` for a program; exit 1 when the slot carries none |
| `kdos update theme` | Re-apply the accent to the home directory after an update |

The commands that change the system need root, the administrator account, which is why the
messages below spell them with `sudo`.

New versions arrive with the ports tree, because a recipe pins its version. Every image carries
the recipe-only tree at `/ports`, without the source archives; see
[How KDOS is built](../05-developer/how-kdos-is-built.md#packaging-70_image). A newer one arrives
over the network. `ports/publish --release` puts the tree of the release's commit beside the ISO
as `kdos-ports.tar.xz`, with a `TREE` stamp naming the commit, its time and the release. It is
signed with the release key as `kdos-ports.tar.xz.sig`.

**The image's own tree names its release when the build was a release build.** `105_ports.sh`
writes `/ports/TREE` with `kdos-tree 1`, `commit` and `time`, and adds `version <tag>` only when
`KDOS_GIT_RELEASE` is set. How that variable gets its value:

- `script/chroot/exec.sh` sets it, when the checkout is clean (untracked files included), to the
  one release tag on `HEAD`. That tag is `KDOS_GIT_TAG`, which the `Makefile` takes from
  `git tag --points-at HEAD --list 'v[0-9]*'`, so an archive tag such as `sources-N` never names
  a release.
- When `HEAD` carries several release tags, the build stops until one is named with
  `make build KDOS_GIT_TAG=<tag>`. `KDOS_GIT_TAG=none` builds with no release.
- On any other checkout `KDOS_GIT_RELEASE` is empty.

The build's log says `/ports/TREE names release <tag>`, or why it does not.

What this means for a machine:

- An image built from a release tag finds its release's binhost with no `update.conf`.
- Any other image names only its commit. Until it takes a published tree, its prebuilt installs
  need `binhost =` in `/etc/kdos/update.conf` or `$KDOS_UPDATE_BINHOST`.
- A fetch repairs an unnamed tree: when the published tree is the same commit and names a
  release, it replaces the installed one, and the next fetch reports
  `the ports tree is current (<commit>)`.

`/ports/RELEASE` holds the release's notes, copied from `ports/RELEASE`. `kdos update notes` and
What's New read it. The build fails without it, or with one over 16 KiB.

**What `kdos update fetch` does:**

1. It downloads the tree and its signature from the latest release, unless `--from`,
   `KDOS_UPDATE_TREE` or `tree =` in `/etc/kdos/update.conf` names another place.
2. It verifies the signature against `/etc/kdos/keys/tree`, which holds the public half of the
   release key the image was built with, and only then unpacks the tree and exchanges it with
   `/ports`. A tree older than the installed one is refused.
3. It takes the release's [release index](#the-release-index) and, through it alone, the binhost
   index (`PACKAGES` and `PACKAGES.sig`) into `/var/lib/kdos/binhost` and the slot-image manifest
   into `/var/lib/kdos/image/offer`.

Where the binhost's index and the image's manifest are read from:

- **The binhost's index** is read from `binhost =` in `update.conf`, `KDOS_UPDATE_BINHOST`, or
  the release `<version>` that the tree's `TREE` names. When the tree names a release, the
  release index must be for that version.
- **The image's manifest** is read from `image =`, `KDOS_UPDATE_IMAGE`, or the latest release.

A `build/binhost` carries the build's `KDOS_GIT_RELEASE` as its index version on a clean tagged
build, and otherwise the commit cut to twelve characters. It therefore serves the tree the same
build wrote, named or not.

When no binhost can be found, `fetch --binhost-only` exits 1. A full fetch prints the same line
and keeps its own exit status. The line says why:

| Situation | Message |
|---|---|
| The tree names no release and nothing else names a binhost | ``kdos update: no binhost is named: <root>/TREE names no release and /etc/kdos/update.conf has no `binhost =` line; `sudo kdos update fetch` takes a published tree that names its release`` |
| The last fetch refused the published tree as older than this machine's, as it does for a build newer than the release, so fetching again would not help | ``kdos update: no binhost is named: <root>/TREE names no release, and the published tree is older than this machine's; name one with `binhost =` in /etc/kdos/update.conf``; `check`'s `binhost:` line says the same |
| The named place publishes no binhost | `kdos update: no binhost is published at <base>` |
| `binhost =` or `$KDOS_UPDATE_BINHOST` names a binhost the last fetch did not see (in the refusals and hints of other commands) | ``<base> names a binhost the last fetch did not see; `sudo kdos update fetch --binhost-only` takes its signed index`` |

What a fetch checks:

- Each index is verified against `/etc/kdos/keys`.
- Each file an index names is kept only with the size and hash it gives.
- The binhost index and manifest are verified by their own signatures too.
- Everything lands under a `new/` directory first and replaces the cached set only once all of
  it holds.
- Every download is HTTPS or a local path, with no redirect to plain HTTP. Everything is verified
  by a signature or a signed hash anyway, but a fetch an observer can read says which release a
  machine is taking.

A package is **behind** when its installed version, or at an equal version its release, is older
than what its recipe pins. A recipe changed without a `version =` or `release =` bump is not an
update. A machine with one slot takes nothing else: it updates in place, package by package, and
keeps its build of every package that is not behind. So a port whose package installs or does
something the previous release's did not raises its `release` at an unchanged version, and every
port under `src/` changed since that release does. `testing/updatecompat.sh` fails a port at the
previous release's version and release with another recipe hash, unless the port is outside
`src/` and `ports/kept-v0.4` gives the reason the kept build serves (see
[Testing](../05-developer/testing.md#updatecompatsh)). The files KDOS ships from `fs/` reach such
a machine in a package of their own.

**What goes in first.** An update of packages, in place or into a slot, installs `musl`, then
`kdos-kpkg`, then `kdos-base-files` before the rest, each only when it is part of the update. Every
later package is then installed by the `kpkg` of its own release. `musl` leads because a `kpkg`
linked against a newer C library does not start on an older one.

### Files KDOS ships from `fs/`

`fs/` holds what no other port installs: `inittab`, `rcS` and the service scripts, `os-release`,
the polkit rules, SDDM's configuration, the shell profile, and KDOS's defaults for the desktop.
The build copies it into the root first of all (see
[Syncing fs/](../05-developer/build-system.md#syncing-fs)). The `kdos-base-files` package then
carries the same files, so an update that installs packages brings them too. `kdos-tools` depends
on it, which brings it to a machine that lacks it.

`kpkg` replaces every file a package ships, whoever edited it. So the package ships only `fs/usr`
at its own paths. The files of `fs/etc` are under `/usr/share/kdos/etc-default/kdos-base-files/`,
and its install hook runs `/usr/lib/kdos/etc-defaults`, which decides each one. A file is *known*
when a [release list](#what-the-arm-carries-into-the-slot) under `/usr/share/kdos/etc-pristine/`
gives its bytes for its path, meaning nobody edited it:

| On the machine | What happens |
|---|---|
| The file is known | The new default replaces it |
| The file was edited, and the default changed | The file stays. The new default is beside it as `<file>.kdos-new`, or as the hidden `.<file>.kdos-new` in a directory whose name ends in `.d` |
| The file was edited, and the default did not change | Nothing is written |
| There is no file, and a list names the path | It stays removed, since the machine removed it. A deleted `/etc/service.disabled/sshd` is an SSH server switched on |
| There is no file, and no list names the path | The default is new, and is put in place |
| A link or a directory is at the path | It stays as it is |

The hook then:

- writes the defaults it installed to a list of their own, `etc-pristine/kdos-base-files`, so the
  next update knows them;
- adds each file it kept to `/var/lib/kdos/etc-kept`, which `kdos update notes` prints;
- deletes each file missing from the new `fs/`, when no package owns it and, under `/etc`, it is
  known;
- adds the commit and date of `/ports/TREE` to `os-release`, as an image build does.

**What it leaves alone.** The account files, `fstab`, `hostname` and `resolv.conf` belong to the
machine, and four files of `/etc/skel` hold the accent `kdos theme` wrote. The package does not
ship them. An account added to `fs/etc/passwd` or `fs/etc/group` therefore does not reach a machine
updated in place, so a program that needs a new account makes it in its own port's
`postinstall.sh`.

`kdos-kpkg` ships `/etc/kpkg.conf` the same way. Any package may: put the files under
`usr/share/kdos/etc-default/<package>/etc/`, depend on `kdos-kpkg`, and run `etc-defaults` from the
recipe's `postinstall.sh`. In a build tree the helper does nothing.

### The three lanes

For `apply`, a **lane** is one way of writing a newer release into the inactive slot. `apply`
writes the slot by the first lane that can do it, and `--image`, `--binhost` or `--source` names
one:

| Lane | Used when | What it writes |
|---|---|---|
| Image | A verified manifest of a newer release than the one running, for this architecture, is in the cache | The [slot image](#slot-images), through its delta from the running release, then the world set from the same release's binhost |
| Binhost | No newer image, and the signed binhost index covers every package that is behind and was installed prebuilt | Each package from the binhost (or rebuilt from a [delta](#deltas)), installed into the slot by the slot's own `kpkg binhost`; a package built here is built in the slot again |
| Source | Only when asked for with `--source` | Each package built from source, as below |

An image is newer when its release time is later than the running root's. The running root's
time is `TREE_TIME` in `/etc/kdos-release`, else the time of the image the root was written from.
With no time known on either side the versions decide, so a signed manifest of an older release
is never offered.

The `VERSION` a filled slot's `/etc/kdos-release` records has one form, the image build's and
`kdos update`'s alike:

- A release gives its number without its tag's `v` (`0.3`).
- Anything else gives `os-release`'s `VERSION_ID`, `+` and the commit as the tree's `TREE` file
  records it, twelve characters (`0.3+4dc1f7f826a3`: the image build's short hash, with `-dirty`
  from an image built from a tree git had not recorded).

The tree's `version` line keeps its tag (`v0.3`), the name the binhost index is found by. An
image's manifest names an unnamed build by its commit alone (`version 4dc1f7f826a3`); a root that
image fills, a slot or a `--root`, still records the second form, with the `VERSION_ID` of the
image's own `os-release`.

#### Each package keeps its route

**An update keeps the route each package arrived by.** A package arrives either `prebuilt`, from
the binhost, or from `source`, built on the machine. `/var/lib/kdos/origin` holds one
`<package> prebuilt|source` line for every package an install or an update added. A package with
no line is `prebuilt`, which is how everything the image brought arrived.

In the binhost lane:

- A package whose origin is `source` is fetched with
  [`kpkg fetch`](#fetching-sources-on-a-machine) and built in the slot's chroot with
  `kpkg install`. A [chroot](../06-reference/glossary.md#chroot) runs a command with another
  directory as its root, here the slot.
- Every other package comes from the binhost. `kpkg`'s three equality tests decide each prebuilt
  one, under the build environment recorded in `/etc/kdos/chroot.env`.
- A prebuilt package that fails the tests refuses the whole binhost lane before the slot is
  touched, with `N packages need a source build`. A package somebody chose to take prebuilt is
  not silently compiled.
- Every source and every package file is fetched and checked before the first package is
  installed.

`check` runs the same tests against the cached index, so what it offers is exactly what `apply`
will take. The update document counts the packages the update will build here as `builds`.

#### Run-time needs, not build needs

**A prebuilt apply carries what the world packages run with, not what they were built with.**
The world packages are those in the world set, `/var/lib/kdos/world`: what was installed on
purpose (see [Upgrades and removals](#upgrades-and-removals)).

The binhost lane and the image lane's world step take every package that is behind, every world
package the slot lacks, and the dependencies of those. The dependencies are cut the way a
prebuilt [`kdos update install`](../04-programs/kdos-command.md#install-routes-and-groups) cuts
one port's, from all of them at once. An edge, a dependency link from one port to another, that
leads into a port `ports/buildonly` lists is followed only in two cases:

- where the package's `N:` line in the index names that port;
- where the package's origin is `source` and it is compiled in the slot. All of that package's
  own edges are followed.

`kmines` and `micro` from the binhost bring `openal-soft` and `libkdegames` and no CMake, Ninja,
Go, pip or Python build backend. A stanza with no `N:` line keeps every edge, and the source lane
keeps them all, because it compiles.

#### The world step of the image lane

**A slot image is the base alone**, so the image lane carries the world set over itself. After it
writes the slot, `apply` installs every package of `/var/lib/kdos/world` the image lacks, with
every dependency it needs, from the same release's binhost. It builds the ones whose origin is
`source`.

A port built here gets what it compiles against first:

- the build tools;
- the build-only header ports its dependencies' headers include (`ports/buildheaders`);
- the development files of what it builds with;
- under `build-deps = prebuilt` (the default), every package of its own dependency closure the
  slot lacks and the binhost covers, prebuilt. A port's dependency closure is everything it
  depends on, directly or through its dependencies.

The base leaves `ports/buildonly` out, so without that last part `kpkg install` would build such
a package from source in the slot (`doxygen`, which `libxml2` names, under `llvm`, under `rust`,
under `bat`).

Whether the world step can finish is decided before the slot is written. The world set and every
dependency of it the world step installs, walked through the tree's recipes over the same cut
edges, must be built here or covered by the signed index. Otherwise the image lane is refused with
`N package(s) of what was installed on purpose is/are not in release X's binhost`, naming the
first few, and nothing is written.

Coverage is judged under the release's build configuration, the `B:` of the signed index's header
(see [the build-config hash](#b--the-build-config-hash)). The reason is that the world step runs
under the slot's own `/etc/kdos/chroot.env`, which the image writes, and `kpkg binhost` there
tests each package against its hash. Judged under the running root's file, a release that changed
`CC`, `CFLAGS`, `CXXFLAGS` or `LDFLAGS` would refuse every machine with an application installed.
An index whose header names no `B:` is judged under the running root's file.

A machine with no world set takes no world step.

**A world package the release has no port for is said, not skipped.** libkpkg has no `provides` or
`replaces`, so a port the new tree removed or renamed leaves its world package with no recipe.
Nothing updates it, and a slot image is written without it. The machine is told in three places:

- The image lane prints `left out: N package(s) installed on purpose has/have no port in release
  X (…); the slot is written without it/them` before it writes anything.
- The filled slot lists them, one per line, in `/var/lib/kdos/dropped`. That is a file of its
  own, which no arm carries, the next fill rewrites and a slot written by packages loses with the
  image record.
- `kdos update check` names them on a `dropped:` line and in the update document's `dropped`, and
  Discover's Updates page says so when no problem is reported (see
  [Discover](../04-programs/discover.md)).

The name stays in `/var/lib/kdos/world`, so a release that brings the port back installs it
again.

**What the running root keeps whole stays whole.** A slot image's packages carry the records of
the stripped base, and the world step installs under the slot's `FACETS=run`. So each package the
running root [keeps whole](#facets) is put back whole in the slot:

- One the world step installs goes in under `KPKG_FACETS=all`.
- One the image brought stripped is installed again whole after the world step, from the binhost
  or built here again by its origin. Its file is fetched with the rest before anything is
  installed.

Whether the release can do this is decided with the world set's coverage, before the slot is
written. A package by the prebuilt route that the index does not cover refuses the image lane with
`N package(s) this system keeps whole is/are not in release X's binhost`. A binhost apply into a
slot does the same for the slot's own stripped copies.

#### The source lane

The source lane builds every package that is behind, from source. It needs the network for the
sources, and compiles on the machine, for hours on a large set.

1. It fetches every source of every package that is behind with
   [`kpkg fetch`](#fetching-sources-on-a-machine), stopping before any build when one cannot be
   had.
2. It builds each package with `chroot <slot> kpkg install -f`, in dependency order. The build
   runs on the slot's own compiler, headers and libraries, so a package whose dependency was
   upgraded earlier in the run links the copy just installed.

Into the chroot it binds (makes visible inside the slot) `/proc`, `/sys`, `/dev`, the ports tree,
the running root's source cache that the fetch filled (named to the slot's `kpkg` as
`SOURCE_DIR`) and `/etc/resolv.conf` when the slot has a regular file there. Each is made a slave
of the running root's mounts before anything runs in the chroot. A slave mount receives the
mounts and unmounts made under the original and passes none of its own back. The lane unmounts
them all before checking the slot, and the unmount leaves the running root's `/dev/pts`,
`/dev/shm`, `/sys/fs/cgroup` and efivarfs in place.

A bind that cannot be made a slave stops the apply with `cannot make <dir> private` after a second
try. That bind stays mounted, and so does the slot unless nothing holds it. The apply says
`slot stays mounted at <dir>` and unmounts neither lazily, since a lazy unmount of a shared copy
would take those mounts with it.

Two options change where the work is done:

- `--root DIR` does none of the slot handling. It points `KPKG_ROOT` at `DIR`, which moves only
  the installs and the package database, and builds on the running root.
- `--in-place` updates the running root instead of a slot, which gives up the rollback.

### Acquire, then arm

An update is two steps: **acquire** fills the inactive slot, and **arm** makes the machine try
that slot on the next boot. They are separate because Discover shows progress for the first and
not the second. `apply` with neither flag does both.

**Acquire** (`apply --acquire`) does all the long work:

- the download;
- the write or install into the slot;
- [`kpkg check --all`](#checking-an-installed-root) on the slot. A missing file or a changed one
  outside `/etc` leaves it unarmed and marked `incomplete`, recorded `slot-check-failed` with the
  packages the check found damaged.

It refuses on a boot that is itself running a slot on trial, in a
[trial boot](../06-reference/glossary.md#trial-boot) that is not confirmed yet.

Before the first byte of the slot is rewritten, in every lane, acquire cancels any trial of the
slot and runs `kdos-bootctl unfill <x>`. That marks the slot `incomplete` until the arm's deploy
clears it, so a slot an update stopped writing is neither tried nor offered on the boot menu (see
[`kdos-bootctl`](boot-and-init.md#kdos-bootctl)). A mark that cannot be written stops the update
as a failed build, with `slot <x> could not be marked as being written` (the source-build lane
says `the slot could not be marked as being written`).

A slot marked `incomplete` is not taken as it is. The binhost and source lanes check it first, and
every package that check finds damaged is installed again in the same run, at the version the slot
holds, so a file an earlier run left broken is replaced even when its package is not behind. The
image lane writes every file of the slot again and needs no such check. The messages are in
[`kdos update`](../04-programs/kdos-command.md#applying).

Two options go with it:

- With `--progress FD` it writes one line per event for a program to read.
- `--mount` mounts an inactive slot nobody mounted at `/run/kdos/slot-<x>` for the run. It
  unmounts the slot at the end of the run whichever way it ends, a stop by `SIGTERM`, `SIGINT` or
  `SIGHUP` included. A group signal such as Ctrl-C also kills the install in flight, and the run
  ends as a failed install. `--dry-run --mount` on an unmounted slot says what it would mount and
  exits 0.

**Arm** (`apply --arm`) takes only a slot an acquire of this tree or image filled. It:

- carries this machine's configuration into the slot;
- copies `/ports` into it unless an image brought its own tree;
- records its version;
- puts the slot's kernel on the [ESP](../06-reference/glossary.md#esp), the EFI system partition;
- asks `kdos-bootctl` to try it on the next boot.

The slot is confirmed only after a desktop session on it has answered; see
[Counting and confirming](boot-and-init.md#counting-and-confirming).

#### What the arm carries into the slot

**A slot is a whole root, and a machine's configuration is not in the image.** Only `/home` is
shared between the slots, with the pack store bound from `/home/.kdos/packs`. The accounts, the
network, the host keys and every other edit under `/etc` live in the root the machine runs. The
arm carries them into the slot, by one rule per file:

| File | Rule |
|---|---|
| A file nobody edited: its hash is the one the running root's package database recorded, or the one a release list gives for its path | The slot keeps its own copy, the newer default |
| A file somebody edited, or one neither names (the hostname as the installer wrote it, the host keys, network profiles) | The running root's copy wins, and a different copy the slot held is kept beside it as `<file>.kdos-new`; inside a directory whose name ends in `.d` it is kept as the dotfile `.<file>.kdos-new`, because a program that reads such a directory whole (SDDM's `sddm.conf.d`, `cron.d`) skips a hidden file and would otherwise read the slot's copy too, after the machine's |
| `passwd`, `group`, `shadow`, `gshadow`, `subuid`, `subgid` | Merged by name: every running entry, then every entry only the slot has, so an account made since and a system account the new release adds both survive. An entry only the slot has is left out when an [account list](#account-lists) of the running root names it: that account is one the machine removed. The machine keeps its own numbers and the slot's files keep the image's, which is why every image numbers its accounts by [`ports/accounts`](../05-developer/build-system.md#account-numbers): a number that moved between releases would hand each file of the slot that account owns to whichever account holds the number on the machine |
| `fstab` | The running root's, with the slot's own root line, from the boot state. Every absolute mount point it names that the slot lacks is created (mode 0755, owned by root), at every arm and without following a symbolic link, because a slot written from an image holds only what the image names, and an image need not name every mount point the machine's fstab adds |
| `kdos-release`, `mtab`, `ld.so.cache`, `udev/hwdb.bin` | The slot's own, never carried |

**The `/etc` files no package owns are in release lists, not in the package database.** No
package's manifest names `os-release`, `inittab`, `rcS`, the service scripts or the polkit and SDDM
files, which KDOS ships from `fs/` (see [above](#files-kdos-ships-from-fs)), nor the files the image build writes under `/etc`, such as the CA
bundle `cert.pem`, the signing keys and the theme files of `/etc/skel`. Each release's list,
`/usr/share/kdos/etc-pristine/<release>`, gives their hashes as that release shipped them, one
`<sha256>  etc/<path>` line each. The image phase writes the image's own as `image`
(`70_image/108_etc_pristine.sh`). A release whose image has no list of its own (0.2) has one
committed under `fs/`, which `script/etc-pristine.sh` writes from two parts: the files of `fs/etc`
at its tag, and the files its image build wrote, measured once from its published image into
`script/etc-measured/<tag>`. A package
whose install hook places `/etc` defaults keeps a list under its own name. The arm reads the lists
of the running root and of the slot. A slot
that an older client armed without them is corrected on its first boot; see [Settling a slot's `/etc`](boot-and-init.md#settling-a-slots-etc).

#### Account lists

**An account a machine removed stays removed.** The installer renames the live account `kdos` to
the name the owner chose, or drops it on an OEM install, and an owner may remove any other
account. Each release's image names its accounts in `/usr/share/kdos/accounts-pristine/<release>`,
one `user <name>` or `group <name>` line each. The image phase writes the image's own as `image`
(`70_image/018_accounts.sh`), and 0.2's, whose image had none, is committed under `fs/`. Every
installed root began as one of those images, so an account a list of the running root names and
the running root lacks is one the machine removed, and the arm adds no entry for it to the slot.

KDOS 0.2's arm reads no list and adds every entry only the slot has. So the slot image's account
files hold no person's account 0.2's image held, which is the live account `kdos` and its group
(see [The release step that makes the image](#the-release-step-that-makes-the-image)). Without
that, every 0.2 machine whose owner chose another name would gain a second account `kdos` at the
owner's uid 1000, with the live system's public password. The image keeps 0.2's system accounts,
so a system account an owner removed comes back on an update that 0.2's client arms, with a
locked password and its own number; an update the later client arms leaves it out.

**A group a release adds is the owner's.** The image makes the live account `kdos` a member of
every group the desktop account joins, and the installer renames it to the owner's name in every
member list, so an installed machine's owner holds them. A group the machine does not have yet
(`vboxsf`, new in 0.3) comes into the slot as the image wrote it, by either client's
arm, naming `kdos`; the slot image's files keep that member, which is how the new root knows the
group was the live account's. On a machine with no account `kdos`, the new root's first boot gives
each such membership in `/etc/group` and `/etc/gshadow` to the account numbered 1000 (the
installer keeps the live account's number when it renames it, and the first account Plasma Setup
makes takes it too), or drops it where there is none, before init starts (see
[Settling a slot's `/etc`](boot-and-init.md#settling-a-slots-etc)). `wheel` only loses the name:
being an administrator is the installer's answer. A machine that kept the name `kdos` keeps every
list as it is.

Machine state under `/var` follows as whole trees:

- the world set and the origin file;
- the pending boxed applications and the pending groups;
- the D-Bus machine id;
- the state of Bluetooth, AccountsService, SDDM, ALSA, NetworkManager and cron.

Root's home, `/root`, follows the same way, and so do the paths named by `carry =` lines in
`/etc/kdos/update.conf`. Nothing else under `/var` follows. Virtual machine disks under
`/var/lib/libvirt`, Samba's accounts and shares under `/var/lib/samba` and every server's store,
such as PostgreSQL's cluster in `/var/lib/postgres/data`, stay in the slot they were written in,
and the new slot starts with none of them (see
[Known gaps](../06-reference/known-gaps.md#data-under-varlib-stays-in-the-slot-it-was-written-in)).

Nothing else is carried. The rest of `/var`, and `/opt`, `/srv` and `/usr/local`, stay in the
running slot, and an image fill removes from its slot every path on the slot's filesystem that the
manifest does not name, so the next image update into that slot erases them. The carry walks the
files the running root has, so a file the machine deleted is not deleted in the slot.

**A service switched on stays on.** `/etc/service.disabled/` is the one place where a deletion is
carried. A marker the slot's image ships (`sshd`) and the running root lacks is deleted from the
slot when a release list of the running root, or an earlier release's list in the slot, names it.
So an SSH server you turned on is on in the new version. A marker only the new release names
belongs to a service that release added switched off, and stays. This is done once per slot,
recorded in the slot as `/var/lib/kdos/services-carried`. For a slot armed by a client that does
not do it, see [Services switched on](boot-and-init.md#services-switched-on).

The configuration is carried at the arm and not the acquire. What a person changes between the
download and the restart, a password or a network, is therefore in the slot that boots.

The pack manifest is not carried. It lives in the shared pack store, and the pack daemon grafts
whatever it names into the slot it starts in (see
[Packs and boxes](packs-and-boxes.md#grafts-and-data-packs)).

### What a surface reads

Two records hold the state of updates, for a command or a program such as Discover to show.

**The last problem** is recorded in `/var/lib/kdos/update.state`, and `kdos update check` reports
it. What it can record:

- no tree, or no network;
- a fetch that failed;
- a release index, binhost index or image manifest that does not verify or that no key on the
  machine could verify;
- a build, an install or an image write that failed.

**The update document** is what `check --json` writes. It holds:

- what is behind;
- the version on offer and its `lane` (`image`, `binhost` or none);
- the size to download;
- how many packages the update `builds` here (each counts as covered, so the update is still
  offered);
- the date of the release and the key that signed it;
- the origins the image and the binhost are read from (`image` and `binhost`, which decide
  whether Discover says the size is "to copy" or "to download");
- the world packages the tree has no port for (`dropped`);
- the last problem.

The `update-check` timer writes the document nightly to `/var/lib/kdos/update.json` from the tree,
index and manifest already in place, without fetching. Discover's update notifier and
`kdos-sysupdated` read it. The network is reached only when somebody asks, in one of two ways:

- Discover's Refresh on its Updates page. That is `check --fetch`, run by `kdos-sysupdated`; on a
  machine with no second root slot, the live medium among them, it is `fetch --binhost-only`
  alone.
- `kdos update fetch`.

With no binhost index, `check` names the next step:

- `kdos update apply --source` when something is behind;
- `sudo kdos update fetch --binhost-only` when `update.conf`, `$KDOS_UPDATE_BINHOST` or a tree
  that names its release gives a binhost;
- otherwise, that the tree names no release and `sudo kdos update fetch` takes one that does.

Its tree line shows `(<version>)` only for a tree that names a release.

The update path has not been run against a published release; see
[Known gaps](../06-reference/known-gaps.md#the-update-path-has-not-been-run-against-a-published-tree).
Every option is in [the kdos command](../04-programs/kdos-command.md#kdos-update).

## Installing more software

`kdos update install` adds software to a running system. What the
[base image](#the-base-image) does not carry, a machine installs from the binhost of its own
release, or builds itself. The command takes these forms:

```sh
kdos update install [--dry-run] [--prebuilt | --source] [--build-deps=prebuilt|source] [--keep MiB] [--root DIR] <port|group>
kdos update install [--dry-run] [--prebuilt | --source] --pending
kdos update install [--dry-run] --dev [--deps] [--root DIR] <port|group>...
```

| Route | What it does |
|---|---|
| `--prebuilt` | The port and every package it lacks from the release binhost `kdos update fetch` keeps in `/var/lib/kdos/binhost`, each through `kpkg binhost` under `KPKG_REQUIRE_SIG`. A package the signed index does not cover refuses the whole install before anything is fetched, naming `kdos update install --source <port>`. With no signed index on the machine it refuses with `kdos update: no signed binhost index is on this machine`, followed by the step that gets one: the no-binhost-named line of [Updating a machine](#updating-a-machine) when the last fetch found none, otherwise `` `sudo kdos update fetch --binhost-only` fetches the release's signed index `` |
| `--source` | The port built here: `kpkg fetch` of every source first, then `kpkg install` under `/etc/kdos/chroot.env`, so the package's `B:` is the binhost's. Each package it lacks is downloaded (`--build-deps=prebuilt`, and one the index does not cover is built instead) or built too (`--build-deps=source`) |

With neither flag, `install =` in `/etc/kdos/update.conf` names the route and `build-deps =` the
dependencies' route. Both are `prebuilt` by default, and any other word is a usage error. A
prebuilt install takes its dependencies prebuilt whatever `build-deps =` says.

A recipe's `build.sh` runs as root on the machine in a source install; see
[The security model](security-model.md#software-a-person-installs).

Discover offers the same two routes for a port that is not installed, as two origins of one
application; see [Discover](../04-programs/discover.md).

#### The rules every install keeps

- **An install never rebuilds an installed package**: the base stays what the release built and
  tested. A port already installed by the other route is installed again, alone, by the one asked
  for.
- **A dependency installed and older than its recipe refuses the install** with `apply the system
  update first`, because the new package is built, here or for the binhost, against the newer one.
- **Everything is fetched and checked before anything is installed.** Each package records its
  route in `/var/lib/kdos/origin` as it goes in. An install stopped half way therefore keeps what
  finished, and the next update takes each by its route (see
  [The three lanes](#the-three-lanes)). The port joins the world set only once everything
  installed.
- **A cut download is continued.** The bytes that arrived stay in the cache as `<file>.part`. The
  install exits 1 saying where it was cut off and that the same command continues it. That
  command asks for the rest with a Range request, an HTTP request for part of a file, and the
  joined file is checked against the signed index's hash like any other.
- **A download that stalls is cut the same way.** Every download ends when less than 1024 bytes a
  second arrive for 60 seconds (curl's `--speed-limit` and `--speed-time`), is tried twice more,
  and then says it `stalled at <n> of <size> bytes`. A connection that stops sending therefore
  holds no install for ever.
- **The download must fit.** Before anything is downloaded, its size is compared with the free
  space of the filesystem the cache is on. When it does not fit, the install prints `kdos update:
  the packages to download take <size> and <cache> has <size> free; nothing was downloaded` and
  exits 1. `--dry-run` prints its plan and then the same refusal, without the last clause, and
  exits 1 too.
- **On the live medium the cache does not keep what it installed.** The cache is in the RAM
  overlay there, the writable layer the live system keeps in memory (see
  [overlay](../06-reference/glossary.md#overlay)). So each package file and its `.sig` is deleted
  once it is installed, and a run of installs does not fill the memory the session runs in.

#### What an install prints

`--dry-run` decides all of it, touches nothing and needs no root. It prints:

- one line per package, `<pkg> prebuilt <file> <bytes>` or `<pkg> source <version>-<release>`;
- then `total <prebuilt-count> <bytes> <source-count>`, whose bytes are what is still to
  download: nothing for a file the cache holds, and for a cut download the rest its `.part`
  lacks.

An install prints `==> downloading <file> (<size>)` as each download the cache lacks starts, then
`==> installing <pkg> (prebuilt)` or `(built here)` per package.

#### Which dependencies an install follows

**A prebuilt install takes what a package runs with, not what it was built with.** `depends =`
names build and run-time needs alike, so following every edge (every dependency link) would bring
`cmake`, `sphinx` and `pip` with a prebuilt `kcharselect`. Two records make the cut possible:

- The image's `/ports` and every published tree carry `buildonly`, the list of build-only ports.
- Each binhost stanza carries an `N:` line: the build-only ports that package needs at run time,
  measured where it was built (see [The binary host](#the-binary-host)).

The rule is then:

- An edge into a listed port is followed only when the package's `N:` line names it.
- An empty `N:` line drops every such edge.
- The named port is always kept.
- A stanza with no `N:` line was not measured and keeps every edge.

A `--source` install cuts its order the same way except where something is compiled. The port
itself, and every package the run builds (with `--build-deps=source`, or one the index does not
cover), follow every edge. A package that comes prebuilt follows only its `N:` edges, so
`extra-cmake-modules` comes prebuilt without Sphinx, pip or the Python build backends it was
built with.

#### Installing into another root

`--root DIR` installs into a root that is not running, with `DIR` absolute, and only prebuilt,
since a build compiles against the root it runs in: `--source` with it is a usage error. The
package database, the world set and the origin file are `DIR`'s.

### Building here

This section is about building a port from source on an installed machine: what the machine has
to fetch first, how much room it takes, and what stays afterwards.

A machine installed from the image is not ready to compile:

- It has `FACETS=run`, so its packages lack the files a compile reads. A [facet](#facets) is a
  class of a package's files, and the `dev` facet holds the files only a compile needs, such as
  headers.
- Its base carries no build tools (`build-tools` is a [group](#groups)). gcc is there for its
  run-time libraries, with its compiler in its `dev` facet.

Before the first build of a run, a source install therefore does three things, and prints each as
it does it.

#### Step one: the build tools

**It installs every member of the `build-tools` group that is not installed**, and every package
they lack at run time. The base carries none of binutils, make, CMake, Meson, Ninja, pkgconf, the
autotools or `fortify-headers`, whose `/usr/include/fortify` every build's `-D_FORTIFY_SOURCE=2`
needs on musl.

- They come prebuilt from the binhost, whatever `--build-deps` says, each printed as
  `==> installing <pkg> (prebuilt, for building)`.
- Each package records `prebuilt` in the origin record, and each member joins the world set.
- Because the tools come prebuilt, their own `ports/buildonly` dependencies are cut by their `N:`
  lines as in any prebuilt install: Sphinx, the Python build backends, Muon and scdoc stay out.
- A tree with no `build-tools` group stands for it with `gcc`, `binutils`, `make`, `cmake`,
  `meson`, `ninja`, `pkgconf` and `fortify-headers`.

#### Step two: the header ports

**It installs the build-only ports that installed packages' headers include.** The image leaves
out `ports/buildonly`, and the walk stops at an installed package. So nothing would order
`xorgproto` under an installed `libX11`, whose `X11/Xlib.h` includes `X11/X.h` and whose `x11.pc`
requires `xproto`.

`ports/buildheaders` (`/ports/buildheaders`) lists the build-only ports whose headers, pkg-config
files or protocol files other packages' development files include: `xorgproto`, `xcb-proto`,
`wayland-protocols`, `vulkan-headers`, `spirv-headers`, `opencl-headers` and `nlohmann-json`.
`boost` is not listed: its `numpy` edge would bring `numpy` and `openblas` to every such build.

A header port is installed when all of these hold:

- a package of a built port's declared closure names it in `depends =`;
- that package is installed, or the run installs it prebuilt (as a build tool, a dependency or
  what another header port needs);
- the header port is not installed.

It is installed prebuilt with what it lacks at run time, printed as `==> installing <pkg>
(prebuilt, for building)` (`<pkg> prebuilt` in a dry run).

A header port joins the world set as a build tool does, whichever step of the plan installs it.
So `removable` lists it, `remove` takes it and an A/B apply installs it in the next slot. It and
what it lacks at run time record `prebuilt` in the origin record; with no origin line the removal
graph would read them as the image's.

A header port the index does not cover refuses the install with `kdos update: <pkg>, whose headers
<m>'s headers include, cannot be installed prebuilt: <reason>`. The reason is the stanza test that
failed (`not in the binhost`, `different recipe`, …). A package the header port needs at run time
is named as `<dep>, which <pkg> needs (<m>'s headers include <pkg>'s)`.

#### Step three: the development files

**It restores the `dev` facet** of every installed package the builds compile against (each
built port's declared closure, `musl`, `linux` and the build tools) that is installed without
it. It does so by installing that package again whole from the binhost, printed as
`==> restoring the development files of <pkg> (prebuilt)`.

- A package this machine built itself (origin `source`) is built again instead.
- A package the index does not cover, or that is older than its recipe, refuses the install
  before anything is fetched.
- A later build against the same closure restores nothing.
- `sudo kdos update install --dev --deps <pkg>` is the same restore asked for by name.

The restore sets how much the first build downloads:

- **The kernel package.** The kernel's API headers under `/usr/include` are in the `linux`
  package, so the first source build downloads the whole kernel package for them (about 190 MiB,
  beside about 80 MiB for gcc's compiler), however small the port. Its reinstall changes no file
  the machine runs: unchanged files keep their inodes (see
  [Upgrades and removals](#upgrades-and-removals)), and the kernel's hook prints `linux <version>
  is already on the ESP` and writes nothing there.
- **The closure, not the port, sets the size.** The first build of a KDE application on a fresh
  install restores the development files of most of Qt, KDE Frameworks and the libraries under
  them, about 170 to 260 packages. With the build tools that build downloads roughly 600 MiB and
  takes about 1.5 GB of the root slot, most of it the restored development files (a source
  install of `kcolorchooser` takes `/` from 57% to 74% used).

#### The room a build needs

The room the builds need is checked before the first of them, by `kdos update install` and by
both lanes of `kdos update apply` that build. A run's builds go one after another, and each that
succeeds removes its tree, so the work directory holds one tree at a time.

The run is reckoned as the sum of three things:

- six times the source archives of its largest build;
- each other distinct archive once, for the package and installed files every earlier build
  leaves;
- 512 MiB once, for a build's scratch.

Two details of the count:

- Ports that build from one archive (`openmp`, `clang` and `lld` from `llvm-project`) count it
  once.
- An archive not on the machine yet counts at the size
  [`kpkg fetch --size`](#fetching-sources-on-a-machine) reads for it, one call for the run. One no
  server gave a size for counts nothing and is named on a dry run's stderr.

A run that the filesystem of `/var/cache/kpkg/work` cannot hold is refused, once before anything
is fetched and again once every source is.

The figures are an estimate, not a bound: a build can outgrow them, and a run they refuse might
have fitted. So every build `kdos update` starts runs under `KPKG_CLEAN_FAILED=1`. That variable
has `kpkg` remove a failed build's work directory and record in
`/var/cache/kpkg/work/.kpkg-failed` the free space it measured before the removal. From that
record `kdos update` tells a root that filled up apart from any other failure.

A build that is stopped or killed removes nothing: its directory stays until it is deleted or the
port is built again. Without the variable, as in the tree's own build, a failed build keeps its
directory for the developer to read.

#### What a building run installs and lists

Everything a run that builds installs, it installs whole (`KPKG_FACETS=all`). A port built later
in the run therefore finds what an earlier step placed, and each such package stays whole across
updates. The same plan runs before the source items of an A/B update, in the binhost lane and the
source lane, inside the slot.

`--dry-run` lists the plan first, each line counted in the `total` line:

- `<pkg> prebuilt <file> <bytes>` for a build tool;
- `<pkg> dev <file> <bytes>` for a restore;
- `<pkg> dev-source <version>-<release>` for a package built again.

#### What a removal takes with a source-built package

The build dependencies a source-built package's own recipe names stay with it and go with its
removal. The removal graph keeps every recipe edge of a package whose origin is `source`, its
`ports/buildonly` edges among them, since the next update builds it here again against the same
dependencies. The index's `N:` line measures the binhost's build, not this one.

For example, after `kdos update install --source kcolorchooser`:

- `removable` lists `kcolorchooser`, then `cmake` and `ninja`, which its recipe names, under
  `kept, needed by an installed package:` as `(needed by kcolorchooser)`, and nothing left by
  removals.
- `kdos update remove kcolorchooser` takes the prebuilt `extra-cmake-modules` its build brought,
  when nothing else installed needs it.

A build-only port brought for a dependency the same plan installs prebuilt is held by neither.
That dependency's `N:` line cuts its edge, so it is listed under `left by removals:` and `remove`
takes it by name.

#### Restoring development files by name

`kdos update install --dev <port|group>...` is the restore asked for by name. Each named port, or
every installed member of a group, is installed again whole, prebuilt from the binhost (built
again here when its origin is `source`), and stays whole across updates.

- A port not installed is named and skipped (and fails the command when it was named directly).
- One installed whole prints `every file of <port> is installed`.
- One older than its recipe refuses.
- `--dry-run` prints the `dev` lines and a `total` line.

`--dev --deps` adds, for each named port, the set that step three above restores before building
it (kp_facet_wanted: its declared closure, `musl`, `linux` and `gcc`). A project built against
`qt6-qtbase` therefore finds the `libglvnd` and `mesa` headers Qt's CMake files look for.

`kdos update install build-tools` installs the toolchain without a build. Each member it adds goes
in whole. It then restores the `dev` facet of every installed member and of `musl`, `linux` and
`gcc` that lacks it, as `--dev` does, the kernel package among them. Afterwards `cc` builds a C
program against the C library's and the kernel's headers.

### Groups

A **group** is a named set of native applications installed in one step. `ports/groups` lists
them, a `group <id> <title>` line and then its member ports. The image stages the file at
`/ports/groups`, where a machine reads it:

| Group | Members |
|---|---|
| `kde-games`, `kde-education`, `kde-pim`, `kde-multimedia`, `kde-graphics`, `kde-utilities`, `kde-devtools` | The `kde-gear-*` meta of the same subject |
| `kde-network` | `ktorrent`, `krdc`, `krfb`, `kio-gdrive`, `kaccounts-providers`, `kdenetwork-filesharing` |
| `kde-system` | `filelight`, `sweeper`, `kfind`, `ksystemlog`, `kwalletmanager`, `kcharselect`, `khelpcenter` |
| `kde-artwork` | `plasma-workspace-wallpapers`, `oxygen` |
| `kde-extras` | `krusader`, `kid3`, `kphotoalbum` |
| `everyday` | `libreoffice`, `thunderbird` |
| `office` | `libreoffice`, `calibre`, `texstudio`, `xournalpp` |
| `graphics` | `gimp`, `gimp-help`, `krita`, `inkscape`, `darktable`, `blender` |
| `internet` | `thunderbird`, `chromium`, `librewolf`, `nextcloud-desktop`, `fractal` |
| `multimedia` | `vlc`, `mpv`, `obs-studio`, `audacity`, `shotcut`, `handbrake`, `kodi`, `easyeffects`, `qpwgraph`, `mixxx`, `subtitlecomposer` |
| `games` | `supertux`, `supertuxkart`, `neverball`, `wesnoth`, `xonotic`, `openttd`, `openttd-opensfx`, `openttd-openmsx`, `freeciv`, `crawl-tiles`, `brogue-ce`, `nethack`, `powder-toy`, `chocolate-doom`, `luanti`, `scummvm`, `retroarch`, `retroarch-assets`, `libretro-database` |
| `science` | `octave`, `qgis`, `stellarium`, `kstars`, `freecad`, `kicad`, `openscad`, `wxmaxima` |
| `development` | `rust`, `go`, `nodejs`, `zig`, `gdb`, `valgrind`, `strace`, `lldb`, `podman-compose`, `cutter`, `rz-ghidra`, `godot` |
| `windows` | `wine` |
| `gaming` | `gamemode`, `mangohud`, `winetricks`, `wine`, `moonlight-qt` |
| `hardware` | `solaar` |
| `build-tools` | `gcc`, `binutils`, `make`, `cmake`, `meson`, `ninja`, `pkgconf`, `autoconf`, `automake`, `libtool`, `bison`, `flex`, `fortify-headers` (the overlay headers `chroot.env`'s `-D_FORTIFY_SOURCE=2` needs on musl) |
| `lang-zh`, `lang-ja`, `lang-ko` | `fcitx5-chinese-addons`, `fcitx5-anthy` or `fcitx5-hangul`, with `fcitx5-gtk`, `noto-cjk` and `noto-cjk-prefer-zh`, `-ja` or `-ko` |
| `lang-in` | `fcitx5-table-other`, `fcitx5-sayura` and `fcitx5-gtk`; the m17n engine is on the base |

A group is no package. `kdos update install <id>` installs each member as the port it is, with the
same flags, and each member joins the world set by its own name. A member a later tree drops from
the group therefore stays installed, and one it adds arrives with the next install of the group.

Installing a group works on an installed machine and on the live ISO, where the packages go into
the RAM overlay and are gone at the restart.

`kdos update groups [--json]` lists every group, installed or not, with:

- how many of its members are missing;
- how many packages installing it would add;
- their download size from the cached index. The size is not shown (`null` in the JSON) without
  an index or when some of those packages are not prebuilt.

A group id is a port-name word that is no port's name, and a member must be a port;
`imageset.py --check` refuses either.

The installer offers every group (see [The installer](../04-programs/kinstall.md)). With the
network up it does two things:

1. It fetches its own release's binhost index (`kdos update fetch --binhost-only`, into the new
   disk's `/var/lib/kdos/binhost`, since the live cache is in RAM).
2. It runs `kdos update install --prebuilt --keep <MiB> --root <target> <name>` for each chosen
   group, then for each port picked alone (the answers' `ports`) that no chosen group holds,
   `--keep` holding back the target's 128 MiB floor and the swap file the install makes after the
   groups.

A group or port that does not install, and every one when the index cannot be had, is written to
the new disk's `/var/lib/kdos/groups-pending` with a warning, never a failure.
`kdos update install --pending` installs each id there, removing it from the file once it is in,
and prints `nothing is pending` when the file names nothing.

## Vulnerability tracking

`kdos cve` reports which packages are older than the version that fixed a known security issue.
A CVE is the public identifier of one such issue. The command has three forms:

```sh
kdos cve              # every package
kdos cve openssl      # one package
kdos cve --json       # the same, as a document
```

`kdos cve` compares versions and does not scan files. A package is reported when its version is
older than the version the database gives as fixing an issue.

- **Which versions it reads.** On a running system the versions are those in the installed
  package database. With no database, as in a checkout, they are the versions the ports tree
  pins. The report says which it used.
- **How it compares.** The comparison is the package manager's own version comparison, shared
  with the upstream-version checker (`ports/update`), so the two cannot disagree about what
  "newer" means.

The data is a vendored, pruned copy of Alpine's security database. Vendored means a copy is kept
in this repository. It is installed as `/usr/share/kdos/secdb.txt` from
`src/system/kdos-tools/secdb/secdb.txt`, and `KDOS_SECDB` names another file.

It is a committed, diffable text file generated by `vendor.py` beside it and merged from fourteen
Alpine branches (`main` and `community` for v3.19 to v3.25), so the answer needs no network.
Alpine is a close proxy for KDOS because it is also a musl distribution building the same
upstream tarballs. See
[Decisions](../01-philosophy/decisions.md#alpines-security-database-not-nvd-or-osv) for why Alpine
rather than a larger source.

Five details each change the answer:

- **Alpine's packaging revision is stripped before comparing.** Leaving it on makes every version
  look old.
- **"Fixed in 0" means never affected in that branch.** It falls out of the comparison, since
  nothing is older than 0.
- **Each CVE is judged on its own, against the branch the version is on** (its first two fields,
  `3.6` of `3.6.7`). Alpine records a CVE once per branch that shipped the fix, so mbedtls 3.6.7
  appears behind the 4.1.1 row for holes its own 3.6.7 row closed. The rules are:
  - A CVE is closed when a row on the version's branch fixed it at or below the version, or when
    the version is at or above every row naming it.
  - An open CVE's fix is the lowest row above the version on its branch, or the lowest above it
    on any branch when its own has none.
  - The newest of those fixes is the one reported, because it closes every open one, and the open
    identifiers from all rows are merged.
- **A row Alpine recorded under a version upstream never released is corrected or dropped** as
  the table is written, from `secdb/corrections.txt` beside it. Such a row is above every real
  version and would flag every pin for good. aerc's `1.21.0` is 0.21.0, and vorbis-tools' `9.54`
  is 1.4.3.
- **A `secdb =` key in a recipe maps a port whose name differs from Alpine's.**

Four things to keep in mind when reading a report:

- A package the database does not carry is reported as UNKNOWN, never as clean. A large part of
  the tree is in that state and the summary says so.
- A fix Alpine never shipped is invisible to the check.
- A fix Alpine ships as its own patch, in any packaging revision of one upstream version, `-r0`
  included, is credited to that upstream version, because the revision is stripped. Alpine builds
  Qt WebEngine 6.140.0 with Chromium fixes taken from Qt's branch after the release and records
  them under `6.140.0-r0` to `6.140.0-r7`; the `6.140.0-r0` row already names fixes the release
  does not carry. A pin of the 6.140.0 release alone therefore reads as clear of CVEs its source
  still has. `qt6-qtwebengine` builds a Chromium commit named in its recipe rather than the
  release's, and its `kfs.md` says which of Alpine's revisions that commit matches. Whether a
  release carries a fix is read in upstream's release, never in the report.
- The database's age is printed with every run, with a warning once it is more than 180 days old.

### Bundled copies

Some programs carry a library inside themselves, where the version check above cannot see it. A
library compiled into a program from a vendored crate (a Rust library the port brings in its vendor
bundle) has a version of its own that no package records.

Two libraries are compiled in this way in the tree:

- **AWS-LC**, the TLS library under rustls' default crypto provider, which `aws-lc-sys` builds
  into the binary.
- **hidapi's hidraw backend**, which the `hidapi` crate compiles into a helper of
  `kdeplasma-addons` rather than linking the `hidapi` port (see
  [kdeplasma-addons' note](../../../ports/core/kde/kdeplasma-addons/kfs.md)).

A port whose crate offers a TLS backend on the system OpenSSL takes it instead: `xh` builds with
`native-tls`, and its `build.sh` stops unless the binary NEEDs `libssl.so`. The rest offer no such
feature, and switching would mean patching their manifests and regenerating their vendor bundles.
Their copies are therefore listed in an inventory instead:
`src/system/kdos-tools/secdb/bundled.txt`, installed as `/usr/share/kdos/bundled.txt`, one row
`<port> <crate> <component> <version>` per copy.

| Port | Crate | Component | Version |
|---|---|---|---|
| `iamb` | `aws-lc-sys` 0.46.0 | AWS-LC | 5.11.0 |
| `termusic` | `aws-lc-sys` 0.38.0 | AWS-LC | 1.69.0 |
| `chess-tui` | `aws-lc-sys` 0.47.0 | AWS-LC | 5.12.0 |
| `mqttui` | `aws-lc-sys` 0.44.0 | AWS-LC | 5.5.0 |
| `surfer` | `aws-lc-sys` 0.39.0 | AWS-LC | 1.71.0 |
| `sniffnet` | `aws-lc-sys` 0.47.0 | AWS-LC | 5.12.0 |
| `fractal` | `aws-lc-sys` 0.46.0 | AWS-LC | 5.11.0 |
| `kdeplasma-addons` | `hidapi` 2.6.7 | hidapi | 0.15.0 |

What `kdos cve` does with the inventory:

- It checks each row whose port it checks, under the component's name.
- It reports a version behind a recorded fix as `<port>/<component>`.
- It lists every row under *bundled copies*.

The version is the one the vendored sources state (for AWS-LC, `AWSLC_VERSION_NUMBER_STRING` in
`aws-lc/include/openssl/base.h`). A bump that regenerates a port's vendor bundle therefore
rewrites its row in the same change, and a stale row reports the old copy's version. Alpine's
database carries neither an `aws-lc` nor a `hidapi` package, so every row is listed as not in the
database.

`ports/update --cve` is the online cross-check. It asks repology (repology.org, a service that
tracks package versions across distributions) whether each pinned version is flagged vulnerable.
That is one request per port against a rate-limited service, and that cost is why the vendored
table is the everyday answer.

## See also

- [How KDOS is built](../05-developer/how-kdos-is-built.md) — the build as one story, from clone to ISO
- [How KDOS differs](../01-philosophy/how-kdos-differs.md) — this packaging set against other distributions'
- [The build system](../05-developer/build-system.md) — how phases are run and drive `kpkg`
- [Writing ports](../05-developer/writing-ports.md) — the recipe format and how to add one
- [The ports catalogue](../06-reference/ports-catalogue.md) — every port, by shelf, with its phase
- [Developing](../05-developer/developing.md) — fetching sources and running the build
- [Packs and boxes](packs-and-boxes.md) — the other packaging system, and why it is separate
- [The security model](security-model.md#signing-and-trust) — the trust argument behind the keyrings
- [The kdos command](../04-programs/kdos-command.md) — `kdos cve` and `kdos update`
- [Discover](../04-programs/discover.md#system-updates) — the system update as Discover shows it, through `kdos-sysupdated`

<!-- book-nav -->
---

*Part III — Architecture, chapter 15.* Previous: [14. The session](session.md) · [Contents](../README.md) · Next: [16. Packs and boxes](packs-and-boxes.md)
