# Status

This chapter says how mature each part of KDOS is, and what each verdict rests on. Read it when
you are deciding whether to try KDOS, what you can rely on once it is running, or where a
contribution would help most. It assumes the vocabulary of the
[Architecture overview](../03-architecture/overview.md); read that first if terms such as
*KWin*, *box* or *pack* are new.

Every status table below has three columns: the subsystem, a verdict, and the evidence. The
evidence is always something you can check yourself. It is one of these:

- a test in `testing/selftest.sh`, `testing/plasmatest.sh` or `testing/preflight.sh`;
- a recorded *fixture*, which is a frozen copy of the machine state a program reads, such as a
  `/proc` tree or a device tree;
- a script run on a booted image;
- daily use.

Where the evidence is weaker than the verdict suggests, the row says so. Other terms, such as
*lane* and *rig*, are defined in the [Glossary](glossary.md).

The companion chapter [Known gaps](known-gaps.md) lists what does not exist at all.

## Release line

The latest release of KDOS is **v0.2**. This tree builds the next one, 0.3, the Winter edition.

The system reads its version from `fs/etc/os-release` (`VERSION="0.3"`). A build of this tree
therefore calls itself `0.3+<commit>` until the `v0.3` tag is on its commit. A release build and
`ports/publish --release` both check the tag against that file: they refuse a tag that is not the
file's `VERSION_ID` with a `v` before it.

The v0.2 line is a desktop built on KDE Plasma 6.8, KDE Frameworks and KDE Gear (all but five
Gear modules, which cannot run here). Around it sit KDOS's own packaging, boxes, updates, daemons
and identity. Its interfaces are stable enough to describe, which is what this book does.

