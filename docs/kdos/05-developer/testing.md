# Testing

A full build takes many hours. This chapter shows how to find out whether a change works without
waiting for one. The tools are under `testing/`. Read [Developing](developing.md) first, for the build
they fit into.

Two commands catch most mistakes, and need neither a build nor a container:

```sh
testing/preflight.sh     # the wiring of the tree: two to three minutes
testing/selftest.sh      # the C libraries, daemons and programs: a few minutes
```

`make check` runs these two and every other check that needs no build. Run it before you push. The Qt
code has a suite of its own, [`plasmatest.sh`](#plasmatestsh), and what only a running desktop can
show is checked on [the rig](#the-qemu-rig), a virtual machine that boots the real image, drives it and
photographs it.

## Which one to run

| You changed | Run |
|---|---|
| A recipe, a phase list, or anything under `script/` or `fs/` | `testing/preflight.sh` |
| A library, a daemon or a C program of KDOS's own | `testing/selftest.sh` |
| A parser | `CC="cc -fsanitize=address,undefined -g" testing/selftest.sh` |
| A Qt port, a QML file, a Plasma package or the SDDM theme | `testing/devdeps-image.sh plasmatest <port>` |
| A default KDOS gives a KDE program | `make defaultscheck xdgcheck`, then its row in `testing/fixtures/defaultscheck/defaults.tsv` |
| A shortcut, a window rule or the default applications | `testing/preflight.sh` |
| The controls or labels of a KDOS window | `testing/atspi/headless.sh <surface>` in the development image, then `make atspi` |
| NetworkManager, `dnsmasq` or encrypted DNS | `testing/netcheck.sh`, in a development image with the rebuilt ports |
| A recipe's sources | `make fetch-check` |
| A recipe, a patch, a `kfs.md`, or a file *KDOS from Scratch* includes | `python3 testing/kfscheck.py`, then `make book-stamp` |
| A page of either book | `bash testing/docscheck.sh`, `python3 testing/anchorcheck.py`, `python3 testing/booknav.py` |
| The chapters themselves: added, removed or moved | The contents in `docs/kdos/README.md`, then `python3 testing/booknav.py --write` |
| `site/`, `README.md` or a fact the site states | `make site`, then `make sitecheck` |
| A verb, an option, an exit status or a shell completion | `python3 testing/clicheck.py` |
| A row of the box catalogue | `python3 testing/catcheck.py --rows <id>` |
| The version of the kernel | `testing/kconfigdiff.py`, on the two unpacked kernels |
| The build flags, `kpkg`'s verbs, an update format, the boot menu, or anything else an installed machine reads from the next release | `testing/rclanes.sh build/rc` after the build, then `make updatecompat` |
| Something only a running session shows | `testing/quick.sh`, then the rig on a real ISO |
| The login, the start of the session or a session daemon | `make session-probe`, and [the login flows](#the-login-flows) |
| Flatpak, the portals or `kdos doctor`'s Flatpak section | `testing/flatpak-check.sh` |

After a build, these read the finished tree. Run them as root or from a container:

| You changed | Run |
|---|---|
| A recipe's flags, `depends` or installed files | `make linkcheck`, `make entrycheck`, `make debuginfo` |
| A Python port, its `runtime =`, or `ports/buildonly` | `python3 testing/pyimports.py` |
| Anything, before you build a phase with `--port-jobs` | `make depdrift` |
| `fs/etc/udev` or the `eudev` port | `make netnames`, then a boot that lists `ip -br link` |

[Make targets](developing.md#make-targets) lists the targets. `make check` leaves out the sanitized
self-test, `make selftest-asan`, and `make plasmatest`, which needs the development image.

## What each tool proves

Use this table to judge how far you can trust a green run. None of these tools proves that the build
works: only a build does.

| Tool | A pass means | It does not show |
|---|---|---|
| `preflight.sh` | Every name, option and path the build relies on exists, and every script parses | That anything works |
| `selftest.sh` | The C code compiles and behaves, against recorded data and stand-in services | That the system boots |
| `plasmatest.sh` | Every KDOS Qt port builds, passes its tests and loads | That a page looks right |
| `defaultscheck.py`, `xdgcheck.sh` | KDE programs read the defaults KDOS means to give | That the program obeys the key |
| `vnc-shot.py` | A real session did this, in a photograph | What the renderer in use cannot draw |
| `plasma-probe.sh` | The session has its processes, services, panels and windows | That they are usable |
| `flows/` | Login, logout, lock, VT switching and screen capture work | A resume from suspend |
| `session-cost.sh` | The time to the panel and the memory at idle | Hardware other than the rig's |
| `atspi/` | No KDOS window's accessibility tree changed, and every control has a name | That it is laid out well |
| `quick.sh` | A changed component behaves in a booted session | Anything about the shipped image |
| `docscheck.sh`, `anchorcheck.py`, `booknav.py` | The books' links, contract, limits and footers hold | That a page is true |
| `kfscheck.py` | *KDOS from Scratch* matches the recipes | That a note is still true |
| `clicheck.py` | Commands answer help and mistakes alike, and completions match them | That a verb does what it says |
| `catcheck.py` | Every catalogue row can be built from its pinned sources | That the application runs |
| `updatecompat.sh` | The published v0.4 update client takes this release | That the updated machine boots |
| `install-to-disk.sh` | The installer installs, and what it wrote | That the result boots, until you run its second half |
| `bios-boot.sh` | The image boots with no UEFI firmware | Anything about UEFI |

## preflight.sh

Preflight finds the mistakes that would otherwise stop a build after hours: a missing port, a
misspelt option, a script that does not parse.

```sh
testing/preflight.sh
```

Each check has a `==>` line. A failure names the file to look at, and the last line is
`preflight clean` or the number of problems. It exits 1 when anything failed.

Some checks read `build/fs`. Without one they print `skipped — no build tree`, or say which smaller
check they made from `fs/` and the recipes. A `build/fs` that is only partly built counts as a tree,
and what it lacks is reported.

| Group | What is checked |
|---|---|
| Layout | Every port is at `ports/core/<shelf>/<name>/` or `src/<area>/<name>/`, its shelf is in `ports/shelves`, its directory has its `name =`, and no two ports share a name |
| Packages | Every listed or depended-on name is a port. Each package phase from `30_foundation` on [installs exactly its list](build-system.md#every-phase-installs-exactly-its-list). Ports made from one tarball agree on its version. `ports/base`, `ports/buildonly` and `ports/groups` name real ports |
| Release sets | KDE Frameworks, Plasma, Gear and the Qt 6 modules are each at one release |
| Recipes | Each parses and has its banner, `description`, `homepage`, SPDX `license`, `sha256` and a catalogue row with the same description. No `build.sh` edits a file in place. A new or changed patch has a `Subject:` line |
| Build options | Every meson option passed is one the port defines. Go binaries are stripped, and `pip install --root` passes `--ignore-installed` |
| Sources | Every source file of a KDOS port is compiled by its recipe. No fetched archive is tracked by git, and `ports/sources.idx` is well formed |
| The session | No systemd unit and no X server configuration ships. SDDM's greeter runs on Wayland. Every program `inittab`, an init script or the About page runs is on the image |
| Plasma packages | Metadata, shortcuts, window rules, desk layouts and default applications parse, and name things that exist |
| Accounts and permissions | `/etc/shadow` is private, polkit and udev rules belong to root, no system account can log in, and [account numbers](build-system.md#account-numbers) agree |
| Shell | Every shipped and build script parses, and what it sources or names exists |
| Toolkits and colours | KDOS's code links only what [its area allows](../01-philosophy/principles.md#the-desktop-is-kde-plasma), and takes every colour from a role |
| Shipped data | The `/etc` lists of earlier releases are current, handlers and menu entries exist on the image, and every `kdos-*` command has a manual page. A menu entry that reads as a server or a diagnostic needs a line in `testing/visible-entries.allow` |
| Terminal tools | Every character they draw is one the console font holds, and labels are never drawn in a fill colour |

Three of these need an explanation when they fail:

- **A source file nothing compiles.** The self-test compiles every file in a directory, so it does not
  notice a file that `build.sh` forgets. Name the file in the recipe or its `CMakeLists.txt`.
- **A KDE port at another release than its family.** Such a tree builds and then fails at run time.
  [Bump the whole family](developing.md#rebuilding-one-thing).
- **A colour literal in `src/desktop`.** No accent, light or dark switch or Phosphor mode can reach
  it. Read the colour from `Kirigami.Theme` in QML and from `KColorScheme` in C++.

### The desktop's defaults

KDOS's defaults for KDE programs are in `/usr/share/kdos/xdg`, the last directory of
`XDG_CONFIG_DIRS`. `/etc/xdg` comes earlier and belongs to the machine's owner, so a key set there
wins, and an update never collides with an edited file. These scripts hold that arrangement:

| Script | Checks |
|---|---|
| `defaultscheck.py` | Each row of `testing/fixtures/defaultscheck/defaults.tsv` reads back as it says. `--kreadconfig CMD` reads with the real `kreadconfig6`, and `--root build/fs` reads a built tree |
| `xdgcheck.sh` | `/etc/xdg` holds only the files that must be there, and a login gets the directories in the right order |
| `chordcheck.py` | No shortcut KDOS ships is bound twice, counting KDE's and fcitx5's own. `--live` reads a running session |
| `mimecheck.py` | Every application the default-applications lists name is installed, and the lists are well formed. An application whose tarball is not fetched is reported, and fails only with `--strict` |
| `monofont.py` | The monospace font covers what KDOS promises, in cells of one width, with `0`, `1`, `l` and `I` distinct. By hand: `--root build/fs`; it needs fontTools |
| `aboutcheck.sh` | Each program behind the About page prints its two lines in under 100 ms. One that prints fewer stops System Settings. By hand: on a booted machine, or with `--root` in a chroot |
| `lnfcheck.py` | The global themes hold only what Plasma reads, with a splash, a layout and previews; the Plasma style's pictures have their parts, and no Discover category has a file-type icon. `--tree build/fs` also checks that a built tree has every icon KDOS names |

Preflight runs `chordcheck.py`, `mimecheck.py` and the About programs. `make check` runs the others
by their targets, and the self-test proves `monofont.py` on a font made to fail.

## selftest.sh

The self-test compiles the libraries in `src/libs/`, the daemons and every C program of KDOS's own
with your compiler, and runs their assertions. It needs no container and no network.

```sh
testing/selftest.sh
```

Each block has a `==>` heading. Warnings are errors. A block whose library or tool your machine lacks
is skipped by name, so read the skips before you trust the result.
[The development image](#the-machine-where-nothing-is-skipped) skips almost nothing.

Besides the libraries it covers:

- the package manager and the update client: reproducible packages, the
  [package lint](../03-architecture/packaging.md#the-package-lint), signatures, deltas, the binhost,
  the A/B slots with their rollback, and the files the slots share;
- the build orchestrator, on a small synthetic tree: failure and retry, snapshots, `--port-jobs`;
- the installer: its plan, its answer file, every page of the terminal wizard, an install beside
  another system, and a repair;
- the daemons and the polkit rules, each answering on a private bus;
- boxes, packs and launchers;
- the `kdos` command in a made-up Plasma session, its `--json` output, and the credits that the About
  window shows.

When you remove the last shipped caller of something, remove its assertions too. A test of code that
nothing ships reports green about nothing.

### Run it sanitized when you touch a parser

```sh
CC="cc -fsanitize=address,undefined -g" testing/selftest.sh      # or: make selftest-asan
```

The two sanitizers report a read past a buffer or an overflowing size that a plain run takes for a
pass. The suite must stay clean under both. Leak checking is on only for the library assertions,
because the programs keep what they have parsed until they exit.

### TMPDIR

Use a short `TMPDIR`, and not a symbolic link. Several programs under test hold a path in a buffer of
fixed size, so a path of more than about 170 characters fails blocks that have nothing wrong.

If you add a block that binds a socket, put the socket under `$SOCKD`, a short directory the suite
makes in `/tmp`. A Unix socket's path has at most 108 bytes.

### The cached host helpers

`ports/.kpkgbin/`, `ports/.portup` and `ports/.portup-tools/` hold compiled helpers, which run only
with the C library they were built against. After a run in a container, delete them from a container
before you run on your machine. Otherwise the suite says that the version checker reproduced no
outcome, which looks like a defect of the checker. See
[Where the build puts things](developing.md#where-the-build-puts-things).

### Reading pkgstore-check.log

A build with `KDOS_PKG_STORE=check` rebuilds every port the
[package store](../03-architecture/packaging.md#check-mode) would have reused, and writes those that
came out differently to `build/logs/pkgstore-check.log`:

```text
<port> <key12> stored=<sha256> built=<sha256>
  - <mode>  <sha256 or link target>  <path>     the stored package's member
  + <mode>  <sha256 or link target>  <path>     the rebuilt one
```

An empty or missing log means that everything was the same. At most ten files are listed for a port.

- **A file that differs every time**, such as one with a date in it, is a defect of the port. Confirm
  it with `kpkg verify --repro <port>`. `linux`, `libcamera` and `python3` are
  [known to do this](../06-reference/known-gaps.md#building), and the ports above `python3` then have
  nothing to be compared with.
- **A port that differs only after a change elsewhere** usually has an undeclared dependency. Its own
  log says `<port> links <owner> without declaring it`.

## plasmatest.sh

This suite builds and tests KDOS's Qt code: its System Settings pages, widgets, KWin plugins,
Discover backend, windows and installer. It needs the [development
image](#the-machine-where-nothing-is-skipped), and refuses to run anywhere that lacks a library.

```sh
testing/devdeps-image.sh plasmatest                    # every port
testing/devdeps-image.sh plasmatest kcm-kdos-boxes     # one port, and the ports it is generated by
make plasmatest PLASMATEST_ARGS=--selftest             # inside the image: the suite on its own fixtures
```

It has four stages, and each fails by itself:

1. **Build and QtTest.** Each port is built by its own `build.sh` with its tests switched on, and the
   tests in `src/desktop/<port>/tests/` run with no screen and a session bus each.
2. **Plugins.** Every plugin is loaded. Plasma drops a broken plugin without a word, so a missing
   symbol shows here.
3. **Packages.** Every Plasma package is installed into a scratch directory with `kpackagetool6`.
4. **qmllint.** Every QML file is linted, and every finding fails, except names that exist only at run
   time. Import a module that only its host program registers, such as `org.kde.kwin`, under an alias:
   `import org.kde.kwin as KWinComponents`. An applet's QML reads its own C++ class through
   `Plasmoid as <Alias>.<Class>`.

`--keep` leaves the scratch tree and prints where it is.

A KWin effect is only linted and installed here, because KWin needs a graphics device that a container
does not have. See it working on the rig.

## Fixtures

A **fixture** is recorded system state, or a stand-in for another program, that a program under test
reads instead of your machine. They are under `testing/fixtures/`, one directory for each subject:
`oomd` holds recorded process trees, `kdos-command` a made-up Plasma session, `portup` the answers of
upstream sites, `accounts` and `slotdata` the files of installed machines.

To add one, record the state and point the program at it, through the variable or option it has for
that. A stand-in for a D-Bus service is a separate process on a private bus, because one compiled into
the test hides the mistakes that only a real conversation shows.

**Then break the thing the fixture guards, and watch the check fail.** A check that cannot fail proves
nothing. The fixtures of a preflight check hold a bad case for this, and the check runs on it first.

A few fixtures are a test of their own. `testing/fixtures/slotdata/run.sh <binaries> <scratch>` checks
that the files two slots share are copied, continued after a power loss and never overwritten. The
self-test runs it, and `<binaries>` is a directory with the programs it compiled.

## The machine where nothing is skipped

The *development image*, `kdos-devdeps`, is the KDOS SDK with this tree's own Qt, KDE Frameworks,
Plasma and other libraries installed over it. Both suites run whole in it.

```sh
testing/devdeps-image.sh                       # build the image, then run selftest.sh in it
testing/devdeps-image.sh plasmatest [ports]    # the Qt suite
testing/devdeps-image.sh -- <command…>         # anything else, with the checkout at /kdos
```

It installs packages from a [binhost](../06-reference/glossary.md#binhost), so you first need a build
made with `KDOS_MAKE_BINHOST=1`. **Each package must match its recipe in the checkout.** When one does
not, the run stops and names it. Rebuild it with
[a narrow build](developing.md#rebuilding-one-thing) and `KDOS_MAKE_BINHOST=1`.

| Variable | Means |
|---|---|
| `KDOS_DEVDEPS_BINHOST` | The binhosts to search, separated by spaces; `build/binhost` by default |
| `KDOS_SDK` | The SDK image to start from, instead of the one `ports/sdk.idx` pins |
| `KDOS_DEVDEPS_IMAGE` | The image's tag, `kdos-devdeps:latest` by default. Give each checkout its own when two build at once |

`testing/devdeps` names the ports. When a recipe under `src/desktop` or `src/art` gains a dependency,
add it there if preflight says that the list does not cover it. A build tool from `ports/buildonly`
must always be named there itself.

The container is not privileged, so the blocks that mount something are still skipped. To run those
too:

```sh
docker run --rm --privileged --pull=never -v "$PWD":/kdos -w /kdos kdos-devdeps:latest \
    bash testing/selftest.sh
```

## Running a shipped program without booting

`build/fs` is a complete system, so a program in it that only reads a file and writes text can be run
at once:

```sh
docker run --rm --pull=never -v $PWD/build/fs:/rootfs -v /path/to/inputs:/rootfs/tmp/in:ro \
    "$(script/lib/sdk.sh builder)" chroot /rootfs /bin/sh -c 'w3m -dump /tmp/in/page.html'
```

There is no `/proc`, no `/sys` and no session, and a program that tries to make a namespace is
refused. Anything that needs one of these needs the rig.

**Whatever the program writes stays in `build/fs`, and ships on the next ISO.** Mount inputs read-only
under `/tmp`, clean up afterwards, and run `testing/preflight.sh`, which reports a stray file at the
top of the tree.

## The QEMU rig

The rig boots a real KDOS image in QEMU, works it with keys, pointer and commands, and photographs the
screen. Your machine needs `/dev/kvm` and a container engine, and no QEMU of its own.

```sh
testing/rig-image.sh          # builds kdos-qemu-py:latest; needs the network, once
docker run --rm --device /dev/kvm -v $PWD:/kdos -w /kdos kdos-qemu-py:latest \
    python3 testing/vnc-shot.py --audio --size 1920x1080 --dismiss-picker \
    --cmd 'systemsettings kcm_kdos_boxes' --sleep 4 --shot build/shots/x.png
```

This opens one System Settings page and photographs it. The steps run in the order you give them, so
one boot can take many pictures. The ISO it boots is `build/iso-build/kdos.iso`, or what `--iso` names.

**The picture is a raw PPM whatever its name says.** Convert it before you open it. Then look at it
enlarged: a picture of the whole screen hides most defects.

### The readiness gate

No step runs until the guest is ready. `--until` chooses what the rig waits for:

| `--until` | Waits for |
|---|---|
| `plasma` (the default) | The Plasma shell on the session's bus, and the end of the splash |
| `greeter` | The login screen, drawn and ready for a password: an installed disk with no automatic login |
| `shell`, or `--no-session` | The root shell on the serial console only |

When the gate does not pass within `--gate-timeout` seconds, 300 by default, the run fails and prints
the processes and the session's log.

The first login opens Welcome Center with the desk picker over the desktop. Put `--dismiss-picker`
before the first `--shot`.

### The flags

Steps, in the order they run:

| Flag | Does |
|---|---|
| `--shot <file>` | Photograph the screen |
| `--burst N,GAP,PREFIX` | Photograph it `N` times, `GAP` seconds apart, into `PREFIX-001.ppm` and on. The rig manages about two frames a second at 1920×1080, and one with `--gl` |
| `--cmd <cmd>` | Start a program in the session, and do not wait for it |
| `--root-cmd <cmd>` | Run a command as root on the serial console, wait, and print its output |
| `--root-script '<file> [args]'` | The same with a script from your machine. The run ends with status 3 when it fails |
| `--keys <keys>` | Tap a key, such as `meta_l` |
| `--chord <keys>` | Hold the modifiers and tap the key, such as `meta+shift+t`. Use this for anything with two modifiers |
| `--type <text>`, `--text <text>` | Type with, or without, Return at the end |
| `--mouse X,Y`, `--click X,Y[,BTN]` | Move the pointer; click there with button 1, 2 or 3 |
| `--drag X1,Y1,X2,Y2[,BTN]` | Press at the first point and release at the second |
| `--sweep X1,Y1,X2,Y2[,N[,MS[,BTN]]]` | The same at the speed of a real mouse: `N` moves, `MS` milliseconds apart |
| `--press X,Y[,BTN]`, `--release [X,Y]` | A drag held open across steps, to photograph it half way |
| `--hold-keys <keys>`, `--release-keys` | Keys held across steps, to photograph Alt+Tab's window list |
| `--sleep <s>` | Wait |
| `--wait-lit [s]` | Wait up to `s` seconds (60) for a screen that is neither black nor a text console. The run ends with status 3 when it stays dark |
| `--dismiss-picker [s]` | Close Welcome Center once it opens |

The machine, and the run:

| Flag | Does |
|---|---|
| `--size WxH`, `--mem <size>`, `--cpu <model>` | The screen, `1280x800` by default; the memory, `4G`; the processor, `host` |
| `--gl` | Draw with OpenGL. Phosphor mode needs it. Pass `--device /dev/dri` to the container |
| `--audio` | A sound card for playback. Without it every sound path is untestable |
| `--seabios` | Boot with a legacy BIOS |
| `--no-net`, `--nic MODEL` | No network card, or another one: `virtio-net-pci` by default, `e1000`, `e1000e`, `igb`, `rtl8139`, `vmxnet3`, `usb-net` |
| `--disk <qcow2>`, `--disk-if nvme` | Attach the disk an installation writes to, as `/dev/vda`, or as `/dev/nvme0n1` |
| `--no-cdrom`, `--boot-disk` | Boot the disk without the ISO, or with the ISO still attached |
| `--data-disk <file>` | Carry a large file into the guest, as a raw disk. The disk is padded to whole sectors, so cut the file to its length there |
| `--scratch <file>` | Bring files out: the guest writes a tar onto this raw disk |
| `--usb <file>` | Attach an image as a USB 3 stick: to boot from, or to test removable disks. Use `--data-disk` for a plain file, or the desktop reacts to a new stick |
| `--allow-disk-growth` | Install even if the qcow2 could fill your disk. Without it such a run is refused |
| `--spice`, `--spice-port <n>` | Serve the display over SPICE too, on port 5930 |
| `--venus` | Ask for Vulkan as well as `--gl`. It does not work on an NVIDIA host |
| `--user <name>` | The session's account, `kdos` by default |
| `--root-password <pw>` | What an installed system's serial login asks; `kdos` by default |
| `--console-cmd <text>`, `--console-login USER[:PW]` | Log in on `tty2` and type this, before any step |
| `--wait <s>` | Seconds to settle after the gate, 4 by default |
| `--soak <s>` | Let the session run on after the last step, before the picture `--out` names, which is taken only when no `--shot` was given |
| `--script-timeout <s>` | How long a `--root-cmd` or `--root-script` may take, 900 by default |
| `--key-delay <s>` | The gap between typed keys, 0.1 by default; 0.5 is a person's pace |
| `--serial-log <file>`, `--vnc-port <n>`, `--keep` | The console's log, `/tmp/kdos-serial.log`; the port, 5909; leave QEMU running |
| `--print-qemu` | Print the QEMU command and boot nothing |

### The fast loop

To look at a changed program you do not need a new ISO. `testing/quick.sh` rebuilds the port, patches
its files into a booted ISO and restarts what had loaded the old ones:

```sh
testing/quick.sh plasmoid-kdos-privacy -- --sleep 3 --shot /kdos/build/shots/x.png
```

Everything after `--` goes to `vnc-shot.py`. You need an ISO from one full build, and on a `release/*`
branch or a release tag `KDOS_MAKE_BINHOST=1` or `KDOS_NO_BINHOST='<reason>'`, as for any build.

| Variable | Does |
|---|---|
| `KDOS_QUICK_PHASES` | The phases to build, `50_desktop` by default. For a port of another phase add it: `43_toolkits,50_desktop` |
| `KDOS_QUICK_NOBUILD=1` | Use what is already in `build/fs` |
| `KDOS_QUICK_KEEP=1` | Restart nothing. Right when the run itself starts the program |
| `KDOS_QUICK_RESTART` | `auto`, `none`, or a list of `kwin`, `plasmashell`, `kded` and `krunner` |
| `KDOS_QUICK_FILES` | More paths under `build/fs` to carry, such as a default under `/usr/share/kdos/xdg` |
| `KDOS_QUICK_SKEL=1` | Copy `/etc/skel/.config` over the live user's configuration, for a file under `/etc/skel` |

**What it cannot carry:**

- a new port, a kernel or initramfs change, or a file under `fs/` that no build has installed yet;
- an SDDM theme, because the live session is already past the login;
- a program that owns a name on the session bus, such as a notification server. The old one keeps
  answering.

Use a real build for these. The fast loop is no evidence about the shipped image: take the picture that
counts from an ISO.

### Checking the session

```sh
make session-probe
```

This boots the ISO once. It measures the boot and the memory, and then runs `testing/plasma-probe.sh`,
which prints `ok` or `FAIL` for each process, bus name, panel and window the session must have. Its
exit status is the number of failures. `SESSION_ARGS` and `PROBE_ARGS` pass options on. To run the
probe alone in a run of yours:

```sh
python3 testing/vnc-shot.py --root-script 'testing/plasma-probe.sh --desk kdos'
```

| Option | Checks |
|---|---|
| `--desk kdos\|dock\|tiling`, `--no-desk` | The panels are this desk's; or do not look at them. Without either, the account's own choice |
| `--phosphor` | The Phosphor effect is loaded. Without the option it must not be |
| `--window ERE` | A window matches this expression |
| `--box NAME` | A window of this box is up, and the box sees the session's accent |

### Time to the panel, and memory at idle

`testing/session-cost.sh` prints `session-cost:` lines, also into `build/session-cost.txt`: the seconds
from the kernel's start to the login, the session and the panel, and the memory in use `--settle`
seconds (60) after that. `<=` before a time means that the watch began after the event. `--gl` is the
configuration the time budget is set for. Measure a release on its own image: no release's numbers are
recorded yet.

### The login flows

Each script in `testing/flows/` boots the rig once and drives one way into or out of the session. Run
them when you change the login, the lock screen, logout, suspend or VT switching:

```sh
testing/flows/run.sh           # all eight, one boot after another
testing/flows/run.sh 04 06     # two of them
```

| Flow | Boots | Tests |
|---|---|---|
| `01` | The ISO | The automatic login |
| `02` | An installed disk | A password at the login screen |
| `03` | An installed disk | Logging out, back to the login screen |
| `04` | The ISO | Locking with Meta+L, and unlocking |
| `05` | The ISO | That suspend [is refused](../06-reference/known-gaps.md#a-virtio-gpu-machine-is-offered-no-suspend) on this display and leaves the session up |
| `06` | The ISO | Ctrl+Alt+F2 and back |
| `07` | The ISO | That nothing typed into Plasma reaches a text console |
| `08` | The ISO | A screen recording and a screen share that hold a moving picture |

Flows 02 and 03 use `build/kdos-target.qcow2`, and do not change it. Make that disk with
[`install-to-disk.sh`](#the-other-harnesses), or name another in `KDOS_FLOW_DISK`, with its password in
`KDOS_FLOW_PASSWORD`. When the session is not on the first VT, set `KDOS_FLOW_SESSION_VT`. The pictures
and the serial log are in `build/shots/flows/`.

After a change to KWin, PipeWire, WirePlumber, Mesa or libglvnd, run flow 08 on both kinds of graphics,
which take the picture by different roads:

```sh
testing/flows/run.sh 08
KDOS_FLOW_GL=1 KDOS_FLOW_DEV="--device /dev/dri" testing/flows/run.sh 08
```

### The site's screenshots

`testing/siteshots.sh` takes every picture of the gallery on kdos.dev from the ISO. Run it again for
each release. It needs the rig image, `/dev/kvm`, `/dev/dri` and Python with Pillow.

```sh
testing/siteshots.sh                    # every run, then convert
testing/siteshots.sh accents console    # take those again; the other pictures are kept
testing/siteshots.sh --convert          # convert what build/siteshots already holds
```

The runs are `boot`, `desktop`, `accents`, `installer`, `console`, `installed` and `season`. `season` is
refused outside December, because Welcome Center shows its page only then. It and `installed` need a
disk that `install-to-disk.sh` made from the same ISO, in `KDOS_SITESHOTS_DISK`. `KDOS_RIG_IMAGE` names
another rig image, and `KDOS_SITESHOTS_DOCKER_ARGS` adds arguments for the container.

The pictures go to `site/assets/shots/`, with their titles and alt texts in `shots.tsv`. A picture that
is missing or black is named, and the script exits 1. **Look at every picture before you publish it:** a
run that passes can still have photographed a half-drawn window or an error message.

### Phosphor mode in the rig

A plain virtual display has no graphics processor, and Phosphor mode refuses to start there. Pass
`--gl`, and `--device /dev/dri` to the container, or use the accelerated image behind `make run-hw`.

### Vulkan in the rig

A Vulkan program in the rig draws on the processor, and nothing says so. Run `vulkaninfo --summary`
first. While it names `llvmpipe`, every Vulkan number is about your processor.

### A real capture device, with no emulator flag

The rig's sound card cannot record. To test recording, load the kernel's loopback card. What is played
into `hw:Loopback,0` is recorded from `hw:Loopback,1`:

```sh
modprobe snd-aloop
sox -n -r 16000 -c 1 -t alsa hw:Loopback,0 synth 8 sine 200-2000 vol 0.5 &
sleep 2
sox -q -t alsa hw:Loopback,1 -t raw -e signed -b 16 -c 1 -r 16000 /tmp/cap.raw trim 0 3
sync
```

Run it as a `--root-script`. Start the player first, and use a tone that changes: with silence
or one steady tone, a level meter that is hard-coded passes too.

### The host may not have an emulator

QEMU, its firmware and its OpenGL and SPICE modules are all in the rig image. The scripts start it with
the engine `KDOS_ENGINE` names, or the one `script/lib/engine.sh` finds. Under rootless Podman it needs
the crun runtime, or an ACL on `/dev/kvm` that names you.

### Harness traps

Read these before you trust a surprising result:

- **A step takes seconds.** `--cmd` waits 4 seconds after itself and `--chord` 3, and a picture takes up
  to a second more. Photograph a notification or a tooltip with no `--sleep` before the shot, or you
  photograph the desktop after it has gone. Raise one with `--type` or `--chord`, because a `--root-cmd`
  takes longer than a notification stays.
- **Write, then `sync`.** The rig stops the emulator with no shutdown, so a file a script wrote comes
  back empty without it.
- **Use a login shell for the session**, `su - kdos -c`. Without one the box tools look for their home in
  `/` and fail. `--cmd` does this for you.
- **A program started with `--cmd` gets no password dialog**, because it runs outside the login session.
  Start it from KRunner or a terminal in the session.
- **A `pkill -f` pattern also matches the loop that waits for it**, and ends that loop.
- **An exact-name `pkill` cannot match a name longer than 15 characters**, such as
  `xdg-desktop-portal-kde`. Nothing is restarted, and the old program keeps answering.
- **A daemon's output is not on the pipe that started it.** It is in `/run/kdos-svc.<name>.log` and the
  system log.
- **A still screen draws no frames.** Animate something before you measure dropped frames.

## Goldens

A **golden** is a committed file that a check compares its output with. KDOS's goldens, in
`testing/atspi/goldens`, hold the accessibility tree of each window and page KDOS makes: every control
with its role, name and state, as the Orca screen reader gets it. They show a change that nobody meant,
and they stop a control with no name from shipping.

```sh
make atspi                          # boot the ISO, read every surface, compare
make atspi ATSPI_ARGS=--update      # write the goldens from this ISO
make atspi-selftest                 # the format, the gate and every surface file; no ISO
```

A dump has one line for each control, so a change is a diff you can read:

```text
  frame "Boxes" [enabled, sensitive]
    button "Apply" [enabled, focusable, sensitive]
    check_box "Allow network" [checkable, enabled, focusable, sensitive]
```

The check fails when a dump differs from its golden or has none, when a visible control has no name, and
when the window shows an error page in place of the surface.

**After a change you meant**, write the golden again from a booted ISO and read `git diff
testing/atspi/goldens` before you commit. Each changed line is a control that a person meets
differently. To do one surface:

```sh
testing/atspi/golden.sh --update kdos-about
```

**For a quick look while you work**, `testing/atspi/headless.sh <surface>` runs in the development image
with no virtual machine. `--prefix DIR` uses what `plasmatest.sh --keep` built, and `--runs N` fails
unless N runs give the same bytes. It never writes a golden, because the compositor there is not KWin.

**To add a surface**, write a file in `testing/atspi/surfaces`. It names the program to start, or the
running program to attach to, and the steps that lead to the page. Mask what changes by itself: a time,
a size, a version, a processor. `kdos-about.json` is an example, and `keycard.json` is one that attaches.

| Key | Holds |
|---|---|
| `app` | The command that opens the surface |
| `settle` | Seconds to wait after the window appears, 3 by default |
| `steps` | `click`, `type` and `wait`, in order; a control is named by its accessible name. A click on a control that stays disabled for ten seconds fails the dump |
| `mask` | Patterns for names that change, each with a `role` if you like. The dump writes `"<masked>"` |
| `allow_unnamed` | Roles that may have no name. Only for controls KDOS did not write |
| `attach`, `close` | The running program to read, and the command that puts the surface away afterwards |

`make atspi-selftest` refuses an unknown key. The new file needs no golden to be committed: write it at the
next ISO with `golden.sh --update`. An attached surface whose opener does nothing gives the tree of the
program alone, so read a new golden before you commit it.

The golden of Welcome Center's hardware page names the rig's own devices. A change to the machine that
`vnc-shot.py` makes changes it too.

`welcome-05-season` is the December page of Welcome Center. In another month its dump fails, so name the
other surfaces in `ATSPI_ARGS`.

## Checking the sources

```sh
make fetch-check        # offline, about a minute
```

It reads every source a recipe names and lists what is missing or damaged. A good run ends with `All N
archived sources present and verified`. If N is 0, nothing was checked. A file that git tracks, such as
a patch, is not counted.

If preflight says `recipe-hashed archives are tracked by git`, run `git rm --cached` on what it names.
What the pre-push hook checks is in [The pre-push check](developing.md#the-pre-push-check).

## docscheck.sh

```sh
bash testing/docscheck.sh                                     # both books and README.md
bash testing/docscheck.sh --book docs/kfs                     # one book
bash testing/docscheck.sh docs/kdos/05-developer/testing.md   # the pages you name, one under site/ too
```

| Report | Means |
|---|---|
| `DEADLINK` | The file a relative link names does not exist |
| `HISTORY` | A phrase that records the past. Say what is true now |
| `NOTITLE`, `NOSEEALSO` | The first line is not a `# ` title, or there is no `## See also` |
| `UNLISTED` | The book's `README.md` does not link the page |
| `WIKISKEL` | A page of *KDOS from Scratch*'s administration part whose sections are not Installation, Configuration, Usage, Tips, Troubleshooting, Known gaps and See also, in that order |
| `BUDGET` | The page is above its word limit, or has no limit; see [bookbudget.py](#bookbudgetpy) |
| `BOOKCOUNT` | A count of ports, or a row of the ports catalogue, that the tree contradicts |
| `MISSING` | A path you gave does not exist |

It cannot see history told in other words, nor a statement that is false.

Exact counts of ports stand on three pages only: [Status](../06-reference/status.md),
[The ports catalogue](../06-reference/ports-catalogue.md) and
[Packaging](../03-architecture/packaging.md). Say "about 2,000" on any other page.
`testing/bookcounts.py` compares those pages with the tree, by the sentences that state the numbers. If
you reword one, change its pattern in the script. After a version bump,
`python3 testing/bookcounts.py --write` corrects the versions in the catalogue.

## bookbudget.py

`testing/bookbudget.tsv` gives each page of both books a word limit and a goal, and
[`docscheck.sh`](#docschecksh) fails a page above its limit.

```sh
python3 testing/bookbudget.py           # every page against its limit
python3 testing/bookbudget.py --lower   # after shortening: bring limits down to what is written
python3 testing/bookbudget.py --todo    # the pages above their goal, longest way first
```

- **A page is too long?** Cut something, or raise its limit in the table in the same change, where a
  reviewer sees it. `--lower` never raises a limit, and never goes below the goal.
- **A new page** needs a line: `path<TAB>limit<TAB>goal`. A removed page loses its line.
- **A port's `kfs.md`** is held by [`kfscheck.py`](#kfscheckpy) to
  [a limit of its kind](writing-ports.md#the-ports-note-kfsmd), and needs a line only while it is longer
  than that.

Chapter footers, the generated contents of *KDOS from Scratch* and the tables of the ports catalogue are
not counted.

## factdiff.py

`testing/factdiff.py` lists what an edited page does not say any more, so that a shorter page does not
lose a fact by accident. It compares the page with its text at `HEAD`:

```sh
python3 testing/factdiff.py docs/kdos/02-user-guide/installation.md
python3 testing/factdiff.py --sections PAGE          # the old page's sections, with their words
python3 testing/factdiff.py --section ID PAGE        # one old section against the whole new page
python3 testing/factdiff.py --base v0.4 PAGE         # against another ref
python3 testing/factdiff.py --old FILE-OR-DIR PAGE   # against a file, or a copy of the tree
```

| Line | Means |
|---|---|
| `GONE` | A command, option, path, key, number with a unit, heading id or link that no page has now |
| `ELSEWHERE` | The same, and the pages named still have it |
| `REVIEW` | A warning (never, must, cannot, erases…) with no sentence like it on the new page |

It is an aid and not a gate: it exits 0 whatever is lost, and 2 when it cannot read the old text. It
compares words and not meaning, so a second reader still compares the two texts.

## anchorcheck.py

`python3 testing/anchorcheck.py` checks the part of each link after `#`, in both books, in every port's
`kfs.md` and in `README.md` and `CLAUDE.md`. `--book DIR` or a path narrows the run.

The ids are the ones GitHub makes: the heading in lower case, without punctuation, with `-` for each
space, and `-1`, `-2` for a repeated one. An `<a id="…">` counts too. When you rename a heading, a link
to it breaks here, and so does the Help button of a settings page that opens it. In `README.md` and
`CLAUDE.md` it also checks that each `<img src="…">` names a file.

On a page of *KDOS from Scratch*, `#port-<name>`, `#phase-<name>` and `#shelf-<phase>-<shelf>` lead to
generated pages and are checked against the tree. Write a `+` in a port's name as `x`. These links work
only there and in a `kfs.md`, and only with no page name in front.

## booknav.py

```sh
python3 testing/booknav.py            # check the footer of every chapter
python3 testing/booknav.py --write    # rewrite them; the same as make booknav-write
```

The order of this book comes from the contents in `docs/kdos/README.md`, which you edit by hand. The
order of *KDOS from Scratch* comes from the `<!-- kfs:order … -->` line of each part, and `--write` also
writes that book's contents. Run it after you add, remove or move a page, and after a port is the first
of its shelf in a phase, because that adds a chapter to *KDOS from Scratch*. Where a `kfs:order` line
groups its pages under `[Label]`s, it must name every page of the part.

## kfscheck.py

*KDOS from Scratch* is made from the recipes, the `kfs.md` beside them and the files its pages include.
This check fails when one of these has changed and the book has not:

```sh
python3 testing/kfscheck.py                 # or: make kfscheck
python3 testing/kfscheck.py --only stamp    # one check
```

| Check | Fails when | Fix |
|---|---|---|
| `sidecars` | A `kfs.md` explains a flag its `build.sh` does not pass or a patch that is not there, has a section other than About, Flags, Patches and Notes, or is above its word limit | Correct the note |
| `notes` | A new or changed port [that needs a `kfs.md`](writing-ports.md#the-ports-note-kfsmd) has none | Write it |
| `patches` | A new or changed patch has no `Subject:` line | Add one |
| `upstream` | A patch of a KDE module does not say, once, [where it stands with upstream](writing-ports.md#kde-frameworks-plasma-and-gear) | Add the line |
| `stamp` | `docs/kfs/data/recipes.stamp` is not this tree's. It covers the recipes, the `kfs.md` files, the phase lists, `ports/shelves`, `ports/sources.idx` and every file a page includes | `make book-stamp`, after `ports/publish` too |
| `includes` | A page includes lines of a file that have moved or changed | `python3 testing/kfscheck.py --repin` if they moved. If they changed, read the text around them first |
| `kernel` | A row of the kernel option tables differs from `kdos.config`, or names an option it does not set | Correct the row |
| `render` | A port has no place in the book, or the renderer warns | Read the warning |
| `snapshot` | With `--strict` only: the book's data is older than the recipes | `make book-data` after a build |

"New or changed" means on no remote yet. `--base REF` or `KDOS_CHECK_BASE=REF` measures against a ref
instead. Moving a port to another shelf does not make its patches new.

## sitecheck

`README.md` and kdos.dev are made from the pages under `site/`. `make sitecheck` renders them in memory
and fails when `README.md` differs, when a page names a link, fact or picture that does not exist, when
an accent's text has too little contrast, and when a page would load anything from another host.

- **`README.md` differs:** edit `site/`, and run `make site`.
- **A fact is not found:** the script reads each number from a sentence or a line of the tree. Restore
  the wording, or change the pattern in `script/site/mksite.py`.
- **A screenshot is shown by no page**, or a page shows one that is not in `shots.tsv`: correct the page or
  the list.
- **The artwork is stale:** run `python3 site/art/genart.py`.
- **A licence is not listed:** a port on the ISO has terms that limit passing it on, and the site's list
  must name it. Add it to `LICENCE_LIMITS` or `LICENCE_READ` in the script.

`python3 script/site/mksite.py --check --out DIR` also writes the site into `DIR`.

## clicheck.py

Every KDOS command [answers help and mistakes alike](../04-programs/kdos-command.md#synopsis): help goes
to standard output with status 0, and a usage error to standard error with status 2. This check compiles
the programs and tries them:

```sh
python3 testing/clicheck.py     # make clicheck also proves the check itself
```

It also fails when a bash or zsh completion offers a verb or option that its program does not have, or
lacks one it has, and when the [table of subcommands](../04-programs/kdos-command.md) differs from
`kdos`. `--only convention`, `--only options` or `--only completion` runs one part, and `--keep DIR`
keeps the programs. When you add a verb, add it to both completions and to that table.

`kpkg install`, `remove`, `fetch` and `binhost` exit 1 with no operand, because the `kdos update` of
installed machines expects it. Do not change that.

## Continuous integration

`.github/workflows/checks.yml` runs on every push and pull request. It runs the self-test, preflight,
`docscheck.sh`, `anchorcheck.py`, `booknav.py`, `kfscheck.py`, the site check, `phaseclosure.py` and
`clicheck.py`. A step runs even when one before it failed, so one run names everything that is broken.

The machine has no `build/`, so it proves what a fresh clone proves. These run nowhere but with you:
`make plasmatest`, `make atspi`, `updatecompat.sh`, and every check of `build/fs`. A failed run marks the
commit and refuses nothing.

## updatecompat.sh

An installed machine reads the next release with the update program it already has, and no release can
change that program first. `testing/updatecompat.sh` therefore runs the published v0.4 client against a
release candidate. It takes minutes and needs no network. Run it as root or with `fakeroot`
installed.

```sh
testing/rclanes.sh build/rc           # as root, after a build: write the candidate
make updatecompat                     # UPDATECOMPAT_ARGS passes options on
testing/updatecompat.sh /path/to/rc   # a candidate somewhere else
```

**With no candidate it does not run the client**, and says so. It then checks only the first two rows of
the table below, and exits 0 when they hold. That is what `make check` does on most machines. The evidence
for a release is a run that names its candidate.

It needs the tag `v0.4` in the checkout, and the published ISO, `PACKAGES` and package files of v0.4 in
`--ref`, `$KDOS_V04_REF` or `~/.cache/kdos-portwork/v0.4-artefacts`. The package files go in `binhost/`
there, and those the release replaced in `binhost-superseded/`. Without them the rows on sonames and on
moved files fail. `--work` or `$KDOS_UPDATECOMPAT_WORK` names
its scratch directory, `build/updatecompat` by default, which it empties first and which needs several
GiB. `$KDOS_UPDATECOMPAT_ROOT` names another built root than `build/fs`. It refuses to run on a machine
that has an `/etc/kdos/update.conf`.

Each `FAIL` line says what a v0.4 machine would meet. These are the ones you can cause with an ordinary
change:

| Checked | What to do when it fails |
|---|---|
| `ports/holds-v0.3` | Each line is `<port> <version> <reason>`, with the version of the recipe, once for each port |
| Changed recipes at an old version | A machine with one slot takes a package only when its version or release moved. Raise the port's `release`. If v0.4's build still serves, give the port a `<port> <reason>` line in `ports/kept-v0.5`; a port under `src/` may not have one. A dependency you add to a port whose version and release stay is not installed there either; a `--` line names it |
| Removed ports | Give each a `<port> <reason>` line in `ports/removed-v0.5`. A `firmware-*` port may not be removed |
| Sonames the release drops | Raise the `release` of each program that still links the old library, and of each that uses Qt's private interface when Qt moved |
| Files that move to another package | The package that loses the file must lead to the one that gains it: by `depends`, and by `replaces =` in the one that gains it |
| Programs that v0.4's own scripts run | Keep the program, or ship `kdos-base-files`, which replaces those scripts |
| The build-config hash | Every package of the candidate has the same one |
| Names and sizes | A file is under 2 GiB, the slot image has at most 1,000 files, and the notes at most 16 KiB |
| `/etc`, accounts and services | The update keeps the owner's edits, brings the new defaults, gives no account another number and brings back none that the machine removed. See [Account numbers](build-system.md#account-numbers) and [Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc) |

It then takes the candidate through the whole update as a machine would: `kdos update fetch`, the
signature checks, the offer, the writing of the slot, and `kpkg check` on the result.

A `--` line is a note. One marks a real limit: nothing here can parse the boot menu with the Limine that
v0.4 machines have on their disk. Only a boot of such a disk shows that the menu works.

`--root-time T` and `--trust DIR` are for trying the check itself, on files that do not follow v0.4.

## Measuring frame rate

Say which rate you measured, because three are called "fps":

| Number | Counts | Limited by |
|---|---|---|
| Render rate | Frames a program finished drawing | The graphics card and its driver |
| Compose rate | Frames KWin put together | The display's refresh, which KWin follows |
| Present rate | Frames that reached the screen | The display mode |

The rig's display refreshes 60 times a second, so a higher number there is a render rate, and those
frames were thrown away. Measure what a faster screen shows on that screen. KWin has no limit of its own:
a number that stops at a round figure is the display mode, the driver or the program.

For the compose rate, load KWin's own counter. It counts nothing while the screen is still:

```sh
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect showfps
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect showfps
```

### The overlay, which is already on every machine

Mesa can draw the render rate over any program that uses OpenGL:

```sh
GALLIUM_HUD=fps es2gears_wayland
GALLIUM_HUD=fps+frametime glmark2-es2-wayland     # both curves in one pane
GALLIUM_HUD=simple,fps es2gears_wayland           # text, no graph
GALLIUM_HUD=csv+fps+frametime es2gears_wayland    # values to stdout, for a script
GALLIUM_HUD=help es2gears_wayland                 # every name this driver can draw
```

`+` shares a pane, `,` opens one below and `;` opens a column. `GALLIUM_HUD_PERIOD` is the time between
updates in seconds, and `0` means every frame. A Vulkan program draws no overlay: `vkgears` prints its own
rate, and `vkcube --c <n>` draws `n` frames for you to time.

### Taking the cap off

A program that waits for the display measures the display. To measure the graphics card, tell the driver
not to wait:

```sh
vblank_mode=0 es2gears_wayland
MESA_VK_WSI_PRESENT_MODE=immediate vkgears
```

`glmark2` does not wait unless you give it `--swap-mode fifo`, so its score compares machines and not
screens.

### Which tool answers which question

| Question | Tool |
|---|---|
| How fast is a trivial scene | `es2gears_wayland` |
| One score to compare machines by | `glmark2-es2-wayland`, or `glmark2-wayland` for desktop OpenGL |
| The same without a desktop | `glmark2-es2-drm` or `glmark2-drm`, from a text console with no desktop running; `glmark2-es2-gbm` or `glmark2-gbm` need no display |
| The same for Vulkan | `vkgears`, or `vkcube`, where you can choose how frames are shown |
| Is there a Vulkan driver, and which | `vulkaninfo --summary`. Run it first: a Vulkan program falls back to the processor without saying so |
| What a Wayland program gets | `eglinfo` |
| What an X11 program gets through Xwayland | `glxinfo`, `glxgears`, `es2gears_x11`, from a box |

They are in the ports `mesa-demos`, `glmark2` and `vulkan-tools`.

### Desktop GL and GLX

A Wayland program reaches desktop OpenGL through EGL, and an X11 program through GLX. KDOS carries both:
`libglvnd` and Mesa are built with GLX, and Xwayland serves it. What an image holds:

```sh
unsquashfs -ll build/iso_root/system.sfs | grep -E 'libGL|libOpenGL|libGLX'
ls build/fs/usr/lib/libGL.so*                # the same question of the build tree
```

The X11 test programs come from a [box](../06-reference/glossary.md#box), and then run by name:

```sh
kdos app install app.mesa-utils
es2gears_x11                                  # through Xwayland
kdos-appbox -b app.mesa-utils run eglinfo     # the box's copy, not the host's
```

The difference between `es2gears_x11` and the host's `es2gears_wayland` is what Xwayland and the box
cost.

## The other harnesses

"Guest" means that the script runs as root inside a booted KDOS, sent there with
`vnc-shot.py --root-script`. "Host" means your machine.

| Harness | Runs | Does |
|---|---|---|
| `install-to-disk.sh` | Guest, with `--disk` | Installs KDOS with no questions; see [below](#an-unattended-installation) |
| `install-fail.sh` | Guest, live medium | Makes the next installation fail on purpose, to look at the installer's failure. `arm [PROGRAM]` breaks that program, `mkfs.vfat` by default; `disarm` mends it. Disarm before **Retry**. It writes to no disk. The installation must be a real one, onto the rig's disk, because a dry run starts no program |
| `bios-boot.sh` | Host | Boots the ISO as a USB stick with a legacy BIOS. Waits `KDOS_BIOS_SECS` seconds (90) and prints `bios-boot: ok` or `FAILED`. Its log is `build/shots/bios-serial.log` |
| `flatpak-check.sh` | Host; needs the network and 12 GB for the guest | Adds Flathub, installs an application, opens a file with it through the document portal, and removes everything. `--app ID` and `--user NAME` choose others, `--keep` leaves it installed, and what follows `--` goes to `vnc-shot.py` |
| `appsweep.sh <outdev> <lane> [max]` | Guest, `--boot-disk` | Installs, starts and photographs the applications of the catalogue; see [The store lane](#the-store-lane) |
| `appreport.sh <scratch.img> [outdir]` | Host, needs ImageMagick | Makes a table and a contact sheet from what the sweep wrote |
| `packlane.sh` | Guest | Installs and starts an application from packs. `PACKLANE_APP` and `PACKLANE_GTKAPP` name others |
| `catcheck.py` | Host, needs the network and `gpg` | [Checks every catalogue row](#catcheckpy) |
| `catsizes.py` | Host, needs the network and a container engine | Measures what each catalogue row adds to the disk. `--write` puts the figures in the catalogue, `--rows ID,…` limits it. Run it after a row's packages change. It does not measure base and runtime rows, rows with a `bin` line, or rows that use a `release` suite: give those the size of their built image by hand |
| `usability.sh` | Host | Works the desktop with pointer and keys only, for you to read against `testing/usability.md`. The pictures go to `build/shots/usability`, or `KDOS_USABILITY_OUT`. It aims at the KDOS desk's panel at the usual font size and scale; for another, take its positions again |
| `netcheck.sh` | Development image | Runs the real NetworkManager and `dnsmasq` on virtual links: a lost cable event, the captive-portal check, encrypted DNS. `--nm` and `--dnsmasq` test binaries built elsewhere |
| `wifi-hwsim.sh` | Guest | Joins a WPA2, a WPA3 and a WPA2-Enterprise network on simulated radios. Pass the `hostapd` package with `--data-disk` |
| `hostcheck.sh` | Guest | Checks that the right `blkid`, and others like it, comes first in the search path |
| `oomd-fire.sh` | Guest | Uses up the memory and checks that `kdos-oomd` stops the right program |
| `volumetest.sh <binaries>` | Host | Writes [application volumes](developing.md#the-offline-media) and installs from them, good and damaged ones. The self-test runs it |
| `hwcheck.py <kdos-tools binary> <scratch>` | Host | Tests the verdicts of `kdos hardware` on made-up machines. The self-test runs it |
| `kconfigdiff.py OLD-TREE NEW-TREE` | Chroot | Prints what a new kernel does to the options `kdos.config` does not name. Both trees are unpacked and not built; `--config FILE` names another configuration. It exits 1 when something wants reading |
| `src/libs/libkbase/genkeymaps.py --check` | Host, needs Docker and a built tree | Fails when the [console keymaps](c-libraries.md#console-keymaps) differ from the tree's `kbd` and `xkeyboard-config`. Without `--check` it rewrites them, and `--report` prints each row |
| `passplan.sh` | Host | [Plans the builds since a commit](developing.md#everything-since-a-build) |
| `bootcheck/` | Host | Small tools for a scripted boot with no display; see its `README.md` |
| `qemu-hw/` | Host, needs Docker and the NVIDIA container toolkit | The accelerated QEMU behind `make run-hw`. `probe.py` prints what the guest finds of it |
| `qemu-audio.sh` | Sourced | Picks a sound backend that your QEMU has |
| `test_runner.py`, `report_gen.py` | Host | Build ports one at a time, each in a fresh container of the SDK, and report in `testing/report.html`. `--package` names one port |

`test_runner.py` cannot build a KDE module, whose libraries exist only in this tree. Use
`make build BUILD_ARGS="--phases <phase> --rebuild <port>"`, or the tree's
[chroot](build-system.md#the-chroot). In the chroot, export `CC`, `CXX`, `CFLAGS` and `LDFLAGS` from
`script/env/chroot.env`, or a port can pass there and fail in the build.

**The ISO carries no application packs.** `packlane.sh` and the pack lane of `appsweep.sh` need a medium
or a store that you have put packs into. The store lane does not. The pack lane is
`appsweep.sh <outdev> <runtime|all|id:ID…>`, and refuses a medium with fewer than ten packs.

### An unattended installation

```sh
docker run --rm -v $PWD:/kdos -w /kdos kdos-qemu-py:latest \
    qemu-img create -f qcow2 build/kdos-target.qcow2 64G
docker run --rm --device /dev/kvm -v $PWD:/kdos -w /kdos kdos-qemu-py:latest \
    python3 testing/vnc-shot.py --disk build/kdos-target.qcow2 --until shell --script-timeout 7200 \
    --root-script testing/install-to-disk.sh
```

It prints a line every 15 seconds and then shows what was written. The disk needs room on your machine
for everything the ISO holds. Then boot the result with `--no-cdrom` and `--until greeter`. The
password is `kdos`, for root too.

To change what is installed, put `export` lines with these variables at the top of a copy of the script,
and run the copy:

| Variable | Means |
|---|---|
| `INSTALL_DISK` | The disk, `/dev/vda` by default; `/dev/nvme0n1` with `--disk-if nvme` |
| `INSTALL_LUKS=1`, `INSTALL_LUKS_PASS` | Encrypt it, with this passphrase, `kdosdisk` by default |
| `INSTALL_LVM=0` | One system and no second slot |
| `INSTALL_SWAP`, `INSTALL_SWAP_MB` | `none` (the default), `file` or `partition`; and its size in MiB, 4096 by default |
| `INSTALL_APPS` | Catalogue groups and applications to offer at the first login |
| `INSTALL_GROUPS`, `INSTALL_PORTS` | Native groups and ports to install from the binhost |
| `INSTALL_CAP` | Seconds before it gives up, 5400 by default |

The smallest disk for two slots is 26.5 GiB with no swap and 30.5 GiB with the default size of swap. A disk
too small for the system at all is refused with status 2 before anything is written.

### The store lane

`appsweep.sh` tries catalogue applications one after another. For each it runs `kdos app install`, starts
it, waits for its window and photographs it. `store` takes every application, `store:<runtime>` those on
one runtime, and `store:id:<id> …` the ones you name. It needs the network, and can be resumed.

```sh
testing/appsweep.sh --dry-run - store 20     # on your machine: list what a sweep would do
```

On a machine without KDOS, set `KDOS_APPBOX` to a `kdos-appbox` and `KDOS_CATALOGUE` to the tree's
catalogue for that. `INSTALL_TIMEOUT` is how long one installation may take, an hour by default.

The results are in `/var/tmp/sweep/store.tsv`, with the pictures in `store/` and the output of each build
and start in `logs/` beside it. All of it is written to `<outdev>` at the end. A row is `ok`,
`skip` for an application with commands only, or `fail`. Read these columns beside the picture:

| Column | Holds |
|---|---|
| `luma`, `theme` | The brightness of the window and of the colour scheme. A light window under a dark scheme fails with `look:`. An application that always paints itself light reads the same, and the picture tells them apart |
| `gpu` | The graphics libraries the application loaded, after `render:` when it uses the graphics card |
| `pw` | `node` when it has a sound or video stream. Many open none until they are asked |
| `portal`, `tray`, `notify` | Whether a file dialog, a tray icon and a notification work from inside its box |

### catcheck.py

`python3 testing/catcheck.py` checks that every row of the box catalogue could be built, with no
container and nothing built. The first run downloads about 120 MB of package lists, into
`~/.cache/kdos-portwork/catcheck`.

| Check | Fails when |
|---|---|
| `structure` | A row is malformed, or names a row that does not exist |
| `chain` | A package does not exist at the pinned Debian snapshot, or its dependencies cannot be met |
| `recommends` | A program lacks a package that it only recommends and cannot work without |
| `ships` | The packages do not ship the command or the menu entry the row names |
| `vendor` | A publisher's download, key or signature does not answer or does not match |
| `toolkit` | The application is on a runtime without its toolkit, and would ignore the theme |

A `WARN` line does not fail the run. Exit 2 means that a package list could not be read, and nothing was
checked. `--rows ID,…` checks those rows, `--no-vendor` asks no publisher, `--offline` checks the
structure alone, `--mirror` names another server and `-v` shows what is read.

It reads no publisher's own packages, so what those ship shows only in the store lane. No `make` target
runs it over the network: run it before a release.

### Undeclared link dependencies

```sh
python3 testing/depdrift.py --root build/fs        # or: make depdrift
```

Run this on a finished tree before you build a phase with `--port-jobs`. A `DRIFT` line names a package
that links another one of its own phase without declaring it. Only the order of the build made that
work. Add the owner to `depends`. A `note` is present either way. `--strict` exits 1 on a `DRIFT` line,
and `--repo` names other port directories. A library that a program loads while it runs, or a program it
starts, is not seen.

### Python imports a prebuilt install leaves unmet

```sh
python3 testing/pyimports.py --root build/fs      # --pkg <name> for one package
```

| Class | Means | Fix |
|---|---|---|
| `CUT` | The module comes from a port of `ports/buildonly`, which an installed machine does not get | Name it in the recipe's [`runtime =`](writing-ports.md#keys-the-package-manager-reads) too |
| `UNDECLARED` | The module's port is not in `depends` | Add it, unless the import is an optional feature |
| `MISSING` | No port has the module | Usually another platform's module, or one its host program provides |

Most findings are optional features. Fix the ones that the start of a program or a documented feature
reaches. `mod` at a line means that the import runs when the file is loaded, and `fn` only when a function
runs. `--all` reads tests and examples too, and `--strict` exits 1 on a `CUT` or `UNDECLARED` import at
`mod`. An import inside a `try` that catches its absence is not reported, and one made from a string is not
seen. `runtime =` is read from the recipe as it is now, so a fixed recipe needs no rebuild to pass.

### Recipe metadata and switched-off features

```sh
python3 testing/recipemeta.py            # every finding; --brief prints a count per rule
python3 testing/optdeps.py               # every switch that turns off a feature a port provides
python3 testing/optdeps.py --count       # the number of those switches only
python3 testing/optdeps.py --claims      # every kfs.md line saying something is not a port
```

`recipemeta.py` checks `description`, `homepage`, `license` and the catalogue row, and preflight fails
with it.

`optdeps.py` is a report. A `--without-X` for a library that KDOS has is either a choice or a feature lost
by mistake, and the script cannot tell. Read `--claims` too after you add a library: a name marked `*` is
a port now. When upstream spells a library's name differently, add it to the script's alias table.
Features whose library has no port are in
[Known gaps](../06-reference/known-gaps.md#features-whose-library-has-no-port).

### Debug information in the built tree

```sh
make debuginfo                                    # as root or from a container
python3 testing/debuginfo.py --root <root>        # --files lists every file
```

No port is meant to ship debug information, and `kpkg` does not strip it. This lists what each package
carries, largest first, and exits 1 above 1 MiB in all, or above `--threshold BYTES`. Turn off `-g` in
the port's flags. In the image build it is a report, because the tree
[still carries more](../06-reference/known-gaps.md#built-packages-still-carry-debug-information).

### Files nothing owns

```sh
python3 testing/unowned.py --root build/fs        # --all lists every path
```

A file that no package and no path under `fs/` owns is never removed and never updated. It comes from a
build that wrote outside its package, or from a program run in `build/fs`. Find the writer, and delete the
file from a container. `--fs` names another `fs/`.

`70_image` runs it with `--fail-under` for the directories of documentation and translations, and stops on
a file there. Elsewhere it only reports.

### Run-time references

```sh
python3 testing/linkcheck.py --root build/fs      # --all also lists the unresolved warnings
```

| Line | Means | Fix |
|---|---|---|
| `FAIL undeclared` | A program links a library whose port it does not declare, so a removal can break it | Add the owner to `depends` |
| `FAIL interpreter` | The interpreter a script or program names is not there | Correct the first line, or depend on it |
| `FAIL openssl` | One process would load OpenSSL 3 and 4 together | Build both sides against one |
| `WARN python` | A script asks for `python` | Name `python3` |
| `WARN unowned`, `WARN unresolved` | A library no package owns, or that is not on the program's search path | A plugin is often right all the same |

`70_image` stops on a `FAIL`.

### Links, launchers and rules

```sh
python3 testing/entrycheck.py --root build/fs
```

It reports a reference to nothing: a symbolic `link`, the program of a menu entry, autostart entry or
D-Bus service (`exec`), the `icon` of a visible menu entry, or the program of a `udev` rule. An entry whose
`TryExec=` is not installed is hidden, and is not checked. `70_image` stops on any finding.

### Network interface names

```sh
make netnames                                        # build/fs
bash testing/netnames.sh <root>                      # another tree, or KDOS_NETNAMES_ROOT
KDOS_NETNAMES_EUDEV=<pkg> bash testing/netnames.sh   # a test build of the eudev port over build/fs
```

It asks the built `udev` to name four made-up cards, and compares the names with
[the documented ones](../02-user-guide/administration.md#network-interface-names). A changed name would
cut a machine off at its next update, because a saved connection can be tied to the old one. The names come
from the `eudev` in the tree, so a change to that port shows only after a rebuild, or through
`KDOS_NETNAMES_EUDEV`. The initramfs is not checked: boot to see it. Without a
built tree or a container engine it exits 0 and says so.

### accountcheck.py

```sh
python3 testing/accountcheck.py --root build/fs
```

| Line | Means |
|---|---|
| `FAIL unrecorded` | An account or group that no file in `fs/etc`, no port's `postinstall.sh` and no boot script makes. An upstream install step usually wrote it |
| `FAIL login shell`, `FAIL password` | A [system account](../03-architecture/security-model.md#system-accounts) that can log in. `root` and `plasma-setup`, the first-boot wizard's account, may |
| `FAIL hook shell` | A `useradd` in a `postinstall.sh` without `-s /sbin/nologin` |

Stop the port from making the account, with a patch if it has no option. A rebuild does not remove an
account that is already in the tree: run `userdel -R <root> <name>` as root. `70_image` stops on a
finding, and preflight checks `fs/`. Run it as root to have the passwords checked too. `--tree` names another checkout.

### firmwarecheck.py

```sh
python3 testing/firmwarecheck.py --root build/fs   # --list prints each file found
```

It compares the firmware that the network and Bluetooth drivers ask for with what the image holds. A
machine whose only network card lacks its firmware cannot fetch it.

- `FAIL missing`: add the `firmware-*` port that ships the file to `ports/base`. To do without it on
  purpose, write `absent <glob> <reason>` in `testing/firmware.allow`. The head of
  `firmwarecheck.py` explains the two other kinds of line.
- `FAIL no …`: the tree has no firmware map or no drivers, so nothing was compared.
- `-- no port ships …`: a note. Drivers name versions that upstream has not released.
- `-- the allow line …`: this line of `testing/firmware.allow` covers nothing now. Remove it.

`70_image` stops on a `FAIL`. Only a boot on the hardware shows that a card works.

## What is not tested

- **The build.** The self-test runs the orchestrator on a small synthetic tree, not on the distribution.
- **`kdos-oomd` stopping a program**, except when you run `oomd-fire.sh`.
- **A resume from suspend**, which no display of the rig can do, and **user switching**, which a person
  checks in photographs.
- **The pack lane on the shipped ISO**, which carries no packs, and a pack rollback on a booted machine.
- **KWin's effects anywhere but on the rig**, and Phosphor mode anywhere but with `--gl`.
- **Hover, tooltips, drags and the pointer.** Look at them on the rig.
- **Colours on the screen.** The contrast of the generated schemes is checked. A page drawn in the wrong
  colour passes its golden.

## See also

- [Developing](developing.md): the builds these checks save you
- [Build troubleshooting](build-troubleshooting.md): when a build fails all the same
- [Writing ports](writing-ports.md): recipes, sources and the pre-push hook
- [Writing desktop software](writing-desktop-software.md): KDOS's Qt code
- [The C libraries](c-libraries.md): what the self-test covers
- [Known gaps](../06-reference/known-gaps.md): what does not exist or does not work

<!-- book-nav -->
---

*Part V — Building and developing, chapter 37.* Previous: [36. Writing desktop software](writing-desktop-software.md) · [Contents](../README.md) · Next: [38. The ports catalogue](../06-reference/ports-catalogue.md)
