# Testing

A full build of KDOS takes hours. This chapter shows how to find out whether a change works without
waiting for one. It is for anyone changing the tree: a
[recipe](../06-reference/glossary.md#recipe) (the files that describe how to build one package), a
library, a daemon (a program that runs in the background), a System Settings page or a widget, a
shipped configuration file or a page of this book.

The checking tools live under `testing/`, and this chapter calls each one a *harness*. Each is
described in turn: what it proves, what it cannot prove, how long it takes and how to run it. Read
[Developing](developing.md) first. It covers the build and its iteration loops, which these
harnesses fit into.

If you are new here, start with the two tables: [What each tool proves](#what-each-tool-proves)
and [Which one to run](#which-one-to-run). Then read the section for the harness you need.

KDOS ships no test binaries. Its checks fall into four families:

- **Offline checks over the tree.** These need no build and no emulator (a program that imitates a
  whole computer, so that the image can boot without a real machine).
  - `preflight.sh` checks the wiring of the tree in two to three minutes. With it come checks of
    the defaults KDOS gives KDE's programs, its shortcuts and its default applications.
  - `selftest.sh` compiles the C libraries, the daemons and every C program that uses them, and
    runs their assertions in a few minutes. An assertion is a line of test code that states
    something that must be true and fails when it is not. Part of the self-test is the *fixtures*:
    recorded system state and stand-in peers that a program can be pointed at instead of the live
    machine.
  - `docscheck.sh`, `anchorcheck.py` and `booknav.py` check this book and *KDOS from Scratch*.
    `kfscheck.py` checks the second book against the recipes it is generated from.
  - `updatecompat.sh` checks `ports/holds-v0.3` against the recipes, checks every port at v0.3's
    version and release with another recipe against `ports/kept-v0.4`, and reads a built release
    candidate with the update client of the published v0.3.
- **The Qt suite**, `plasmatest.sh`. It builds KDOS's Qt code (its System Settings pages, widgets,
  KWin plugins, Discover backend and installer) with its QtTest suites, loads its plugins,
  installs its Plasma packages and lints its QML. No bare host has what it needs, so it runs in
  the development image.
- **A source check**, `make fetch-check`. It confirms that every upstream source a recipe names is
  on disk and matches its hash.
- **Boot-time harnesses** built on the *rig*, a virtual machine that boots the real image, drives
  it and photographs it.
  - `vnc-shot.py` is the rig's driver.
  - `plasma-probe.sh` checks that the Plasma session is whole.
  - `session-cost.sh` times the session and weighs it.
  - The AT-SPI harness reads every KDOS surface's accessibility tree against its *golden*.
  - `quick.sh`, `packlane.sh`, `install-to-disk.sh`, `install-fail.sh` and `bios-boot.sh` are
    built on the rig or beside it.

A *surface* here is one window or page KDOS draws in the session: a System Settings page, a Welcome
Center page, the installer. A *golden* is defined under [Goldens](#goldens). The terms *fixture*
and *rig* are also defined in the [glossary](../06-reference/glossary.md).

## What each tool proves

Use this table to judge how far a passing run can be trusted. Each row names a tool, what a pass
tells you, what it leaves unproven and how long a run takes. Each tool has its own section further
down the page.

| Tool | Proves | Cannot prove | Takes |
|---|---|---|---|
| `testing/preflight.sh` | The wiring: every reference resolves, every option exists, every script parses, every KDE family is one release, KDOS's code links only the toolkit its area allows, and the shipped shortcuts, window rules, desks and default applications hold | That anything works | Two to three minutes |
| `testing/selftest.sh` | The libraries' invariants, that every C consumer still compiles, that the build orchestrator and package manager behave, and that the daemons and the `kdos` command answer their peers as those peers expect | That the system boots | A few minutes on a bare host |
| `testing/plasmatest.sh` | That every KDOS Qt port builds and passes its QtTest suites, that its plugins load, that its Plasma packages install, and that its QML lints | That a page looks right or reads well in the session | Minutes, in the development image |
| Fixtures | That a reading or a decision is correct against recorded state, or that a program speaks a protocol the way its real peer expects | That the reading is correct on a live machine | Part of the self-test and preflight |
| `testing/defaultscheck.py`, `testing/xdgcheck.sh` | That every default KDOS gives a KDE program reads back as intended through the configuration cascade, and that those defaults stay out of `/etc/xdg` | That the program honours the key | Seconds |
| `testing/vnc-shot.py` | That a real session does a thing, photographed | Anything the renderer in use cannot show | Minutes per boot |
| `testing/plasma-probe.sh` | That the booted session is whole: its processes, its bus names, logind's view of it, its desk and its windows | That anything in it is usable | One boot |
| `testing/flows/` | That the login paths work end to end: autologin, the greeter, logout, the lock screen, VT switching, that suspend is refused on the rig's display and leaves the session up and lit, and that no key typed into Plasma reaches a tty; and that a screen recording and a screen share hold a moving picture | How the greeter and the lock screen look; a resume from suspend, which no rig display survives | One boot per flow |
| `testing/session-cost.sh` | How long the boot takes to reach the panel, and what the session costs in memory at idle | Anything about hardware other than the rig's | One boot |
| AT-SPI goldens | That a KDOS surface's accessibility tree has not changed, and that every visible control in it has a name a screen reader can say | That it is laid out well | One boot for the gate; a minute per surface headless |
| `testing/quick.sh` | That a changed component behaves in a booted session, without repacking the ISO | Anything about the shipped image | A few minutes |
| `testing/docscheck.sh` | That both books' links resolve, that they avoid the common historical phrasings, that each page keeps its book's contract, and that the port counts and catalogue rows match the tree | Anything a reader has to judge | A few seconds |
| `testing/anchorcheck.py` | That every `#fragment` link in both books, every port's `kfs.md`, `README.md` and `CLAUDE.md` lands on a heading, and that every help address a KDOS settings page names is a section that exists | That the heading says what the link promises | Under a second |
| `testing/booknav.py` | That every chapter footer, and the contents of *KDOS from Scratch*, follow the reading order | Whether the order is a good one | A few seconds |
| `testing/kfscheck.py` | That *KDOS from Scratch*'s notes, includes, kernel option table and recipe stamp match the tree, that every port renders, that a new or changed patch carries a `Subject:` line, and that every patch of a KDE module says where it stands with upstream | That a note is still true | A few seconds |
| `script/site/mksite.py --check` | That `README.md` is what the pages under `site/` make, that every fact the site states is read from the tree, and that every link and picture it names exists | That a page says something true about what the facts mean | About a second |
| `testing/clicheck.py` | That `kpkg`, `ksvc`, `kdos-pack`, `kdos-appbox`, `kdos-boxsock` and `kdos search` answer help and usage errors by one convention, that every bash and zsh completion offers exactly the verbs its program has and each `kdos update` verb and `kinstall` the options its source parses, and that the `kdos` subcommand table in the book names exactly the subcommands | That a verb does what its usage says, or that a completion's later words (a box name, a file) are right | Under a minute, most of it compiling |
| `.github/workflows/checks.yml` | That every push and pull request passes the checks above that need no built tree, on a clean machine that is not the author's | Anything those checks cannot | Several minutes a run, on GitHub |
| `make fetch-check` | That every source a recipe names is on disk and matches its hash | That the sources build | About a minute, offline |
| `testing/updatecompat.sh` | That the update client of the published v0.3 takes a release candidate's tree, binhost and slot image, covers a world set of every v0.3 package, writes a slot its own `kpkg check` passes, finds every v0.3 port still there, finds no v0.3 build a one-slot machine keeps linking a soname the release drops or binding a moved Qt's private API, and leaves no file of a v0.3 package, no directory another package lists and no program v0.3's `fs/` runs to the in-place update of a one-slot machine; that the slot's `/etc` holds the candidate's defaults once its initramfs has settled what v0.3's carry kept; that every account keeps v0.3's number, so v0.3's carry leaves each file of the slot to the account the image gave it to; that neither v0.3's carry nor the candidate's gives a machine back the live account `kdos` its installer renamed or dropped, and the candidate's no other account it removed, and that after either the new root's settle gives the groups the slot brings to the machine's owner; that every hold in `ports/holds-v0.3` is its recipe's version; that no port under `src/`, and no other port `ports/kept-v0.4` does not name, is at v0.3's version and release with another recipe | That the slot boots, that the menu parses under the ESP's Limine 12.9.0, and anything the network adds | A few minutes and several GiB of scratch per candidate; seconds when there is none |
| `testing/catcheck.py` | That every catalogue row resolves at the pinned Debian snapshot layer by layer with what its programs only recommend and cannot work without, ships the commands and launcher it names, reaches every vendor source it names, and sits on the runtime its toolkit needs | That the image builds or the application runs, which is `appsweep.sh`'s store lane | A few minutes, networked |
| `testing/packlane.sh` | The pack lane (installing boxed applications from packs; see [Packs and boxes](../03-architecture/packs-and-boxes.md#two-lanes-one-box)) end to end on a booted machine | Anything without application packs to install | Minutes |
| `testing/install-to-disk.sh` | That the installer installs, and what it wrote | That the installed system boots, which is the second half of the run | Minutes, and host space for the whole payload |
| `testing/bios-boot.sh` | That the image boots on a machine with no UEFI firmware at all | Anything about the UEFI path | About two minutes |

None of them proves the build works. A package manager and a build orchestrator (the program that
runs the build's stages in order) are only fully tested by building the distribution with them.

## Which one to run

Find what you changed in the left column and run what the right column names. The paths are
relative to the root of the repository.

| You changed | Run |
|---|---|
| A phase list, a recipe, a `depends` line, anything under `script/` or `fs/` | `testing/preflight.sh` |
| A library under `src/libs/`, a daemon, or a C program of KDOS's own | `testing/selftest.sh` |
| A parser | `CC="cc -fsanitize=address,undefined -g" testing/selftest.sh` |
| A Qt port under `src/desktop`, a QML file, a Plasma package or the SDDM theme | `testing/devdeps-image.sh plasmatest <port>` |
| A default KDOS gives a KDE program, under `fs/usr/share/kdos/xdg` or `fs/etc/xdg` | `make defaultscheck xdgcheck`, then the row in `testing/fixtures/defaultscheck/defaults.tsv` if the change is intended |
| A shortcut, a window rule or the default-applications list | `testing/preflight.sh`, which runs `chordcheck.py` and `mimecheck.py` |
| A KDOS surface's controls or labels | `testing/atspi/headless.sh <surface>` in the development image, then `make atspi` on a real ISO, and `ATSPI_ARGS=--update` once the change is intended |
| NetworkManager's or `dnsmasq`'s patches, their configuration, or encrypted DNS | `testing/netcheck.sh`, after `testing/devdeps-image.sh` has taken in the rebuilt ports |
| A recipe's `sha256 =` line or its sources | `make fetch-check` |
| The build flags in `script/env`, `kp_hash.c`, a port's name or area, `kpkg`'s verbs, the image or index formats, `kdos-bootctl`'s menu, or anything else an installed v0.3 machine reads from the next release | `testing/rclanes.sh build/rc` after the build, then `make updatecompat` |
| Something only a running session shows | `testing/quick.sh`, then the rig on a real ISO |
| The session itself: login, startup, a session daemon | `make session-probe` on a real ISO |
| A page of either book | `bash testing/docscheck.sh`, `python3 testing/anchorcheck.py` and `python3 testing/booknav.py` |
| A command line of KDOS's own: a verb, an option, a usage message, an exit status, or a bash or zsh completion file | `python3 testing/clicheck.py` |
| A row of the box catalogue, its snapshot or a vendor source | `python3 testing/catcheck.py --rows <id>`, then the whole catalogue before a release |
| kdos.dev or `README.md`: anything under `site/` or `script/site/` | `make site`, then `make sitecheck`; and a heading of the book the site links, the facts it reads (an os-release, a recipe's version, `ports/RELEASE`, `KCOL_SCHEMES`) or a screenshot, since each can stale `README.md` |
| A chapter added, removed or reordered | `python3 testing/booknav.py --write`, after editing `docs/kdos/README.md`'s contents for this book |
| A recipe, a patch, a `kfs.md`, a phase list, `kdos.config` or a script a page of *KDOS from Scratch* includes | `python3 testing/kfscheck.py`, then `make book-stamp` when it reports the stamp stale and `kfscheck.py --repin` when it reports an include range moved |
| Nothing, but a build finished and a phase is about to be built with `--port-jobs` | `python3 testing/depdrift.py` in the development image |
| A Python port's `depends` or `runtime =`, or a port moved into `ports/buildonly`, once built | `python3 testing/pyimports.py` |
| A recipe's flags, `depends` or installed files, once its port is built | `make debuginfo`, `make linkcheck` and `make entrycheck`, from a container or as root; `70_image` runs the last two and stops on them |
| Anything under `fs/etc/udev`, the eudev port or how the initramfs carries udev | `make netnames` once `build/fs` holds the eudev to check, or `KDOS_NETNAMES_EUDEV` naming a test build of the port; then a boot that lists `ip -br link` |

Each offline check also has a make target of its own name, so you can type `make` and the name
in place of the script's path:

- `make preflight`, `make selftest`
- `make docscheck`, `make anchorcheck`, `make booknav`, `make kfscheck`, `make sitecheck`
- `make phaseclosure`, `make clicheck`
- `make defaultscheck`, `make xdgcheck`, `make lnfcheck`, `make aboutcheck`
- `make atspi-selftest` and `make updatecompat`

Three more targets are useful to know:

- `make selftest-asan` runs the self-test under the sanitizers, with the compiler in
  `SELFTEST_CC`. The sanitizers are explained under
  [Run it sanitized when you touch a parser](#run-it-sanitized-when-you-touch-a-parser).
- `make check` runs every target in the list above, in that order, in one command. It leaves out
  the sanitized self-test.
- `make plasmatest` is not part of `make check`, because it needs the development image.

The full list of targets is under [Make targets](developing.md#make-targets).

## preflight.sh

Preflight checks the tree's wiring without building anything. The wiring is every name, option and
path the build will rely on: preflight checks that each one exists and that every script parses.
Run it so that a mechanical mistake fails in minutes on your machine instead of hours into a
build.

```sh
testing/preflight.sh
```

A run goes like this:

1. It compiles its own copy of `kpkg` (the package manager) from `src/`, into a temporary
   directory, and invokes it under the five names it is installed as.
2. It runs 83 checks, each headed by a `==>` line. The table below groups them.
3. It prints each failure with the file to look at, and ends with either `preflight clean` or the
   number of problems found.

It exits 0 when every check passes and 1 when any fails. The exit status is the number a command
hands back to the shell when it finishes, which is how `make` and other scripts tell a pass from a
failure.

Several checks read the built tree under `build/fs`, the directory the build installs the system
into. Without one, each says what it left out rather than passing quietly.

These checks print `skipped — no build tree`:

- orphaned packages;
- the links of KDOS's own programs;
- the file modes and the polkit and udev rule ownership;
- the built `kinstall`;
- the console font's glyphs;
- desktop entries;
- the entries the application menu may list;
- the `kdos-*` manual pages.

These run a reduced check from `fs/` and the recipes and say so:

- the programs a recipe's embedded scripts name;
- the programs `fs/etc/inittab` names;
- the programs an `fs/etc/init.d` script's `supervise` line runs;
- the `mimeapps` rows;
- the build tree's root.

A partial `build/fs` counts as a build tree, and a check that finds its directory there reports
what is missing from it.

The table lists every check by group. Each cell is a list of separate checks, divided by
semicolons.

| Group | Checks |
|---|---|
| Layout | Every recipe under `ports/core` sits exactly at `ports/core/<shelf>/<name>/kpkgbuild`, and `ports/core` holds nothing but shelves; `ports/shelves` lists every shelf once, each with a volume that is a positive integer and a description, an id of lowercase letters, digits and `-`, not `libs` or `core` and not a port's name, and each a non-empty directory; `src/` holds only its six areas and every port of KDOS's own sits at `src/<area>/<name>/`; the orphan sweep searches every `src/` area that holds a recipe; every bare name is one port across the shelves and the `src/` areas; every `name =` is its directory's name; every `group =` family sits on one shelf; every file of a `packages.d/` is `00-order.txt`, a listed shelf's `<shelf>.txt` or a `src-<area>.txt`, and names only ports filed there, and no phase has both `packages.txt` and `packages.d/` |
| Packages | Each package phase from `30_foundation` on installs exactly the ports its list names, and each port of `41_system` to `44_apps` is in the phase the phase table gives its closure, computed by `testing/phaseclosure.py` (see [Every phase installs exactly its list](build-system.md#every-phase-installs-exactly-its-list)); every package named in a phase list has a port; ports built from one tarball agree on its version and hash (`linux` and `perf`, `python3` and `python3-tkinter`, `gettext` and `libintl`, `glib` and `glib-introspection`, `llvm` with each of its subprojects, and the other pairs the check lists); every `firmware-*` vendor port builds `linux-firmware`'s tarball with the same `build.sh`, so each firmware file lands in exactly one package, and the `linux-firmware` meta port depends on every one; each KDE family, KDE Frameworks, Plasma and KDE Gear, is at one release, and so is the Qt 6 set (see below); every Gear application nothing else depends on is named by exactly one `kde-gear-*` meta port; every list resolves to a dependency order with clean output and valid tokens; every `depends` entry names a port that exists, and names no more than the 128 `kpkg` reads; every port of KDOS's own is built by something; the build tree carries no package whose port is gone or listed in `ports/unbuilt`; `ports/base`, `ports/buildonly` and `ports/groups` name only ports, phases and `src/` areas that exist, and no group id is a port's name (`script/lib/imageset.py --check`, under "the installation medium's base names ports that exist") |
| Recipes | Every port has a build script and it parses; every recipe parses as metadata; every one declares a name, version and release; every recipe and build script carries the KDOS banner; every source a port declares is named by a checksum and is non-empty where it is on disk (one not yet fetched is reported as a `make fetch` note, not a failure); every recipe carries a `description`, a `homepage` and a `license` that is an SPDX expression, its first source spells the version as `$version` (`docbook-xml` excepted), and its `description` is exactly the one its row in the [ports catalogue](../06-reference/ports-catalogue.md) gives, every port having one row there (all read by `testing/recipemeta.py`); the switches that turn off a feature whose library is a port are counted by `testing/optdeps.py`, a report that never fails; every `.patch` or `.diff` under `ports/` or `src/` that is new or changed (on no remote yet) has a `Subject:` line in its mail header, by `testing/kfscheck.py --only patches`, with `KDOS_CHECK_BASE=<ref>` measuring against a ref instead (see [kfscheck.py](#kfscheckpy)); no `build.sh` edits a file in place, with `sed -i` (or `--in-place`, or a cluster such as `-Ei`) or `perl -i` (or `-pi`, `-0pi`), read from each `sed` and `perl` to the end of its command with quoted words set aside, except a port of the check's `INPLACE_OK`, which holds `gnutls` alone and fails once that port makes no such edit; no `build.sh` runs `rsvg-convert` except a port of the check's `RSVG_OK`, and every port that list names exists and still runs it |
| Build options | Every meson option a recipe passes is one that port defines, checked against the tarball's own option file, with the two closed-value option types validated; every recipe that runs `meson setup` names its buildtype; every `go build` and `go install` passes `-s` and `-w` in its `-ldflags`, read with its backslash continuations joined, and a recipe that runs `make.bash` exports both in `GO_LDFLAGS`; no recipe or phase script sets a `LIBGCC2_` variable, which GCC's top-level makefile never passes down to libgcc; every `pip install` into a package root (`--root`) passes `--ignore-installed`, or pip removes the build root's own copy of what it installs; `script/bin/ninja`, run against a stand-in ninja, adds `-j$KDOS_JOBS` only to a call that gives no job count, passes `-t`, `--version` and a given `-j` through unchanged, and runs `/usr/bin/ninja` by absolute path; `script/bin/meson` adds `--wrap-mode=nodownload` to an explicit or implicit `setup` that names no wrap mode and hands `compile`, `install`, `configure`, `subprojects` and `--version` on unchanged; every recipe that runs cargo builds against a shared C library |
| Sources | Every source file in a port of KDOS's own is compiled by its recipe, unless that recipe globs its own `$PORT_SRC` directory (a glob of the shared `libk*` trees does not exempt it) or runs CMake on it, in which case the files its `CMakeLists.txt` names count as compiled; a first source whose members are `./`-prefixed is accounted for; a flat first source is unpacked by its own recipe |
| The sources archive | No archive a recipe hashes is tracked by git; `.gitignore` ignores every archive suffix under `ports/core` and the source cache, and none of the archive fixtures under `testing/fixtures`; `ports/srclib.sh`, `ports/fetch`, `ports/publish` and `script/hooks/pre-push` exist, are executable where they must be, and pass `bash -n`; `ports/sources.idx` holds every format-2 rule: `# kdos-sources-index 2` on line 1, each line `<sha256> <tag> <asset> <port>/<file>` with an optional `parts=<N>:…` of 2 to 99 hashes, each tag `sources-<N>` with `N` a positive integer, or a `src-<name>` of the older layout, which passes and is counted in a `WARNING` note saying `make publish-rehome` moves those lines, one line per hash, no part hash equal to a line's hash, no two asset names in one tag equal ignoring case (a split file's parts and its bare name counted), and hash order. An unset `core.hooksPath` is printed as a note, not a failure |
| The session | No systemd unit ships: a `.service` is a D-Bus service file under `usr/share/dbus-1` or a libaccounts service description under `usr/share/accounts/services` and nowhere else, no `.socket` ships, and a `.timer` lives only in the tables KDOS hands to `snooze` (`etc/kdos/timers.d`, `etc/kdos/user-services/timers.d` and skel's `.config/kdos/timers.d`); `startkderc` tells `startplasma-wayland` there is no systemd; SDDM's greeter runs on Wayland and nothing configures an X server, with `fs/etc/X11` absent; every program the About page's `kcm-about-distrorc` runs prints a label and a value (see `aboutcheck.sh` below); no `profile.d` script exports `XCURSOR_THEME`, which KWin would prefer over the Cursors page; "Get New…" is off for every application through `[KDE Action Restrictions] ghns=false`; every program `fs/etc/inittab` names is on the image; every program a `supervise` line in `fs/etc/init.d` runs, the daemon and whatever runs it, is on the image; every filesystem the installer offers, the initramfs can mount; the driver of every disk controller a hypervisor or a PC offers by default is in the initramfs and built by `kdos.config`; the ISO step builds every boot path (BIOS and UEFI, disc and written stick); the built `kinstall` is the installer in this tree |
| Plasma packages | Every KDOS plasmoid, KCM and look-and-feel carries a `metadata.json` that parses and has what Plasma keys on (an `org.kdos.*` id, `X-Plasma-API-Minimum-Version` 6 for a plasmoid); the shipped `kglobalshortcutsrc` and `kwinrulesrc` parse, every chord has one owner and every `[services]` group names a desktop entry some port installs (by `testing/chordcheck.py`), and `kwinrulesrc`'s count and rule list agree with its groups; every desk's `layout.js` parses (with `node`; skipped without it); every desktop id `/usr/share/kdos/xdg/kde-mimeapps.list` names is installed (by `testing/mimecheck.py`); every command a KRunner route in `menu.conf` names exists |
| Permissions and accounts | `/etc/shadow` on the built tree is mode 600 or 640 and the file-system step narrows it; the polkit and udev rule directories and files are owned by root; no udev rule sets `GROUP=`, `MODE=` or `OWNER=` on a device class that has no node, and every group a rule grants is one the desktop user is in; every account a shipped daemon drops to exists in `fs/etc/passwd`; no system account in `fs/` has a login shell or an unlocked hash, and every `useradd` in a port's `postinstall.sh` passes `-s /sbin/nologin` (by [accountcheck.py](#accountcheckpy)); the desktop user is in the groups its pages need (`lpadmin` for the Printers page); `ports/accounts` names no account and no number twice and agrees with `fs/etc/passwd` and `fs/etc/group` (`script/lib/accounts.py check`); the `accounts` fixtures' 0.3 build numbers fail `accounts.py compare` against 0.2's and `accounts.py carried` against the files 0.2's carry made from them, and pass `compare` once `accounts.py apply` has renumbered them, and under `fakeroot` `apply` re-owns two accounts that swap numbers, a hard link and a setgid file to the table's numbers (see [Account numbers](build-system.md#account-numbers)); `fs/usr/share/kdos/accounts-pristine/v0.2` is `accounts.py names` of the 0.2 fixture, `accounts.py slot` with it leaves the renumbered 0.3 build every account but `kdos` and refuses a list that names nothing, the result passes `compare` with the table, and `accounts.py gained` passes a carry that added nothing and fails one that brings back `kdos` beside the account it was renamed to (see [Account lists](../03-architecture/packaging.md#account-lists)) |
| The firmware gate | `testing/firmwarecheck.py --self-test` reports each fault planted in a fixture root, and `testing/firmware.allow` parses (see [firmwarecheck.py](#firmwarecheckpy)) |
| Shell | All shipped and build shell is syntactically valid; every file a build script, a `phase.env` or a shared environment file sources exists, and a step sources its own phase's `phase.env`; a script a recipe ships inside a `KDOS_SH` heredoc parses too, and every program it names as the first word of a line is one the image carries; no build script names a command inside double quotes and runs it; every helper the Makefile runs is on disk |
| Consistency | The build tree's root carries nothing but a root filesystem; KDOS's code links only the toolkit its area allows (see below); KDOS's desktop code takes every colour from a role, never a literal; every daemon an init script starts is installed by a port; every script under `fs/etc/init.d` but `service_helper` is executable in the work tree and recorded as `100755` in git; the root filesystem carries no script whose interpreter is gone; nothing points at a removed file or invokes a retired tool; every `port:`, `path:`, `see:` and `cite:` a recorded reason names still resolves; no chroot step reads the ports tree through `/kdos/ports`; the compiler cache sets no `base_dir`, checks the compiler by a string rather than a modification time, has its `KDOS_CCACHE` switch both passed by the `Makefile` and named by `script/chroot/exec.sh`, and puts no masquerade directory on a `PATH`; the package store's `KDOS_PKG_STORE` and `KDOS_PKG_STORE_MAX` are passed by the `Makefile`, `exec.sh` names those two and `KPKG_STORE`, `KPKG_STORE_CHECK` and `KPKG_STORE_SALT`, and `make cleanbuild` keeps `build/pkgstore`; the catalogue's rows match the tree, and no `app` row carries a package that is a host port's name (bar the libraries and firmware the lint allows, `zstd`, which a `bin` row's build runs to unpack a `.tar.zst`, and `bubblewrap`, which Steam's container runtime runs in its box), a check that first proves itself on a clean fixture row and a `kcalc` row it must flag; the application catalogue is installed by a port; a frame a terminal tool draws that opens the synchronized-output bracket closes it on every path; in the terminal tools, a literal colour is set at the render boundary and nowhere else |
| Shipped data | Every release's `/etc` list under `fs/usr/share/kdos/etc-pristine/` is what `script/etc-pristine.sh` writes from its tag and its measured part (see [Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc)); `mc`'s shipped rows name programs that exist; every `kdos-*` handler in the shipped `mimeapps` lists is on the image; the generated `aerc` styleset is one `aerc` will load; every `kdos-*` command on the built tree has a manual page |
| Terminal chrome | Every glyph in `libktui`'s UTF-8 table is one the shipped console font can draw; no text draw under `src/` takes `KT_DIM` as its foreground, except a rule, shade or block glyph, a blank cell, or a call marked `/* not text */`; no text draw takes `KT_SURFACE` or `KT_BG` ink on a selection fill; every visible desktop entry's icon and command exist on the image (an icon that is a symlink in its theme counts), and no two visible entries share a `Name=`; no visible entry reads as a server, session picker, launch pad, tray helper or diagnostic unless `testing/visible-entries.allow` names it, and that file names only entries that are visible and read that way |

Preflight cannot prove the build works. It proves the build will not fail for a mechanical reason
such as a missing [port](../06-reference/glossary.md#port), a misspelt option or a script that
does not parse. Run it after touching a phase list, a recipe, or anything under the build scripts.

### Checks that catch what a compiler cannot

Five of these checks catch a whole class of failure that never reaches a compiler. Each is
described here with the mistake it catches.

The first is that every source file in a port of KDOS's own is compiled by its recipe.

- A file the build script neither names nor matches passes every gate on a development machine,
  because the self-test globs those directories (it compiles every file a wildcard pattern
  matches). The same file then fails to *link* in the build. Linking is the step that joins the
  compiled files into one program.
- A whole page can be exercised by the harness and be absent from the shipped binary.
- A port whose `build.sh` runs CMake on its own directory compiles what its `CMakeLists.txt`
  names, so a file named there counts.

The second is that every meson option is one the port defines. meson is a build system, and a
recipe that uses it passes it options. meson fails at setup on an unknown option, before a line is
compiled, and there is no universal spelling. Without this check a misspelt option costs an
hour-long round trip through the build to find.

The third is that **each KDE family is one release**. KDE Frameworks, Plasma and KDE Gear are each
released and tested as one set. A tree holding two releases of a family builds without a complaint
and then fails at run time in ways no recipe shows.

- A port belongs to a family by the directory its tarball comes from on `download.kde.org`
  (`stable/frameworks`, `stable/plasma`, `stable/release-service`), or by `group = plasma` or
  `group = gear` when its source is elsewhere. Every port on the `kf6` shelf is a Framework.
- A Plasma or Gear release is the first three version components and a Frameworks release the
  first two, so a respin belongs to the release it fixes.
- Plasma's side releases, such as `plasma-wayland-protocols`, belong to no family.
- The check proves itself on `testing/fixtures/releaseset` first: the set passes, and a copy with
  one port moved to another release fails.

The Qt 6 set is held the same way, by name:

- Every `qt6-*` module but `qt6-qtwebengine` is one version, Qt WebView included, because each
  builds against `qt6-qtbase`'s private headers.
- Qt WebEngine, which Qt numbers by its Chromium, is on the line the check's table names for the
  set's minor release (`6.140` is the line made for Qt 6.12).
- `python3-pyside6`, whose patch releases lag Qt's, is at the set's first two version components.
- That check proves itself on `testing/fixtures/qtset`, where each of these must be refused: a
  module moved alone, Qt WebView moved alone, Qt WebEngine on a line the table does not name, Qt
  WebEngine on another release's line, and PySide6 moved alone.

The fourth is the **toolkit guard**: KDOS's code links only the toolkit its area allows. A toolkit
is a library that draws windows and controls, such as Qt or GTK, and an
[area](../06-reference/glossary.md#area) is one of the directories under `src/` that divide KDOS's
own code. The rule differs by where the code lives:

- Applications may link any toolkit.
- Code under `src/desktop`, KDOS's Plasma code, may link Qt 6, KDE Frameworks 6 and the Plasma
  libraries built on them, and nothing else from the toolkit list: no GTK, no libadwaita, no
  WebKitGTK, no Qt 5, no wxWidgets, FLTK or Tk, no Xlib.
- Code under `src/system`, `src/daemons`, `src/art` and `src/devtools` links no toolkit at all.
  Neither does a set-id file, anything under `sbin`, or a program `rcS` starts, whatever its area.
  The reason is that root, early-boot and library code that pulls in a GUI stack makes the login
  depend on that stack.

The guard works on the built files:

- Every ELF file a port under `src/` installs is read for its `NEEDED` entries. ELF is the format
  of Linux programs and libraries, and a `NEEDED` entry names one library the file loads when it
  starts.
- Each library those entries name is read too, one level down, because a daemon linking a Plasma
  library links Qt through it.
- `libxcb` is not on the list and Xlib is refused only when named directly: Xwayland speaks XCB,
  and the Frameworks the desktop links reach Xlib themselves.
- The guard reads ELF headers itself, with Python and no `readelf`. It proves itself on
  `testing/fixtures/toolkit/cases`, built with `cc`, before it reads `build/fs`. Without a build
  tree only the proof runs.

The fifth is that every glyph the terminal tools draw is one that `ter-kdos32n`, the console font,
carries. A glyph is the drawn shape of one character.

- `libktui` draws `kdosbuild`, the installer's terminal wizard and the other terminal tools. It
  picks its UTF-8 glyph table whenever the terminal reports UTF-8, which the Linux console does.
- The console font holds 512 glyphs. An entry that font lacks renders on a text console as a
  blank: the cell is written, the flush succeeds, and a piece of the tool's own frame is missing.
- `▓`, the half blocks `▀ ▄` and the double tees `╠ ╣ ╦ ╩` all look reasonable in an editor and
  none of them is in the font.
- The check reads the shipped font itself, because a hand-kept list of what it carries is the
  thing that goes stale.

### Colour in KDOS's desktop code

This check keeps fixed colours out of KDOS's desktop code, so that its colours follow the colour
scheme in use.

The KDOS accents reach Plasma only as the `.colors` files generated from `libkcolor`'s palette.
Every Qt surface reads them back through a role, which is a named slot that the scheme fills in:
`Kirigami.Theme` in QML, `KColorScheme` in C++. A literal is a colour value written straight into
the code. One in `src/desktop` is a colour no accent, no light or dark switch and no Phosphor mode
can reach, and on one of the eight schemes it is unreadable.

Preflight reads each `.qml`, `.js`, `.cpp` and `.h` under `src/desktop`, and each `.qml` and `.js`
under `src/art`, with its comments removed. It looks for:

- a quoted `#rgb`, `#rrggbb` or `#aarrggbb`;
- a `Qt.rgba`, `hsla` or `hsva`, or a `QColor` built from numbers, a string or a
  `Qt::GlobalColor` other than `transparent`;
- a named colour assigned to a colour property.

Two things are let through:

- A test under `tests/` or `autotests/` is not read. Its colours are the known values it checks a
  role mapping against.
- The allow list names each literal that is no scheme's to give. It names the literal by its file
  and its exact text, with the reason beside it, so a second literal in the same file still fails.

The check proves itself on `testing/fixtures/colourlit` first.

### The desktop's defaults

KDOS sets defaults for KDE's programs, and these scripts check that each default does what it is
meant to do.

The defaults live in `/usr/share/kdos/xdg`, the last directory of `XDG_CONFIG_DIRS`.
`XDG_CONFIG_DIRS` is the list of system directories a program searches for its configuration, and
an earlier directory wins. Putting KDOS's defaults last means `/etc/xdg` stays the machine
owner's: a key set there outranks KDOS's, and an image update never collides with an edited `/etc`
file.

Several scripts hold those defaults to what they are meant to do. Three run in `make check`, with
the proof of a fourth. The rest run from preflight or on their own.

| Script | Checks | Run by |
|---|---|---|
| `testing/defaultscheck.py` | Every row of `testing/fixtures/defaultscheck/defaults.tsv`, one key each, reads back as the table says, through the cascade `/etc/xdg:/usr/share/kdos/xdg` with the earlier directory winning a key, and with `/usr/share/kdos/xdg-vm` or `/usr/share/kdos/xdg-live` in front for a `vm` or `live` row. Its own KConfig reader handles nested groups, comments, escapes, `[$e]` expansion and `[$i]` immutability, so it needs nothing but Python; `--kreadconfig CMD` reads every row with the real `kreadconfig6` instead, which proves the reader agrees with KConfig; `--root build/fs` reads a built tree; `--selftest` breaks each kind of row and requires each to fail. Defaults a port of KDOS's own installs are read from that port's source | `make defaultscheck`, `make check` |
| `testing/xdgcheck.sh` | No file under `fs/etc/xdg` but the ones that must be there (`kdeglobals` with only `[KDE] LookAndFeelPackage`, `konsolerc`, `fcitx5/config`, `fcitx5/conf/wayland.conf` with `Allow Overriding System XKB Settings=False`, `mimeapps.list`, `autostart/`, `menus/`); no file shipped under both `fs/etc/xdg` and `fs/usr/share/kdos/xdg` but `kdeglobals`; a login shell's `XDG_CONFIG_DIRS` is `<config home>/kdedefaults:/etc/xdg:/usr/share/kdos/xdg`, from an empty environment, from one that already holds `/etc/xdg`, under the shell's own `XDG_CONFIG_HOME` and with the profile read twice; `kdos_session_xdg_dirs` takes that `kdedefaults` entry out again, leaving the session's list for `startplasma` to put it in front of once; with `--root`, none of the files the installer writes per machine (`kxkbrc`, `kdosrc`, `kwinrc`) is in the image's `etc/xdg` | `make xdgcheck`, `make check` |
| `testing/chordcheck.py` | No chord KDOS ships is bound twice. It builds the session's bindings from KDE's compiled-in defaults (a table measured from the Plasma and Frameworks sources), the `X-KDE-Shortcuts` of desktop entries, the `registerShortcut()` calls of KWin scripts and the `ShortcutHandler` blocks of KWin's QML effects and scripts, the shipped `kglobalshortcutsrc` along the cascade, and fcitx5's compiled-in hotkeys and the shipped `fcitx5/config`. A chord with two owners fails when one of them is a KDOS file; one between two upstream defaults is reported. `--live` reads what `kglobalaccel` holds in a running session instead | Preflight |
| `testing/mimecheck.py` | Every desktop id that `/usr/share/kdos/xdg/kde-mimeapps.list` or `/etc/xdg/mimeapps.list` names as a default or an added association is installed (a removed association may name an application that is not, since it takes effect once that application is installed), and the run fails with no `kde-mimeapps.list` at all: with `--root`, in the image; otherwise traced to `fs/`, to a port of ours, to a `build.sh` that writes it, or to the fetched tarball of the port it names (an id whose tarball is not fetched is reported as unverified, and fails only under `--strict`). Each list, `/etc/xdg/mimeapps.list` among them, must hold only the specification's three groups, a MIME type or scheme as every key, once per group, and a desktop-named list such as `kde-mimeapps.list` no `[Added Associations]` or `[Removed Associations]`, which KService and GLib do not read there | Preflight |
| `testing/monofont.py` | The KDOS monospace face, JetBrains Mono, is first for `monospace` in the shipped `45-kdos-mono.conf`, and with the fallbacks that file names covers box drawing, block elements, braille, Latin Extended-A and -B, Greek and Cyrillic; its cell, measured on `M`, is the advance of every covered glyph; its zero is marked and its `1`, `l` and `I` differ. It records the cell and line height at 10 pt and scales 1, 1.25 and 2. Needs fontTools; `--selftest` builds a face that fails each gate | The self-test's last block (`--selftest`); by hand with `--root build/fs` |
| `testing/aboutcheck.sh` | Every program the About page runs prints exactly two non-empty lines, a label and a value, in under 100 ms, in the session's language and under `LANGUAGE=en_US:C`, on a machine with one root and no A/B boot state and with `/var` read-only. kinfocenter runs each on its GUI thread and stops System Settings with the page when one prints fewer than two lines | Preflight runs each script with an empty environment; `make aboutcheck` and `make check` run its `--selftest`; the full run is on a booted machine or with `--root` in a chroot |
| `testing/lnfcheck.py` | The KDOS global themes hold only the `[file][group] key` entries Plasma's look-and-feel manager reads, every font a theme applies is declared where the manager decides a theme has fonts, every theme has its splash, layout and previews, and every launcher a desk pins is a box the login warms | `make lnfcheck`, `make check`, with its `--self-test`; by hand, `--tree build/fs` reads the installed packages |

## selftest.sh

The self-test is the regression suite for `src/libs/` and every C program built on it. A
regression suite is a set of tests you run after a change, to find out whether something that
worked has stopped working. This one runs on the host, meaning your own machine and not the system
being built. Run it after changing a library, a daemon or a C program of KDOS's own.

```sh
testing/selftest.sh
```

It compiles everything with the host compiler into a temporary directory, with
`-Wall -Wextra -Werror`. Those three flags turn on the compiler's warnings and make each warning
an error, so code that warns does not pass. It then runs each block in turn, printing a `==>`
heading per block.

It needs no container and no network. On a bare development machine it takes a few minutes and
skips, by name, the blocks it lacks libraries or tools for (see
[What it does not cover](#what-it-does-not-cover)).

The blocks fall into nine groups, in roughly this order. Each group is listed here with what it
tests.

1. **The libraries.** The shared assertion program, `src/libs/selftest.c`, is linked from the nine
   libraries and `kdos-portup`'s extractor, and run. The nine are `libkbase`, `libkcolor`,
   `libkpkg`, `libkbuild`, `libktui`, `libkproc`, `libkxdg`, `libksig` with its vendored
   monocypher, and `libkpack`.

2. **The consumers.** A consumer is a program that uses the libraries. `kinstall`, `kdos-appbox`,
   `kdos-theme`, `kdos-tools`, `kdos-kpkg`, the daemons, `kdosbuild`, `kdos-portup`, `kdos-packd`
   and `kdos-pack` are compiled against the libraries to prove the headers still agree with their
   callers. Several run their own `--selftest` against fixtures.

   `kinstall`'s plan resolves over the shipped catalogue, and its answer file reads back what
   `--save` writes. On a pseudo-terminal of 60x17, under the wizard's 62x18, Ctrl+Q and Ctrl+C
   each end it from the screen-too-small notice.

   `kdos-theme`'s identity kit is held to its floors:

   - one KDE colour scheme per accent and the grey `KDOSBox` scheme;
   - every scheme above its contrast floors (the view's text over a translucent selection and the
     quiet Window shades among them), with `paper`'s accent as its selection and a dark accent's
     selection carrying the text;
   - the check proved to refuse a dark selection, a bright one, a vivid Window ground and a bright
     selection hover;
   - one editor theme per accent carrying its scheme's view and selection backgrounds;
   - the login screen's merged `kdeglobals` byte-stable, keeping the keys it does not own and
     carrying the scheme's contrast;
   - every Konsole profile naming its scheme with ligatures off;
   - every Konsole scheme carrying its 24 colours and every qt5ct palette its 21 roles per group;
   - every wallpaper package carrying a dark and a light picture at the sizes asked for.

3. **Boxes and packs.** Box profiles, and the pack store, its solve, its grafts and its signature
   checks. A [box](../06-reference/glossary.md#box) and a
   [pack](../06-reference/glossary.md#pack) are defined in the glossary.

4. **Packaging and the build.**

   - The version checker against a recorded corpus, offline. Its consumer counts (`--revdeps`)
     are checked against the corpus's package database. Its `--revert` is checked against a
     scratch git repository with a `v0.2` tag: a directory restored byte for byte, the hold
     written and rewritten in place, a port the tag lacks and an untracked file refused.
   - The ports tree resolving through `kpkgdepends`.
   - `kpkg` refusing a recipe whose `depends` outgrow its limit.
   - The desktop entries of four game ports (`nethack`, `frotz`, `bsd-games` and `moon-buggy`),
     read from their build scripts, checked for their category, terminal flag and command.
   - A package built twice being byte-identical.
   - The package lint refusing a synthetic port for each rule (an unreadable file, a program with
     no `x` bit, a world-writable file, a `.orig`, a `usr/lib64` or `usr/etc` path, an `etc/X11`
     or `usr/lib/systemd` path, an empty `.pc` `Version`, a build-directory `RPATH`, an executable
     stack). It must also roll one that holds a path from each allowlist, with the Python bytecode
     compiled into the package and `direct_url.json` left out.
   - `kpkg` copying licences and pruning manuals and translations, and compressing cheaply only a
     package it deletes after installing.
   - The shared indexes, file ownership, and `kpkg check` finding missing, changed and unowned
     files while passing an edited `/etc`.
   - The run-time needs `kpkgadd` records (a soname of an ELF linked in the test, a `#!` script, a
     `.qml` file's imports, a package `__init__.py`'s imports and a `runtime =` line),
     `kpkg needs --resolve` naming each provider, and `imageset.py --verify` failing a base
     without the QML module's provider, in the tree and in a stage trimmed from it.
   - Skip-if-installed, the package store, `kpkg install --build-only` and `--commit`, the binary
     host's signed index and `kdos update` offering only what it covers.
   - `kdos update install`'s routes (`--source` planning a build here and building a dependency
     the binhost lacks, an unknown `--build-deps` and `--source` or a relative path with `--root`
     refused as usage).
   - A group listed with its size and installed by id.
   - `kdos update install` with `--pending` taking what the installer recorded.
   - A package of origin `source` counted in `builds` and planned as a build.
   - A world package the binhost does not hold refusing the image lane unless it is built here,
     judged under the index's own `B:` and not the running root's `chroot.env`. A world package
     is one in the machine's world set, the list of packages somebody installed on purpose, which
     an update installs into a slot that lacks them (see
     [Packaging](../03-architecture/packaging.md#what-a-removal-does-to-the-world-set)).
   - A world package with no port named as left out and listed as `dropped`.
   - `kpkg fetch` taking a source from a local archive and telling an offline network from a
     missing file, and delta packages.

5. **The system programs.**

   - Thumbnails landing in the shared cache.
   - A terminal view noticing its host terminal hang up.
   - Timers and reminders.
   - Service supervision: a crash-looping service shown as `[FAIL]`, a running one supervised
     once, `stop` waiting out its grace period, a daemon never orphaned and sent one `SIGTERM`,
     `--restart-with`, `service list`.
   - Each user's service table, and the backend through which `turnstile` starts the user
     services at the first login and stops them backwards.
   - Per-user timers; `kdos app tui`; `kdos-share`; the `-march` keep decision; `kdos rebuild`'s
     refusals; `kdos doctor`'s microcode check.
   - The A/B slots (the two root filesystems on an installed disk; see
     [root slot](../06-reference/glossary.md#root-slot)):
     - a bad update rolling itself back;
     - each slot booting its own kernel;
     - a UEFI candidate getting one boot through `BootNext`;
     - a slot named by its version;
     - `kdos update --arm` arming only a filled slot;
     - a slot image signed, rebuilt from its delta and refused when tampered with;
     - its bundle cut off and continued with a Range request (or read whole past what was given
       when the server serves no range) and given up as stalled after three tries that bring
       nothing;
     - the slot image's signed manifest recorded on the ISO by `script/lib/imagerecord.sh` and
       refused there for another version, another tree or an edited manifest;
     - a slot armed with the machine's own configuration, and given no account the machine
       removed that its account lists name;
     - a newer slot image offered and written into the inactive slot.
   - `kdos-sysupdated` answering Discover over fixture slots.
   - The initramfs's encrypted-root unlock.
   - The shipped console palette matching the default scheme.
   - The boot splash's two motions, and its hold on the last frame ending when the compositor
     takes the display.

6. **The orchestrator.**

   - `kdosbuild --selftest` laying out the build screen and its HUD at every size, retrying a
     failed phase over a three-phase tree, its jobserver and `timings.json`.
   - `kdosbuild` running a synthetic build end to end, writing its snapshots as a full archive and
     layers that each restore exactly, running no step for a port installed and current, and
     building a phase by level under `--port-jobs`.

7. **The installer and the daemons.**

   - `kinstall --dry-run` saying what it would do.
   - `kinstall-core`'s JSON event stream, the answers every front end shares and the ones it
     refuses: a user name the system holds (read from a live root of the image's own `passwd`,
     `group` and `ports/accounts`, `$KDOS_LIVE_ROOT`, never the host's), a value over its byte
     limit, and an encrypted root with a swap partition beside it.
   - Every page of the terminal wizard drawn at 80x33 with every `mkfs` present, as on the medium,
     through stand-ins first on `PATH`: each filesystem row one line, and nothing off the body.
   - The native groups `kinstall-core` reads from `ports/groups`: none chosen by default, ticked
     by `groups =`, an unknown id ignored, named in the plan.
   - The files `kinstall-core` writes for a Plasma machine (SDDM's autologin, starting locked
     where asked, the global theme, the desk, Orca on for the login screen and the account when
     the live session had it on) and its A/B layout, with its 11 GiB slot floor.
   - The install beside another system, planned, written, undone and retried on GPT disk images, with
     every sector of the image compared before and after, and refused on each kind of disk it must
     refuse (`testing/fixtures/kinstall/beside.py`).
   - What a repair believes of a disk's boot state and menu, which slot it takes and which
     partition the loader goes back to (`testing/fixtures/kinstall/repair.sh`).
   - The shipped polkit rules answering as the security model says.
   - `kdos-powerd` letting the wheel group change the firewall, the accent and the splash and
     asking polkit for anyone else.
   - `kdos-settingsd` keeping `hostname1`, `timedate1`, `locale1` and encrypted DNS in the files
     KDOS reads.
   - `kdos-energyd` attributing energy to applications.
   - The ports helper and the ports builder refusing bad usage, unsafe names and an unprivileged
     caller, the builder taking `--build-deps` only before the name.
   - `kdos-mdnsd` answering `.local` names from Avahi and refusing malformed packets.
   - `kdos-oomd` choosing the victim the desktop can afford to lose and never the Plasma session.

8. **Boxes in the session.**

   - `kdos clone`.
   - `genlaunchers` turning an image's entries into host commands and naming each launcher with
     the app id KWin gives its windows.
   - A launch handing the box only its own sockets, or refusing.
   - A throwaway box.
   - `kdos-appbox open`.

9. **The `kdos` command in a Plasma session.** These run against stand-ins from
   `testing/fixtures/kdos-command`: a fake `kwriteconfig6`, a fake Plasma session bus, a fake
   compositor offering only the window list, a fake mpd and a fake `pw-dump`.

   - `kdos cve`.
   - `kdos hey` and `kdos appid` reading KWin's window list.
   - `kdos theme --audit`, and `kdos theme` in a session moving only what is KDOS's, with Phosphor
     mode putting every key back.
   - The session verbs reaching Plasma's switches.
   - `kdos backup run`; `kdos-sfx`; `kdos privacy`; `kdos places`; the checklist, persistence and
     speech verbs; `kdos help --keys`.
   - The MPRIS bridge for mpd.
   - The KDOS shortcut layer reaching a person once.
   - The firewall prompt.
   - The KRunner plugin's answers.
   - `kdos firmware sync` naming the firmware ports the hardware asks for.
   - `kdos hardware` calling a device working only on a measured state (`testing/hwcheck.py`).
   - `kdos webapp` quoting what a page says, and choosing whose icon a site that sends on gets.
   - `kdos-notice` saying each change once and confirming only a session that stays up.
   - The About page's rows.
   - The key card placing every shortcut KDOS ships.
   - The monospace gates.

The suite keeps its own state directory. It sets `XDG_STATE_HOME`, the variable that tells a
program where to keep its state files, to a directory inside its temporary output. Nothing it
runs then reads back what a previous run, or the developer's own session, left behind, and nothing
it runs can damage that session's state.

Its assertions are the libraries' invariants, the properties that must always hold. Each states a
property that was measured, and the suite notices when it stops being true. One is
counter-intuitive: the two colour-mixing functions are asserted to *disagree*, because each
generated file was written against exactly one of them.

A test whose only subject is code nothing ships is not coverage. It reports green while the
behaviour a person sees goes untested. When the last shipped caller of something goes, its
assertions go with it.

### TMPDIR

`TMPDIR` is the environment variable that names the directory for temporary files. The suite
makes its temporary directory with `mktemp -d`, under `$TMPDIR`. This section matters when your
`TMPDIR` is long or unusual, because several programs under test hold a path in a buffer of fixed
size.

- **`kdos-pack`.** A `TMPDIR` of 172 characters was measured to pass. One of 214 fails at
  `kdos verify`, whose fixture key path then exceeds the 256 bytes `kdos-pack` holds a path in
  (`KPK_PATH`).
- **Sockets.** A Unix socket's path is at most 108 bytes. Every block that binds a socket or makes
  a box's runtime directory therefore keeps its tree under `$SOCKD`, a second directory the suite
  makes under `/tmp` and removes on exit. If you add a block that binds a socket, put it there
  too.
- **Packs.** The packs block keeps its store and medium under `$SOCKD` as well, because
  `kdos-packd --fixture` prints a pack's overlay line from a 512-byte buffer and a longer store
  path cuts it before the base layer is named.
- **The installer.** The installer holds a disk path of at most 63 bytes, so its harness is handed
  image names relative to the suite's directory.
- **The initramfs scan fixture.** It widens the init's 80-column `RESCUE_TRIED` cut by its own
  directory's length, then checks the width once that directory is stripped.
- **Symbolic links.** A `TMPDIR` that is a symbolic link fails the thumbnail block, because the
  thumbnail's URI is made from the resolved path.

### Run it sanitized when you touch a parser

A parser is code that reads structured input, such as an archive header or a configuration file.
After changing one, run the suite a second time under the sanitizers, which catch mistakes a plain
run misses:

```sh
CC="cc -fsanitize=address,undefined -g" testing/selftest.sh
```

The command sets `CC`, the compiler the suite uses, to `cc` with two sanitizers switched on. A
sanitizer is a compiler feature that adds checks to the compiled program. The program then prints
a report when it does something invalid while it runs. The two are AddressSanitizer, for
memory errors, and UndefinedBehaviorSanitizer, for operations the C language leaves undefined.

The suite must stay clean under both sanitizers. They catch what a plain run takes for a pass, for
example:

- a size field in an archive header overflowing a signed type and becoming an enormous unsigned
  length;
- a copy called with a null source;
- a read past the end of a buffer that was last resized smaller than the loop assumes.

A variadic `printf`-style wrapper guards its own format string, in `libkbase` and in the two
programs that have one of their own (`kdos-kpkg` and `kdos-packd`). A null format is undefined in
`vfprintf` anyway, and the sanitizer build's whole-program analysis cannot prove one non-null.
Without the guard `-Wformat-overflow` refuses to build the suite and the sanitized run cannot be
done at all.

Leak checking is off by default (`ASAN_OPTIONS=detect_leaks=0`) and on for the library assertions.
Every program under test owns its parsed state until it exits. A leak checker reports that as a
leak and turns it into a non-zero exit. The library suite is the one binary whose subject is code
called repeatedly inside a long-lived process.

### What it does not cover

Several blocks need libraries or tools a bare development machine does not have, and are skipped by
name when they are missing:

- the daemons' bus faces, the session verbs, the MPRIS bridge, the KRunner plugin, the notices and
  `kdos-sysupdated` need an sd-bus library (basu or libsystemd), `dbus-daemon`, `dbus-run-session`
  and, for some, `busctl`, `dbus-send`, `dbus-monitor` or Python's `dbus` module;
- `kdos-boxsock` needs `wayland-client` and the `security-context-v1` protocol data;
- `kdos-theme` needs the `libpng` headers;
- the polkit block needs `duk` or `node`;
- the MIME blocks need `shared-mime-info`;
- the microcode block needs `cpio`;
- the slot-image blocks need `curl`, `zstd` and `xz`;
- the monospace gates need fontTools;
- a slot arm needs root, and the firewall client check a user namespace;
- the slot-damage apply (`a slot that failed its check is written again by the next apply`) needs
  root that may mount `/proc`, or a user namespace with its own mounts. Root without
  `CAP_SYS_ADMIN`, as in an unprivileged container, is probed with a `/proc` mount and skips the
  block rather than failing it.

A bare host still reaches every section and exits clean. What it loses is inside them, and each
block it cannot build says so.
[The machine where nothing is skipped](#the-machine-where-nothing-is-skipped) is the development
image that runs nearly all of them.

Every conditional block keeps one rule: a missing tool or library is a skip with a name, decided
before the block starts, so its absence cannot take the rest of the suite with it.

The terminal tools built on `libktui` compile here with format-truncation warnings disabled and
nothing else relaxed. Those programs truncate on purpose: every label goes into a fixed number of
cells, so a cut label is the intended behaviour. Where truncating *is* a defect, such as a socket
path or a device node, the code holds it with an explicit bound rather than relying on a warning
that cannot tell the two apart.

The Qt code is not here at all. It is `plasmatest.sh`'s.

### Reading pkgstore-check.log

This log tells you which ports do not rebuild to the same bytes. The
[package store](../03-architecture/packaging.md#check-mode) keeps built packages so that a later
build can reuse them. A build with `KDOS_PKG_STORE=check` builds every port the store would have
reused, and appends one stanza to `build/logs/pkgstore-check.log` for each whose package differs
from the stored one:

```text
<port> <key12> stored=<sha256> built=<sha256>
  - <mode>  <sha256 or link target>  <path>     the stored package's member
  + <mode>  <sha256 or link target>  <path>     the rebuilt one
```

Up to ten differing members follow each line, in the fingerprint `kpkg verify` uses. A member is
one entry in the package, a file or a link. Read the log like this:

- A member that differs on every rebuild, such as an embedded date or a random seed, is a
  reproducibility defect in the port. Confirm it with `kpkg verify --repro <port>`. Three ports
  have one, each in [Known gaps](../06-reference/known-gaps.md#building):
  - `linux` logs its modules;
  - `libcamera` logs its library and its IPA modules' `.so.sign` files;
  - `python3` logs its `libpython3.14.so.1.0`, `libpython3.14.a`, `python.o` and `lib-dynload`
    modules. The ports above `python3` then build under new keys, with nothing to compare.
- A port that differs only after a change elsewhere read an input the key does not cover, usually
  an undeclared dependency. The port's own log names each undeclared library link as
  `<port> links <owner> without declaring it`.
- An empty or absent log means every hit rebuilt to the same bytes.

### The cached host helpers

The scripts under `ports/` compile helpers on first use and cache them: `ports/.kpkgbin` (the
recipe reader), and `ports/.portup` and `ports/.portup-tools` (the version checker). You need to
know about them when you switch between running the suite in a container and running it on your
host.

The C library is the basic library every C program is linked against, and the container's may not
be your host's. A binary built against one C library cannot run under the other. A host run
straight after a container run therefore has to delete the cached helpers first.

The failure does not say so. The recipe reader fails, the version checker cannot render a
candidate, and the suite reports that it reproduced no outcome, which reads as a regression in the
version checker.

A container run as root also leaves those files owned by root, so deleting them as yourself fails
and the stale binary survives. Delete them from a container rather than with `sudo`.

## plasmatest.sh

`testing/plasmatest.sh` is the Qt half of the regression net, the set of checks that tell you when
a change breaks something that worked. Run it when you change a System Settings page, a widget, a
KWin plugin, the Discover backend, the installer or any other Qt code of KDOS's own.

`selftest.sh` covers KDOS's C code and runs on a bare host. This suite covers the Qt code, which
no bare host can build. It needs Qt 6, KDE Frameworks 6 and Plasma's development files installed,
and the place that has them is the development image, described under
[The machine where nothing is skipped](#the-machine-where-nothing-is-skipped). Anywhere else it
refuses to run and names what is missing. It does not skip, because a skipped run would read as a
pass.

```sh
testing/devdeps-image.sh plasmatest                    # every port, in the development image
testing/devdeps-image.sh plasmatest kcm-kdos-boxes     # one port and the ports it is generated by
make plasmatest PLASMATEST_ARGS=--selftest             # inside the image: the pipeline on its fixtures
```

The suite builds the desktop's [ports](../06-reference/glossary.md#port):

- every `src/` port that is Qt code, which means its `CMakeLists.txt` finds ECM (KDE's Extra
  CMake Modules), Qt 6 or a Framework;
- every `src/` port that ships Plasma packages, which means its source holds QML, a
  `metadata.json` or an SDDM theme's `metadata.desktop`;
- every `src/art` and `src/desktop` port those depend on. That is where the generators of a
  look-and-feel, a colour scheme or a wallpaper live.

A daemon or a system tool that those ports need only at run time is left to `selftest.sh`.

The suite runs four stages, and each one is reported as a failure of its own.

1. **Build and QtTest.** QtTest is Qt's framework for unit tests. Each port is built by its own
   `build.sh`, with one change: its CMake configure gets `-D BUILD_TESTING=ON`. Its tests then
   run under `ctest --output-on-failure`, CMake's test runner, set up like this:

   - The tests run headless (`QT_QPA_PLATFORM=offscreen`), with a fresh home and runtime
     directory.
   - Each test gets a session bus of its own. Tests that serve fakes of the same D-Bus name can
     then run side by side.
   - Each port sees the ports built before it on `CMAKE_PREFIX_PATH` and `PATH`.
   - Each port also sees what the earlier ports installed under `/usr/share/kdos` at that path,
     as the build gives it. Where the system has no `/usr/share/kdos`, the run links it to the
     merged `usr/share/kdos` of every port built so far and removes the link when it ends. Where
     it has one, as the development image does from `fs/`, each built file is copied in only
     where its path is free, never over the system's own, and removed when the run ends. This
     is how the SDDM theme draws its preview from `kdos-plasma-look`'s greeter sets.

   The tests live beside each port in `src/desktop/<port>/tests/`. They cover the Discover
   backend parsing `kpkg`, pack and box output, the System Settings pages' models against fake
   `kdos` helpers, the KRunner plugin's matches and the notices' decisions. `kdos-discover`'s
   `sysupdatepagetest` drives the installed Discover's own sysupdate1 backend, the `discover`
   port's patches in it, through Update All against a fake `kdos-sysupdated`: a failed update
   stays listed, and one that ends well, first or after failed ones, offers the restart.
2. **Plugins.** Every plugin a port installs under `lib/qt6/plugins` is loaded with
   `QPluginLoader`. Plasma drops a broken plugin without a word, so this stage is where you find
   out about a missing symbol, a library the image lacks or metadata with no `KPlugin.Name`.
3. **Packages.** Every Plasma package a port installs is installed with `kpackagetool6` into a
   scratch package root under its package structure. That covers each look-and-feel, desk, Plasma
   style, plasmoid, KWin script and effect. An SDDM theme is checked for the `metadata.desktop`
   and main script `sddm-greeter` loads, and is copied into a scratch themes directory the way
   the Login Screen page installs one.
4. **qmllint.** `qmllint` is Qt's checker for QML files. Every QML file a port installs or
   compiles into its plugin is linted against three sets of QML modules: the installed ones, the
   ones the ports just built, and the modules in their build trees. Everything qmllint finds
   fails the stage, with these exceptions and special cases:

   - **An applet's own module.** An applet's `plasma.applet.<id>` is compiled into its plugin
     with no `qmldir` installed, and it is where the C++ applet class it registers
     (`QML_ELEMENT`) is read from. The applet's QML therefore reads that class's members through
     `Plasmoid as <Alias>.<Class>` rather than through `Plasmoid`, which qmllint knows only as
     `Plasma::Applet`.
   - **Names known only at run time.** A context property (a KCM's `kcm`, the greeter's `sddm`)
     and a type a C++ plugin registers at run time cannot be resolved by reading the file. So
     unqualified access, unresolved types and unused imports are reported without failing.
   - **Modules a host program registers in C++ with no `qmldir`.** These are Discover's
     `org.kde.discover`, plasma-welcome's private module, the installer's, and KWin's
     `org.kde.kwin`, which `kwin_wayland` registers for its scripts and effects. Each is let
     through by name and through its alias. A file therefore imports it under an alias
     (`import org.kde.kwin as KWinComponents`, as KWin's own effects do) and names each of its
     types through it.
   - **Upstream's files.** A file copied from an upstream package is upstream's, and so is a line
     of a file made from one that the upstream file has word for word.

   The desk layout scripts are checked by `node`.

Three options narrow or change a run:

- Naming ports runs stages 1 to 3 for those and the ports they are generated by, and stage 4 for
  their QML.
- `--keep` leaves the scratch tree and prints where it is.
- `--selftest` runs the whole pipeline on `testing/fixtures/plasmatest`, where every stage must
  pass its good case and fail its bad one. The cases are a Qt port whose test passes and whose
  plugin loads, the same port with a failing `QCOMPARE` and a plugin naming a symbol nothing
  defines, a configure that fails, a clean and a broken QML file, and a plasmoid whose metadata
  has no id.

One thing this suite cannot show is a KWin effect working. A KWin effect's QML needs KWin to run,
and KWin's virtual backend needs a render device a container does not have. The effects are
therefore linted and installed here, and seen working only on the rig.

## Fixtures

A **fixture** is recorded system state, or a stand-in for a peer, that a program can be pointed at
instead of the live machine. A peer is the program at the other end of a conversation. Fixtures
are what make a monitor, an attribution engine, a kill-selection policy or a D-Bus service
testable at all, because each of those reads the machine it runs on or talks to another program.
(D-Bus is the message bus that desktop programs and system services use to call each other, and
a bus name is the address a service takes on it.)

A program is pointed at a fixture in one of three ways:

- the process and system filesystems sit behind a movable root;
- a variable moves one directory walk;
- a fake takes the real peer's bus name on a private bus.

There are 35 fixture directories under `testing/fixtures/`. The table says what each one records
and what that makes testable.

| Fixture | Records | Makes testable |
|---|---|---|
| `res` | A process and system tree, and a second one (`next/`) taken later | `libkproc`'s readings, deterministically, including the rates that need two samples |
| `energy` | Four recorded power and process trees | The nesting rule, the counter wrap, the roll-up onto one application, and the short-lived residue |
| `oomd` | Trees arranged so only the memory budget produces the right answer, a Plasma session's processes, and a stand-in for logind's session lookup | That the budget check matters, that a stall with 80% of memory available kills nothing while the same tree at 7.5% does, and that the session's processes (`kwin_wayland`, `plasmashell`, `ksmserver`, `kded6`, `sddm` and the rest) are never chosen |
| `box` | Four box profiles | What a profile says it enforced and what it could not |
| `pack` | The metadata of six packs, not the packs | What `kdos-packd` would mount and what it refuses: which stack, which cannot, which is signed |
| `catalogue` | A small catalogue with every row type | The catalogue parser, in `kdos-appbox` and in the Discover backend's tests |
| `catcheck` | A catalogue whose `app.<fault>` rows each plant one fault, over a small Debian archive (`trixie` and `trixie-backports`, amd64 and i386, with Contents indexes) | That `catcheck.py` reports each fault, by row and check, and no clean row |
| `clone` | Three hand-built image headers | The two-record length rule |
| `cve` | Six ports and an eleven-row database | A version behind two fixes, one that only looks behind because of a packaging revision, a name mapping, a package the database has never heard of, and two ports on an older release branch |
| `portup` | Recorded upstream responses; under `ports/`, the recipes seven ports were recorded at; under `root/`, a four-package database with run-time needs records, one package unmeasured | Every discovery adapter and filter in `kdos-portup --selftest`, offline and unaffected by bumps to the live recipes, and the `--revdeps` consumer counts |
| `recent` | A recently-used list | The recent-files reader |
| `polkit` | A rule harness, a stub of polkit's JavaScript environment and the upstream defaults, run under `duk` | What the shipped polkit rules grant an active local session, an inactive one and a wheel member, and what they must not |
| `settingsd` | A configuration tree, a keyboard layout list and a stub of polkit and NetworkManager | `kdos-settingsd`'s four services against the files KDOS keeps, on a private bus |
| `sysupdated` | Fixture slots, a client and a polkit stub, a diff of its interface against Discover's, and `clockstep.c`, a preload that steps the daemon's wall clock back | `kdos-sysupdated` answering Discover's `sysupdate1` calls, member for member, and confirming a trial across a clock step |
| `kinstall` | A stand-in install target and `harness.c` | The files `kinstall-core` writes for a Plasma machine |
| `kdos-command` | A fake `kwriteconfig6`, a fake Plasma session bus with `timedate1`, `hostname1` and `locale1`, a fake compositor offering only the window list, a fake mpd, a fake `pw-dump` and a backup configuration | The `kdos` command's session verbs, without a session |
| `view` | `viewcheck.c` | `libktui`'s four list views |
| `firmware` | A machine: devices under `/sys/bus` by modalias, a `modules.alias`, a `modinfo` stand-in, a kernel log and a root with the firmware map and two vendor ports installed | That `kdos firmware sync` names the vendor port each missing firmware file belongs to, once, and names nothing for a file already there |
| `mdnsd` | `drive.py`, which sends good and broken DNS packets and a stand-in for Avahi that answers most names, never answers one, answers another for IPv4 only and hangs up on a third | That `kdos-mdnsd` answers `.local` names, refuses malformed packets, and does not hold one question up behind another |
| `splash-hold` | `shim.c`, a preloaded stand-in for `/dev` that also runs the clock twenty times faster | That the boot splash's hold on the last frame ends when the compositor takes the display, and logs what ended it |
| `plasmatest` | Qt ports, QML files and Plasma packages that pass and fail on purpose | `plasmatest.sh --selftest` |
| `releaseset`, `gearmeta` | Recipe trees holding each KDE family at one release, and every Gear application in one meta | That preflight's release-set and Gear-meta checks fail a split release, an application no meta names and one two metas name |
| `qtset` | A recipe tree holding the Qt 6 modules at one version, Qt WebEngine and Qt WebView at another, and PySide6 at the modules' minor version | That preflight's Qt set check fails a module, Qt WebEngine, Qt WebView or PySide6 moved alone |
| `toolkit` | ELF cases built at run time | That the toolkit guard refuses what each area may not link |
| `colourlit` | A QML and a C++ file with literals marked | That the colour check reports every literal and only those |
| `chordcheck` | Shortcut sets that collide (Meta+Space bound to KRunner while fcitx5 keeps it, Meta+Q rebound while plasmashell keeps it, a forward switch moved onto its own backward one, a QML effect taking a chord) and a recorded `kglobalaccel` session | That `chordcheck.py` fails each, from files and live, and passes a clean set |
| `mimecheck` | Lists that are good, dangling and malformed, a desktop-named list carrying a removed association, a fixture tree, and a tree with `/etc/xdg/mimeapps.list` and no `kde-mimeapps.list` | That `mimecheck.py` fails an id nothing installs, a list that does not parse, a removal in a list nothing reads it from, and a tree that ships no `kde-mimeapps.list` |
| `defaultscheck` | `defaults.tsv`, one row per default | What `defaultscheck.py` checks |
| `accounts` | The published 0.2 image's `/etc/passwd` and `/etc/group`; a 0.3 build's, numbered by the order it installed the ports, with the owners other than root its image manifest holds; and the two files 0.2's carry made from them on a machine updated through Discover | That preflight's account checks fail the build's numbers and pass the table's, that the committed 0.2 account list is the 0.2 image's names, and that the slot image's account files leave 0.2's live account out |
| `kpackage`, `kwinrules`, `layoutjs`, `sddm`, `aboutdistro`, `units` | Good and bad cases for preflight's metadata, window-rule, desk-layout, greeter, About-page and unit checks | That each of those checks can fail |

To know that a fixture tests something, disable the check it guards and watch it fail. The
fixtures added for a preflight check are run by the check itself first, and a check that cannot
fail its bad case fails the run.

The fakes on a private bus are separate processes on purpose. A protocol is a conversation
between two peers. A mock compiled into either side lets through the mistakes that only a real
peer exposes.

## The machine where nothing is skipped

The *development image*, `kdos-devdeps`, is the one place where both suites run whole. Use it
when you want a self-test with nothing skipped for a missing tool or library, and for every run of
the Qt suite. `selftest.sh` runs everywhere and skips what it cannot build, saying so each time.
`plasmatest.sh` runs nowhere else.

`devdeps-image.sh` runs the container unprivileged, as its root without `CAP_SYS_ADMIN`. The
blocks that need a mount skip there with their reason, the slot-damage apply among them, and so
do the refusals only an ordinary user meets. The same image run privileged reaches the mount
blocks too:
`docker run --rm --privileged --pull=never -v "$PWD":/kdos -w /kdos kdos-devdeps:latest bash testing/selftest.sh`.

The image is a container image: a packaged file system that a container engine such as Docker or
Podman runs a command in, apart from the rest of your machine. It is the KDOS SDK, the image
`make build` runs the build in, with this tree's development packages installed over it. The SDK
alone is not enough, because it carries the packaging toolchain but none of the libraries the two
suites probe for.

One script builds the image and runs a command in it:

```sh
testing/devdeps-image.sh                       # builds kdos-devdeps, then runs selftest.sh in it
testing/devdeps-image.sh plasmatest [ports]    # the Qt suite in it
testing/devdeps-image.sh -- <command…>         # anything else, with the checkout at /kdos
```

**The packages are this tree's builds, from a binhost.** A
[binhost](../06-reference/glossary.md#binhost) is a directory of packages a build has already
made. The image is filled from one in these steps:

1. `testing/devdeps` names the ports, in the syntax of `ports/base`. The image takes them and
   their closure over `depends =`, which is every port they depend on, directly or through
   another port (`script/lib/imageset.py --seeds testing/devdeps --closure`).
2. For each port, `devdeps-image.sh` takes the file whose stanza in a binhost's `PACKAGES` carries
   the tree's [recipe hash](../06-reference/glossary.md#recipe-hash) as its `E:`, checks it
   against the stanza's `C:`, and stages it with its recipe in `build/devdeps`.
3. `testing/Dockerfile.devdeps` starts from the SDK and installs them with `kpkgadd`, in
   dependency order, upgrading what the SDK holds at another build.

Four rules decide where the pieces come from:

- **The binhosts** are `KDOS_DEVDEPS_BINHOST`, directories separated by spaces and searched in
  order. The default is `build/binhost`, which `make build` writes with `KDOS_MAKE_BINHOST=1`.
- **A port no binhost holds at its recipe's hash** stops the run, naming each one. Build it with
  a narrow build (`--rebuild <port>`). It is never taken from another recipe.
- **The SDK** is `KDOS_SDK`, or the image `ports/sdk.idx` pins, pulled when the engine lacks it.
- **The image's tag** is `KDOS_DEVDEPS_IMAGE`, `kdos-devdeps:latest` by default. Two checkouts
  building at once each name their own, or one runs its suite in the other's image.

So Qt, KDE Frameworks, Plasma, Discover and plasma-welcome in the image are the releases, flags
and patches the tree ships. Three things follow that an image of another distribution could not
give:

- `kdos-discover`, whose plugin interface carries Discover's exact release in its identifier,
  configures against the Discover beside it.
- qmllint reads `Utils.globalShortcutTexts` from that build's `qmltypes`. The tree's
  plasma-welcome patch adds it and the KDOS Welcome pages call it.
- The SDDM theme's build finds `plasma-desktop`'s licence texts in `/usr/share/licenses/`, where
  every KDOS package keeps its own.

The image has three halves, as `testing/devdeps` calls its three parts. Each is named there with
its reasons:

- **The C half**, exactly what `selftest.sh` probes for or calls: `basu`, `libpng`, `sqlite3`,
  `wayland-client` and the `security-context-v1` protocol, `dbus-daemon` and its tools, `duk`,
  `busctl`, `node`, `cpio`, `xz`, `zstd`, GNU `tar`, procps-ng's `pgrep` and fontTools.
- **The Qt half** has two parts. The first is what a KDOS Qt port's `CMakeLists.txt` asks for:
  Qt 6 with its private headers, every Framework a KCM, plasmoid, KWin plugin or the installer
  links, and `libplasma`, KWin, KDecoration, `plasma-workspace`, `libksysguard`,
  `layer-shell-qt` and Plasma Activities. The second is what `plasmatest.sh` runs: `ctest`,
  `qmllint`, `kpackagetool6` with every package structure Plasma installs, `clang-format`, `node`
  for the desk scripts, Pillow for the SDDM theme's preview, `rsvg-convert` for kdos-addons'
  winter pictures, and the applications whose QML modules KDOS's QML imports (`plasma-welcome`,
  `plasma-desktop`, `sddm`, System Settings, the system monitor).
- **The headless half** is what runs a surface with no screen attached: Weston's headless backend
  with its desktop shell, `at-spi2-core`, `pyatspi` and the Python libraries
  selenium-webdriver-at-spi needs, for the AT-SPI dumps (see [Goldens](#goldens)), Python's D-Bus
  and GObject bindings for the fake Plasma session, and shadow's `useradd` and `su` for the
  account the dumps run as.

**Preflight holds the list to the ports it serves.** It refuses a name in `testing/devdeps` that
is no port. Beside that, `imageset.py --check --covers desktop --covers art` refuses a port that
a recipe under `src/desktop` or `src/art` names in `depends =` and the closure leaves out. The
reason is that `plasmatest.sh` builds those ports in the image, and a library missing there fails
their configure there and nowhere else. A build-only port (`ports/buildonly`) is in the closure
only where `testing/devdeps` names it, so the build tools those recipes list are named there too.

Three packages are there for what they unblock, and their absence would be reported as something
else:

- GNU `tar`. Without it the reproducible-build block answers "the synthetic port did not build"
  and stops the suite there.
- `duktape`, whose `duk` runs the shipped polkit rules in the engine polkitd runs them in. Those
  rules are the whole of KDOS's daemons' authorisation. Without `duk` the block falls back to
  `node`, which proves the answers but not that Duktape parses the file.
- procps-ng, whose `pgrep` is how `kdos-session-wrapper` finds a session's teardown still running.
  Without it the wrapper sees no teardown, and the session-wrapper block fails with
  "teardown-not-seen" as though the wrapper were wrong; the per-user timers block calls `pgrep`
  itself and exits 127.

`busctl` comes from `elogind`, and gates the `kdos-powerd` and `kdos-sysupdated` bus blocks: the
self-test skips them where `busctl` is not installed.

## Running a shipped program without booting

Use this to check a filter chain, a converter or any program that reads a file and writes text.
It runs the binaries that ship rather than the host's, and it takes seconds rather than minutes.

`build/fs` is the tree the build installs every package into, and it is a complete
[musl](../06-reference/glossary.md#musl) root: a whole root file system built on the musl C
library. A program already installed there can therefore be run directly, with no ISO and no
emulator:

```sh
docker run --rm --pull=never -v $PWD/build/fs:/rootfs -v /path/to/inputs:/rootfs/tmp/in:ro \
    "$(script/lib/sdk.sh builder)" chroot /rootfs /bin/sh -c 'w3m -dump /tmp/in/page.html'
```

The command starts a container of the builder image with `build/fs` mounted at `/rootfs` and a
directory of input files mounted read-only at `/rootfs/tmp/in`. Inside it,
[`chroot`](../06-reference/glossary.md#chroot) makes `/rootfs` the root directory and runs the
shipped `w3m` on one of the input files.

The method has three limits:

- There is no `/proc` and no `/sys`. Anything that reads either behaves differently. `w3m`, for
  one, prints a garbage-collector warning here that it does not print on the machine.
- `unshare` is refused inside the chroot, so a program that probes for a namespace takes its
  fallback path. The fallback is easy to exercise and the namespace path is impossible. Loosening
  the container does not help: `--privileged`, `seccomp=unconfined`, `apparmor=unconfined` and
  `--cap-add SYS_ADMIN` all still answer `Operation not permitted` for a `chroot`ed process.
- Nothing is supervised and no session exists. A program that wants `$XDG_RUNTIME_DIR`, a bus or a
  terminal needs the rig.

Take care with what the run leaves behind. Everything the program writes stays in `build/fs`, and
the ISO is built from `build/fs`. A bind mount creates its own mountpoint, and a program run under
the chroot writes to its `HOME`, `/tmp` and wherever else it likes. None of that is owned by a
package or by `fs/`, so neither the [orphan sweep](build-system.md#sweeping-orphaned-packages) nor
the [`fs/` manifest](build-system.md#syncing-fs) removes it, and it ships.

To keep the tree clean, bind inputs read-only under `/tmp`, clean up afterwards, and run
`testing/preflight.sh`, which refuses a `build/fs` whose top level is not a root filesystem.

## The QEMU rig

The rig boots a real KDOS image in QEMU, drives it with keys, pointer and commands, and
photographs the screen. QEMU is an emulator: a program that imitates a whole computer. The
system running inside it is called the *guest*, and your own machine is the *host*.

Use the rig for what nothing offline can show: the login, the session coming up, a page as a
person sees it, window management, a boxed application, and Phosphor mode, whose CRT effect
loads only on GPU rendering.

`testing/vnc-shot.py` is the driver. It does the following:

- It boots `build/iso-build/kdos.iso`, or the image `--iso` names.
- It boots headless, which means with no window on your screen, under UEFI firmware (SeaBIOS
  with `--seabios`).
- It puts the serial console and the QEMU monitor on Unix sockets. The serial console is a text
  terminal into the guest, and the monitor is QEMU's own command line for controlling the
  emulated machine.
- It logs root in on the serial console.
- It reads the framebuffer, the picture on the guest's screen, over the remote-framebuffer (VNC)
  protocol.

Steps run in the order they are given on the command line, so one boot can open a surface,
photograph it, close it and open the next.

The first command below builds the container image the rig runs in. The second boots the ISO,
opens one System Settings page, waits four seconds and photographs the screen:

```sh
testing/rig-image.sh          # builds kdos-qemu-py:latest; needs the network, once
docker run --rm --device /dev/kvm -v $PWD:/kdos -w /kdos kdos-qemu-py:latest \
    python3 testing/vnc-shot.py --audio --size 1920x1080 --dismiss-picker \
    --cmd 'systemsettings kcm_kdos_boxes' --sleep 4 --shot build/shots/x.png
```

The shot is written as raw PPM whatever its extension. PPM is a plain uncompressed image format,
so convert the file before opening it as a PNG.

### The readiness gate

The **readiness gate** is the rig's test that the guest is ready to be driven. The rig passes it
before any step runs.

`inittab` starts SDDM on `tty1` once `rcS` has returned. SDDM is the display manager, the program
that shows the login screen and starts the session. On the live medium,
`/etc/sddm.conf.d/kde_settings.conf` logs `kdos` in with no greeter (the login screen). An
installed disk shows the greeter. The gate is polled in the guest over the serial console, and
`--until` chooses what it waits for:

| `--until` | The gate waits for |
|---|---|
| `plasma` (the default) | `org.kde.plasmashell` owned on the user's session bus, `/run/user/<uid>/bus`, and KSplash at its last stage or gone |
| `greeter` | `sddm-greeter` and its KWin running as the `sddm` account, then a lit screen, for a disk with no autologin |
| `shell` | Nothing past the serial root shell, for a run whose root script is the test; `--no-session` is the same |

The greeter runs for several seconds before it draws, and a password typed at the black screen in
between is lost. The password field has the focus from the first frame, so a run that has passed the
`greeter` gate can log in with `--type`. `--wait-lit` waits for the same lit screen later in a run,
after a logout for example. What counts as lit is in [The login flows](#the-login-flows).

A gate not passed within `--gate-timeout` seconds (300) fails the run instead of photographing a
black screen. When a process is what is missing, the rig prints the processes, SDDM's log and the
session log. Once the gate has passed, `--wait` seconds (4) let the splash fade and the panel
finish laying out.

The first login opens Welcome Center with the desk picker over the desktop, so a run's first
`--shot` photographs the picker rather than what you asked for. `--dismiss-picker` closes it once
it opens. Put it before the first `--shot`, as `testing/quick.sh` and `make shots` do.

The steps reach the guest by different routes:

- `--keys`, `--chord` and `--type` reach the active virtual terminal, which is KWin's on `tty1`,
  so they go to the focused window of the session.
- `--cmd` runs a command in the session. It uses a login shell of `--user` (`su - kdos -c`, so
  that podman resolves the home directory) with the running plasmashell's environment. The
  program it starts is therefore on the session's bus and display, as it would be from Kickoff.
- `--root-cmd` and `--root-script` run as root on the serial console, so neither disturbs what is
  on screen.
- `--console-cmd` switches to `tty2` with Ctrl+Alt+F2 after the gate, logs in there as
  `--console-login` and types its text. `--chord ctrl+alt+f1` returns to the session.

### The fast loop

The fast loop lets you look at a changed program in a booted session without rebuilding the ISO.
`make build` with packaging spends most of a small change's time writing the ISO, even with
`KDOS_ISO_COMP=zstd:3`. Repacking the whole medium to carry a 200 KB plugin makes every
look-at-it cycle wait on it. `testing/quick.sh` avoids that:

```sh
testing/quick.sh plasmoid-kdos-privacy -- --sleep 3 --shot /kdos/build/shots/x.png
```

This rebuilds the `plasmoid-kdos-privacy` port, patches it into a booted ISO, waits three seconds
and photographs the screen. It needs an ISO from one full build. The script works in these steps:

1. It rebuilds the named ports into `build/fs` with no packaging and no snapshot
   (`--phases 50_desktop --rebuild <ports>`).
2. It tars exactly the files those ports own into `build/fix.tar`. It does this in a container of
   the builder image the build ran in (`script/lib/sdk.sh builder`), since `build/fs` is root's.
3. It boots the ISO at 1280×800 with that tar on a raw disk.
4. Once the readiness gate has seen the Plasma session up and the desk picker is closed,
   `testing/quickpatch.sh` unpacks the tar over the live medium's in-memory overlay and restarts
   what reads the files.
5. Everything after `--` is passed to `vnc-shot.py` and runs after the patch.

The build is a `make build`, so on a `release/*` branch or a release tag it needs
`KDOS_MAKE_BINHOST=1` or `KDOS_NO_BINHOST='<reason>'` in the environment, as any build there does
(see [Cutting a release](developing.md#cutting-a-release)).

What is restarted follows from what the tar holds, one rule per kind of component. The machine is
never rebooted, because the patch lives only in the overlay:

| The tar holds | What happens |
|---|---|
| KWin itself, a KWin plugin, a decoration, a compiled effect, a QML effect or a QML script | `org.kde.KWin` `replace`: KWin exits with status 133, its wrapper starts the new binary, and the session's windows reconnect to it |
| A JavaScript effect (`kwin/effects/<id>`) | `unloadEffect`, then `loadEffect`, only when it was loaded |
| A JavaScript KWin script (`kwin/scripts/<id>`) | `unloadScript`, `loadScript` and run, only when it was loaded |
| `kded6` or a kded module | `kded6 --replace`, with the old `kded6`'s environment |
| A KRunner plugin | KRunner quits; the next query starts it again |
| plasmashell, a plasmoid, a Plasma package, `libplasma`, an `org.kde` QML module | plasmashell quits and is started again with its old environment |
| A System Settings page, a Discover backend, any other program | Its running instances end; the next launch is the new code |

**Only JavaScript reloads inside a running process.** The other two kinds of code keep their old
copy:

- A plugin library stays mapped once Qt has loaded it, and loading the same path again hands back
  the old code.
- KWin's QML effects and scripts share one QML engine, whose type cache answers a reload of the
  same file with the type it compiled first.

A reload of either would photograph the old code and call it the new, so both take a new process.
A JavaScript effect or script gets an engine of its own per load, so it needs no new process.

These environment variables change what the loop does:

| Variable | Does |
|---|---|
| `KDOS_QUICK_PHASES` | The phases to build (default `50_desktop`); widen it to the phase of a port outside the desktop, e.g. `43_toolkits,50_desktop` |
| `KDOS_QUICK_NOBUILD=1` | Reuse what is already in `build/fs` |
| `KDOS_QUICK_KEEP=1` | Restart nothing: right whenever the program under test is started fresh by the run (a System Settings page, Discover, the installer), which then runs the new code |
| `KDOS_QUICK_RESTART` | `auto` (the default, from the tar), `none`, or a list of `kwin`, `plasmashell`, `kded` and `krunner` to restart exactly those |
| `KDOS_QUICK_FILES` | Extra paths under `build/fs` to carry, such as a default under `/usr/share/kdos/xdg` |
| `KDOS_QUICK_SKEL=1` | Copy `/etc/skel/.config` over the live user's configuration in the guest |

The file list comes from the package database. `build/fs/var/lib/kpkg/db/<port>` is what that
port installed, so a component that gains a new file is carried without anyone adding it.

`KDOS_QUICK_FILES` carries a file from the tree's `fs/`. Those paths are installed into `build/fs`
by the file-system step and belong to no package, so the database does not list them. Add
`KDOS_QUICK_SKEL=1` for a file under `/etc/skel`, because skel seeds a *new* account and the live
user's home was seeded at boot.

What the loop cannot carry:

- A new port, anything under `fs/` that the file-system step has not installed, a kernel change or
  an initramfs change. Use the real build.
- An SDDM theme. The live session is already logged in, and no greeter runs to read it. Log out,
  or boot an installed disk.
- Anything that owns a D-Bus name on the session bus. A restarted owner races its old self for the
  name and clients keep talking to the old one, so check a daemon or a notification server on a
  real boot.
- Evidence about the shipped image. What `make build` writes is the ISO. This is the loop to
  iterate in *before* taking the photograph that counts.

### The flags

This table lists the options `vnc-shot.py` takes. The flags that are steps run in the order they
are given.

| Flag | Does |
|---|---|
| `--shot <file>` | Photograph the screen now, into this path |
| `--burst N,GAP,PREFIX` | Photograph the screen `N` times, one frame every `GAP` seconds, into `PREFIX-001.ppm` onwards: the frames of an animation. Without `--gl` the monitor's `screendump` writes each frame, about two a second at 1920×1080; under `--gl` they are read over VNC, about one a second, and a `GAP` shorter than that is stretched to it |
| `--out <file>` | Where the final shot goes when no `--shot` was given (default `/tmp/kdos-shot.ppm`) |
| `--keys <keys>` | A monitor `sendkey`, e.g. `meta_l` |
| `--chord <keys>` | Hold the modifiers and tap the key over VNC, e.g. `meta+shift+t` or `ctrl+alt+f2`. Use it for anything with two modifiers: `sendkey` presses and releases the whole combination at once, and such a chord never arrives |
| `--type <text>` | Type into whatever has the focus, then Return: the greeter's password field, KRunner, a Konsole the run opened |
| `--text <text>` | Type and stop, with no Return, for a search field or filter where Return would act on the first match |
| `--key-delay <s>` | The gap between keys that `--type` and `--text` send, after each key's monitor round trip (default 0.1 s); 0.5 gives a human typing pace |
| `--mouse X,Y` | Move the pointer, in absolute pixels |
| `--click X,Y[,BTN]` | Move there and click; `BTN` is 1, 2 or 3 |
| `--drag X1,Y1,X2,Y2[,BTN]` | Press at the first point, move to the second with the button held, release |
| `--hold-keys <keys>`, `--release-keys` | Keys held down across later steps, e.g. `--hold-keys alt --chord tab --shot x.png --release-keys` photographs Alt+Tab's switcher, which closes the moment Alt comes up. qemu's VNC server lets go of Shift, Ctrl and Alt whenever any client disconnects, so the held keys keep a connection of their own, a `--chord` made while they are held taps over it, and every other step's connection (a `--shot`, a `--click`) stays open until `--release-keys` |
| `--press X,Y[,BTN]`, `--release [X,Y]` | A drag held open across later steps, so a `--shot` between two `--press`es photographs it in progress. A button stays down only while its VNC connection is open, so the whole gesture uses one connection, which is why this is two flags and not a longer `--drag` |
| `--sweep X1,Y1,X2,Y2[,N[,MS[,BTN]]]` | A drag at a real mouse's report rate: `N` interpolated motions `MS` milliseconds apart (default 120, 2 and button 1). `--drag` and `--press` space events 150 ms apart, so a defect that needs a fast hand needs this |
| `--sleep <s>` | Wait this many seconds before the next step |
| `--wait-lit [s]` | Wait up to `s` seconds (60) for a lit graphical screen, neither black nor a text console. A screen still unlit fails the run, with status 3, once every step has run |
| `--dismiss-picker [s]` | Close the first-run Welcome Center window once it opens, waiting up to `s` seconds (30) |
| `--until plasma\|greeter\|shell`, `--no-session` | What the readiness gate waits for; see [The readiness gate](#the-readiness-gate) |
| `--gate-timeout <s>` | Seconds from the serial shell to a passed gate before the run fails (default 300) |
| `--user <name>` | The session's account, for the gate, `--cmd` and `--dismiss-picker` (default `kdos`) |
| `--wait <s>` | Seconds to let the screen settle once the gate has passed (default 4) |
| `--soak <s>` | Let the session run this many seconds after the last step, before the final `--out` picture (taken only when no `--shot` step ran) (default 0) |
| `--cmd <cmd>` | Start a command in the background in the session, as `--user` with plasmashell's environment; nothing waits for it to finish |
| `--root-cmd <cmd>` | Run a command as root on the serial console, wait for it to finish and print its output |
| `--root-script '<file> [args]'` | Send a local script into the guest and run it as root with those arguments. A script that exits non-zero fails the run, with status 3, once every step has run |
| `--script-timeout <s>` | How long a `--root-script` or a `--root-cmd` may take (default 900) |
| `--console-cmd <text>`, `--console-login USER[:PW]` | Switch to `tty2` after the gate, log in there (default `kdos:kdos`, the live medium's) and type this, before any step |
| `--size WxH` | The guest's screen (default `1280x800`, virtio-gpu's own default) |
| `--iso <file>` | Boot this image instead of `build/iso-build/kdos.iso`. It is attached as a CD, so the file is only read and may sit on a read-only mount |
| `--mem <size>` | The guest's memory, in QEMU's `-m` syntax (default `4G`); a bare number is MiB, and a size with no number or a unit QEMU does not take is refused before the boot |
| `--cpu <model>` | The guest's CPU model, as QEMU's `-cpu` takes it (default `host`) |
| `--seabios` | Boot on QEMU's own SeaBIOS rather than OVMF, the path a machine with no UEFI firmware takes. The ISO is still a CD; `bios-boot.sh` is the USB stick |
| `--spice` | Also serve the display over SPICE on `--spice-port` (default 5930, loopback, no ticket), with a `virtio-serial` port named `com.redhat.spice.0` on a `spicevmc` channel, which is the device the guest's `spice-vdagent` opens. Needs the rig image's SPICE module; a QEMU without one is refused before the boot |
| `--no-net` | Give the guest no network card at all, for what a machine with no connection does: the live session, an install, and installing applications from the [offline media](../03-architecture/packaging.md#the-offline-media) |
| `--nic MODEL` | The network card the guest sees: `virtio-net-pci` (the default), `e1000`, `e1000e`, `igb`, `rtl8139`, `vmxnet3` or `usb-net`. Each is driven by another kernel module |
| `--print-qemu` | Print the QEMU command line the other options make and exit, booting nothing |
| `--gl` | `virtio-vga-gl` on a headless EGL display, so KWin composites with OpenGL on the host GPU through virgl and Phosphor mode can load. Needs `/dev/dri` passed into the container. No Vulkan |
| `--venus` | With `--gl`, also publish a Vulkan capability set. Does not work on an NVIDIA host; see below |
| `--audio` | Give the guest an HDA controller, so audio paths reach a real device: backed by the host's sound server when `testing/qemu-audio.sh` finds one, by a silent backend otherwise |
| `--disk <qcow2>` | Attach a disk, the target an unattended `kinstall` writes to: a virtio disk, `/dev/vda`, or with `--disk-if nvme` an NVMe one, `/dev/nvme0n1`, which `install-to-disk.sh` takes as `INSTALL_DISK`. `--scratch` and `--data-disk` stay virtio, so behind an NVMe target the first of them is `/dev/vda`. With the ISO attached (an install run) the run refuses, before it boots, a qcow2 whose virtual size less what it already holds is more than the host has free |
| `--allow-disk-growth` | Run that install even when the qcow2 could outgrow the host's free space |
| `--no-cdrom` | Leave the ISO off, so the disk is what boots |
| `--root-password <pw>` | What to answer when the serial console's login asks root for a password, as an installed system does; the live image asks none (default `kdos`, the one `install-to-disk.sh` sets) |
| `--boot-disk` | Boot the disk with the ISO still attached, so an installed system can still reach the medium. `appsweep.sh` reads packs from `/mnt/iso/packs`, which only a medium you have put packs into carries; the shipped ISO has none |
| `--data-disk <file>` | Attach a raw file as a plain virtio disk, to carry a large file into the guest. The guest's one network card is QEMU's user-mode network, which reaches out through the host but forwards no port in and shares no folder, so the host cannot hand it a file any other way. Input only |
| `--scratch <file>` | Attach a raw file the guest writes a tar onto, which is how files come back out |
| `--usb <file>` | Attach a raw disk image as a removable USB 3 stick, on its own xHCI controller |
| `--keep` | Leave the emulator running after the steps |
| `--serial-log <file>` | Where the serial console is logged (default `/tmp/kdos-serial.log`) |
| `--vnc-port <n>` | The VNC port (default 5909) |

Several of those answer questions a screenshot alone cannot. Three need more explanation than a
table cell holds.

**`--audio`** gives the guest a sound device. Without it PipeWire, the session's sound server,
finds no card and every audio path in the guest is untestable.

- The rig asks `testing/qemu-audio.sh`, the same probe every `make run*` target uses, for a real
  host backend, and falls back to `-audiodev none` when it finds none.
- The rig image carries neither PipeWire nor PulseAudio, so it gets the null backend.
- A null backend consumes samples on a timer and a real one consumes them as a device does. A
  guest whose timing follows its own playback therefore runs to a different clock on the two.
- To reproduce what `make run-hw` does, use the accelerated image (`testing/qemu-hw`), which
  carries PipeWire.
- The device is playback-only (`hda-output`), so recording is tested through `snd-aloop` instead;
  see [A real capture device, with no emulator flag](#a-real-capture-device-with-no-emulator-flag).

**`--soak`** lets the session run on after the last step and before the final picture. A
program's cost over its first few seconds is its start-up, which is not what is being measured.
A `--shot` or `--root-cmd` step runs before the soak, not after it.

**`--root-script`** is the form for a check too long to be one command.

- The script travels base64-encoded, in short lines. A terminal in canonical mode silently drops
  everything past its line limit, and an encoded payload contains nothing the shell acts on
  before decoding.
- The rig then waits for a marker the *guest* prints, so a step taking minutes is waited for
  rather than cut off.
- `--root-cmd` waits on a marker the same way, up to the same `--script-timeout`, and prints what
  the command wrote. It is the form for anything that fits on one line.
- Only `--cmd` is fire and forget: the rig starts the command and does not wait for it.

### Checking the session

`testing/plasma-probe.sh` asks whether the Plasma session on a booted KDOS is whole: whether its
processes are running, its services answer and its desktop is the one expected. Run it after
changing the session itself, such as the login, the start-up or a session daemon. It runs in the
guest as root, through `--root-script`, once the gate has passed. `make session-probe` runs it
after `session-cost.sh` on one boot.

```sh
python3 testing/vnc-shot.py --root-script 'testing/plasma-probe.sh --desk kdos'
```

Every check prints one line, `ok` or `FAIL` and what it looked at. The exit status is the number
of failed checks, so 0 is a whole session and `vnc-shot.py` fails the run on anything else.

Between the checks the probe prints what you need to act on a failure: every well-known name on
the session bus, KWin's loaded effects, the renderer, logind's view of the session, the panels and
the windows. (logind is the service that tracks who is logged in and on which seat; on KDOS it is
[elogind](../06-reference/glossary.md#elogind).)

It checks:

- the session's processes: `kwin_wayland`, `plasmashell`, `ksmserver`, `kded6`,
  `xdg-desktop-portal-kde` and the polkit agent;
- the names on the session bus, each asked with a `Ping`: `org.kde.KWin`, `org.kde.plasmashell`,
  `org.freedesktop.Notifications`, `org.kde.StatusNotifierWatcher` and
  `org.freedesktop.portal.Desktop`, and every `io.kdos.*` or `org.kdos.*` name the bus holds,
  which must answer; and `org.freedesktop.login1` on the system bus;
- logind's view of the session: `loginctl show-session` gives `Active=yes`, `Type=wayland` and
  `Seat=seat0`, and KWin's log has no `Failed to take control of` line;
- the desk: plasmashell's panels match the desk named by `--desk` (`kdos`, `dock` or `tiling`), or
  the account's own choice in `~/.config/kdosrc`, unless `--no-desk`. The KDOS desk on a screen
  under 64 grid units wide, as plasmashell measures it now, is not asked for the pager, which its
  layout leaves out there
  ([How the KDOS desk fits a narrow screen](../04-programs/plasma-shell.md#the-desks));
- Phosphor mode: `kdos_crt` is a loaded effect with `--phosphor`, and is not without it;
- windows, with `--window ERE` (a window line must match) and `--box NAME` (a window of the box
  with that whole name, `app.hugin` for a store box or the pack's id for a pack box, is mapped,
  and the portal's accent inside the box is the session's). A Wayland window of a box is found
  by its launcher id, `<box>` or `<box>.<stem>`, as its desktop file or its sandbox app id, and
  must carry it. An X11 window reaches KWin through Xwayland and carries no tag, so it is found
  by the process KWin names for it, by the rule `kdos hey` uses: the box's cgroup scope, else
  `KDOS_BOX` in the environment of a process in the box's mount namespace. The accent is read
  with `kdos-box enter <box>` over the box's filtered bus, through `gdbus` or else `dbus-send`
  inside the box, with stdin `/dev/null` so the serial console never becomes the exec's
  terminal; the box needs a window open, since the bus is its keeper's. The reply comes through
  the exec's terminal with each line ended in `\r\n`, and is read with the `\r` dropped.
  `--self-test` checks the window match, the process rule on a fixture `/proc`, both clients'
  replies, a reply through a terminal, the call into the box (with a stand-in `kdos-box`) and the
  KDOS desk's widgets by width on any machine, and `selftest.sh` runs it.

Two details explain how the probe gets its answers:

- **Calls on the session bus.** The session bus admits only the account that owns it, so every
  call on it runs under `setpriv` with the account's ids, which opens no PAM session of its own.
  (PAM, Pluggable Authentication Modules, is the library that checks a login and opens its
  session.)
- **The window list.** Windows come from KWin itself. A KWin script lists
  `workspace.windowList()` and sends each window to a bus name nobody owns, `io.kdos.RigProbe`.
  The failed call reaches a `dbus-monitor` first, which is how the lines get out of the
  compositor with no service of the probe's own. The sandbox fields of a window line are the
  window properties KDOS's KWin patch adds.

### The login flows

A *login flow* is a script that boots the rig once, drives one way of getting into or out of the
session, and asserts every state it reaches. Run the flows when you change anything on the login
path: the greeter, the lock screen, logout, suspend or switching between virtual terminals.

`testing/flows/` holds seven of them and one flow for [screen capture](#the-screen-capture-flow),
with `run.sh` to run them, `probe.sh` and `cast.sh` for the checks and `lib.sh` for what they
share. Their state is:

- Flows 01, 04, 05, 06 and 07 have run on the rig against the live ISO and pass.
- Flow 05 asserts that the rig's virtio-gpu display is refused suspend (see
  [Known gaps](../06-reference/known-gaps.md#a-virtio-gpu-machine-is-offered-no-suspend)).
- Flows 02 and 03 need an installed disk and pass on one that `testing/install-to-disk.sh` made
  with its default answers and two slots.
- Flow 08 passes against the ISO on plain and on virgl graphics.
- Every flow is syntax-checked (`bash -n` in preflight, and ShellCheck).

```sh
testing/flows/run.sh                 # all eight, one boot after another
testing/flows/run.sh 04 06           # the lock and the VT flows
testing/flows/04-lock-unlock.sh      # one flow
```

| Flow | Boots | Drives | Asserts |
|---|---|---|---|
| `01-live-autologin.sh` | the ISO | nothing | the session was opened by the `sddm-autologin` PAM service, is Active, Wayland and class `user` on seat0, and `plasma-probe.sh` passes |
| `02-greeter-password.sh` | the installed disk | the password typed at the greeter | the greeter is the active session with no session of the account; then a session opened by the `sddm` PAM service, and `plasma-probe.sh` passes |
| `03-logout-greeter.sh` | the installed disk | a password login, then `org.kde.Shutdown logout` | plasmashell exits, the greeter is the active session again and its screen is lit |
| `04-lock-unlock.sh` | the ISO | Meta+L, then Shift and the password | `org.freedesktop.ScreenSaver` `GetActive`, logind's `LockedHint` and `kscreenlocker_greet` agree the screen is locked, then that it is not |
| `05-suspend-resume.sh` | the ISO | `loginctl suspend` on the rig's virtio-vga, where `40_elogind.sh` turns suspend off | a virtio-gpu device is bound, logind's `CanSuspend` answers `no`, `loginctl suspend` leaves `suspend_stats/success` unchanged, the session is still up and unlocked, `plasma-probe.sh` passes, and `flow_lit` finds the shot lit |
| `06-vt-switch.sh` | the ISO | Ctrl+Alt+F2, then Ctrl+Alt+F1 | tty2 is in front with its getty and the session inactive; then the session's VT is in front and the session Active |
| `07-no-tty-leak.sh` | the ISO | `touch /root/kdos-flow-leak` and Return, typed with no window focused | the file does not exist, the session VT's keyboard is in `K_OFF` mode and its tty holds no unread input |
| `08-screen-capture.sh` | the ISO | `spectacle -R s`, a click on the screen, and a second start of Spectacle; then a ScreenCast portal client and a click on the monitor in its chooser | KWin's stream is linked to each reader, both files hold a moving picture, and a GL call on a thread with no context returns |

**How a flow checks.** Each flow is one `vnc-shot.py` run whose steps alternate input with
`--root-script testing/flows/probe.sh CHECK`, so a check sees the state the step before it left.
The probe asks three sources:

- logind: which session is active, its class, the PAM service that opened it, its VT (virtual
  terminal) and its lock hint;
- the account's session bus: the shell's name and the screen saver;
- the kernel: the foreground VT, the VT keyboard mode through `KDGKBMODE`, the unread bytes
  through `FIONREAD`, the suspend counter, and for `no-suspend` whether a virtio-gpu device is
  bound.

**Whether the screen is lit.** All three sources report a healthy session while QEMU's scanout
is inactive, which means the emulated display is showing nothing. So a flow that sets `FLOW_LIT`
also has those shots read by `flow_lit` in `testing/flows/lib.sh` once every probe has passed.

- A frame is unlit when its 64 by 36 sample grid holds fewer than 16 colours, or one colour on
  more than 98% of its points. The flow then fails with status 4 naming it.
- QEMU's *Display output is not active* frame and a black screen are unlit. The lock screen and
  the desktop hold about a hundred colours.
- Flow 05 sets it on the shot taken after the refused suspend, and flow 08 on both of its shots.
- `--wait-lit` and the `greeter` gate of `vnc-shot.py` use the same measure while the run goes on.
- A text console is unlit by this measure.

The other shots, in `build/shots/flows/<flow>/` with the serial log, are for the person reading a
failure.

**The greeter flows.** The two greeter flows boot a throwaway qcow2 overlay of an installed disk.
qcow2 is QEMU's disk image format, and an overlay records changes on top of a disk image without
altering it. The disk is `build/kdos-target.qcow2` by default (`KDOS_FLOW_DISK`), made by
`testing/install-to-disk.sh` with its default answers, which set no autologin. Logout is tested
there because the live medium's autologin sets `Relogin=true` and logs straight back in. The
password is `KDOS_FLOW_PASSWORD`, `kdos` by default, which is both the live medium's and the
installed disk's.

**The VT flow.** It presses Ctrl+Alt+F1 for the session's VT (`KDOS_FLOW_SESSION_VT` names
another) and prints the VT logind records for the session, which is the number to set when they
differ.

**The leak flow.** It types a path under `/root` because typing on the desktop opens KRunner,
whose command runner runs the line as the account. A path the account may write would be created
by KRunner and tell nothing about a tty.

**The suspend flow.** It needs a virtio-gpu device bound, so that `40_elogind.sh` turns suspend
off. The probe's `suspend` check, which needs QEMU's S3 and `mem` in `/sys/power/state`, is run
by no flow.

### The screen capture flow

A recorder writes a valid, playable file even when no picture ever reached it, so the existence of
a file proves nothing. `08-screen-capture.sh` keeps a terminal printing so that the screen moves,
records it, and has `testing/flows/cast.sh recorded` decode the file inside the guest.

- The file fails with fewer than ten frames, with more than one blank frame, or when fewer than
  five frames differ from the one before.
- A frame is blank when all its greys lie within 64 levels, so the noise a codec adds to black
  does not pass for a picture. `testing/selftest.sh` holds this test on black, noisy, frozen and
  moving frames.
- Spectacle and the portal's chooser wait for a click and announce on no bus that they are ready.
  The flow clicks eight times over forty seconds, and a click neither wants does nothing.
- The portal client is a short Python program `cast.sh client` writes into the guest. It takes the
  same road as a browser's screen share and records with GStreamer.
- The `no-context` check makes the GL call Firefox ends a share with. It is there because that
  call takes the whole browser down when libglvnd has no table for the thread.

`KDOS_FLOW_GL=1` runs it on virgl, which hands the capture over as graphics-card buffers rather
than as memory. Run both when you change KWin, KPipeWire, PipeWire, WirePlumber, Mesa or libglvnd:

```sh
testing/flows/run.sh 08
KDOS_FLOW_GL=1 KDOS_FLOW_DEV="--device /dev/dri" testing/flows/run.sh 08
```

### Time to the panel, and memory at idle

`testing/session-cost.sh` measures two things: how long the boot takes to reach the panel, and
how much memory the session uses at idle. It boots the ISO on the rig, measures from inside the
guest, and prints a block of `session-cost:` lines, also written to `build/session-cost.txt`.

It runs on the host and starts the rig container itself. `--gl` boots with `virtio-vga-gl`, the
configuration the timing budget is set for, and passes the GPU into the container.

**Times** are seconds since the kernel started.

- For the display manager, the greeter, the session, KWin and the shell, the time is each
  process's start time in `/proc/<pid>/stat`, which is exact however late it is read.
- Two events leave no process behind: KSplash's last stage (seen by `dbus-monitor`) and
  `org.kde.plasmashell` becoming owned. They are timed by watching, every quarter second from the
  moment the serial console has a shell.
- Where the watch began after an event, its line says `<=`.

**Memory** is the proportional set size (PSS) from `/proc/<pid>/smaps_rollup`. It is read
`--settle` seconds (60) after the panel is up, summed over the session's processes and over the
whole system, with the fifteen largest listed. PSS divides each shared page among the processes
mapping it, so a library shared by fifty processes is counted once.

The numbers for each release are recorded here once they are measured on a release image. No
release's numbers are recorded.

### The site's screenshots

`testing/siteshots.sh` takes every picture in kdos.dev's gallery from `build/iso-build/kdos.iso`.
It is run again for each release, so that the gallery shows the release the site offers.

It runs on the host and starts the rig container itself, once per boot. It runs as the invoking
user, so that every file it leaves under `build/` is the user's. It needs:

- the rig image;
- `/dev/kvm`;
- `/dev/dri` for the runs that use `--gl`;
- python3 with Pillow built with WebP, for the conversion.

```sh
testing/siteshots.sh                    # every run (season only in December), then convert
testing/siteshots.sh accents console    # take those runs again; the others' frames are kept
testing/siteshots.sh --convert          # convert what build/siteshots already holds
```

A run is one boot at 1920×1080, except `season`, which boots one disk three times:

| Run | Boots | Photographs |
|---|---|---|
| `boot` | The ISO, with QEMU driven directly | The Limine menu 5 seconds after power-on, and the boot splash 7 seconds after the kernel's mode switch |
| `desktop` | The ISO, `--gl` | Welcome Center, the desktop, the Start menu, Konsole with fastfetch, the `kdos` command, Dolphin, Kate, the Overview, KRunner, Okular, KDOS Look in System Settings, and Discover's home and one application's page |
| `accents` | The ISO, `--gl` | The desktop in every accent of `libkcolor`'s table, Phosphor mode's retro preset, the dock and tiling desks, and the lock screen |
| `installer` | The ISO, `--gl`, a blank disk | The graphical installer's Welcome, Disk and Look pages. No step presses Install, and nothing is written to the disk |
| `console` | The ISO | The login banner on `tty2`, and kdos-bb full screen in Konsole: a burst for the animation, and stills |
| `installed` | An overlay of an installed disk, `--gl` | The SDDM greeter |
| `season` | One overlay of an installed disk three times: `--gl` and logged in, then by time, then `--gl` to the greeter | The holiday look in the default accent: the winter desktop after `kdos season on --splash`, Snowfall after `kdos season on --snow --splash`, Welcome Center's December page, the snow splash 3 seconds after the mode switch, and the winter login screen |

**The `boot` run** does not use `vnc-shot.py`'s steps. The menu has gone before the kernel takes
the serial console, which is when `vnc-shot.py` starts.

- It starts QEMU itself, with `vnc-shot.py`'s `Monitor`, and photographs by time from power-on
  with `screendump`. The `season` run's second boot photographs the snow splash the same way.
- Nothing is written to the serial line, because Limine (the boot loader, which draws the menu)
  reads it as input and a byte there stops the countdown.
- The firmware and Limine draw at the firmware's 1280×800. The menu sits at the top of that
  frame, and the conversion cuts the empty rows below it so that the picture is 1280×720, the
  16:9 the gallery frames every picture in.

**The `season` run** is taken on an installed disk. Its `--splash` is the machine's half of the
holiday look: `kdos-powerd` writes `kdos.splash=snow` into the ESP's `limine.conf` and puts the
winter picture behind the login, and the live medium keeps neither across a boot.

- Its first boot logs in at the greeter by typing the password, as a person does. It waits for
  `plasmashell` and the end of KSplash, closes the first-login tour and sets the default accent.
  The installed disk wears the Phosphor accent. Phosphor mode stays off, because its CRT splash
  outranks the snow.
- It then turns the look on, first without and then with Snowfall, and opens Welcome Center on its
  December page alone. It ends with a `sync`, since the rig stops the emulator without a shutdown.
- Its second boot photographs the splash 3 seconds after the mode switch. The splash starts flakes
  only for its first six seconds, and once they have fallen it is the picture of Modern, the flat
  default splash (see [The splash](../03-architecture/boot-and-init.md#the-splash)).
- Welcome Center shows the December page only in December. The guest takes the host's clock in
  UTC, the installed disk's time zone. So in any other month the script refuses a named `season`
  run before any boot, and leaves it out of a run of everything. That run's conversion then uses
  the frames the last December run left in `build/siteshots/season/`.
- Every picture `shots.tsv` lists must be shown on some page of the site. The season pictures
  therefore need a page that shows them before `make site` runs on a conversion that has them.

**How the session runs are staged.**

- Every window is placed by a KWin script the run installs as `/run/kdos-rig/site-place`, so a
  picture frames the same way from one release to the next.
- kdos-bb's Konsole is put full screen with its toolbars hidden through Konsole's own calls on
  the session bus.
- Konsole itself is opened with Meta+Return, as a person opens it. A program `--cmd` starts
  belongs to the login session `su` opens, and `kdos version` in a terminal started that way
  names that `tty` session instead of the desktop's.
- Apart from that, the runs put on the machine only what a user would have: the accent
  wallpapers copied into `~/Pictures`, and `kdos-doc(1)` printed to `~/Documents/kdos-doc.pdf`
  through `mandoc -T ps` and `ps2pdf`.
- That page is one with no bulleted list and no table, because mandoc's PostScript draws a
  bullet as an `o` struck over a `+`, and a table's rules in characters that do not line up in a
  proportional font.
- The accents are read from `KCOL_SCHEMES` in `src/libs/libkcolor/kcolor.h`, so a new accent is
  photographed without the script changing.

**The conversion** writes `site/assets/shots/`:

- `<name>.webp` at full size and quality 80;
- `<name>-640.webp` 640 pixels wide;
- `kdos-bb.webp` animated from the burst, with `kdos-bb-still.webp`, its title frame at the
  animation's size, which the lightbox shows until Play is pressed;
- `shots.tsv`, one row per picture with the columns `file`, `thumb`, `title`, `caption` and
  `alt`.

The gallery in `site/pages/tour.md` sets the order the tour shows them in. The titles, captions
and alt texts are in the script beside each picture's name. The raw frames stay in
`build/siteshots/<run>/`, with each boot's serial log: `serial.log`, or `serial-<boot>.log` for each
of a run's boots that `vnc-shot.py` drives.

**When a picture is bad.** A picture is named and the script exits 1 when it is missing, or when
it has fewer than three colours or one colour on more than 99.5% of its pixels (a black frame, or
QEMU's *Display output is not active*). The others are still written, but `shots.tsv` is left as
it was. Only a conversion with every picture rewrites `shots.tsv` and removes any other WebP in
the directory.

**Look at every picture before it is published**, cropped and enlarged. A run that passes can
still have photographed a half-drawn window, a dialog over its subject or an error message.
kdos-bb's frames are taken by time, so a slow host can move a scene by a frame or two. Check that
the animation's frames and the two stills still show the titles and a portrait.

These environment variables change a run:

| Variable | Does |
|---|---|
| `KDOS_SITESHOTS_DISK` | The installed disk the `installed` and `season` runs boot a throwaway qcow2 overlay of (default `build/kdos-target.qcow2`). Make it with `testing/install-to-disk.sh` from the ISO being photographed, because the greeter names the release it runs in its corner. That script's answers name the account KDOS Test and choose the Phosphor accent, which the greeter wears |
| `KDOS_RIG_IMAGE` | The rig image (default `kdos-qemu-py:latest`) |
| `KDOS_SITESHOTS_DOCKER_ARGS` | More arguments for every container run, such as `--gpus all` for NVIDIA's own EGL |

### Phosphor mode in the rig

Photographing Phosphor mode needs the rig's `--gl` flag, or the accelerated image. A plain
virtual display puts KWin on llvmpipe, Mesa's renderer that draws on the CPU, which KWin treats
as software rendering. Phosphor mode's CRT effect refuses software rendering, so
`kdos phosphor on` is refused there and nothing of the effect is in a photograph.

What `--gl` needs and gives:

- The rig image carries QEMU's OpenGL module, `virglrenderer` and Mesa for it.
- `--gl` needs a render node in the container: `--device /dev/dri`.
- Mesa renders the guest's GL on the host's GPU when it has a driver for it, and on the host's
  llvmpipe when it has none, as on an NVIDIA card. Either way the guest's KWin sees a virgl GPU
  (`virgl (LLVMPIPE …)` in its support information on the second), so the effect loads.
- NVIDIA's own EGL comes in only with `--gpus all`, as `session-cost.sh --gl` passes it. That
  needs the NVIDIA container toolkit and a driver whose kernel module matches its libraries.

### Vulkan in the rig

A Vulkan measurement from the rig is a software renderer's unless you check otherwise. `--gl`
alone starts `virtio-vga-gl` with no Vulkan capability set, so the guest's virtio driver opens
nothing and every Vulkan tool silently falls back to lavapipe, the CPU rasteriser.

The sign is `vulkaninfo --summary` naming `llvmpipe` with `PHYSICAL_DEVICE_TYPE_CPU`. A `vkcube`
or `vkgears` rate taken that way is a number about the host's cores.

`--venus` adds `venus=true` and blob resources. That requires the guest's memory to come from a
shared `memfd`, so it also changes the machine's memory backing.

On an NVIDIA host neither end works:

- With `--gpus all` (the only way the container has a host Vulkan device to forward to), QEMU
  aborts during guest boot with exit 134.
- Without it the guest boots, the virtio driver loads, and instance creation fails with
  `ERROR_OUT_OF_HOST_MEMORY`, taking lavapipe with it.

`--venus` therefore stays opt-in, and a Vulkan number from this rig is lavapipe's until
`vulkaninfo` names a GPU.

### Driving the accelerated image

The accelerated image (`testing/qemu-hw`) needs no Python of its own, because you drive it from
the host:

1. Start its emulator with the serial and monitor devices on Unix sockets in a bind-mounted
   directory.
2. `chmod 666` them from inside once QEMU has made them, because the container runs as root and
   the driver does not.
3. Drive it from the host by importing `vnc-shot.py`'s own `Serial` and `Monitor`.

Meta+Return opens Konsole in the session, so `Monitor.type()` is enough to start a program.

### How the rig reads the screen

This section explains why `--shot` and `--burst` take the time they do.

A monitor `screendump` answers "no surface" under accelerated graphics, so `--shot` reads the
framebuffer over VNC instead, in the raw encoding. VNC's encoding negotiation has an exact field
layout, and one extra padding field desynchronises the stream so every later read blocks forever.

QEMU's server takes about half a second to send a raw 1920×1080 frame, and a second under `--gl`,
where it reads the frame back from the GPU first. Without `--gl`, `--burst` uses `screendump`,
which writes a frame in about 0.4 seconds.

### A real capture device, with no emulator flag

Use this to test recording, which needs sound coming into the guest. The emulated codec has no
input, so nothing `--audio` gives can produce a capture signal. `snd-aloop`, the kernel's
loopback sound card module, can. It is already on the image (`CONFIG_SND_ALOOP=m` in the kernel
configuration, with modules compressed with zstd).

Loading it gives the guest a card named `Loopback` with two PCMs, each with eight playback and
eight capture subdevices, cross-wired: what is written to `hw:Loopback,0` is read from
`hw:Loopback,1`. The script below loads the module, plays an eight-second swept tone into one
side, and two seconds later records three seconds from the other side into `/tmp/cap.raw`:

```sh
modprobe snd-aloop
sox -n -r 16000 -c 1 -t alsa hw:Loopback,0 synth 8 sine 200-2000 vol 0.5 &
sleep 2
sox -q -t alsa hw:Loopback,1 -t raw -e signed -b 16 -c 1 -r 16000 /tmp/cap.raw trim 0 3
sync
```

Run it as a `--root-script`, with nothing else holding the loopback's capture side. Three points
make the result trustworthy:

- **Use a swept tone**, one whose pitch rises as it plays. Silence and a flat signal pass
  identically whether a level is computed from the samples or hard-coded to zero. A sweep does
  not. The three seconds above come back as exactly 96,000 bytes peaking at 16382, which is half
  of full scale, the `vol 0.5` that was played.
- **The rates need not match.** The player negotiates 48 kHz and the capture asks for 16 kHz
  signed 16-bit. ALSA's plug layer converts, `sox` warns that it cannot use the format natively,
  and the bytes that arrive are correct. What matters is that the player opens first, so the
  capture side has a stream to read.
- **End with `sync`**; see [Harness traps](#harness-traps).

### Moving a large file into the guest

A large file reaches the guest on a virtual disk that the rig attaches.

Use a plain virtual disk (`--data-disk`), not a USB device. A plain disk is not removable, so the
session's removable-media handling has nothing to act on.

Use `--usb` only when the test needs a removable device, which is the removable-media daemon's
subject, or a stick to boot from. It attaches the image as a USB 3 stick on its own xHCI
controller, because the machine's default USB controller is USB 1.1. A session booted off a stick
on that controller reads its image so slowly that the login outruns turnstile's `login_timeout`
and Plasma never starts.

A file is read back by block copy and truncated to its exact length, because a raw drive is
rounded up to a sector boundary.

### The host may not have an emulator

You do not need QEMU installed on your machine. The rig runs unmodified inside a container image
that carries one, with the repository bind mounted and hardware virtualisation passed through.
Hardware virtualisation is the processor feature that lets a guest run at close to full speed,
and Linux offers it to programs as the device `/dev/kvm`.

Every script that starts the rig, and the `Makefile`'s rig targets, do it the same way:

- They start it with the container engine `KDOS_ENGINE` names, or the one `script/lib/engine.sh`
  picks.
- They hand it `/dev/kvm` with `script/lib/engine.sh kvm`.
- Under rootless Podman that adds `--group-add keep-groups`, which keeps your `kvm` group in the
  container with the crun runtime and is ignored by runc. Under runc the container opens
  `/dev/kvm` only when its ACL (access control list) names you.

The image is built from this tree:

```sh
testing/rig-image.sh          # builds kdos-qemu-py:latest from testing/Dockerfile.qemu
```

It needs the network once. Everything afterwards runs offline against the ISO. The image is
Debian with:

- QEMU and its disk utilities;
- the OVMF firmware an EFI boot needs;
- QEMU's OpenGL module with `virglrenderer` and an EGL stack, for `--gl`;
- QEMU's SPICE module, for `--spice`;
- python3.

It holds nothing else, because `vnc-shot.py` speaks VNC using only the standard library. There is
no pip step, so the only versions that matter are the distribution's QEMU and OVMF.

Because the image is built from the tree, a photograph is reproducible from any clone.

### Harness traps

The following behaviours of the rig and the guest cause false results. Read the list before you
trust a result that surprises you.

- **A program started from outside the session gets no authorisation dialog.** A program started
  through `--cmd` or `su` runs outside the logind session, so polkit has no graphical agent for
  it and an action it asks for fails with `Error creating textual authentication agent`. (polkit
  is the service that decides whether a program may do something privileged, and its agent is
  the dialog that asks for a password.) To see the dialog, start a program whose action needs
  authorisation from the session itself (KRunner, or `--keys` presses).
- **Driving the session means a *login* shell** (`su - kdos -c`). A plain user switch leaves the
  container tooling resolving the home directory to `/`, and every call fails on a permission
  error. A command that talks to the session also needs its bus, `DBUS_SESSION_BUS_ADDRESS`
  (`unix:path=/run/user/1000/bus`), which `--cmd` takes from plasmashell.
- **Phosphor mode needs GPU rendering.** A plain virtual display puts KWin on software
  rendering, so Phosphor mode is refused and not in the photograph. Use `--gl`, or the
  accelerated image.
- **The desk picker covers the first shot.** The first login opens Welcome Center's desk picker
  over the desktop. Dismiss it (`--dismiss-picker`) before any other shot.
- **A pattern kill can kill the loop that is watching.** `pkill -f PATTERN` also matches any
  shell loop whose own command line contains `PATTERN`, such as a `while pgrep -f PATTERN` wait
  loop, so it kills the monitoring loop itself along with the target.
- **An exact-name kill misses long names.** It cannot match a process name past 15 characters, so
  a restart that uses one restarts nothing and the old program keeps answering.
  `xdg-desktop-portal-kde` and `polkit-kde-authentication-agent-1` are past it.
- **A root script has to `sync` after writing.** The harness stops the emulator without a
  shutdown. Without the `sync`, which writes pending data to the disk, a file the script wrote
  comes back zero-length, whether it is read out of the guest or found on the next boot.
- **A supervised daemon's output is not on the pipe that started it.** `service start x | cat`
  returns as soon as the script does, with the script's own lines only. The daemon's lines are in
  `/run/kdos-svc.<name>.log` and syslog.
- **A static screen produces no frames**, so anything about dropped frames needs something
  animating first.
- **A step costs seconds**, so photograph anything that has a timeout with no sleep before it.
  - Every input step waits after itself: `--cmd` 4 seconds, `--keys` and `--chord` 3, `--click`
    2.5, `--type` and `--release-keys` 2, `--hold-keys` 1.
  - Typing goes one character per monitor round trip, about a fifth of a second each.
  - A `--shot` reads a whole frame over VNC, up to a second at 1920×1080.

  With a five-second notification, a pulse or a tooltip's own delay, a `--sleep` before the shot
  photographs the desktop after the thing has gone, and the picture looks exactly like the
  feature being broken.
- **A `--root-cmd` or `--root-script` round trip outlasts a five-second notification.** It runs
  over the serial console and waits for the command to finish, which takes longer than the
  notification it raised stays on screen. Raise one with `--type` or a chord, which go over the
  keyboard and are quick, or ask for a timeout longer than the rest of the run.

## Goldens

A **golden** is the committed reference file that a check compares its output against. Goldens
tell you when a change altered what a person meets on screen, including a person who uses a screen
reader.

KDOS's goldens record the accessibility trees of its own surfaces. An accessibility tree is the
description of a window that a program hands to assistive software: every control, with its role,
its name and its state. A screen reader such as Orca speaks from that tree.

The goldens are in `testing/atspi/goldens`. They cover:

- every KDOS System Settings page;
- every KDOS page of Welcome Center;
- the installer, on its first page and on its Account page;
- the two widgets of `kdos-addons`, each in `plasmawindowed`, the window Plasma gives one widget
  outside a panel;
- the key card;
- Move from Windows, Windows Program and Web Apps, each on its first page;
- the KWin pages KDOS configures.

Each surface is described by a file in `testing/atspi/surfaces`. The file's name says what it
opens:

| Surface file | Opens |
|---|---|
| `kcm_*.json` | The page in `kcmshell6` |
| `welcome-NN-*.json` | The one Welcome Center page, `plasma-welcome --pages NN-*.qml` |
| `installer.json` | The installer on its Welcome page |
| `installer-pages.json` | The installer, then Next four times, to the Account page |
| `plasmoid-focustimer.json`, `plasmoid-phosphorclock.json` | The widget in `plasmawindowed`, which shows its full view |
| `kdos-migrate.json`, `kdos-webapps.json` | Move from Windows with no Windows disk attached, and Web Apps with no web app added |
| `kdos-windows-program.json` | What a double-clicked `SpotifySetup.exe` gets: the program to use instead |
| `keycard.json` | The key card, attached to `kwin_wayland` and opened through kglobalaccel's `invokeShortcut` |

The harness reads a tree the way Orca reads it, over AT-SPI2, the interface a Linux desktop offers
to assistive software. One golden therefore does two jobs. It is a regression check, which catches
a change nobody intended, and it is an accessibility gate.

### What a dump is

A dump is the tree written out as text, one node per line, indented by depth. Two runs of one build
print the same bytes, so a change to a surface shows up as a line diff anyone can read:

```text
# kdos-atspi 1
# surface: kcm_kdos_boxes
application "kcmshell6"
  frame "Boxes" [enabled, sensitive]
    button "Apply" [enabled, focusable, sensitive]
    check_box "Allow network" [checkable, enabled, focusable, sensitive]
```

Each line has the form `<role> <name> [desc=<description>] [<states>]`. The name and the description
are written as JSON strings. The parts follow these rules:

- **The role** is AT-SPI's role name with spaces as underscores. The one exception is a push
  button, which is written `button`. `at-spi2-core` names that role two ways depending on its
  version, and a golden must not change with the bus library.
- **The states** kept are the ones that describe the control (checked, editable, expandable,
  required). The ones that describe the moment (focused, active, showing, armed, hovered) change
  between two identical runs, so they are dropped.
- **A masked name.** A surface file may mask a name that changes by itself, such as a clock or a
  size. The dump then writes it as `"<masked>"`. The installer's two surfaces mask sizes and
  percentages, every time of day (`13:42`, `9:05 PM`), the release (`KDOS 0.4+<commit>`) and the
  processor: the Welcome page names the zone's local time, which would fail the golden a minute
  later, the release it installs, which would fail it on the next build, and the host's processor,
  which would fail it on another machine. The Welcome Center's hardware page masks the rows that
  name an `input<N>`, a number the kernel gives out in the order devices answer. Its other rows
  name the rig's virtual devices, so a different `vnc-shot.py` machine changes them.
- **Steps.** A surface file may give `steps` (clicks, typing, waits) that reach a page behind a
  button. That page then has its own golden.

A key, a step or a mask the harness does not know, or a value of the wrong kind, stops the file's
load. `make atspi-selftest` loads every surface file, so a typo fails there rather than on the rig,
checks that each Welcome surface opens a page `kdos-welcome` installs (plasma-welcome shows its
error page for a missing one, and that golden would pass while testing nothing), and checks that
the installer's surfaces mask a clock.

A surface that lives inside a running program, such as the key card inside KWin, is read by
**attaching**. Its surface file has three keys for it:

- `attach` names the running program;
- `app` is the command that opens the surface, and may exit at once;
- `close` puts the surface away after the dump, so the next surface is not dumped with it on the
  screen. It runs whenever `app` answered without an error.

The dump waits for `app` to exit, and fails when it exits with an error, since the program's tree
without the surface would otherwise be dumped in its place. An opener that succeeds without opening
anything, such as `invokeShortcut` with a name KWin does not know, still dumps the program's tree
alone, so read a new attached golden before committing it. The tree is that of the newest process
of that name the session's account runs, found by its process id as a started program's is.
Attaching works only on the direct route (below), and the headless loop cannot dump the key card,
since its compositor is not KWin.

The harness can read the tree by two routes:

- With `--webdriver`, the surface is launched and driven by KDE's selenium-webdriver-at-spi, and
  its page source is what is dumped.
- Without it, the tree is read over the bus directly through Atspi's GObject binding and written
  into the same XML first.

Both routes print identical dumps. The goldens are written from the direct route. The WebDriver's
click runs a control's "Press" action, and a Qt Quick check box answers Press without toggling. A
step that toggles a check box, a switch or a toggle button therefore behaves only on the direct
route.

A direct click waits up to ten seconds for a disabled control to be enabled, and fails the dump
when it stays disabled. A disabled control takes the action and does nothing, so the page the click
should have left would be dumped in place of the next.

### The gate

The gate is the check that decides whether a dump passes. `atspi.py check` compares each dump with
its golden and fails on any difference. It also fails a dump in two other cases:

- A visible control (a button, a check box, an entry, a menu item, a tab, a slider, a list item)
  has no accessible name. Orca reads nothing for such a control.
- The dump holds a host's error page instead of the surface (kcmshell6's "Could not find plugin",
  a QML file that did not compile). A surface that did not load can therefore never become its own
  golden.

A surface file may exempt roles it does not own. It cannot exempt a control KDOS wrote.

These are the commands:

```sh
make atspi                          # boot the ISO, dump every surface, check them
make atspi ATSPI_ARGS=--update      # write the goldens from the shipped image
make atspi-selftest                 # the dump format and the gate on fixtures, every surface file; no ISO
```

The script behind `make atspi` is `testing/atspi/golden.sh`. It works in five steps:

1. It boots the ISO.
2. It carries the harness in as a tar on a data disk.
3. It dumps each surface inside the session with `testing/atspi/guest.sh`. That script runs as the
   session's account, with plasmashell's environment, after telling the accessibility bus to
   switch on.
4. It brings the dumps back on a scratch disk to `build/atspi/dumps`.
5. It runs the check.

The boot also has a blank 40 GB qcow2 disk attached, `build/atspi/target.qcow2`. The installer's
Welcome page keeps Next off while no disk can take the install, so `installer-pages` reaches the
Account page only with a disk there. No surface presses Install, and the disk is deleted after the
boot.

### Regenerating

Goldens describe the shipped image. For that reason only `golden.sh --update` writes them, from a
booted ISO, and it refuses a dump that fails the gate.

Read `git diff testing/atspi/goldens` before you commit. Every changed line is a control a person
meets differently.

A dump with no golden fails, `no golden`, with the command that writes it.

A new surface file needs no golden to be committed. `make atspi-selftest` checks only that it
loads. Its golden is written by the next `--update` on an image, or, for that surface alone, by
`testing/atspi/golden.sh --update <surface>`.

`welcome-05-season` is the December page of the tour. Welcome Center shows it only while the
guest's date is in December, and the rig's guest takes the host's clock, so its golden is written
and checked in December. In any other month its dump is not that page and fails the check, so a
`make atspi` then names every other surface in `ATSPI_ARGS`.

For a quicker loop while you work, `testing/atspi/headless.sh` dumps surfaces in the development
image with no virtual machine. That is a minute's loop instead of a boot. It starts a session bus,
the accessibility bus and Weston's headless backend. (Weston is another Wayland compositor.) That
backend renders with pixman and needs no render device, where KWin's virtual backend would quit
the first time it drew its own QML.

It takes two options:

- `--prefix DIR` puts an install root first, so a [KCM](../06-reference/glossary.md#kcm) built by
  `plasmatest.sh --keep` can be dumped. The root is mounted read-only at `/prefix` in the
  container, and its programs, Qt plugins, QML modules and data come before the image's.
- `--runs N` dumps every surface N times and fails unless every run printed the same bytes. This
  is how a surface is shown to be deterministic before its golden is trusted.

`headless.sh` never writes a golden. The image carries the tree's KDE build, but a page that asks
KWin itself over D-Bus sees Weston. A difference there is either the change under test or the
compositor, and a `golden.sh` run says which.

## Checking the sources

Upstream source files are not in git. A [recipe](../06-reference/glossary.md#recipe) names each
one by a SHA-256 hash, a fingerprint computed from the file's contents that changes if any byte of
the file does. This section covers the checks that tell you whether the sources on your disk are
the ones the recipes name.

`make fetch` resolves each source from the local
[source cache](../06-reference/glossary.md#source-cache), the project's
[source archive](../06-reference/glossary.md#source-archive) or upstream. It verifies the file
against the recipe's `sha256 =` line and puts it in its port directory (see
[Where sources come from](developing.md#where-sources-come-from)). Three checks verify it:

| Check | Run | Answers |
|---|---|---|
| `make fetch-check` (`ports/fetch --check [port…]`) | Offline, about a minute | Every hashed source that git does not track is on disk and matches its hash; it lists what is missing or corrupt and exits 1 if anything is |
| Preflight's source checks | `testing/preflight.sh` | No recipe-hashed archive is tracked by git, `.gitignore` keeps fetched sources and the cache out of commits, the fetch and publish scripts parse, and `ports/sources.idx` is a well-formed format-2 index |
| The pre-push hook | Enabled with `git config core.hooksPath script/hooks` | Offline first, a pushed tip whose ports layout breaks is refused: a recipe not exactly at `ports/core/<shelf>/<name>/`, a shelf missing from `ports/shelves` or named `libs`, `core` or after a port, or a bare name held twice across `ports/core` and `src/<area>/` (`KDOS_SKIP_LAYOUT_CHECK=1` skips it). Next, a new or changed `.patch` or `.diff` under `ports/` or `src/` without a `Subject:` line is refused (`KDOS_SKIP_PATCH_CHECK=1` skips it). Then `testing/docscheck.sh`, `testing/kfscheck.py` and `script/site/mksite.py --check` run over the working copy, not the pushed commit, so push from a checkout of what is pushed (`KDOS_SKIP_BOOK_CHECK=1` skips them). Last, a new `ports/sdk.idx` line whose asset its release does not hold is refused, and so is a push naming a source hash that `ports/sources.idx` and the archive do not hold, or one of whose parts the archive lacks, as is one made while either host is unreachable (`KDOS_SKIP_PUBLISH_CHECK=1` skips those checks only); see [Writing ports](writing-ports.md#the-pre-push-hook) |

Three details help when you read the results:

- A file git tracks, such as a patch or a configuration file beside a recipe, is never treated as
  an archived source. `ports/fetch` and `--check` skip it.
- A recipe-hashed archive that git tracks fails preflight with "recipe-hashed archives are tracked
  by git — git rm --cached them", and `make fetch-check` reports it as neither present nor
  missing.
- A successful check ends with `All N archived sources present and verified`. A count of 0 there
  means nothing was checked.

## docscheck.sh

`testing/docscheck.sh` is the check to run while you write or edit a page. It covers both books:
this one under `docs/kdos` and *KDOS from Scratch* under `docs/kfs`. You can run it over
everything, over one book or over the pages you name:

```sh
bash testing/docscheck.sh                                     # both books, plus README.md
bash testing/docscheck.sh --book docs/kfs                     # one book (repeatable)
bash testing/docscheck.sh docs/kdos/05-developer/testing.md   # only the named pages
```

A named page may also be one of the website's pages under `site/`. There docscheck checks only
the relative links and the phrasing. The link check skips a link inside a comment and the targets
that only the site understands (`book:`, `kfs:`, `page:`, `repo:`, `asset:` and `{{NAME}}`),
because [`mksite.py --check`](#sitecheck) is the check that resolves those. The phrasing check
reads the whole file, comments included.

Each problem it finds is printed with one of these labels:

| Report | Means |
|---|---|
| `DEADLINK` | A relative link whose target file exists neither beside the page nor from the repository root. The part after `#` is not checked; [anchorcheck.py](#anchorcheckpy) checks it. On a page under `site/`, the site's own targets are not relative links and are never reported |
| `HISTORY` | A line containing a phrase from the list in the script's `BAD` variable, phrases that almost always record the past rather than state the present. At most five lines are printed per page |
| `NOTITLE` | A page of either book whose first line is not a `# ` title |
| `NOSEEALSO` | A page of either book with no `## See also` section |
| `UNLISTED` | A page its own book's `README.md` does not link (whole-book runs only). In `docs/kfs` the contents is written by `testing/booknav.py --write`, so an unlisted page there is one booknav has not been run over |
| `WIKISKEL` | A topic page of *KDOS from Scratch*'s system administration part (the `*-wiki` directory, every page but its `intro.md`) whose `## ` headings are not exactly Installation, Configuration, Usage, Tips, Troubleshooting, Known gaps and See also, in that order. Deeper headings are free |
| `MISSING` | A path given on the command line that does not exist |
| `BOOKCOUNT` | A port count on one of the three pages that state exact counts, or a row of the ports catalogue, that the tree contradicts (whole-book runs that include `docs/kdos` only; see below) |

When nothing is reported it prints `docscheck: ok` and exits 0. Otherwise it exits 1. It cannot
catch a paragraph that narrates history in its own words.

A whole-book run that includes `docs/kdos` also runs `testing/bookcounts.py`, which keeps the
numbers the book states about the ports tree equal to the tree. Exact counts are written on three
pages only: [Status](../06-reference/status.md), [The ports
catalogue](../06-reference/ports-catalogue.md) and [Packaging](../03-architecture/packaging.md).
Every other page says "about 2,000" or links to one of them.

The script recomputes each figure those pages state:

- the recipes in `ports/core` and in each `src/` area;
- the shelves;
- the list lines and distinct names;
- each phase's names, installs and `packages.d/` files (resolved over `depends =` as
  `phaseclosure.py` resolves them);
- each shelf's count.

It then checks the catalogue:

- The catalogue has every recipe exactly once, under its shelf or area, with the recipe's version
  and the phase that installs it.
- Its list of ports named by more than one phase is complete.
- No port in its application-developer platform table has gained a consumer.

It also fails in three cases that concern `ports/unbuilt`:

- A recipe no phase installs is not named in `ports/unbuilt`.
- A name there is one a phase does install, or has no recipe.
- The catalogue row for a recipe that no phase installs gives a phase other than `not built`.

The script finds a figure by the sentence or table row that states it. If you reword one of those
sentences, the check reports the figure as not found until you change the pattern in the script
with it.

`python3 testing/bookcounts.py --write` updates the catalogue's version numbers for you. It first
rewrites the version cell of every catalogue row, under its own shelf or area heading, whose recipe
names another version. It leaves every other byte of the page as it was. Then it runs the checks on
the page it wrote. It writes nothing else: a missing, duplicated or misfiled row and every count
still fail, and the recipe edits it follows still need `make book-stamp` for *KDOS from Scratch*.

## anchorcheck.py

A link can name a section of a page by adding `#` and an id after the page's name. That last part
is called the fragment, and a fragment that matches no heading sends the reader to the top of the
page instead of the section. `python3 testing/anchorcheck.py` checks the part of a link after `#`,
in every page of both books, in every port's `kfs.md` and in `README.md` and `CLAUDE.md`.

You can narrow the run:

- `--book DIR` checks one book, and `--book docs/kfs` keeps the `kfs.md` notes.
- A path checks one page.

The fragment must be an id the target page has as GitHub assigns it. GitHub makes an id from a
heading this way:

- It takes the heading's rendered text and lowercases it.
- It drops every character other than a letter, digit, `_`, `-` or space.
- It turns each space into `-`.
- It gives a repeated id the suffix `-1`, `-2` in page order.

An `<a id="…">` counts too. A heading inside a code fence does not. The rule is the one
`script/book/kfsgen.py` and `kdos-doc`'s `mkbook.py` give their headings, so the three change
together.

Each broken link is printed as `BADANCHOR page:line -> target` with the reason, and the last line
counts the fragment links it checked.

The default run checks two more kinds of reference:

- **Pictures in `README.md` and `CLAUDE.md`.** A reader opens these two files before either book.
  In them, an HTML `<img src="…">` must name a file that exists, since the title page's picture is
  a raw tag no Markdown link check sees.
- **Help addresses.** A port under `src/` can ship an `X-DocPath`, in a KCM's metadata or a
  desktop file. Every one that names `kdos/<page>.html#<id>` (the `help:` form a settings page
  uses) or `file:///usr/share/doc/kdos/<page>.html#<id>` is checked as a link to
  `docs/kdos/<page>.md#<id>`. `kdos-doc` installs the book's pages under those names, so a renamed
  heading is a help address that names nothing.

The package pages of *KDOS from Scratch* need a different check. They are generated and never
committed, so a link to one is checked against the tree instead. On a `docs/kfs` page:

- a bare `#port-<name>` must name a recipe (`+` spelled `x`);
- `#phase-<name>` must name a directory under `script/phases`;
- `#shelf-<phase>-<shelf>` must name a phase and a shelf.

The same anchor after a page name, or on a `docs/kdos` page, is refused, because neither the
renderer nor GitHub can resolve it.

A port's `kfs.md` becomes its package page, so its links are read as a `docs/kfs` page's are. A
bare `#<page id>` in one is a link to that page, where the page id is kfsgen's id for a `docs/kfs`
page (`index`, a part's directory, or `<part>-<stem>`).

## booknav.py

Every chapter of both books ends with a footer that lets a reader move through the book in order.
The footer comes after a `<!-- book-nav -->` line and holds the part and chapter number, then
Previous, Contents and Next. The footers are generated, and `booknav.py` is the tool that writes
and checks them.

- `python3 testing/booknav.py` checks every footer. It exits 1 and names each page whose footer
  differs from the one it would write.
- `--write` (`make booknav-write`) rewrites them.

The two books get their order from different places.

**In `docs/kdos`** the order and the titles are read from `docs/kdos/README.md`'s contents, which
stays the authority. A chapter number out of sequence fails the check.

**In `docs/kfs`** the order is the rendered book's, and booknav writes the contents too, between
`<!-- book-contents -->` and `<!-- /book-contents -->` in `docs/kfs/README.md`.

- A part's `<!-- kfs:order … -->` directive gives its page order.
- A `[Label]` written between the names heads the pages after it in the contents with a
  `#### Label` line. The rendered book ignores the labels.
- In a part that uses labels, a page its directive does not name fails the check, because it would
  otherwise be listed under the last label.

The chapter numbers of `docs/kfs` count the generated chapters (one per shelf of each package
phase), which only a render knows. So booknav runs `kfsgen.py` into a temporary directory and reads
the result. A recipe that gives a phase its first port on a new shelf therefore renumbers every
later chapter, and the check fails until `--write` is run.

## kfscheck.py

*KDOS from Scratch* is rendered from the tree: from the recipes, the notes beside them (`kfs.md`)
and the scripts its pages include. `python3 testing/kfscheck.py` (`make kfscheck`) holds the book
to the tree it is rendered from, so it fails when one has changed and the other has not. `--only`
runs a subset of its checks by name:

| Check | Fails when |
|---|---|
| `sidecars` | A `kfs.md` beside a recipe has a section other than About, Flags, Patches or Notes; a `## Flags` bullet names a flag the port's `build.sh` does not name whole (a prefix of a longer flag or value does not count), or names none; a `## Patches` bullet names a file that is not in the port's directory |
| `notes` | A new or changed port meeting a Tier B criterion (a patch, vendored dependencies, a `build.sh` of more than 30 lines, 20 or more reverse dependencies) has no `kfs.md` with an About or a Notes section |
| `patches` | A new or changed `.patch` or `.diff` under `ports/` or `src/` has no `Subject:` line before its first `diff `, `--- ` or `Index: ` line |
| `upstream` | A patch of a KDE module (a port on the `kf6` shelf, one whose recipe says `group = plasma` or `gear`, or one with a source on `download.kde.org`, `invent.kde.org` or `files.kde.org`) does not say, in one line of its description after the `Subject:` (or of its `kfs.md` Patches bullet, for a patch with no `Subject:`), where it stands with upstream: `Offered upstream: <merge request or commit URL>`, `To offer upstream: <group>/<repo>` or `KDOS-only: <reason>`; or says it twice. How many are still to offer is printed; see [Writing ports](writing-ports.md#kde-frameworks-plasma-and-gear) |
| `snapshot` | Only with `--strict`: a port's version and release in `docs/kfs/data/packages.tsv` are not its recipe's. Without it the count is printed |
| `stamp` | `docs/kfs/data/recipes.stamp` is not this tree's digest, which covers every recipe (by its recipe hash) and every `kfs.md`, except a port that links a book under `docs/`; the phase lists and environments; the `00_cross` and `10_bootstrap` step scripts; `ports/shelves`, `ports/sources.idx`, `testing/optdeps.py` and `fs/etc/os-release`; and every included file; `make book-stamp` rewrites it with no built tree, `make book-data` after a build |
| `includes` | A `kfs:include` names a file that does not exist; or its `lines=A-B` lies outside the file, carries no `pin=`, or holds other lines than the ones its pin was taken from. When the pinned lines are elsewhere in the file the failure says where, and `kfscheck.py --repin` moves the range there and pins every unpinned one; a range whose lines changed is never repinned, so the prose around it is read again first |
| `kernel` | A row of the option tables in `docs/kfs/14-kernel/configuring.md` disagrees with the `linux` port's `kdos.config`. A row's first cell is the backquoted `CONFIG_…` symbol and its third the backquoted value: `y`, `m`, `n` for a `# CONFIG_… is not set` line, or the text after `=`, quotes kept. A row also fails when `kdos.config` does not set its symbol, since a kernel default is checked by nothing, and so does a repeated symbol, a row of fewer than four cells, or a page with no rows |
| `render` | `kfsgen.py` leaves a port unplaced or prints a warning |

Two of these checks, `notes` and `patches`, apply only to what is new or changed. That means on no
remote yet, which covers three things:

- the paths that HEAD's commits not held by any `refs/remotes/*` ref add or modify;
- the working tree's changes against HEAD;
- its untracked files.

A move that keeps the content whole is not a change, so reshelving a port does not make its old
patches new. A file already new or changed stays so when a later commit moves it, because the
commits are read oldest first and a move carries the state to its new path.

`--base REF`, or `KDOS_CHECK_BASE=REF`, measures against `REF` instead. With no remote-tracking ref
and no base, or outside a checkout, the two gated checks print how many ports and patches they
would refuse and pass.

Two other tools run parts of `kfscheck.py` for you:

- `testing/preflight.sh` runs `--only patches`.
- `script/hooks/pre-push`, the hook git runs before a push, applies the same `Subject:` rule to the
  commits it pushes. It then runs `docscheck.sh`, `kfscheck.py` and `mksite.py --check` over the
  working copy. `KDOS_SKIP_PATCH_CHECK=1` and `KDOS_SKIP_BOOK_CHECK=1` skip those two parts of the
  hook.

## sitecheck

`README.md` and the kdos.dev website are both generated from one source, the pages under `site/`
(see [Developing](developing.md#rebuilding-one-thing)). `make sitecheck` runs
`python3 script/site/mksite.py --check`, which holds `README.md` and kdos.dev to that source.

It renders every page and the README in memory. When the committed `README.md` differs, it prints a
unified diff (a listing of the lines that differ) and exits 1. `make site` writes the README. The
check also fails, naming the cause, on anything that would make either output wrong:

| Fails when | Because |
|---|---|
| A page, `site/menu.md` or `site/template.html` names a `{{NAME}}` the script does not know | Every number on the site is read from the tree, never typed |
| A fact cannot be found: `VERSION_ID` in `fs/etc/os-release`, a recipe's `version`, the catalogue's `app` rows, `KCOL_SCHEMES` and `KCOL_DEFAULT_ID`, `KDOS_ISO_MAX` in the `Makefile`, the disk sizes in `ports/RELEASE`, the release key's id in Getting started, either book's parts and chapters in its README, the sources' and a complete build's disk in Developing, the accents `kdos phosphor on` trades for phosphor in `phosphor.c` | The file stopped saying it the way the script reads it, and the site would state a number nothing checks |
| A page's front matter lacks its `title` or `description`, names a key the script does not know, a release page under `site/news` has no `date: YYYY-MM-DD`, two pages claim one `readme:` position, or the homepage is not the README's first | The page would go out without its title, card or place |
| A `page:` link names a page `site/` does not have, or a `#fragment` none of that page's headings has as the script renders it; in `README.md`, a `#fragment` its own headings lack | Both outputs would carry the dead link |
| A `book:` link names a page `docs/kdos` does not have, or a `#fragment` none of that page's headings has; a `kfs:PAGE.md` link names a page `docs/kfs` does not have, or carries a `#fragment`; a `repo:` or `asset:` link, or an `::: include`, names a missing file | Both outputs would carry the dead link |
| A screenshot in `site/assets/shots/shots.tsv` is shown by no page, or one a page names is not in it; a picture a page names (a pixel icon, a book cover, a badge) is not in `site/assets/art` | The pages and their manifests drift apart |
| An accent's text, links or quieter text on its ground, its cards or the alternate sections falls below WCAG AA contrast | The site is set in each accent's own colours |
| An input of the artwork, the `KCOL_SCHEMES` rows, `logo.txt`, `penguin.h`, `kdos.png` or a `kdos-icons` mark, hashes to other than the SHA-256 `site/assets/art/inputs.tsv` records for it | The committed pictures would keep the old colours or shapes beside a page that reads the new ones; `site/art/genart.py` redraws them and the record |
| A port of the ISO (the closure of `ports/base`) names in its `license =` a `LicenseRef-` id or a Creative Commons NC or ND id that `LICENCE_LIMITS` and `LICENCE_READ` in the script do not hold, or the ISO has no port of one of the kinds the spec sheet and the press kit list (not for sale, unmodified binaries, conditions on use) | Both pages list every component of the ISO whose licence limits passing it on, and a port with new terms would reach the ISO unlisted; `selftest.sh` holds the rule on a made-up tree, through `depends`, past `ports/buildonly`, and with an unread LicenseRef, NC and ND id |
| A page it writes, or the bar it adds to the books, loads a script, stylesheet, font or picture from another host | The site makes no third-party request |
| The Atom feed of the release pages, `news/feed.xml`, does not parse as XML, is not an Atom `<feed>`, or does not hold one entry per page of `site/news`, newest first, each with a title, a date and a summary | A feed reader drops a feed it cannot parse, and one that lost a release never announces it; `selftest.sh` feeds it made-up releases with markup in their titles and out of order, and a lost entry and broken XML must stop it |

`--check --out DIR` also writes the site into `DIR`, as the Pages workflow does, even while
`README.md` is stale. Without `--out` it writes nothing.

With both books in `DIR`, as the workflow puts them, it gives every page of both the site's bar.
In that case it also fails when:

- a link of the KDOS book into *KDOS from Scratch* names a page or a heading id the rendered book
  does not have; or
- a `kfs:` link of the site names a page it does not have.

These links are checked because `mkbook.py --site` and `mksite.py` name those pages by
`kfsgen.py`'s rule, and the scripts can drift apart. A second run over the same `DIR` replaces the
bar the first put there. `selftest.sh` holds the same rule without a render: it names every
`docs/kfs` page both ways and fails where they differ.

## clicheck.py

Every KDOS command line answers in one way, so a script and a person can tell asking for help from
a mistake and an answer from a complaint
([The kdos command](../04-programs/kdos-command.md#synopsis)). `clicheck.py` checks that the
programs keep to that convention, and that the shell completions (the files that let a shell finish
a command when you press Tab) offer what the programs accept.

`python3 testing/clicheck.py` first compiles the programs with the host's compiler: `kpkg`, the
`kdos-tools` binary, `kdos-pack` and `kdos-appbox`. It also compiles `kdos-boxsock` where
`pkg-config` finds `wayland-client` and the security-context protocol, and says so when it skips
it. Then it makes three checks:

| Check | Fails when |
|---|---|
| The convention | `help`, `--help` or `-h` exits other than 0, prints nothing on standard output, or prints on standard error; or a usage error (no command, an unknown command or option, a missing operand) exits other than 2, prints on standard output, or prints nothing on standard error. `kpkg install`, `remove`, `fetch` and `binhost` without an operand must exit 1 instead, the status an installed machine's `kdos update` knows. The probes are the `HELP`, `USAGE` and `FROZEN` tables at the top of the script |
| The options | An option a `kdos update` verb's parser compares its arguments with (`kdt_update()` for `check`, `cmd_<verb>()` in `kdos-tools/update.c` for the rest) is missing from that verb's arm of the bash completion, or the arm offers one the parser refuses; the same for `kinstall`'s options (`main()` in `kdos-installer/main.c`) against its completion's last word list. Read from the sources, with no program run |
| The completions | A verb of `kdos` (read from `kdos_dispatch()`), `kdos update`, `kdos app`, `kpkg`, `ksvc`, `kdos-appbox`, `kdos-box` or `kdos-bootctl` (read from its usage) is missing from its bash completion or, for `kdos`, `kpkg` and `ksvc`, its zsh completion, or a completion offers a verb the program does not have; or a subcommand of `kdos` is missing from, or extra in, the table under *Finding a subcommand* in The kdos command |

Three options adjust a run:

- `--only convention`, `--only options` or `--only completion` runs one check.
- `--keep DIR` leaves the compiled programs in `DIR`.
- `--self-test` proves that the check itself can fail, as described below.

`kdos <unknown>` exits 1 by its own documented rule and is not probed.

`--self-test` is the proof. It feeds the checks inputs with known faults and fails unless each
fault is reported:

- It runs the convention and completion checks against a stub program that prints its help on
  standard error and answers a bare call on standard output with 1, and against word lists made to
  differ.
- It runs the options check against copies of the sources with an option removed from a
  completion, renamed in a parser, or added to `kinstall`'s completion.

`make clicheck` runs the proof and then the check, and `make check` runs it.

## Continuous integration

Continuous integration means a server runs the checks on every change, so a problem shows up even
when the author did not run them. KDOS's is the workflow file `.github/workflows/checks.yml`. It
runs on every push to any branch and on every pull request, on one of GitHub's hosted Ubuntu
runners (a runner is the machine GitHub lends to a workflow).

The workflow installs the compiler, `pkg-config` and the optional libraries the self-test builds
against or drives (sd-bus, Wayland, libpng, SQLite, D-Bus, zsh). Then it runs `selftest.sh`,
`preflight.sh`, `docscheck.sh`, `anchorcheck.py`, `booknav.py`, `kfscheck.py`, `mksite.py --check`
(the `sitecheck`), `phaseclosure.py` and `clicheck.py`, each the command `make check` runs. A step
runs even when one before it failed, so a run names every check a change broke.

The runner has no `build/`, and that is deliberate. Each check that reads a built tree reports
`skipped — no build tree`, and the run proves what a fresh clone proves. Four things are not in
the workflow:

- `make plasmatest`, which needs the development image;
- the AT-SPI gate;
- `updatecompat.sh`, which needs a release candidate;
- the checks of `build/fs`.

The patch-header check needs one adjustment on a runner. It checks what is new or changed, measured
against the remote-tracking refs by default, and the commit a runner checks out is already one of
them. The workflow sets `KDOS_CHECK_BASE` instead: the pull request's target branch, or the commit
the push moved the branch from (`origin/main` for a new branch). It checks out the whole history
for that comparison.

A failed run marks the commit and the pull request. It refuses nothing, and the pre-push hook is
still what stops a push before it leaves a clone.

## updatecompat.sh

This check tells you, before a release goes out, whether the update client of the published v0.3
can read it. It starts no emulator, so it does not prove that the updated machine boots.

An installed machine reads the next release with the update code it already runs: `kdos update`,
its `kpkg`, its `zstd`, its keys and, on the [ESP](../06-reference/glossary.md#esp), its Limine
(the boot loader). No release can change any of them before they have read it.
`testing/updatecompat.sh [CANDIDATE]` puts the oldest of those clients, v0.3's, in front of a
release candidate. It runs on the host, in minutes, with no emulator and no network.

The candidate is the directory `testing/rclanes.sh` writes, `build/rc` by default. It holds the
three lanes a machine reads, each a separate route by which an update reaches it:

- `tree/`, the signed `kdos-ports.tar.xz`;
- `binhost/`, a [binhost](../06-reference/glossary.md#binhost) with its `kdos-update.idx`;
- `image/`, what `script/release-image.sh` writes.

How the candidate is made is in [Cutting a release](developing.md#cutting-a-release).

Before it reads the candidate, and also when there is none, the check holds `ports/holds-v0.3` to
the checkout's recipes. That file lists the ports v0.3 keeps below their newest stable release,
one `<port> <version> <reason>` line each. A line fails, named by its number, unless:

- it names exactly one port under `ports/core/<shelf>/` or `src/<area>/`;
- that port's `version =` is the line's version;
- it carries a reason;
- it is the port's only line.

It then holds the checkout's recipes to v0.3's published `PACKAGES`, found as below. A machine
with one slot updates in place and takes a package only when its version or release moved, so a
port at v0.3's version and release whose recipe hash is not its stanza's `E:` leaves that machine
v0.3's build. Such a port fails when it is under `src/`, KDOS's own code, or when
`ports/kept-v0.4` gives no `<port> <reason>` line saying why its v0.3 build still serves; a line
there for a port not in that state fails too. With no published `PACKAGES` found the check says so
on a `--` line.

How the check starts depends on what you give it:

- With no candidate named and no `build/rc`, the check then prints that the v0.3 update client was
  not run and exits 0, or 1 when a hold or a kept build failed. This is how `make check` runs it
  on every machine. That exit 0 covers the holds and the kept builds only and says nothing about
  whether the v0.3 client takes the release, so the evidence for a release is a run that names
  its candidate.
- A candidate named that is not a directory is a usage error, exit 2.
- A path given on the command line or in an environment variable is read from the directory the
  check was started in.

The v0.3 side is built for each run under `--work` (`$KDOS_UPDATECOMPAT_WORK`, default
`build/updatecompat`, emptied first). It has two parts:

- **The client.** `kdos-tools` and `kpkg` are compiled with the host's compiler from
  `git archive v0.3 src`, so the tag must be in the checkout.
- **The machine.** It is unpacked from the published ISO's `system.sfs` with `unsquashfs`: `/etc`
  with its keys and `chroot.env`, `/ports`, the package database and the root's own `zstd`, `xz`
  and `limine`, run through the root's own loader. Its world set (`/var/lib/kdos/world`, the list
  of packages installed on purpose) names every package in v0.3's `PACKAGES`. Both files, the ISO
  and `PACKAGES`, are taken only when their SHA-256 is the published one. They come from `--ref`
  (`$KDOS_V03_REF`, default `~/.cache/kdos-portwork/v0.3-artefacts`), else
  `build/iso-build/kdos.iso` and `build/binhost/PACKAGES`.

Three things about how the client runs are useful to know:

- It reaches the candidate through `KDOS_UPDATE_TREE`, `KDOS_UPDATE_BINHOST` and
  `KDOS_UPDATE_IMAGE`, as a machine reads a stick.
- An `/etc/kdos/update.conf` on the host would be read first, and the check refuses to run beside
  one.
- `kdos update fetch` insists on root. It therefore runs under `fakeroot`, a tool that makes a
  program believe it is root without giving it root's powers, unless the check is run as root.
  You do not need sudo: nothing the check does needs more than the user's own files.

Each FAIL line names what a v0.3 machine would meet. In the table, the slot is the
[root slot](../06-reference/glossary.md#root-slot) the update is written into, and the
[pack store](../06-reference/glossary.md#pack-store) is the directory that holds installed packs:

| Checked | Fails when |
|---|---|
| The build-config hash | The candidate's `PACKAGES` names more than one `B:`, a stanza's differs from the header's, or the slot's `/etc/kdos/chroot.env` makes another. v0.3's client judges a package by the hash the index's own header names, so a release may change its build flags but must carry one value |
| Signatures | A `.sig` line is by a key other than `ccb53bac7fdba3cd` or `68d153e8bd271d30`, the tree carries none by `ccb53bac7fdba3cd`, or a file does not verify against the v0.3 root's rings |
| Names and sizes | An index line breaks `relidx.c`'s limits (release 47 characters, asset 255, its alphabet, sorted paths), a file reaches 2 GiB, an image part passes 1,900 MiB, the image lane 1,000 files, or two assets are one name on GitHub |
| Release notes | The tree's `RELEASE` is over 16 KiB |
| Holds | A line of `ports/holds-v0.3` names no port of the checkout or more than one, a version other than its recipe's `version =`, no reason, or a port an earlier line holds; checked with no candidate too |
| Builds a one-slot machine keeps | A port of the checkout is at the version and release v0.3's `PACKAGES` gives its package, and its recipe hash (`kp_recipe_hash`, computed by `script/book/kfsgen.py`) is not that stanza's `E:`, and the port is under `src/` or not named in `ports/kept-v0.4`. v0.3's client takes a package only when its version or release moved, so a one-slot machine keeps v0.3's build; the port's `release` is raised, or a port outside `src/` whose v0.3 build still serves gets a `<port> <reason>` line. A line of `ports/kept-v0.4` for a port not in that state, for a port under `src/`, with no reason or naming a port twice fails too. Checked with no candidate too; with no published `PACKAGES` at `<ref>` or `build/binhost` it is a `--` line |
| Port continuity | A v0.3 package is no port in the tree's `core/` or `src/{system,art,desktop,daemons}` and has no `<port> <reason>` line in `ports/removed-v0.4`; that file names a `firmware-*` port or a port with no reason; a port of the tree has no stanza in the candidate's `PACKAGES` |
| One-slot continuity | A package is at the same version and release in v0.3's `PACKAGES` and the candidate's, and an ELF file of its v0.3 build (from `<ref>/binhost` or `binhost-superseded`) names a `DT_NEEDED` soname that neither the package itself nor the candidate's root holds. A machine with one slot updates from the binhost package by package and keeps that build, so the program stops loading; the consumer's `release` is raised. An ELF file of that build that binds Qt's private API (a `Qt_6_PRIVATE_API` version reference) fails too when the candidate's `qt6-qtbase` is at another version than v0.3's. The root is `build/fs`, where every port is installed, or `KDOS_UPDATECOMPAT_ROOT`; with no root or no v0.3 package files the row fails |
| `kdos update fetch` | It refuses the candidate, or the sysroot's `/ports` does not then hold the candidate's commit, or the binhost index or the image manifest was not taken |
| The image | `kdos image verify` refuses it, or a bundle does not decode with the v0.3 root's `zstd -d --memory=2048MB` to a `kdos-objects 1` stream; the tree does not decode with its `xz` |
| The offer | `kdos update check --json` does not say `"lane":"image"`, or `kdos update apply --dry-run --image` refuses: a world package or a dependency of one is not covered by the candidate's binhost under the candidate's `B:` and v0.3's recipe hash |
| The slot | `kdos image unpack` cannot write it, or v0.3's `kpkg check --all --brief --log --root` fails on it, with the v0.3 root's pack store in place of the slot's as the acquire binds it |
| The candidate's `kpkg` | Run from the slot through the slot's loader, it refuses one of the argument vectors v0.3's `update.c` gives it: `fetch --size P` with a `<file> <bytes>` line per source, naming the archive as the recipe's `sha256` line does and its size, `fetch P`, `binhost --root R <cache> P`, `remove P`, and `install -f`, which is checked only as far as its parsing because a build needs the slot's chroot: the output must name the port asked for, and never `-f` as an unknown option or a port. P is `which` (`KDOS_UPDATECOMPAT_PORT`), its source served from `ports/.srccache` (`KDOS_SRCCACHE`) as an archive disk |
| The boot menu | The candidate's `kdos-bootctl`, on a fixture ESP taken through `set-slot`, `deploy`, `try`, `theme` and `splash`, writes an option name or a line form that v0.3's `kdos-bootctl` does not write on the same ESP |
| Files that change package | A file a v0.3 package P shipped is shipped in the candidate by another package Q, and Q is in none of these: the v0.3 ISO's package database, P's v0.3 dependency closure, and, when P's version or release moved, P's closure in the candidate, over the edges a prebuilt install follows. v0.3's client installs a dependency only with a package it replaces, so otherwise P's upgrade deletes the file and nothing installs Q. It also fails when P's upgrade brings in Q first and Q's recipe does not name P in `replaces =`, since v0.3's `kpkg` refuses a file another package owns. One line per P and Q, with the count and the first file. Every package file of both binhosts is listed, v0.3's from `<ref>/binhost`, `binhost-superseded` or beside `PACKAGES`, each at its stanza's size; a file missing there fails the row. A file the candidate ships in no package passes. A directory P's v0.3 package lists and its candidate package does not, that another package Q lists, fails too unless a file of a package other than P keeps it filled on every v0.3 root holding P and Q: v0.3's `kpkg`, which installs until the update replaces it, removes an emptied directory an upgrade drops without asking who else lists it, and `kpkg check` then fails on Q. One line per P and Q, with the count and the first directory |
| Programs v0.3's `fs/` runs | The candidate has no `kdos-base-files`, and a program a v0.3 package shipped under a `bin`, `sbin` or `libexec` directory, that no candidate package ships, is named by a line of v0.3's `fs/` that is not a comment, by its path or as a word of its own. With `kdos-base-files` the update replaces v0.3's copy of every such file but one its owner edited, so each program is a `--` line with the first file and line that names it. The row reads the package files the row above lists, and fails when they are not all there |
| `/etc` | The published ISO's `/usr/share/kdos/etc-pristine/image` gives other bytes than its `/etc` holds (hashed before the check writes the root); or, after v0.3's `kdos image carry` from the unedited v0.3 root into a copy of the slot's `/etc` and the candidate's own `kdos-bootctl settle` over it, a `.kdos-new` is left beside a file that holds v0.3's bytes, or `/etc/os-release` is not the candidate's. See [Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc) |
| The SSH server | On a v0.3 machine whose `/etc/service.disabled/sshd` was deleted, v0.3's carry leaves the marker in the slot, and the candidate's `kdos-bootctl carry-services`, run as `rcS` runs it on the slot's trial boot, does not delete it. `mount` and `umount` are stand-ins, so only a boot proves the mount. See [Services switched on](../03-architecture/boot-and-init.md#services-switched-on) |
| `/etc` with one slot | v0.3's `kpkg` cannot install the candidate's `kdos-kpkg` and `kdos-base-files` into a copy of the v0.3 root's `/etc` and package database; or, after it does, a file that held v0.3's default does not hold the candidate's, an edited one lost its edit or has no new default beside it, an SSH server switched on is off, or `os-release` is not the candidate's. It fails too when no package whose version or release moved depends on both, since v0.3's client would then never install them. See [Files KDOS ships from `fs/`](../03-architecture/packaging.md#files-kdos-ships-from-fs) |
| Account numbers | `script/lib/accounts.py compare`: an account the published ISO's `/etc/passwd` or `/etc/group` names has another uid, gid or primary group in the slot's, or an account only the slot has takes a number the ISO gives to another. Then `accounts.py carried`, after v0.3's carry above: a uid or gid names two accounts in the merged files, or an owner or group other than root in the candidate's image manifest names another account under the merged files than under the slot's own. The carry keeps the machine's numbers and the slot's files keep the image's, so either hands files to another account. Both read the slot's accounts from its files and, for the 0.3 accounts those leave out, from the slot's `/ports/accounts` (`--table`). See [Account numbers](build-system.md#account-numbers) |
| Removed accounts | The published ISO's `/usr/share/kdos/accounts-pristine/image` does not name exactly the ISO's accounts; the slot's account files hold a person's account of 0.3's image (a uid or gid from 1000 to 60000: `kdos` and its group), or lack a system account of the ISO the slot's `/ports/accounts` still numbers, which a `postinstall.sh` run in the slot looks for; a machine that kept the live account has no `kdos` after v0.3's carry; or, on three machines made from the ISO's `/etc` as the installer and an owner leave them (`kdos` renamed `ada`; `kdos` dropped and `ada` made at 1000 as on an OEM install; renamed, and `mosquitto` removed), v0.3's carry gives back an account the slot's files leave out, or the candidate's own (run from the slot through its loader, from a root made as one installed from the candidate, with its account lists) gives back any account the machine removed, either brings an account the machine lacks with a hash that is not locked (`accounts.py gained`), or names a uid or gid twice; or, after the candidate's `kdos-bootctl settle` over either carry, a group only the slot brought names `kdos` on a machine without it, or leaves out `ada` where `ada` is numbered 1000. See [Account lists](../03-architecture/packaging.md#account-lists) |

A line that starts with `--` is a note from the check, not a failure. Three of them mark the limits
of what it proves:

- **The boot menu itself.** Limine 12.9.0, which stays on every v0.3 machine's ESP, has no command
  that parses a `limine.conf`. The check says so on a `--` line, and only a boot of a v0.3 disk
  proves the menu itself.
- **Files only root can read.** When the check runs as another user than root, such a file is
  reported `changed` by `kpkg check`. One example is `dbus-daemon-launch-helper` at mode 4110.
  Those lines alone are set aside, by name, and counted on a `--` line.
- **Dependencies a package gained.** v0.3's client installs a gained dependency with the package it
  replaces. A candidate package at v0.3's own version and release that names a dependency a v0.3
  root holding it may lack is not replaced, so the dependency is not installed either; it is named
  on a `--` line.

Two options exist for proving the check itself on artefacts that are not a v0.3 successor:

- `--root-time T` takes `T` as the v0.3 root's `TREE_TIME`, since a machine is offered only an
  image newer than its own release.
- `--trust DIR` adds the `.pub` keys in `DIR` to the v0.3 root's rings, the sets of public keys
  it trusts. Lanes that `rclanes.sh` signed with a test key are then read through, and every
  signature check still fails, because no v0.3 machine holds such a key.

Neither can make a candidate pass that a v0.3 machine would refuse on its keys.

## Measuring frame rate

A frame rate, written "fps" for frames per second, says how smoothly something moves on screen.
Read this section before you quote one. Three different numbers are called "fps", and a
measurement that does not say which one it took cannot be compared with anything.

| Number | Counts | Decided by |
|---|---|---|
| Render rate | Frames the application finished drawing | The driver and the GPU, and whether the swap waits for a refresh |
| Compose rate | Frames KWin composited out of its clients | KWin, which paces off its output's refresh |
| Present rate | Frames that turned into light | The display mode, and the presentation path under it |

The emulator shows why the difference matters. Under `make run-hw` the virtio-gpu virtual display
runs at 60 Hz, which means it refreshes sixty times a second. A number above 60 there is a render
rate. Those frames were drawn and thrown away, and nothing measured in the emulator can show more
than sixty frames a second reaching a screen.

Raising a software cap (a limit a program puts on its own frame rate) raises the first number and
cannot raise the third. What a cap costs on a 144 Hz panel is a claim about real hardware and has
to be measured there.

KWin's own frame counter is its Show FPS effect, which draws the compose rate over the screen while
it is loaded. The first command below loads the effect and the second unloads it:

```sh
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect showfps
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect showfps
```

It counts only frames KWin painted, so it says nothing while the screen is static; see
[Harness traps](#harness-traps).

### The overlay, which is already on every machine

To see the render rate of one program, use the overlay that Mesa, the graphics driver library,
can draw. mesa is built here with `-D gallium-extra-hud=true`, so a Gallium driver (a driver built
on Mesa's Gallium framework) draws its own overlay over any GL or GLES client, which is a program
that draws with OpenGL or with OpenGL ES, its variant for embedded devices. It needs no extra
software and no change to the program. You switch it on by setting `GALLIUM_HUD` in front of the
command:

```sh
GALLIUM_HUD=fps es2gears_wayland
GALLIUM_HUD=fps+frametime glmark2-es2-wayland     # both curves in one pane
GALLIUM_HUD=simple,fps es2gears_wayland           # text, no graph
GALLIUM_HUD=csv+fps+frametime es2gears_wayland    # values to stdout, for a script
GALLIUM_HUD=help es2gears_wayland                 # every name this driver can draw
```

The value of `GALLIUM_HUD` has a small syntax of its own:

- `+` shares a pane;
- `,` opens a pane below;
- `;` opens a column;
- `.w`/`.h`/`.x`/`.y` size and place one.

`GALLIUM_HUD_PERIOD` is the update interval in seconds; `0` means every frame.

The overlay is a GL instrument. The frame sources are in every Gallium build, and
`gallium-extra-hud` adds the disk, network and CPU-frequency ones. A program that draws with
Vulkan, a graphics interface separate from GL, draws no overlay. `vkgears` prints its own rate
instead, and `vkcube --c <n>` runs a fixed number of frames so an external clock can do the
arithmetic.

### Taking the cap off

A GL client that waits for a refresh is measuring the display, not the machine. To measure the
machine, tell the driver not to wait. `vblank_mode` is a driconf option (driconf is Mesa's
per-driver configuration, read from files named `drirc`). An environment variable of the same name
overrides both the default and any `drirc`, so it needs no cooperation from the program:

```sh
vblank_mode=0 es2gears_wayland          # never synchronise, ignoring the application's choice
MESA_VK_WSI_PRESENT_MODE=immediate vkgears
```

The second line is the Vulkan counterpart: it sets the present mode to `immediate` for `vkgears`.

`glmark2` asks for swap interval 0 itself unless `--swap-mode fifo` is given. A swap interval is
the number of display refreshes a program waits between frames, so 0 means no wait. Its score is
therefore a render rate by construction, and it is comparable between machines rather than between
panels.

### Which tool answers which question

Pick the tool by the question you are asking:

| Question | Tool |
|---|---|
| How fast can this machine draw a trivial scene | `es2gears_wayland`, which prints `N frames in X seconds` every five seconds |
| How fast can it draw real ones, as one comparable score | `glmark2-es2-wayland`, or `glmark2-wayland` for desktop GL |
| The same with no compositor in the way | `glmark2-es2-drm` / `glmark2-drm` from a text console while no compositor holds the display; `glmark2-es2-gbm` / `glmark2-gbm` render offscreen and need no display |
| The same for Vulkan | `vkgears`, or `vkcube` for a swapchain whose present mode can be chosen |
| Does this machine have a Vulkan driver, and which | `vulkaninfo --summary`. Run it first under an emulator, because a Vulkan tool falls back to lavapipe on the CPU without saying so |
| Which EGL renderer, extensions and configs a client gets | `eglinfo` |
| What an X11 client sees through Xwayland | `glxinfo`, `glxgears` and `es2gears_x11`, which exist only in a box |

`es2gears_wayland`, `eglinfo` and `vkgears` come from the `mesa-demos` port, the six `glmark2`
flavours from `glmark2`, and `vulkaninfo` and `vkcube` from `vulkan-tools`.

### Desktop GL and GLX

This section explains which graphics libraries a program finds on KDOS, and where to get the
measuring tools that need the older X11 path. Two terms come up throughout. EGL and GLX are the two
interfaces through which a program asks for a GL drawing context: EGL is the one Wayland programs
use, and GLX belongs to the X11 window system.

A Wayland client reaches desktop GL through EGL, never GLX. `glmark2-wayland` binds
`EGL_OPENGL_API` and then opens the GL entry-point library by name, `libGL.so` first and
`libGL.so.1` second. It prints `Error loading GL library` if neither answers.

Four ports are built so that both paths exist:

- **`libglvnd`** is built with `x11` and `glx` enabled, so it installs `libGL`, `libGLX`,
  `libOpenGL`, `libEGL` and `libGLES` with their `gl.pc` and `glx.pc`. `libGLX` dispatches to
  mesa's `libGLX_mesa`.
- **mesa** is built `-D glx=dri -D platforms=wayland,x11`. That is what an X11 client under
  [Xwayland](../06-reference/glossary.md#xwayland) draws with: `libGLX_mesa` behind glvnd's
  `libGL` and `libGLX`, and the Vulkan X11 WSI (window system integration, the part of a Vulkan
  driver that talks to the display).
- **Xwayland** is built `-Dglx=true` (with `-Dglamor=true` and `-Ddri3=true`), so an X11 client's
  `glXChooseVisual` finds the GLX extension.
- **libepoxy** is built `-Dglx=yes` and resolves `glX*` through `libGL.so.1` at run time.

A Wayland client never loads `libGLX_mesa`. But `libEGL_mesa` and the Vulkan drivers link `libxcb`
and `libX11` for their X11 platform, so the X client libraries are on the host either way.

To confirm what an image carries, list the libraries after a build's `70_image` phase has written
`build/iso_root`. The first command looks inside the image's compressed file system and the second
looks in the build tree:

```sh
unsquashfs -ll build/iso_root/system.sfs | grep -E 'libGL|libOpenGL|libGLX'
ls build/fs/usr/lib/libGL.so*                # the same question of the build tree
```

The `mesa-demos` port is built for Wayland alone (`-Dx11=disabled`), so `glxgears`, `glxinfo` and
the X11 EGL demos are not on the host. They come from a [box](../06-reference/glossary.md#box).
The `app.mesa-utils` [catalogue](../06-reference/glossary.md#catalogue) row builds Debian's
`mesa-utils` on the base image and puts `glxgears`, `glxinfo` and `es2gears_x11` on the host's
path as [shims](../06-reference/glossary.md#shim).

Those three names are the ones the host does not carry, so a shim never shadows a host binary. Any
other program in the box is reached with `kdos-appbox -b app.mesa-utils run`:

```sh
kdos app install app.mesa-utils
es2gears_x11                                  # through EGL and Xwayland
glxinfo                                       # the GLX extension Xwayland serves
glxgears                                      # through GLX and Xwayland
kdos-appbox -b app.mesa-utils run eglinfo     # the boxed copy, not the host's
```

That box is also the host-versus-box measurement. Its `es2gears_x11` runs the same test as the
host's `es2gears_wayland`, through Xwayland and a container. The difference between the two numbers
is what that path costs.

### Where the ceilings are

KWin has no frame-rate constant of its own. It paces off its output's refresh and so follows
whatever mode is set. A number that stops at a round figure is the mode, the driver or the client,
never a ceiling written into KDOS.

## The other harnesses

This section collects the remaining harnesses. The table lists each one with where it runs and
what it does. The sub-sections after the table describe the checks that read the recipes or a
built tree, such as the root filesystem a build leaves in `build/fs`.

The table's "Runs" column uses two phrases:

- "In the guest" means the script runs as root inside a booted KDOS, sent there with
  `vnc-shot.py --root-script`.
- "On the host" means the script runs on the machine that holds the repository, outside the
  virtual machine.

Two of these harnesses need application [packs](../06-reference/glossary.md#pack), and the shipped
ISO does not carry any. (The store lane of `appsweep.sh` does not need them: it builds each
application from the catalogue, over the network.) The
[medium](../06-reference/glossary.md#medium) holds the
[catalogue](../06-reference/glossary.md#catalogue) but no application packs (see
[Where a pack comes from](../03-architecture/packs-and-boxes.md#where-a-pack-comes-from)). On a
stock ISO this is what happens:

- `appsweep.sh` reads the pack index at `/mnt/iso/packs/PACKAGES`, finds fewer than ten packs, and
  refuses to sweep with exit status 2.
- `packlane.sh` looks for packs on the medium at `/mnt/iso/packs`, or in the store at
  `/var/lib/kdos/packs` when there is no medium. It then reports every check that needs a pack as
  failed. Those checks are a base, `rt-gtk`, the index, `app.vorta` (`PACKLANE_APP`) and
  `app.meld` (`PACKLANE_GTKAPP`).

Run both against a medium or a store that you have put those packs into.

`install-to-disk.sh` has three variables that choose what the install adds:

- `INSTALL_APPS` names catalogue group ids and application ids, such as `app.gimp`. Without it
  the script chooses no applications. What it names is not built during the install. It is
  recorded in the target's `/var/lib/kdos/apps-pending` for the first login. An id the catalogue
  does not have is dropped, and `/var/log/kinstall.log` names it.
- `INSTALL_GROUPS` names native groups, and `INSTALL_PORTS` single native ports. The install takes
  them prebuilt from the [binhost](../06-reference/glossary.md#binhost) that the live system's
  `update.conf` names. The script then reports the target's world set, its package count and its
  `groups-pending`.

| Harness | Runs | Does |
|---|---|---|
| `packlane.sh` | In the guest, session up | Tests the pack lane end to end: the daemon, the keyring, an install from the medium or the store, the launchers, a box on a pack base, the energy attribution and a timed launch. Each check reports pass, fail or skip with a reason, and the run carries on past a failure. It exercises no rollback. Its checks for a base and `rt-gtk` in the store fail until packs have been imported |
| `install-to-disk.sh` | In the guest, with `--disk` | Runs the installer unattended into the attached disk, with its interface on `/dev/tty3`. **Progress.** Every 15 seconds it prints a heartbeat: the seconds elapsed, the space used on the target mounted at `/mnt/kinstall`, and the last line of `/var/log/kinstall.log`. That lets you tell a slow copy from a wedged one. It gives up after `INSTALL_CAP` seconds (default 5400) and prints the log's last 40 lines at the end. **Room check.** Before it starts it reads the payload and the installer's own figure from the `payload` and `install needs` lines of `kinstall --dump probe`, and the disk's size with `blockdev`. It refuses with exit status 2, printing both in MB, when the disk is smaller than the payload plus 768 MiB plus 2 GiB. That is the rule `kinstall`'s Prepare step applies. It refuses too when it cannot read the payload, the figure or the disk size. The copy writes about the whole payload, the figure the probe printed, so a qcow2 target grows on the host by that much, and `vnc-shot.py` refuses an install run whose qcow2 could outgrow the host's free space. **Settings.** The answer file sets root's password to `kdos`. `INSTALL_DISK` names the target (default `/dev/vda`; `/dev/nvme0n1` for a run with `--disk-if nvme`). `INSTALL_LUKS=1` makes the same run with an encrypted root, with the passphrase in `INSTALL_LUKS_PASS` (default `kdosdisk`). `INSTALL_LVM` is the answer file's `lvm` (default `1`): `0` asks for the one-root layout on any disk, with no LVM group and no second slot. `INSTALL_SWAP` is its `swap`: `none` (the default), `file` or `partition`, at `INSTALL_SWAP_MB` MiB (default 4096). On the A/B layout either kind is a `swap` volume beside the slots and adds its size to the disk the two slots need, so the smallest two-slot disk is about 26.5 GiB with no swap and 30.5 GiB with the default size. Beside one root, `file` is `/swapfile` in the root and `partition` is a partition of its own. Any other value of the three refuses with exit status 2 before the installer starts. **Inspection.** After the install it opens what it wrote: the ESP with its `limine.conf` and the A/B boot state, the volumes of the LVM group `kdos` and every swap area, the fstab with the pack store's bind line, the `kdos` account, SDDM's autologin file, and the shared pack store under `/home/.kdos/packs`. **Second half.** The second half boots the disk with `--no-cdrom`, and the rig logs root in on the serial console with `--root-password` |
| `install-fail.sh` | In the guest, on the live medium | Makes the next install fail on purpose, for a shot of the installer's failure: the `[FAIL]` mark and the console that keeps the last lines. `arm [PROGRAM]` binds a stand-in over the program, `mkfs.vfat` when none is named, which prints five lines, the last two on stderr, and exits 1; the install fails at the step that runs it, Format for `mkfs.vfat` on a UEFI install, before anything is copied. `disarm` removes every stand-in; disarm before **Retry**. The program is found on pkexec's `PATH` and the bind is made over the file its name resolves to, so the window's install and a root shell's both run the stand-in. It is a bind mount in the live root's mount table and writes no disk; it refuses any root that is not the live medium's overlay, so no installed system's programs are replaced. It needs a real install onto the rig's scratch disk: a dry run executes no command, so nothing in one can fail. `--self-test` checks the live-medium rule and the stand-in on any machine, and `selftest.sh` runs it |
| `bios-boot.sh` | On the host | Boots the ISO as a USB stick on an xHCI controller under SeaBIOS (the legacy BIOS firmware QEMU uses by default), with no OVMF (a UEFI firmware for virtual machines) anywhere. `vnc-shot.py` boots UEFI unless given `--seabios`, and then boots the image as a CD, so neither run reads the stick's MBR (the master boot record, the boot code a legacy BIOS reads from the first sector of a disk). It waits `KDOS_BIOS_SECS` seconds (default 90), saves the screen as `build/shots/bios-screen.ppm` and the serial console as `build/shots/bios-serial.log`, then reads the log for `Found KDOS media` and `Switching to new root`. It prints `bios-boot: ok` and exits 0 when both are there, and `bios-boot: FAILED` with exit status 1 when either is missing. The stick is read-only, so the run never writes the image and can run while rig VMs have it attached. QEMU itself is killed rather than shut down, so its own exit status means nothing |
| `appsweep.sh` | In the guest, `--boot-disk` | Has two lanes. The pack lane (`<runtime\|all\|id:ID…>`) tries every catalogue application in turn. For each one it installs it off the medium, launches it through its [shim](../06-reference/glossary.md#shim) (a terminal program in Konsole, as Kickoff launches it), waits for KWin's window list (`kdos hey list --json`, whose fields stay whole where an app id holds a space) to name its window and its box, photographs it, and removes the box. An X11 window has no box, since its Wayland client is Xwayland, so it is matched by its class against the shim's name and the row says so. The store lane (`store`, `store:<runtime>` or `store:id:ID…`) needs the network and no medium: see [The store lane](#the-store-lane). Usage `appsweep.sh [--dry-run] <outdev> <lane> [max]` |
| `src/libs/libkbase/genkeymaps.py --check` | On the host, needs Docker and a built tree (`--fs`, default `build/fs`) | Exits 1 while `libkbase`'s console keymap table, `kb_keymaps.c`, differs from what the tree's kbd and xkeyboard-config give, measured key by key; without `--check` it rewrites the file, and `--report` prints each row with its counts. Run it after a build that moves either port: see [Console keymaps](c-libraries.md#console-keymaps) |
| `catcheck.py` | On the host, needs the network and `gpg`; no container | Checks every catalogue row against what its build would meet: see [catcheck.py](#catcheckpy) |
| `catsizes.py` | On the host, needs podman or Docker (`--engine`) and the network | Measures what each catalogue `app` and `data` row adds over its parent. Run it after a snapshot or a row's packages change, since the store's room check and Discover's size read the figures. **How it measures.** It works in a container of the image the catalogue's `base` row is built from (its `image base` row), pinned to the catalogue's snapshot. The figure is the summed `Installed-Size` of every package `apt-get install -s --no-install-recommends` installs for the row's chain and not for its parent's. A `deb` row's package is fetched as the store fetches it (a `github` row's through the `releases/latest` redirect or the release feed, a `url` row's by its URL) and counted with it. A `repo` row's repository is added under its pinned key first. A package with no `Installed-Size` in its index (Spotify's, Brave's keyring) is downloaded and unpacked, and the `du` of its files is counted instead. **Output.** It prints each row's `meta` figure beside the measured one. `--write` rewrites the `meta` bytes of the measured rows, and `--rows ID,…` limits it. **What it skips.** Base and runtime rows are measured with `du` of a built image: the script never measures them, and `--rows` ignores their ids. A row with a `bin` row is not measured, since most of its bytes are its publisher's unpacked archive. Neither is a row whose chain names a `release` suite, which the simulation does not add. The figure of each row of those two kinds is its built image's size over its parent's, and `--write` leaves it. A row with a package that cannot be sized from its index or its unpacked files is reported, and `--write` leaves its figure too |
| `appreport.sh` | On the host, needs ImageMagick | Reads what the sweep wrote to the scratch disk and renders each lane whose table it holds (`results.tsv`, `store.tsv`) as a table and a contact sheet (`pack-contact.png`, `store-contact.png`). It flags windows that mapped but painted nothing. For the store lane it also prints each window's probe columns. Usage `appreport.sh <scratch.img> [outdir]` |
| `hwcheck.py` | Host | Writes one machine per case (an interface up, down, switched off or absent, a controller with an address or none, a card with streams or without, firmware missing with the kernel log readable or not, a device behind a bridge, a name that holds an escape) and compares each verdict of `kdos hardware`. `selftest.sh` runs it; by hand it is `python3 testing/hwcheck.py <kdos-tools binary> <scratch directory>` |
| `netcheck.sh` | In the development image, on virtual links | Runs NetworkManager and its `dnsmasq` for real: a wired card whose cable event is lost must connect, the captive-portal check must be off as shipped and on after a live boot's `04_live-root.sh`, and with encrypted DNS on each name must reach the right server. `--nm` and `--dnsmasq` test a binary built elsewhere. The image must hold the `networkmanager` and `dnsmasq` ports under test, so it is not part of `make check` |
| `wifi-hwsim.sh` | In a booted guest, through `vnc-shot.py --root-script` | Makes two simulated radios with `mac80211_hwsim`, one of them an access point run by `hostapd` in a network namespace, and joins a WPA2, a WPA3 and a WPA2-Enterprise (PEAP) network with `nmcli`. Each must lease an address and answer a ping, and a wrong password must be refused. `hostapd` is not on the medium: `--data-disk` takes its package, uncompressed |
| `volumetest.sh` | On the host | Builds a small signed binhost, writes it as application volumes and installs from them with the `kdos` it is given, in a tree of its own. It checks what the writer refuses, what `ports/publish --volumes` refuses, which medium is taken first, a set with a volume missing, and that a changed byte, an edited index, a stranger's key, a volume cut short and a symbolic link are each refused for that reason. `selftest.sh` runs it; by hand it is `testing/volumetest.sh <directory with selftest's binaries>`. The fetches need root or a user namespace, and are named as skipped where there is neither |
| `hostcheck.sh` | In the guest | Checks that the shipped binary a caller resolves by name is the one that can do the job. For example, it asks which `blkid` answers first on the search path, against a real LUKS container (an encrypted disk volume) |
| `oomd-fire.sh` | In the guest | Puts the machine under real memory pressure and reads `kdos-oomd`'s own status for the kill count and victim. It then repeats the test after a stall with memory still plentiful, and checks the kernel's own OOM (out of memory) count did not rise. Victim *selection* is tested offline by `kdos-oomd --fixture`; this harness proves the daemon wakes |
| `aboutcheck.sh` | In the guest, as any user; or `--root DIR` in a chroot | Checks that every program the About page runs prints two lines, fast, in every condition a real machine meets; see [The desktop's defaults](#the-desktops-defaults) |
| `usability.sh` | On the host | Drives the desktop with the pointer and chords only and leaves a numbered contact sheet under `build/shots/usability` (`KDOS_USABILITY_OUT`), for you to read against `testing/usability.md`. It waits for the readiness gate, closes Welcome Center, and aims at the KDOS desk's bottom panel. It takes the panel's centre line as twenty pixels above the screen's bottom edge, so a run at another font size, scale or desk has to take the positions again from its own desktop shot |
| `bootcheck/` | On the host | Plumbing for scripted boots with no display. `boot.sh [soft\|gl]` starts QEMU detached, `guest.py` runs a command on the serial console, `type.py` types into the focused window, and `sock.py` owns one QEMU socket. `bootcheck/README.md` describes them |
| `passplan.sh` | On the host, needs git | Prints the `make` commands that carry every change since a commit onto a tree built from it. The plan covers the `10_bootstrap` steps that compile `kpkg` and `kinstall`, the phase to continue from, and the ports no recipe hash reaches, `kdos-installer` among them whenever the `kinstall` step runs, each command with `KDOS_MAKE_BINHOST=1`. It builds nothing; see [Everything since a build](developing.md#everything-since-a-build). The self-test runs it on a scratch repository. It checks the plan for a port, a library, the book, the installer, an unlisted dependency, `fs/`, `LICENSE` and each gate script `70_image` runs, and checks that a `--make` variable overriding `KDOS_MAKE_BINHOST` or `BUILD_ARGS` is refused |
| `quick.sh`, `quickpatch.sh` | Host, then guest | [The fast loop](#the-fast-loop) |
| `plasma-probe.sh`, `session-cost.sh` | Guest; host, then guest | [Checking the session](#checking-the-session), [Time to the panel, and memory at idle](#time-to-the-panel-and-memory-at-idle) |
| `siteshots.sh` | On the host | [The site's screenshots](#the-sites-screenshots) |
| `atspi/` | Host, then guest; or the development image | [Goldens](#goldens) |
| `qemu-audio.sh` | Sourced by the run targets and the rig | Picks a working audio backend rather than hard-coding one, because QEMU aborts at start-up on a backend its build lacks. It also sets the mixer's rate, because QEMU's default is 44100 and the guest drives the codec at 48000 |
| `qemu-hw/` | On the host, needs Docker and the NVIDIA container toolkit | The containerised QEMU with accelerated (virgl) graphics behind `make run-hw` and `make rundisk-hw` (`run.sh iso` and `run.sh disk`, built from its `Dockerfile`). Beside them, `probe.py` boots the ISO with blob resources and prints what the guest's kernel reports about the virtio GPU (its command line, the `virtio_gpu` and DRM messages, the blob and host-visible features). That report tells a blob-capable QEMU from plain virgl. |
| `rig-image.sh`, `devdeps-image.sh` | On the host, with the engine `KDOS_ENGINE` names | Build the rig image (`kdos-qemu-py`, from `Dockerfile.qemu`) and the development image (`kdos-devdeps`, from `Dockerfile.devdeps`) |

`testing/notes/` is a directory you read and do not run. It holds the measurements the pack format
rests on (`packs-w0.txt`: trailing bytes after an [EROFS](../06-reference/glossary.md#erofs)
image, forced ownership, and the other assumptions).

`test_runner.py` and `report_gen.py` build ports one at a time, each in a fresh container,
outside `make build`. Use them to find out whether a single recipe builds against the KDOS SDK on
its own, without the state an incremental build tree has accumulated. They do not replace the
build.

`test_runner.py` does the building:

- It runs `kpkg install -f <port>` for each port under `ports/core`, found one shelf down and
  named by its bare name. With `--package` it builds only the port named.
- Each port gets a fresh container of the KDOS SDK image. The image is the one `KDOS_SDK` names,
  else the one `ports/sdk.idx` pins, pulled when the engine lacks it. The script refuses when
  neither names an image. The container engine is the one `KDOS_ENGINE` names.
- `ports/core` and `src/` are mounted read-only where `kpkg.conf`'s `PORT_REPO` looks. kpkg's
  work, package and source directories are each a fresh tmpfs (a filesystem held in memory).
- Dependencies resolve against the SDK's own package database.
- It records results in `testing/test_results.json` and logs under `testing/logs/`.

`report_gen.py` summarises those results as `testing/report.html`.

A KDE module cannot be test-built that way, because its Frameworks, Plasma and Qt exist only in
this tree. Test-build it in one of two ways:

- in the tree's own [chroot](../06-reference/glossary.md#chroot), with `CC`, `CXX`, `CFLAGS` and
  `LDFLAGS` exported from `script/env/chroot.env`;
- with `make build BUILD_ARGS="--phases <phase> --rebuild <port>"`.

Export those four variables for a chroot test. Without them the test passes where the real build
fails.

### The store lane

`appsweep.sh <outdev> store` sweeps the catalogue as a person meets it. It takes every `app` id
`kdos-appbox catalogue` lists; `store:<runtime>` takes only the rows whose parent is that runtime,
and `store:id:<id> …` exactly those rows. For each one it:

1. builds it with `kdos app install`, giving up after an hour (`INSTALL_TIMEOUT`);
2. starts it with `kdos app launch`, in Konsole for a `Terminal=true` entry, with the session's
   `DISPLAY` and `XAUTHORITY` read from the running `plasmashell`, as a launch from the menu
   has them (without the cookie Xwayland refuses an X11 program such as surf);
3. waits for `kdos hey list --json` to name its window, as the pack lane does;
4. activates the window and photographs it with `spectacle -a`.

Then, with the window still up, it records these columns in `/var/tmp/sweep/store.tsv`:

| Column | What it holds |
|---|---|
| `luma`, `theme` | The window's mean luminance (ImageMagick) and that of the colour scheme's `Colors:Window` `BackgroundNormal`. A window on the other side of the middle (above 0.6 under a scheme below 0.5, below 0.4 under one above) is `fail` with `look:`. A Qt program in Qt's built-in light palette under a dark scheme is the fault this finds, and an application that paints a fixed scheme of its own reads the same; the shot tells them apart |
| `gpu` | What the box's processes map of Mesa: the DRI, gallium, LLVM, Vulkan and VA-API libraries in `/proc/<pid>/maps`, after `render:` when one of them holds a `/dev/dri/renderD*` open and `none:` when none does. The box's processes are those in the mount namespace of the processes carrying `KDOS_BOX=<id>`: a Chromium or Electron program writes its process title over its environment, so its own processes, the GPU process among them, read without the variable |
| `pw` | For a row in `AudioVideo` or on `rt-media`, `node` when PipeWire (`pw-dump`) has a node of the box's, else `none`; `-` for other rows. A node is the box's when its client's `pipewire.sec.pid` is one of the box's pids, or, where that pid is not the client's own (the PipeWire server's for every PulseAudio client, through `pipewire-pulse`; the portal's for a client with `pipewire.access` `portal`, which `xdg-desktop-portal` opened and handed over; or a pid that cannot be inspected), when the `application.process.id` it claims is the last `NSpid` field of a box process running its `application.process.binary`: in a box with a PID namespace of its own the claimed pid is the in-box one. `kdos privacy` names a box by the same rule. Many applications open no stream until asked, so a `none` is read against what the application does at start |
| `portal`, `tray`, `notify` | Asked from inside the box with `kdos-box enter <id> gdbus …`, over its filtered bus, whose address (`dbus-proxy` in the box's runtime directory) the probe passes, since `enter` sets no bus: `FileChooser.OpenFile`, `dialog` when a window of the KDE portal maps (closed again) and `call` when the request was taken and no window came; for the tray, `yes` when the `StatusNotifierWatcher` has a host registered and the box may own `org.freedesktop.StatusNotifierItem-<pid>-4`, the name Chromium's tray gives a fourth icon, for the last of the tray pids `kdos-box profile` prints, which a running application is the least likely to hold already, and `host` when only the first holds or the box has no tray pids; a `Notify` that answers an id. `no` otherwise |

Those columns are results, not states. Only install, launcher, window, shot and look decide
whether a row is `ok`, `skip` (a row with only `cmd` launchers) or `fail`.

The shots are `store/<id>.png`, and the build and launch logs are in `logs/`. The tar written to
`<outdev>` at the end holds both lanes' tables, which `appreport.sh` reads. The lane runs as root
and can be resumed like the pack lane.

`--dry-run - store[:…] [max]` reads the catalogue with `$KDOS_APPBOX` (default `kdos-appbox`,
which on a host needs `KDOS_CATALOGUE` naming the tree's file). It prints each id the batch takes
and the checks it would get, and needs no root, session or network. `testing/selftest.sh` runs it
and checks that it lists every `app` row.

### catcheck.py

`python3 testing/catcheck.py` checks every catalogue row against what its build would meet, with
no container and nothing built. It reads the snapshot the catalogue pins from
`snapshot.debian.org` (`--mirror` names another root). It caches those indexes under
`~/.cache/kdos-portwork/catcheck`, since a pinned snapshot never changes. The vendors, the
publishers whose own downloads and repositories some rows name, are asked on every run. A first
run fetches about 120 MB of indexes and takes a few minutes, most of it spent on the vendors.

| Check | Fails when |
|---|---|
| `structure` | A row's first word is no kind the catalogue knows, a keyword row names no pack row, a `meta` row stands above its pack row, an `app` or `data` row has no `meta` row, a chain does not close in 16 rows, a group member or `needs` row is not a row, an `app` row has no source of packages, a `bin` row stands beside a `deb` or `repo` row, a `repo` row's key URL is not `https` or a fingerprint is not 40 hex digits, or a `data` row has more `graft` or `boxgraft` rows than a pack's metadata keeps (`KPK_GRAFT_MAX`, read out of `kpack.h`), past which the rest never land |
| `chain` | The row's packages, resolved layer by layer up its chain as `apt-get install --no-install-recommends` resolves them, meet a name with no package, a virtual package with several providers, or a Depends or Pre-Depends with no alternative whose candidate version fits. The resolver reads `trixie`, `trixie-updates` and `trixie-security`, i386 where a row of the chain names `:i386`, the `release` suite as `-t` for its row and every row above it, a `repo` row's packages from the vendor's own index, and a `deb` row's control file out of the first MiB of the vendor's `.deb`. It upgrades what apt upgrades (a package named again, the other architecture of a Multi-Arch: same package, a package another one Breaks) and reports a Multi-Arch: same package left at two versions and a Conflicts or Breaks that a package the layer installs declares and that stays standing |
| `recommends` | A row names a package that the `NEEDED` table lists, and neither names nor pulls each package listed with it: what the program only recommends, or runs without declaring, and cannot work without (borg for Vorta, the `dpkg-architecture` of dpkg-dev that Scilab's start script asks for its library directory), which a store build, installing no recommends, leaves out |
| `ships` | A `cmd` or `args` program is under no `bin` directory of a package in the chain, a `graft` or `boxgraft` source is neither a file nor a directory holding something of the data row's packages, or an `app` row with no `cmd` row ships no desktop entry in the packages its own layer adds and names no package whose entry the launcher generator writes itself (the `ENTRIES` table, read out of `launchers.c`: `surf`). It reads Debian's Contents index, so a vendor's files are not checked |
| `vendor` | A `deb github` row's release (the `releases/latest` redirect, or the release feed for a tag prefix) or its asset, a `deb url` or `bin` download, a `bin` row's `<tail>` answer, a `sig` row's `.asc` or key, an `entry` icon URL, or an `image` tag on Docker Hub does not answer; a `repo` row's key lacks a pinned fingerprint, or its `InRelease` carries no good signature by a pinned key, which apt refuses |
| `toolkit` | The row's own packages, resolved over the base, pull KDE Frameworks 6 with no `rt-kde` in the chain, Frameworks 5 or Qt widgets with no `rt-qt`, or Frameworks 5 on `rt-kde` without the row's own `env <id> QT_QPA_PLATFORMTHEME=gtk3`: the rule the store applies to a Debian-lane package, without which the program takes no platform theme. The line names the row's packages that pull the toolkit. A row reached only through `cmd` gets a WARN instead |

A WARN does not fail the run. Two things give one:

- GTK 3 or 4 in a row's own layer off `rt-gtk`. The base's Breeze GTK theme draws it right, but
  the layer stores GTK again. There is none when a runtime of the chain carries GTK, as
  `rt-electron` does, and there is one line against the runtime when three or more of its rows do
  it.
- A row on `rt-gtk`, `rt-qt` or `rt-kde` whose packages pull none of their toolkits. GTK 2 is
  named when it is what the row pulls.

The exit status is 1 on any FAIL. It is 2 when an archive index answers with an error that does
not mean an absent file, which stops the run before any row is reported: a suite read as empty
would report its packages missing, or move their candidates back.

These options change a run:

- `--rows ID,…` checks those rows and their chains.
- `--no-vendor` asks no vendor, and leaves a `repo` row's packages unresolved.
- `-v` names each index and each vendor download as it is read.
- `--offline` runs the structure checks alone.
- `--self-test` runs every check but `vendor` against the fixture under
  `testing/fixtures/catcheck`. The fixture is a catalogue and a small archive in which each
  `app.<fault>` row plants the fault its name says. The self-test fails unless each fault is
  reported in the words of its own branch and no clean row is reported.

`testing/selftest.sh` runs `--self-test` and `--offline`. The networked check is in no `make`
target and no part of `make check`.

catcheck.py cannot see a desktop entry that is `NoDisplay`, what a vendor's `.deb` or a `bin`
archive ships, or what a maintainer script does. The store lane is where those show.

### Undeclared link dependencies

A package lists the packages it needs on its recipe's `depends` line. Its *closure* is that list
together with everything those packages need in turn. `testing/depdrift.py` reads a built tree and
names every package that links against, or whose `.pc` file requires, a package outside its
declared `depends` closure. A `.pc` file is the description of a library that `pkg-config` reads.

Run it from the repository root after a build, in a container with Python (`kdos-devdeps` or the
builder image). Run it before you trust a phase built with `kdosbuild --port-jobs`:

```sh
python3 testing/depdrift.py --root build/fs        # --repo <repo> overrides each phase's PORT_REPO; --strict exits 1 on a DRIFT line
```

The script works in three steps:

1. It maps each path to its owner from the manifests in `<root>/var/lib/kpkg/db`. A manifest is
   the list of files a package installed.
2. It reads the `DT_NEEDED` sonames of every ELF64 file a package owns, and the `Requires` and
   `Requires.private` modules of every `.pc` file. ELF is the format of Linux programs and
   libraries, and a `DT_NEEDED` entry in one names a shared library it must load.
3. It resolves a soname under `usr/lib`, `lib`, `usr/local/lib`, `usr/lib64` and `lib64`, and a
   module under the `pkgconfig` directories.

The declared closure and each port's phase and serial position come from the recipes and phase
lists, resolved as `phaseclosure.py` resolves them. Each undeclared owner is classified:

| Class | Printed as | Means |
|---|---|---|
| Same phase | `DRIFT` | The owner is installed by the package's own phase outside its order run. Only the serial order made it present; under `--port-jobs` it can be absent. Add it to `depends` |
| Order run | `note` | The owner is installed by the same phase from its order run |
| Earlier phase | `note` | The owner is installed by an earlier phase, so it is present either way |
| Unplaced | `note` | The package or the owner is in no phase list |

The script is advisory, and preflight does not run it, because it needs a built tree. Exit status
is 0 unless `--strict` is given and a `DRIFT` line was printed.

It cannot see every kind of dependency. One that is loaded with `dlopen` (a program loading a
library while it runs), run as a program or included only as a header is invisible to it.

### Python imports a prebuilt install leaves unmet

A Python program names the modules it needs with `import` lines, and a missing module shows only
when that line runs. `testing/pyimports.py` reads a built tree and names every Python import a
package makes that a prebuilt install of it may not satisfy. Run it from the repository root after
a build:

```sh
python3 testing/pyimports.py --root build/fs      # --pkg <name> for one package, --all to read tests and examples, --strict to fail
```

**Which files and imports it reads.** Every `.py` file a package owns, and every executable script
of it whose `#!` names a Python, is parsed with `ast`, Python's own parser module. The `#!` line
is the first line of a script, which names the interpreter that runs it. Each absolute import, at
module level or inside a function, is read for its top-level name.

An import is skipped when it is guarded, which means it sits in one of these places:

- inside a `try` that catches `ImportError`, `ModuleNotFoundError`, `NameError`, `Exception` or
  everything;
- in a `with suppress(ImportError)`;
- under `if TYPE_CHECKING`;
- under an `if` that tests the platform or the Python version.

**Where it looks for a name.** A name resolves to the first of these that provides it:

1. the package itself;
2. the tree's standard library and the interpreter's built-in modules;
3. the importing file's own directory;
4. the `site-packages` directories the file runs with. These are the system one, a private
   prefix's own when the file sits under one (Spyder's venv, Sphinx's and Radicale's prefixes),
   and every directory a `.pth` file in either adds.

`distutils` is setuptools' wherever setuptools is.

**What counts as the package's own name.** The package's own names are its top-level modules and
packages on those directories. Added to them are the names in a directory inside one of them that
the program puts on `sys.path` itself: a vendor directory, one holding a `.dist-info`, or one with
no `__init__.py`. Files under a private prefix outside all of them count by basename and by every
directory above them. Any other name in the package counts as its own only when no `sys.path`
directory provides it, so `scikit_build_core/setuptools/` does not hide an `import setuptools`.

**How a finding is classified.** The owner found is placed against the importing package's recipe:

| Class | Means | Fix |
|---|---|---|
| `CUT` | The owner is in the package's `depends` closure only through a port of `ports/buildonly` that no package on the path records as a run-time need, so a prebuilt `kdos update install` leaves it out ([the binhost's `N:` line](../03-architecture/packaging.md#the-binary-host)) | Name the port in the importing recipe's [`runtime =`](writing-ports.md#keys-the-package-manager-reads), as well as in `depends` |
| `UNDECLARED` | The owner is outside the `depends` closure, so only the build tree's install order put it there | Add it to `depends`, or leave it where the import is an optional backend |
| `MISSING` | Nothing on the tree provides the name | A module no port carries, another platform's module, or one the host program registers in-process (Blender's `mathutils`, GDB's `gdb`) |

A package's recorded needs are its `.needs` record resolved to their owners, plus the `runtime =`
words of its recipe as the tree has it at the time of the run. A recipe fixed since the build
therefore reads as fixed.

Each line prints the import's scope:

- `mod` runs when the file is imported;
- `cond` runs under another `if`;
- `fn` runs only when a function runs.

Most findings are optional features: a GUI backend, a plugin, a Sphinx extension, a helper script.
The ones that matter are the imports a program's start or a documented feature reaches, and those
are fixed in the recipe. Files under a `tests`, `examples`, `docs` or `benchmarks` directory and
under `usr/share/doc` are left out unless `--all` is given.

The script is advisory, and preflight does not run it, because it needs a built tree. Exit status
is 0 unless `--strict` is given and a `CUT` or `UNDECLARED` import at `mod` scope was found. An
import by a string (`importlib.import_module`, `__import__`) is invisible to it.

### Recipe metadata and switched-off features

Two scripts read the recipes alone and need no build tree. Preflight runs both:

```sh
python3 testing/recipemeta.py            # every finding; --brief prints a count per rule
python3 testing/optdeps.py               # every switch that turns off a feature a port provides
python3 testing/optdeps.py --count       # the number of those switches only
python3 testing/optdeps.py --claims      # every kfs.md line saying something is not a port
```

**`recipemeta.py`** checks the descriptive keys of each recipe. It reads each `kpkgbuild` the way
`kpkg info` and the version checker do, with the first line of a key taken literally. It reports:

- a recipe with no `description`, `homepage` or `license`;
- a `license` that is not an SPDX expression (SPDX is the standard set of short licence names);
- a first source that spells the version instead of `$version`;
- a `description` that is not exactly its port's row in the
  [ports catalogue](../06-reference/ports-catalogue.md), with ports that have no row and rows that
  name no port.

It exits 1 on any finding, and preflight fails with it.

**`optdeps.py`** looks for build switches that turn a feature off although KDOS has a port of the
library the feature needs. It reads every `build.sh` under `ports/core` and `src/` for these
switches:

- `--without-X` and `--disable-X`;
- a CMake `-D…=OFF` (or `false` or `no`), and `-DCMAKE_DISABLE_FIND_PACKAGE_X=ON`;
- a meson `-DX=disabled` or `-DX=false`.

It maps X to a port by its name, by `lib<X>`, by `python3-<X>` and through an alias table of
upstream spellings (`numa` is `numactl`, `PyGObject` is `python3-gobject`, `libstemmer` is
`snowball`).

A switch whose X is a port is either a choice or a feature lost to the belief that the library is
missing. The switch cannot say which, so the script is a report: preflight prints its count and
never fails on it. An upstream spelling that maps to no port is silent, so a new port whose
upstream name differs from its own needs its row in the alias table.

`--claims` reads every line of each port's `kfs.md`, where the reasons for its flags live, and the
comment lines of its `build.sh`. It prints each line that says something is not a port, naming its
file (`<dir>/kfs.md:N` or `<dir>/build.sh:N`), and marks with a `*` each name in the line that is
a port. On this tree that is several hundred lines.

The features whose library really has no port are listed in
[known gaps](../06-reference/known-gaps.md#features-whose-library-has-no-port).

### Debug information in the built tree

Debug information is the data a compiler can add to a program so that a debugger can map it back
to its source, and DWARF is the format it is stored in. `testing/debuginfo.py` measures the DWARF
a built tree ships. `kpkg` strips no debug information, so a file carries debug sections exactly
when its port's flags produced them, and no port is meant to. Run it on a built root after changing a
recipe's compile or link flags, or after adding a port whose build system defaults to `-g`:

```sh
make debuginfo                                    # build/fs, from a container or as root
python3 testing/debuginfo.py --root <root>        # --threshold BYTES, --files lists every file
```

The script measures in this way:

- One walk over `usr/` reads each regular file's first four bytes, and each ELF file's section
  table is parsed in place. Nothing is spawned per file, and `build/fs` takes about three minutes.
- Every `.debug_*` and `.zdebug*` section that occupies bytes is summed.
- Kernel modules, firmware, the cross-target sysroots (`arm-none-eabi`, `avr`, `riscv*-elf`) and
  BPF objects are left out.
- The totals are grouped by the package whose manifest in `<root>/var/lib/kpkg/db` names the file,
  largest first. A file no manifest names is listed under `(unowned)`.
- A manifest path is keyed as `kpkg` keys it, with a top-level `/bin`, `/sbin`, `/lib`, `/lib64`
  or `/lib32` alias folded into `/usr`. A file a package installed through the alias is therefore
  not misread as unowned.

One pattern is allowed: ghc's `libHSrts*_debug-ghc*.so`, the runtimes `ghc -debug` links. Carrying
DWARF is what they are for, so they are counted on a line of their own and never in the total.

Exit status is 1 when the DWARF outside the allowlist exceeds the threshold, and 0 when it does
not. The threshold is 1 MiB unless `--threshold` says otherwise. The script changes nothing, and
preflight does not run it, because it needs a built tree. `70_image`'s `087_gates.sh` runs it over
the staged image and prints its table as a report, without stopping the image, because the tree
still carries more than the threshold: a program keeps the DWARF of the `libgcc.a` pieces it
linked until its port is rebuilt against `gcc`'s stripped `libgcc`, which `gcc`'s port note
explains, and the ports outside the base that still compile it in are in
[Known gaps](../06-reference/known-gaps.md#built-packages-still-carry-debug-information).

This check and the three after it (`unowned.py`, `linkcheck.py` and `entrycheck.py`) read the root
through one shared module, `testing/treescan.py`, which is not run on its own. The module does the
following:

- walks the root once;
- recognises an ELF file by its first four bytes, and parses its section, dynamic and interpreter
  tables in place;
- reads the `kpkg` manifests with `tar`'s quoting undone;
- folds the merged-`/usr` aliases into their targets.

Because all four checks share it, how a path is keyed is decided in one place.

### Files nothing owns

`testing/unowned.py` lists the files of a built root that no package manifest and no `fs/` path
provides. Removing a package does not take such a file away, and no update replaces it. It comes
from a build that wrote outside its package root, a tool run against the live root, or a manifest
that lost the line.

```sh
python3 testing/unowned.py --root build/fs        # --fs <repo>/fs; --all lists every path
python3 testing/unowned.py --root build/fs --fail-under usr/share/doc   # fail only on findings there
```

Paths are keyed as `kpkg` keys them, and a manifest line is read with `tar`'s quoting undone, so a
name outside ASCII matches the file on disk.

Some files are written on purpose by something other than a package. The script subtracts them
from the report:

- the mount points and build scratch (`proc`, `sys`, `dev`, `run`, `tmp`, `var/tmp`, the chroot's
  `/kdos` and `/ports`, `kpkg`'s caches);
- the homes and `/etc/skel`;
- `kpkg`'s database;
- the merged-`/usr` links and the `var/run` and `var/lock` links the bootstrap makes;
- `kpkg` with its four names and `/etc/kpkg.conf` and `kinstall`, which `10_bootstrap` compiles
  into the root and no port packages;
- the `passwd-`, `group-`, `shadow-` and `gshadow-` copies shadow's tools keep beside the account
  files they edit;
- the files generated over every package (the shared indexes `kpkg`'s triggers and `70_image`
  rebuild, depmod's module indexes, `/etc/ssl/cert.pem`, the launcher table, the `SOURCES` offer
  and the initramfs with its module list in `/boot`);
- every `__pycache__`. Bytecode a package ships is owned. What the build's own tools wrote is
  unowned until `020_cleanup.sh` deletes it, and a run on an unfinished tree would otherwise list
  it.

The report groups paths by directory, largest group first. Exit status is 1 when it reports a path
and 0 otherwise.

`--fail-under DIR`, which may be repeated, keeps the report whole but makes the status 1 only for
a path under one of the named directories. It prints each such path on a `FAIL unowned` line.

`70_image` runs the script in `087_gates.sh` with `--fail-under` for `usr/share/locale`,
`usr/share/man`, `usr/share/doc` and `usr/share/info`. By then `020_cleanup.sh` has removed every
unowned file there that the [size and language policy](writing-ports.md#size-and-language-policy)
prunes. What is left there unowned is documentation that would ship and nothing could remove, and
it stops the image. Any other finding is a report the step does not stop on.

### Run-time references

`testing/linkcheck.py` fails a built tree whose programs reach for something the package does not
declare or the root does not hold. A program that does so can stop working when another package
is removed or updated. Run it from the repository root, which it reads for the recipes and phase
lists:

```sh
python3 testing/linkcheck.py --root build/fs      # --all also lists the unresolved warnings
```

Every file a package's manifest names is read once:

| Line | Means |
|---|---|
| `FAIL undeclared` | An ELF file's `DT_NEEDED` resolves, as musl's loader resolves it (the object's `RPATH`/`RUNPATH` with `$ORIGIN`, then `etc/ld-musl-x86_64.path`), to a file owned by a package outside the consumer's transitive `depends`. musl, gcc and linux-headers are exempt. Add the owner to `depends` |
| `FAIL interpreter` | A script's `#!` interpreter or an ELF file's `PT_INTERP` under `/usr` (or `/bin`, `/sbin`, `/lib`) does not resolve to an executable, or `#!/usr/bin/env NAME` names a command on no `PATH` directory of the root |
| `FAIL openssl` | One process would map both `libcrypto.so.3` and `libcrypto.so.4`, which musl binds to whichever came first. The sets read are each object's own `NEEDED` closure, each Qt 5 plugin together with `libQt5Network.so.5`, and each Python extension module together with `_hashlib` and `_ssl`, except those of `python3-pyqt5`, whose pairing prints `WARN openssl` instead because it is [a known gap](../06-reference/known-gaps.md#a-pyqt5-program-that-also-uses-pythons-ssl-or-hashlib-can-crash) |
| `WARN python` | A `#!` names bare `python`. It runs whatever `python` the `PATH` finds; the script should name `python3` |
| `WARN unowned` | A `DT_NEEDED` resolves to a file no package owns |
| `WARN unresolved` | A `DT_NEEDED` the object's own search path does not find. A plugin can still load when its host has mapped the library, so it is counted, and listed with `--all` |

The declared closure is resolved per package over its phase's `PORT_REPO`, as `depdrift.py`
resolves it. Unlike `depdrift.py`, every undeclared owner fails, wherever it is installed. The
reason is that a dependency that only the build order supplied is one a removal or an update can
take away.

A library loaded only with `dlopen` is invisible to it. Exit status is 1 when a `FAIL` line was
printed. `70_image` runs it in `087_gates.sh`, and a failure stops the image.

### Links, launchers and rules

`testing/entrycheck.py` fails a built tree that carries a reference to nothing. Examples are a
link whose target is missing and a menu entry whose program is not installed:

```sh
python3 testing/entrycheck.py --root build/fs
```

| Line | Means |
|---|---|
| `link` | A symlink that resolves to nothing inside the root. A target under `/proc`, `/sys`, `/dev`, `/run` or `/tmp` is a run-time path and is not checked |
| `exec` | A desktop entry's `Exec=` (applications, autostart and the skel launchers) or a D-Bus service's `Exec=` whose program is not an executable in the root, by path or on the `PATH`. An entry whose `TryExec=` does not resolve is hidden by specification and is skipped |
| `icon` | A visible desktop entry (no `NoDisplay=true`, no `Hidden=true`) whose `Icon=` names no file, and no icon in any theme under `usr/share/icons` or in `usr/share/pixmaps` |
| `udev` | A `RUN`, `PROGRAM` or `IMPORT{program}` key in a udev rule whose program does not exist, by path or in `usr/lib/udev`. udev reports that at debug level only |

Every path is resolved against the root, never the host. Exit status is 1 when anything is
reported. `70_image` runs it in `087_gates.sh`, and a finding stops the image.

### Network interface names

`testing/netnames.sh` checks that a built tree's udev names network interfaces as
[Network interface names](../02-user-guide/administration.md#network-interface-names) states, so
that a NetworkManager profile tied to an interface's name still connects after an update:

```sh
make netnames                                        # build/fs
bash testing/netnames.sh <root>                      # another built tree; KDOS_NETNAMES_ROOT does the same
KDOS_NETNAMES_EUDEV=<pkg> bash testing/netnames.sh   # a test build of the eudev port over build/fs
```

It runs the tree's `udevadm test --action=add` against a fake sysfs that holds three cards, with
the checkout's `fs/etc/udev` in place of the tree's `/etc/udev`:

| Card | Name it must get |
|---|---|
| A virtio card behind PCI `0000:00:03.0`, in slot 3 | `eth0`, the kernel's |
| An e1000 at `0000:00:04.0`, in slot 4 | `ens4` |
| An e1000 at `0000:00:05.0`, in no slot | `enp0s5` |
| The e1000 in slot 4, with `net.ifnames=0` on the command line | `eth1`, the kernel's |

The names come from the eudev port: the naming scheme is compiled into `udevadm` and `udevd`, and
`79-kdos-net-name.rules` is in the package. So the check measures the eudev the tree holds, and a
change to the port shows only once that tree has it. `KDOS_NETNAMES_EUDEV` names the install
image of a test build of the port (its `$PKG`), whose `sbin/udevadm` and `lib/udev/rules.d` then
stand in for the tree's, which checks a recipe change before a build.

`udevadm` takes a device only under `/sys`, and only from a real sysfs unless
`UDEV_DEVICE_VERIFY_SYSFS=0`. The check therefore mounts the fake tree at `/sys` of a chroot into
the built tree, in a container of the builder image. The tree is mounted read-only and every
mount lands on a path it already has, so the run leaves nothing in it. Each card that gets
another name is a `FAIL` line, and the exit status is 1. Without a built tree or a container
engine the check says so and exits 0.

It does not cover the initramfs, which carries the same `udevd` and the same rules from
`/usr/lib/udev` (see
[The programs it carries](../03-architecture/boot-and-init.md#the-programs-it-carries)); only a boot shows the
name an interface ends up with.

### accountcheck.py

`testing/accountcheck.py` fails a root that carries an account the repository does not record, or
a [system account](../03-architecture/security-model.md#system-accounts) that can log in. Run it
from the repository root, which it reads for `fs/` and the port hooks:

```sh
python3 testing/accountcheck.py --root build/fs   # --tree <repo>; --self-test plants each fault
```

| Line | Means |
|---|---|
| `FAIL unrecorded` | An account of the root's `/etc/passwd`, or a group of its `/etc/group`, that is in neither `fs/etc/passwd` nor `fs/etc/group`, and that no `useradd` or `groupadd` creates in a port's `postinstall.sh` or in a boot script under `fs/etc/init.d`. A `useradd` records the group of the same name as well. Something else wrote such an account, typically an upstream install that runs `useradd` in the build chroot, whose `/etc/passwd` is the image's. No package removal takes it away |
| `FAIL login shell` | An account below uid 1000, other than `root` and `plasma-setup`, whose shell is not `nologin` or `false` |
| `FAIL password` | An account below uid 1000, other than those two, whose `/etc/shadow` hash does not start with `!` or `*`. An empty hash fails too. Checked only where the root's `/etc/shadow` is readable: root's on a built tree, anybody's in the repository |
| `FAIL hook shell` | A `useradd` in a port's `postinstall.sh` that passes no `-s /sbin/nologin`. useradd's default shell is `/bin/bash` |

`root` is the administrator. `plasma-setup` is the first-boot wizard's session account, which
`62_plasma-setup.sh` makes at boot with `/bin/sh` and SDDM logs in.

A finding is removed where it is made: a port whose install writes an account carries a patch that
stops it, as `libwebsockets` does. The file-system build step merges the account files and never
removes a line, so a rebuild does not take the account out of a tree that already holds it;
`userdel -R <root> <name>`, run as root, does, and removes its group with it.

Exit status is 1 when a `FAIL` line was printed. `testing/preflight.sh` runs it on `fs/`, and
`70_image` runs it in `087_gates.sh` on the image stage, where a finding stops the image. The
self-test runs `--self-test`, which builds a fixture tree with each fault planted and fails unless
every fault is reported and no clean entry is.

### firmwarecheck.py

`testing/firmwarecheck.py` fails a root whose network drivers request a firmware file that a
`firmware-*` port ships and the root does not hold. Firmware is the code a device needs loaded into
it before it works. A live session whose only link is such a card cannot fetch the file.

```sh
python3 testing/firmwarecheck.py --root build/fs   # --list prints each file found; --self-test
```

It reads every module under `drivers/net`, `drivers/bluetooth`, `net/` and `updates/` of
`/lib/modules` with `modinfo -F firmware`, and the root's `/usr/share/kdos/firmware-map` for the
port that ships each file.

| Line | Means |
|---|---|
| `FAIL missing` | A port ships the file and the root has it in neither `/lib/firmware` nor `/lib/firmware/updates`. Add the port to `ports/base`, move the file in the firmware ports' `fw_vendor` rule to a port the base holds, or excuse it with an `absent` line |
| `FAIL no …` | The root has no firmware map, or no module names a file. Nothing was compared |
| `-- no port ships …` | A file `linux-firmware` does not hold. A report, never a failure: a driver names every firmware version it accepts, and a kernel bump adds names |
| `-- the allow line …` | A line of the allow file that covers nothing any more. Remove it |

`testing/firmware.allow` holds the exceptions, one to a line, each with its reason: `absent <glob>
<reason>` for a shipped file the medium does without, `unshipped <glob> <reason>` for one
upstream does not hold, and `request <module> <path>` for a file a driver requests without
declaring it.

Exit status is 1 when a `FAIL` line was printed. `70_image` runs it in `087_gates.sh` on the image
stage, where a finding stops the image. Preflight runs `--self-test`, which plants each fault in a
fixture root and parses the allow file. It does not show that a card works: only a boot on the
hardware does.

## What is not tested

This section lists what the harnesses above do not cover. Read it before you take a green run as
evidence for one of these things.

**The build itself.** Nothing here tests the build
([How KDOS is built](how-kdos-is-built.md)), which takes hours and a container. The self-test runs
the orchestrator against a synthetic tree. That proves its logic. It does not prove that the
distribution builds.

**The memory daemon firing.** The memory daemon fires only under `testing/oomd-fire.sh`. That is a
rig run rather than a self-test block, because it needs a booted machine with real memory to
exhaust.

**The pack lane on the shipped ISO.** The pack lane (the
[import lane](../06-reference/glossary.md#lane), exercised by `packlane.sh` and `appsweep.sh`'s
pack lane) cannot run against the shipped ISO alone, because the packaging step bakes no
application packs into it. Nothing tests the lane until someone provides packs, and nothing tests a pack rollback on
a booted machine; see [The other harnesses](#the-other-harnesses).

**Parts of the login path.** The login screen, the lock screen, logout, suspend and VT switching
are driven by the [login flows](#the-login-flows). Their state is:

- Autologin, the lock screen, the refused suspend, VT switching and the tty-leak check have run on
  the rig against the live ISO and pass.
- The greeter and logout flows have run on the rig against an installed disk and pass.
- A resume from suspend is tested by nothing. Every rig display is virtio-gpu, where KDOS refuses
  suspend until a resume is measured on the kernel's driver (see
  [Known gaps](../06-reference/known-gaps.md#a-virtio-gpu-machine-is-offered-no-suspend)), and no
  rig configuration has another display.
- User switching is driven by no script. The rig can reach it and a person reads the photographs.

**KWin's effects and scripts outside the rig.** KWin's effects and scripts, the KDOS ones
included, are seen working only on the rig. In the development image they are installed and
linted, never run, because KWin needs a render device a container does not have. A photograph of
Phosphor mode needs `--gl`.

**Hover, tooltips and drags.** Nothing that runs unattended has hovered a button in Plasma.
`plasma-probe.sh` proves the panels are there, and the AT-SPI goldens prove what each KDOS page
says. Neither proves a tooltip, a hover state or a drag looks right. That is a person's job with
the rig.

**Colour.** A golden cannot see a colour. The accessibility tree carries roles, names and states,
not pixels, so a page drawn in the wrong colours dumps identically to a right one. The eight
accents are checked by the contrast floors on the generated schemes, not on screen.

**The pointer.** The pointer's own pixels are in no test. KWin draws the cursor, and a photograph
of a moving pointer is the only place to look at it.

## See also

- [Developing](developing.md): the build and iteration loops these fit into
- [How KDOS is built](how-kdos-is-built.md): the full build these harnesses let you avoid
- [Writing desktop software](writing-desktop-software.md): KDOS's Plasma code from the author's side
- [The C libraries](c-libraries.md): what the assertions cover
- [Build troubleshooting](build-troubleshooting.md): when preflight is not enough
- [Writing ports](writing-ports.md): recipes, sources and the pre-push hook
- [The ports catalogue](../06-reference/ports-catalogue.md): every port `test_runner.py` can build one at a time
- [Glossary](../06-reference/glossary.md): the terms this chapter uses
- [Known gaps](../06-reference/known-gaps.md): the full list of what does not exist

<!-- book-nav -->
---

*Part V — Building and developing, chapter 37.* Previous: [36. Writing desktop software](writing-desktop-software.md) · [Contents](../README.md) · Next: [38. The ports catalogue](../06-reference/ports-catalogue.md)