It comes with no support commitment, no migration guarantee between lines and no tested hardware
list: whoever runs it is the integrator. See [Why KDOS](../01-philosophy/why-kdos.md#the-trade).

The `v0.2` release on GitHub (`kunaldawn/kdos`, marked **Latest**) carries:

- the live ISO, cut into parts where it exceeds the size of one GitHub file;
- its signed `SHA256SUMS` and the release key;
- *KDOS from Scratch*, as a PDF and as HTML.

The ISO holds the [base](../03-architecture/packaging.md#the-base-image), the closure of
`ports/base`. Other releases on GitHub sit beside it:

- The `binhost-v0.2-<NN>` pre-releases carry every package the release built. A machine finds
  them through the release's signed index.
- The numbered `sources-<N>` pre-releases are the source archive described under
  [Host and packaging](#host-and-packaging). They carry no image.
- `v0.1` carries the v0.1 image.

v0.2 publishes no slot image (a whole system image for an A/B update). Its index names no `image/`
file, so it offers no image update and leaves a later release no image to make a delta from.

Downloading and installing the release is in
[Getting started](../02-user-guide/getting-started.md); how a release is made is in
[Developing](../05-developer/developing.md#cutting-a-release).

## Reading the verdicts

The verdicts, from most to least mature:

| Verdict | Means |
|---|---|
| Stable | Used daily, exercised by the test harness, and changes to it are additive |
| Beta | Complete and exercised under real conditions, but not across the range of cases it must handle |
| In progress | Works, and is incomplete or unexercised in the places the row names |
| Experimental | Present, and not to be relied upon |

## Overall maturity

This section gives the short answer for each large part of KDOS. The tables after it give the
detail, row by row.

**The host.** The host is the ports tree, the package manager, the build system and
reproducibility. It is the most mature part of KDOS and the most thoroughly checked, because it
produces every other part of the system. Its least exercised piece is the source archive. The
archive's index names 4,231 archived files, and its scripts and index are checked for soundness,
but no harness publishes to it or fetches from it end to end.

**The desktop.** The desktop is the least proved part. What is known about it:

- Plasma, KWin, the Frameworks and the Gear applications are upstream's, unforked, at the versions
  their recipes pin.
- KDOS's own parts of the desktop each carry a test suite, run in the development image. Those
  parts are the settings pages, widgets, KWin effects and scripts, the Discover backend, the
  runner and the graphical installer, together with the root daemons behind them.
- The ISO built from this tree boots under QEMU, with UEFI and software rendering, to the live
  account's Plasma session. There the shell, KWin, Dolphin, Konsole, Discover and System Settings
  with the KDOS Look and Boxes pages start and draw.
- Under QEMU's `-cpu host` on one AMD processor, the live session ran a desktop load of opening
  and closing applications, a browser and videos for about five hours over eleven boots
  with no crash and no hang (see
  [Known gaps](known-gaps.md#-cpu-host-has-been-soaked-on-one-amd-processor-only)).
- The login flows in `testing/flows/` that run on the ISO pass. They cover automatic login,
  locking and unlocking with the password, a refused suspend, switching to a text console and
  back, and no keystroke reaching a console. The two that need an installed disk, the password
  login at the greeter and logging out to it, pass on one with two slots, and so does the screen
  capture flow on plain and on virgl graphics.
- On the rig's GL display, which gives the guest a virgl GPU, Phosphor mode runs and an installed
  disk boots to the greeter; `testing/siteshots.sh` photographs both for kdos.dev.
- The update tray is described from its code and its tests, not from a running machine.

The rows below say which applies to each part.

**Packs.** The [pack lane](glossary.md#lane) runs from an installed pack to a composed box. It
works end to end on a booted machine that holds packs. The harness that exercises it reports each
skip with its reason rather than passing silently.

**Native applications.** The natively ported applications are mostly unproved.

- The lists of the userland phases, `40_lang` to `44_apps`, name 2,252 recipes for the languages,
  the system, the graphical stacks, the toolkits and the applications. Every source is fetched
  and hashed.
- On the live ISO under QEMU, Dolphin, Konsole, Kate, Okular, Discover, System Settings, KRunner,
  Welcome Center and the graphical installer start and draw, each photographed for kdos.dev.
- Every other application with an entry in the application menu has been started once from that
  entry on an image. None has been used beyond starting, and none has been installed from a
  published binhost under a harness (see
  [Known gaps](known-gaps.md#the-native-applications-have-been-opened-not-used)).

See [Applications and boxes](#applications-and-boxes) below.

**Staying current.** A package in the build tree is current when its recipe's `kp_recipe_hash`
equals the one recorded under `/var/lib/kpkg/db/.recipe/`. The next build rebuilds every package
that is not.

KDOS builds for x86_64 only.

## Host and packaging

The host is everything that builds and installs KDOS itself: the ports tree, `kpkg`, the build
orchestrator and the source archive. A *port* is one piece of software as this repository
describes it, and its *recipe* is the set of files that say how to build it. See
[Packaging](../03-architecture/packaging.md) and
[How KDOS is built](../05-developer/how-kdos-is-built.md).

| Subsystem | Status | Evidence |
|---|---|---|
| The ports tree | Stable | 2,519 recipes, 2,471 of them upstream ports on 102 shelves, listed by shelf in the [Ports catalogue](ports-catalogue.md). Preflight checks three things: that every recipe parses, that it sits where the layout says under a name no other port has, and that every dependency resolves |
| kpkg, the package manager | Stable | It has built the whole tree. The self-test builds and installs synthetic ports through it. It asserts ownership under merged `/usr`, the shared indexes a package feeds, and skip-if-installed comparing the recipe hash. A staged tree that breaks a packaging rule is refused with that rule's message |
| Reproducible packages | Stable | The self-test builds one synthetic port twice, the second time with umask `077`, `TZ=Asia/Kolkata`, `XZ_OPT='-e --check=sha256 -T1'` and a 300 MiB `XZ_DEFAULTS` memory limit. It requires the two packages to be byte-identical, owned by uid and gid 0 with epoch modification times, and equal to their tar recompressed on two threads with `xz -9 --block-size=32MiB`. It also installs the port through `kpkg install`, once with the deleted `xz -0` package and once with a kept cache that must match the `-9` bytes. Full-size ports are not rebuilt twice by any harness |
| The build system | Stable | It builds the distribution. The self-test drives `kdosbuild` headless over a synthetic two-phase tree: a build, a snapshot, a restore that resumes after it, plan narrowing (which suppresses snapshots and sets `KDOS_REPLAY`), a deliberate failure that stops the build without a snapshot, and the `--json` event stream. A second fixture checks that a chroot package phase runs no step for a port installed and current, and does run one for a forced, an edited (before the phase or during it) or an unfindable port. `kdosbuild --selftest` separately asserts the view geometry, the log classifier, the retry of a failed phase, the jobserver and the merge of `build/snapshots/timings.json`, with the machine each figure is filed under. The KDE ports of `43_toolkits`, `44_apps` and `50_desktop` have not been through a full build |
| Snapshots and plans | Beta | Used by every incremental build, and by the synthetic-tree run above. Layered snapshots have been through synthetic trees only. One is the self-test's three-phase fixture. The other is a ten-phase tree emulating the distribution's phases with package installs, in which every phase's restore, including after a restore into fresh inodes and after a retaken phase, matched the tree it came from entry by entry. No real build has written a layered set yet |
| Upstream sources | In progress | `ports/sources.idx` names 4,231 files archived in the `sources-<N>` releases: every recipe-hashed source git does not carry in a port directory, and files whose hash no recipe names. Preflight checks the scripts and the index; no harness publishes to or fetches from the archive |
| The pack format | Stable | Malformed footers, both footer formats, signature states and a flipped payload byte are each asserted by the library self-test |
| The binary host | In progress | Signing, the index and deltas are asserted against a synthetic port, and `kdos update` installing only what a signed index covers is asserted against a fixture binhost. `make build KDOS_MAKE_BINHOST=1` writes a signed one to `build/binhost/` with its release index, and `ports/publish --release` publishes it sharded across releases of at most 1,000 assets, the v0.2 binhost among them. The self-test asserts `kdos update install` against a fixture binhost: a port prebuilt, a port planned as a build here, a group by its members, an install into another root (prebuilt only), the installer's pending record, and a package whose origin is `source` counted as a build rather than looked for in the index. No machine has installed a port from the published binhost under a harness |
| Updates | In progress | The self-test signs a slot image, rebuilds it from a seed root and its delta, refuses a tampered one, carries a machine's configuration into an armed slot, writes a newer image into the inactive slot, and arms only a slot an acquire filled. The release index is asserted to split 2,001 files 1,000, 1,000 and 1 in path order, and to find a slot image through its sharded, signed form. It is asserted to be refused unsigned, signed by an untrusted key, edited, for another release, with no `releases` root, or naming a file of other bytes; a binhost index or manifest it does not name is never offered. `kdos-sysupdated` is driven over fixture slots the way Discover calls it, its API diffed against Discover's own. `kpkg fetch`'s archive-then-upstream order and its refusal of a copy with the wrong hash are asserted. The self-test also asserts that a slot image carries the base alone, and that a port installed on purpose which the release's binhost does not hold refuses the image lane before the slot is written unless it was built here. v0.2 publishes a binhost and no slot image, and there is no later release for an installed machine to update to, so no update from a published release has been applied on one; the image lane has run on an installed virtual machine from a signed local image only. See [Known gaps](known-gaps.md#the-update-path-has-not-been-run-against-a-published-tree) |
| The application catalogue | Stable | 95 applications and 2 datasets over 8 runtimes and 2 base packs, offered in 6 groups (15 `group` lines), none preselected, at a Debian snapshot and base image pinned to one date. 31 come from their publishers (9 GitHub `.deb` releases, 3 `.deb` URLs, 11 apt repositories, 8 archives), 14 of them proprietary. Boxed applications are updated with `kdos app update` and from Discover. Preflight checks the catalogue's rows against the tree. Applications are built on demand on the machine; the image carries the catalogue and no applications. Every application row has been installed in a box by the store lane of `appsweep.sh`, on a virtual machine with software rendering, and every row with a launcher started there; the 15 rows reached only through a command have none and were not started. None was used past its first window; what each publisher's row does is in [Known gaps](known-gaps.md#the-applications-from-their-publishers-have-been-opened-not-used) |

Four of the rows above are shortened. This is what each one rests on.

**The ports tree.**

- Of the 2,519 recipes, 0 are absent from the build tree's package database once a build has run
  every phase, and the database holds no name that no recipe gives.
- Every port is installed by a package phase, as a name on its list or as a dependency of one
  that no earlier phase installed: 15 by `20_selfhost` (its list names 9), 127 by `30_foundation`
  (its list names 138, 11 of them installed by `20_selfhost`), 22 by `31_compilers`, 190 by
  `40_lang`, 1,064 by `41_system`, 196 by `42_graphics`, 345 by `43_toolkits`, 425 by `44_apps`,
  99 by `50_desktop` and 2 by `60_kernel`. `python3 testing/phaseclosure.py` prints these figures,
  and `testing/bookcounts.py` fails on a recipe that no phase installs unless `ports/unbuilt` names
  it.
- On a built tree, you can list the absent names yourself. They are what `comm -23` prints when it
  compares the names of the directories holding a `kpkgbuild` (`ports/core/*/*/kpkgbuild` and
  `src/*/*/kpkgbuild`), sorted under `LC_ALL=C`, against `ls build/fs/var/lib/kpkg/db`.
- `testing/preflight.sh` checks each of these:
  - that every recipe parses as metadata, declares a name, version and release, has a `build.sh`
    that parses, carries the KDOS banner and names a hash for every source;
  - that every recipe sits on a shelf `ports/shelves` lists, under a name no other port has;
  - that every `depends` names a port that exists;
  - that every phase's list resolves to a dependency order;
  - through `testing/phaseclosure.py`, that every package phase from `30_foundation` on installs
    exactly the ports its list names, and that each port of `41_system` to `44_apps` is in the
    phase its closure gives it.

**Upstream sources.**

- `ports/fetch` (run by `make fetch`) resolves every recipe hash from the port directory, the
  cache `ports/.srccache`, the `kunaldawn/kdos` archive or upstream. It regenerates a port's own
  vendor bundle when none of those holds it.
- `ports/publish` uploads new sources and can freeze a release's hash list.
- `script/hooks/pre-push` is a check that git runs before a push. It refuses a push that breaks
  the ports layout, adds or changes a patch without a `Subject:` line, leaves either book failing
  `testing/docscheck.sh` or `testing/kfscheck.py`, names a hash the archive does not hold,
  checking every part of a file stored in parts, or pins in `ports/sdk.idx` an SDK its release
  does not hold. The pre-push hook runs only in a clone that has enabled it.
- `ports/sources.idx` is in format 2, so `make fetch` can take every file from the archive when
  neither the port directory nor the cache holds it, and asks upstream only when the archive gives
  no copy that verifies.
- Preflight checks that the four scripts (`ports/srclib.sh`, `ports/fetch`, `ports/publish` and
  the hook) parse, that git tracks no recipe-hashed archive, and that the ignore rules cover every
  source suffix. It also checks that the index holds every format-2 rule: its first line,
  well-formed lines, known shelf tags, one line per hash, unique asset names within a release, and
  hash order.

See [Packaging](../03-architecture/packaging.md#where-sources-come-from).

**The pack format.** The library self-test asserts four things:

- A footer with a wrong magic, an offset past the end of the file or too little file to hold it is
  refused.
- A pack whose footer declares format 1 (the current writer declares format 2) still opens,
  verifies and can be restamped, which rewrites its footer to the current format.
- An unsigned pack, an empty keyring and an untrusted key are three distinct answers.
- One flipped payload byte fails the hash before the signature is consulted.

**The binary host.**

- Signing, the index, the build-configuration match and package deltas are asserted against a
  synthetic port.
- The refusals asserted are an empty keyring, an edited index, a package whose hash moved, a
  tampered package and a signature from an untrusted key. A different build configuration is
  asserted to be "no match" rather than a refusal.
- The release's binhost gate is asserted to pass the binhost of the build that installed it. It is
  asserted to refuse a file of other bytes, an install with no recorded hash, a port of another
  recipe, a port missing and an install the binhost lacks. A port that links to a tree outside its
  directory, as `kdos-base-files` does to `fs/`, is asserted to hash the same in a commit as in the
  checkout.
- A delta is asserted to be smaller than its package, to reconstruct it byte for byte, and to
  leave nothing behind when tampered with.

See [Packaging](../03-architecture/packaging.md#the-binary-host).

## Boot and system

This section covers starting the machine, logging in, the two root slots that updates switch
between, an encrypted root, and the installer. See
[Boot and init](../03-architecture/boot-and-init.md) and [kinstall](../04-programs/kinstall.md).

| Subsystem | Status | Evidence |
|---|---|---|
| Boot and init | Stable | The ISO boots under QEMU to the live Plasma session. Preflight checks that the ISO script builds every boot path: BIOS and UEFI, from a disc (El Torito) and from a written stick (the partition table). It also checks that every program `fs/etc/inittab` names is on the image. The self-test draws both splash motions and checks that the command line picks one |
| The login | Experimental | `kdos-dm` runs SDDM's Wayland greeter, which SDDM calls experimental, and falls back to a console prompt; `kdos-session-wrapper` starts Plasma on the one session bus. elogind, turnstile and the user services are new to the image: the self-test runs the turnstile backend's start and stop order and the per-user timers. On the live ISO the login flows of `testing/flows/` pass: the automatic login opens an active Wayland session whose Plasma probe passes, and the lock screen, a console switch and a refused suspend each return to it. On an installed disk the probes of flows 02 and 03 pass: a password typed at the greeter opens a session by the `sddm` PAM service whose Plasma probe passes, a logout returns to the greeter, and a second password login from that greeter opens a session again. See [Known gaps](known-gaps.md#the-login-screen-runs-on-a-wayland-greeter-upstream-calls-experimental) |
| A/B root slots | In progress | The state machine is complete and asserted on the build host: each slot boots its own kernel, the menu follows the state, a bad update led by the menu rolls itself back after three boots, and on UEFI a candidate gets one boot through `BootNext`. A trial is kept only when both halves of its bless are in, the end of `rcS` and a Plasma session that stayed up, which `kdos-notice`'s and `kdos-sysupdated`'s self-tests assert. The installer makes and fills slot B on an LVM erase install. On an installed virtual machine with UEFI firmware, slot B's own kernel booted through `BootNext`, a menu-led trial confirmed, and a hung trial rolled back to the confirmed slot; with BIOS firmware a menu-led trial of an encrypted install confirmed. No physical firmware has run a trial; see [Known gaps](known-gaps.md#per-slot-kernels-have-been-booted-on-virtual-firmware-only) |
| Encrypted root | In progress | An unattended erase install of the two-slot layout with LUKS2 around the volume group boots in a virtual machine on UEFI and on BIOS firmware: the passphrase typed at the splash opens the container, slot A reaches a Plasma session, and a trial of slot B from the same container is confirmed. The initramfs unlock path is also exercised against stub tools, and rolling from slot B back to A is asserted on the build host to hand back A's container. The one-root encrypted layout and physical hardware have not been booted; see [Known gaps](known-gaps.md#an-encrypted-root-has-been-booted-only-on-the-two-slot-layout-in-a-virtual-machine) |
| kinstall, the installer | In progress | The terminal wizard installs, exercised on a disk by `testing/install-to-disk.sh`. `kinstall --dump probe` and `--dump plan` print what it sees and what it would run without installing anything. The self-test asserts the plan against saved answers, the event stream the graphical installer reads, the Plasma files it writes for the new machine and the A/B layout. Preflight checks that every filesystem it offers can be mounted by the initramfs. The graphical installer, `kdos-installer-gui`, has its QtTest suite and has not been run on a booted image |

## The desktop

This section covers what you see after you log in: Plasma itself, and the settings pages,
integration, updates, look and accessibility that KDOS adds to it. See
[The session](../03-architecture/session.md) and the chapters of
[The programs](../04-programs/README.md).

| Subsystem | Status | Evidence |
|---|---|---|
| Plasma, KWin and the Gear applications | Experimental | Upstream's, at Plasma 6.8.4, Frameworks 6.32 and Gear 26.12.0, each pinned by a recipe with its flags explained in its `kfs.md`. KWin carries three KDOS patches, and `plasma-workspace`, `libksysguard` and others carry their own. Built into the ISO, the live session starts under QEMU with software rendering, with the shell, KWin, Dolphin and Konsole running. `testing/plasma-probe.sh`, which checks that the session is whole, passes in the automatic-login flow. What the session costs in start-up time and memory is unmeasured; `testing/session-cost.sh` is the harness that measures it |
| KDOS's settings pages | In progress | Boxes, Firewall, Health, KDOS Look and System Versions each have a QtTest suite in `make plasmatest`, run against fake daemons that serve the same bus names. The root daemons behind them are asserted by the self-test |
| The Plasma integration | In progress | `kded-kdos`, the KDOS runner, `kdos-notice`, the library worker, the System Monitor plugin, the privacy and checklist widgets, Transcribe, the key card and the KWin scripts each have their tests: QtTest where they are Qt, the self-test where they are C (`kdos-runner` and `kdos-notice` are). `testing/defaultscheck.py` and `testing/xdgcheck.sh` read every KDOS default for a KDE program back, `testing/lnfcheck.py` holds the global themes and desks to what Plasma reads, and `testing/chordcheck.py` finds a chord bound twice |
| Discover and system updates | In progress | `kdos-discover`'s backend and notifier have QtTest suites over fixture catalogues and a fake `io.kdos.Slots1`. `kdos-sysupdated` answers a stock Discover's calls over fixture slots in the self-test. Discover starts on the live image and shows the catalogue, and opens with an "Update Issue" dialog there. No update has reached Discover on a booted image |
| Phosphor mode | Experimental | `kdos phosphor` is asserted to put back every key it changed but the effect's tuning, which it keeps. The KDOS motion effects have run in a headless KWin on software rendering with animations forced, which shows the motion and says nothing about its cost on a GPU. The CRT pass refuses software rendering and has not been seen. See [Known gaps](known-gaps.md#phosphor-mode-needs-hardware-opengl) |
| The `kdos` command | In progress | The self-test compiles `kdos-tools` and runs most of the 47 subcommands against fixtures or a fake session bus: `app`, `appid`, `backup`, `checklist`, `clone`, `cve`, `desk`, `doctor`, `hardware`, `help`, `hey`, `hostname`, `keymap`, `locale`, `march`, `menu`, `notify`, `panel`, `persist`, `phosphor`, `places`, `privacy`, `rebuild`, `remind`, `report`, `search`, `share`, `speech`, `theme`, `thumb`, `tiling`, `timezone`, `toggle` and `update` among them. See [The kdos command](../04-programs/kdos-command.md) |
| The theme system | Stable | `kdos-theme` generates every accent's colour scheme, editor theme, Konsole profile, qt5ct palette, wallpaper and greeter look at build time and fails the build on a scheme below its contrast floor. `kdos theme --audit` re-runs the terminal programs' generators and compares. The self-test requires an edited, a deleted and a stray file each to be caught and repaired, and an accent change in a session to move only what is KDOS's |
| Accessibility | Experimental | `testing/atspi/` dumps each KDOS surface's AT-SPI tree (the description of a window that a screen reader reads) and compares it with a committed golden on a booted image. `make atspi-selftest` checks the dump format on fixtures and loads every surface file, and no golden has been taken from an image yet. Orca has not been heard on one |

## Applications and boxes

This section covers the two kinds of application. A boxed application runs in a *box*, which is a
container for one application, and a *pack* is one application, runtime, base or dataset as a
single signed file. A native application is built from a recipe, as the rest of the host is. See
[Packs and boxes](../03-architecture/packs-and-boxes.md) and
[kdos-appbox](../04-programs/kdos-appbox.md).

| Subsystem | Status | Evidence |
|---|---|---|
| kdos-packd | Beta | The self-test runs `kdos-packd --fixture`, which solves and composes without mounting. It asserts the lowerdir order (application, runtime, base), signature verification, the refusal to compose a data pack into a box root, and that a store holding `<id>.kpack` and a kept `<id>-<version>.kpack` lists the installed one alone. On a booted machine that already holds packs, `testing/packlane.sh` installs a pack, mounts it read-only, composes a box and reports each skip with its reason. The image carries no packs, so they must be imported before that harness can pass. Rollback is not exercised by any harness |
| Boxes | Stable | One box per application. The self-test asserts that a box profile prints the podman flag behind every key, reports an unknown key by name, and says which keys it cannot enforce rather than reporting success. It asserts that a launch hands a box only its own sockets or does not start, and that a throwaway box gets one file, no network and nothing of the host |
| kdos-appbox | Stable | Every boxed launcher goes through it. The self-test asserts launcher generation from an image's desktop entries, that a boxed launcher is named with the app id KWin gives its windows, that a second box's launcher cannot collide with the default's, and that `kdos-appbox open` resolves a path to the program that opens it |
| Native applications | Experimental | 769 recipes in `43_toolkits` and `44_apps`, with their dependencies in `40_lang` to `42_graphics`. They run from the X11 client libraries, GTK, Qt 6 and 5, QtWebEngine, KDE Frameworks 6, WebKitGTK and wxWidgets up to the browsers, office suites, KDE Gear, creative, science, radio and CAD applications, games and emulators. Each is named in the list of the userland phase that builds it, `40_lang` to `44_apps`, in the file of its shelf. Every source is fetched and its hash recorded. Each is installed by the phase whose list names it, and each with an entry in the application menu has been started from that entry on an image; using them has not been measured. See [Known gaps](known-gaps.md#the-native-applications-have-been-opened-not-used) |
| kdos-boxsock | In progress | Every boxed client is tagged through it with the `security-context-v1` protocol (which marks a Wayland connection as coming from a sandbox), and KWin, through KDOS's `sandbox-policy.patch`, grants a box a global only when its profile names it. The self-test compiles it against the protocol; the patched KWin has not refused a box on a booted image |

## Daemons

A daemon is a program that runs in the background and serves other programs. These are the ones
KDOS writes itself. See [The daemons](../04-programs/daemons.md).

| Subsystem | Status | Evidence |
|---|---|---|
| kdos-powerd | Beta | The self-test asserts through `--explain` and a fixture `/etc` that root and `wheel` may change the firewall, the accent and the splash without a prompt, that anyone else is asked of polkit, and that a group whose name merely starts with `wheel` is not admitted. It also asserts the `io.kdos.Power1` face over a test bus |
| kdos-settingsd | In progress | The self-test keeps `hostname1`, `timedate1`, `locale1` and encrypted DNS in the files KDOS reads, over a fixture tree, with every consumer's call checked against the KDE 6.8.2 sources; the bus half runs only where sd-bus headers exist |
| kdos-sysupdated | In progress | See *Discover and system updates* above |
| kdos-energyd | In progress | Asserted against four recorded power and process trees: nested RAPL domains (the processor's energy counters, where one counter can include another) are not double-counted, a wrapped counter is handled, a boxed application's processes roll up to it, and exited processes are accounted separately. Its report reaches `kdos-energy` and System Monitor's KDOS sensors, and the readings are relative by design |
| kdos-mdnsd | In progress | Not a root daemon: it answers `.local` names for NetworkManager's dnsmasq, as `nobody`. The self-test (`testing/fixtures/mdnsd/drive.py`) runs its parser, answer builder and event loop against crafted packets (good ones and broken ones a resolver must refuse) and a fake avahi-daemon that answers, holds or hangs up, and also under the sanitizers when `CC` asks for them. It has not answered a lookup on a booted image under a harness; see [kdos-mdnsd](../04-programs/daemons.md#kdos-mdnsd) |
| kdos-oomd | Beta | Victim selection is asserted against three recorded trees, one arranged so that only the memory budget can produce the right answer, and one of them replayed with a `meminfo` at 80% available, where no process is chosen. It has fired on a booted image, in a virtual machine and on no physical hardware: `testing/oomd-fire.sh` on a 4 GB guest took `full` memory pressure (the kernel's PSI measure of time during which every task stalled) to 158 ms against a 150 ms trigger, and the socket went from `kills 0` to `kills 1, last: python3 (pid 1615, 3644 MB)`. No run has had to choose between several large processes, and the Plasma processes it protects have not been in a run |

## Libraries, tooling and documentation

This section covers what the rest of the system is built and checked with: the C libraries KDOS
writes, the tests, the virtual-machine rig and this book.

| Subsystem | Status | Evidence |
|---|---|---|
| The C libraries | Stable | 9 libraries, compiled with warnings as errors, with one shared assertion program (`src/libs/selftest.c`) and a check that every consumer still compiles against them. The suite can be run under the address and undefined-behaviour sanitizers with `CC="cc -fsanitize=address,undefined -g" testing/selftest.sh`; see [The C libraries](../05-developer/c-libraries.md) |
| The test harness | In progress | 77 preflight checks, 154 self-test blocks, the Qt suite in `make plasmatest`, 34 recorded fixture sets, seven login flows, five on the live ISO and two on an installed disk, and a screen capture flow, all of which pass. The rig's Plasma harnesses (`make session-probe`, `make shots`, `make atspi`) have not been run against an image of this desktop |
| The QEMU rig | Stable | Drives a real session, photographs it, and runs scripts inside the guest |
| The documentation | In progress | This book. Structural facts are taken from the tree; some measurements, such as the `kdos-oomd` run above, are quoted rather than re-taken. See [Known gaps](known-gaps.md#documentation) |

Some shipped programs carry no verdict here.

Four have none because no harness exercises their behaviour:

- the box init `kdos-boxinit`;
- the boot splash `kdos-splash` as it runs at boot, which the self-test replaces with `true` when
  it runs the initramfs;
- the terminal demo `kdos-bb`, described in [kdos-bb](../04-programs/kdos-bb.md);
- the Welcome Center pages, of which only the rules of the Make It Yours page's group list have a
  test.

The icons, wallpapers, sounds, login theme and add-ons (`kdos-icons`, `kdos-wallpapers`,
`kdos-sounds`, `kdos-sddm-theme`, `kdos-addons`) are artwork and carry no verdict.

## Scale

These are the sizes of the tree. Use them to check a claim made elsewhere in the book. Each row
gives the command or source location that produced it: run the command at the top of a clean
checkout and you should get the same number.

| Measurement | Value | Command |
|---|---|---|
| Port recipes | 2,519 | `find ports/core src/system src/art src/desktop src/daemons -name kpkgbuild \| wc -l` |
| — in `ports/core` | 2,471 | `find ports/core -name kpkgbuild \| wc -l` |
| — in `src/system` | 10 | `find src/system -name kpkgbuild \| wc -l` |
| — in `src/art` | 8 | `find src/art -name kpkgbuild \| wc -l` |
| — in `src/desktop` | 23 | `find src/desktop -name kpkgbuild \| wc -l` |
| — in `src/daemons` | 7 | `find src/daemons -name kpkgbuild \| wc -l` |
| Shelves | 102 | `grep -cvE '^(#\|$)' ports/shelves` |
| Archived source files | 4,231 | `grep -cE '^[0-9a-f]{64} ' ports/sources.idx` |
| Native groups | 26 | `grep -c '^group ' ports/groups` |
| Catalogue applications | 95 | `grep -c '^app ' src/system/kdos-appbox/catalogue` |
| Catalogue datasets | 2 | `grep -c '^data ' src/system/kdos-appbox/catalogue` |
| Catalogue runtimes | 8 | `grep -c '^runtime ' src/system/kdos-appbox/catalogue` |
| Catalogue base packs | 2 | `grep -c '^base ' src/system/kdos-appbox/catalogue` |
| Catalogue `group` lines | 15 | `grep -c '^group ' src/system/kdos-appbox/catalogue` |
| Catalogue groups | 6 | `awk '$1=="group"{print $2}' src/system/kdos-appbox/catalogue \| sort -u \| wc -l` |
| Kernel | 7.3.9 | `grep '^version' ports/core/*/linux/kpkgbuild` |
| C libraries written here | 9 | `ls -d src/libs/*/ \| wc -l` |
| `kdos` subcommands | 47 | the verbs `kdos_dispatch()` in `src/system/kdos-tools/kdos.c` answers, counting `help` and each spelling once |
| Names `kdos-tools` answers to | 12 | the `TOOLS[]` table in `src/system/kdos-tools/main.c` |
| Names `kpkg` answers to | 5 | the `TOOLS[]` table in `src/system/kdos-kpkg/main.c` |
| KDOS settings pages | 5 | `ls -d src/desktop/kcm-kdos-*/ \| wc -l` |
| Qt test suites | 19 | `ls -d src/desktop/*/tests/ \| wc -l` |
| Accents | 8 | the `KCOL_SCHEMES` macro in `src/libs/libkcolor/kcolor.h` |
| Build phases | 13 | `ls -d script/phases/*/ \| wc -l` |
| Preflight checks | 77 | `grep -c '==>' testing/preflight.sh`, less the one that builds `kpkg` |
| Self-test blocks | 154 | `grep -c '^echo "==>' testing/selftest.sh` |
| Recorded fixture sets | 34 | `ls -d testing/fixtures/*/ \| wc -l` |
| Distinct `KDOS_*` variables read | 232 | the command below |

The variable count takes two sets of names and counts each name once. The first set is the
`getenv("KDOS_*")` calls under `src/`. The second is the `$KDOS_*` references in the build
scripts, the sources, the root filesystem, the harnesses, the source-archive scripts and the
`Makefile`. This command prints the count:

```sh
{ grep -rhoE 'getenv\("KDOS_[A-Z0-9_]+' src | sed 's/getenv("//'
  grep -rhoE '\$\{?KDOS_[A-Z0-9_]+' script src fs testing ports/fetch ports/publish \
      ports/srclib.sh ports/update Makefile | sed 's/^\${\{0,1\}//'
} | sort -u | wc -l
```

## See also

- [Known gaps](known-gaps.md) — what does not exist at all
- [Testing](../05-developer/testing.md) — what each harness proves, and what it cannot
- [Why KDOS](../01-philosophy/why-kdos.md) — the trade this chapter measures
- [How KDOS differs](../01-philosophy/how-kdos-differs.md) — the choices whose maturity this chapter rates
- [How KDOS is built](../05-developer/how-kdos-is-built.md) — the build the host rows describe
- [The ports catalogue](ports-catalogue.md) — every recipe counted under *Scale*, by shelf

<!-- book-nav -->
---

*Part VI — Reference, chapter 44.* Previous: [43. Known gaps](known-gaps.md) · [Contents](../README.md) · Next: [45. Glossary](glossary.md)
