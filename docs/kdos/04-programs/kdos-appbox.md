# kdos-appbox

`kdos-appbox` is the program that runs containerised applications on KDOS. A container is an
isolated environment that holds an application and the files it needs, kept apart from the rest of
the system. The program does five jobs:

- it builds applications from the catalogue;
- it creates and starts the containers they run in;
- it writes the launchers that make them look native;
- it confines each box under [KWin](../06-reference/glossary.md#kwin);
- it opens files and links in whatever handles them.

This chapter is its reference. Read it if you want to know exactly what happens between a click
and a window, if you run a development box, if you administer a machine with boxed software on it,
or if you are changing the launch path.

Three other pages cover the ground around it:

- If you only want to install and use applications, read
  [Applications](../02-user-guide/applications.md) first. It covers the everyday commands, and this
  chapter is the detail behind them.
- The pack format and the pack daemon are described in
  [Packs and boxes](../03-architecture/packs-and-boxes.md), which is worth reading before the
  sections on packs. A daemon is a program that runs in the background as a service.
- How this way of running applications compares with distribution packages, Flatpak and Snap is in
  [How KDOS differs](../01-philosophy/how-kdos-differs.md#applications).

One binary (one program file) answers to three names. It looks at the name it was started under
and does that name's job:

| Name | What it is for |
|---|---|
| `kdos-appbox` | Installing applications from the catalogue, launching them, and writing their launchers |
| `kdos-box` | Managing boxes as objects of their own: create, enter, freeze, snapshot, clone, remove |
| `xdg-open` | Opening a file or a link in whatever handles it, boxed or native |

Any other name is a **shim**. A shim is a symbolic link (a file that points at another file) named
after an application and pointing at this binary. It is why `hugin shots.pto` runs Hugin in its box
exactly as the Start menu would.

Five terms come up throughout the chapter:

- A **box** is a rootless Podman container that one application, or one development environment,
  runs in. Podman is the container engine, the program that creates and runs containers, and
  rootless means it runs as your own user, not as the administrator.
- A **pack** is a signed, read-only filesystem image that a box's root filesystem is composed from.
- A **profile** is the small file that records what a box is made of and what it may share with
  the host, which is the system outside the box.
- The **catalogue** is the shipped list of applications KDOS can build,
  `/usr/share/kdos/appstore/catalogue`.
- An **alien app** is a graphical application that this repository does not compile and that runs
  in a box. The `alien-apps` table and the `X-KDOS-Alien` key are named after it.

All five are in the [glossary](../06-reference/glossary.md).

## Quick start

These are the commands most readers need. The line above each one says what it does.

```sh
# the everyday command; it runs kdos-appbox install
kdos app install app.hugin
# everything the catalogue offers, and what is installed
kdos-appbox catalogue
# build and install one application
kdos-appbox install app.hugin
# every installed application is also a command
hugin shots.pto
# open a file in whatever handles its type
kdos-appbox open report.pdf
# a second box on Hugin's base; a pack box's work is copied too
kdos-box clone app.hugin work
# a shell inside it
kdos-box enter work
# what the box is allowed, and how that is enforced
kdos-box profile work
```

## Synopsis

This is every form of the command, under each of its names. Square brackets mark an optional part,
and a vertical bar separates alternatives. Each command is described under [Commands](#commands)
and [kdos-box](#kdos-box).

```text
kdos-appbox [-b BOX] [-l LAUNCHER] [-v] run <app> [args...]
kdos-appbox open [--print] [--choose] <path|uri>...
kdos-appbox throwaway [--pack <id>] <file>
kdos-appbox session save | restore
kdos-appbox catalogue [--groups | --chain | --updates | --selftest]
kdos-appbox update <id|group|deb:package>... [--dry-run]
kdos-appbox update --all [--dry-run]
kdos-appbox install <id|group|deb:package>... [--dry-run]
kdos-appbox uninstall <id|group|deb:package>...
kdos-appbox export <file.ktar> <id|group>...
kdos-appbox import <file.ktar> [<id>...]
kdos-appbox list | apps | warmup | status
kdos-appbox store --selftest
kdos-appbox genlaunchers --packs <fs-root>
kdos-appbox genlaunchers --packs --user
kdos-appbox genlaunchers --packs-dir <dir> <fs-root>
kdos-appbox genlaunchers <desktop-dir> <fs-root>

kdos-box list | ls [--json]
kdos-box create <name> [base=pack:<id>|image:<ref>|box:<name>]
                [key=value ...]
kdos-box enter <name> [command ...] | --window
kdos-box run [-l <launcher-id>] <name> <app> [args ...]
kdos-box apps <name>
kdos-box export <name> <app>
kdos-box unexport <name> <app>
kdos-box freeze <name> [out.kpack]
kdos-box import <file.kpack> [as <name>]
kdos-box clone <src> <dst>
kdos-box snapshot <name> [tag]
kdos-box snapshots <name>
kdos-box rollback <name> <tag>
kdos-box start | stop | restart <name>
kdos-box remove <name> [--force] [--purge]
kdos-box profile <name> [key=value ...]
kdos-box gc [--dry-run] [--session-end]

xdg-open <path|uri>...
<app-name> [args...]
```

### Global options for kdos-appbox

These options go before the command word. They apply only when the program is started under the
name `kdos-appbox`.

| Option | Effect |
|---|---|
| `-b NAME`, `--box NAME` | Run in the box `NAME` instead of the application's own box |
| `-l ID`, `--launcher ID` | The launcher id the launch's windows take: the box, or the box and one more component. Every generated launcher passes one; see [The launch path](#the-launch-path) |
| `-v`, `--verbose` | Let the container engine print to standard error, and a store build print its steps and `RUN` output to the terminal. By default the standard error of every program it starts is discarded, so a click never sends container messages to the desktop, and a store build's output goes to its build log |
| `-h`, `--help` | Print the usage summary to standard output and exit 0; so does the command `help` |

`kdos-appbox` keeps the command-line convention of every KDOS program
([The kdos command](kdos-command.md#synopsis)): a usage error prints on standard error, the
stream a program writes its error messages to, and exits 2. In detail:

- With no command, `kdos-appbox` prints its usage on standard error.
- An unknown option, an unknown command, a `--box` or `--launcher` with nothing after it, and a
  command missing its operand each print one line naming the problem, such as
  `kdos-appbox: unknown command 'x' — try: kdos-appbox help`.
- `kdos-box` with an unknown command prints one line naming it, `kdos-box: unknown command 'x' —
  try: kdos-box help`. With no command or a command missing its arguments it prints its own
  usage. Each exits 2.

`kdos-appbox keeper <box>` is started by a launch and is not a command a person types; see
[The keeper](#the-keeper).

## Description

This section describes the program as a whole: how an application comes to be in a box, how the
program runs other programs, and where its files are installed.

### Two ways an application reaches a box

An application reaches a box by one of two routes, called lanes here. They differ only in how the
box's root filesystem, the directory tree the application sees as `/`, is made. A container image,
which both lanes mention, is the stored, read-only set of files a container is created from.

| Lane | How the application arrives | What the box is | Profile `base` |
|---|---|---|---|
| Store | `kdos-appbox install` builds it on this machine from the catalogue, as a stack of container images `kdos/base`, `kdos/rt-gtk`, `kdos/app.hugin` … | A container made by `podman create` over the top image, with the flag set a pack box gets | `image:kdos/<id>` |
| Pack | A signed pack is installed through the pack daemon, `kdos-packd`: by `kdos-appbox import`, by `kdos-box import`, or from a medium that carries packs | A container made by `podman create --rootfs` over an overlay that `kdos-packd` composes from the pack and every pack it requires | `pack:<id>` |

The two lanes share everything else: one launch path, one environment, one set of launchers, one
profile format and one boundary. Under that boundary each box sees a private runtime directory of
its own as `/run/user/<uid>`. Once a box exists, every launch goes through the same sequence of
`podman start` and `podman exec`, whichever lane created it.

There is a third kind of box. A development box that `kdos-box create` makes over somebody else's
image (an `image:` base naming anything but `kdos/<id>`) is made by `distrobox create` and shares
the session's runtime directory. distrobox is a wrapper around Podman that sets a container up to
share your home directory and your session with the host. Such a box is never more than
[tagged](#confinement).

The box for an application is named after it, `app.hugin`, which is also the catalogue id and the
pack id. A box that a launch creates without a profile records its base in a new profile the first
time it is composed, so every later reader knows what it is made of.

### No shell anywhere

A shell is the program that reads a command line and decides what to run. `kdos-appbox` does not
use one to start programs, for a safety reason. Application names, package names and file names
all arrive from desktop entries (the `.desktop` files that describe an application to the menu)
and from command lines. A shell between them and the program would turn any of them into a way to
run arbitrary commands. Everything is executed through an argument-vector builder instead: the
program hands over a ready-made list of separate arguments, and nothing interprets them again.

The launchers it writes are the exception it has to guard, because Plasma, not this program,
reads them. When you click one, KDE's launcher library splits its `Exec=` line itself only when
the line holds no shell metacharacter (one of `` \ ' " $ ` < > | ; & ( ) { } * ? # [ ] ``) outside
quotes; a line that holds one, it runs through `/bin/sh -c` on the host. A box's or a pack's
desktop entry is written by whoever made the box, so every word `genlaunchers` and
`kdos-box export` copy out of one is double-quoted when it holds such a character, a desktop-entry
reserved character (adding space, tab, newline and `~`) or a leading `NAME=`. An argument such as
`*`, `a(b)` or `~/file` then reaches the application unchanged, with no shell in between. How the
quoting is written is in [Exec lines](#exec-lines).

Two places still involve a shell, and both are limited:

- The one shell command this program runs itself runs *inside* a box, over a fixed string:
  `kdos-box apps` listing a directory.
- The `RUN` line of a generated Containerfile is also shell. A Containerfile is the list of
  instructions a container image is built from. The image build interprets that line over text
  taken from the shipped catalogue: its package lists and its `deb` rows' repositories, asset
  templates and tag prefixes. Each of these is refused unless it is a plain name.

The program is compiled together with the sources of four KDOS libraries, `libkbase`, `libktui`,
`libkcolor` and `libkxdg`, and links no library of anybody else's. Desktop notifications go over the
session bus through `gdbus`, with a two-second call timeout.

Three programs it runs are dependencies of the port:

- `kdos-boxsock`, for every launch's tagged socket;
- `kdos-boxinit`, which every pack box and store box runs as its init, the first process inside
  the box, and through which a launch into a box with a PID namespace of its own starts its
  application;
- `xdg-dbus-proxy`, which the box's keeper runs as its bus.

Without `kdos-boxinit` the box does not start. Without `kdos-boxsock` or `xdg-dbus-proxy` the box
starts but no application is launched into it, and the launch names the missing program and says
`the application was not started`.
`kbuildsycoca6` is run after launchers are written when it is installed, so the Start menu,
KRunner and the Task Manager see them at once.

### Where it is installed

The port, the recipe directory this program is built from, is `src/system/kdos-appbox`. It
installs these files:

| Path | What |
|---|---|
| `/usr/local/bin/kdos-appbox` | The binary |
| `/usr/local/bin/kdos-box` | A symbolic link to it |
| `/usr/local/bin/xdg-open` | A symbolic link to it |
| `/usr/share/kdos/appstore/catalogue` | The catalogue it reads |

`PATH` is the list of directories the shell searches for a command, in order. `/etc/profile` puts
`/usr/local/bin` before `/usr/bin` on the shipped `PATH`, which is why this `xdg-open` answers
ahead of the xdg-utils script. The recipe also depends on `podman`, `distrobox`,
`shared-mime-info` and `xdg-utils`. The container ports are on the
[`containers` shelf](../06-reference/ports-catalogue.md#containers) in the ports catalogue.

Tab completion works for both names. It comes from the base system's files
`/usr/share/bash-completion/completions/kdos-appbox` and `kdos-box`, shipped from `fs/`. They
complete:

- the commands and options;
- the commands `kdos-appbox apps` lists, after `run`;
- store ids and groups, after `install`;
- box names, wherever a box is named.

The full list is under [what each completes](kdos-command.md#tab-completion).

## Commands

This section goes through the commands of `kdos-appbox` one at a time. The commands of `kdos-box`
have a section of their own, [kdos-box](#kdos-box).

### run

```sh
kdos-appbox run hugin shots.pto
kdos-appbox -b scratch run bash
```

`run` starts a program in its box. The first line above opens `shots.pto` in Hugin; the second
runs `bash` in the box `scratch`. See [The launch path](#the-launch-path) for everything that
happens between the command and the window.

Without `-b`, the box is found from the command, in three steps:

1. The program's key is taken from the argument list. An `env` prefix and its assignments are
   skipped, an `sh -c` or `bash -c` wrapper is looked inside, and the result is reduced to a
   basename, the file name without its directory.
2. That key is compared with the same key of each row's command in the name-to-command table
   (your table first, then the system one).
3. The matching row's third field names the box. A two-field row names no box and never matches.

A command that no installed application carries is refused with a sentence naming it and suggesting
`kdos app list`.

### open

```sh
kdos-appbox open report.pdf
kdos-appbox open --print report.pdf   # resolve and print, run nothing
kdos-appbox open --choose report.pdf  # always ask which application
```

`open` works out which application handles a file or a URI (an address such as a web link) and
runs that application. See [The open path](#the-open-path).

`--print` writes what it worked out as tab-separated lines, and runs nothing:

```text
mime        application/pdf
candidates  okularApplication_pdf.desktop   …
default     yes
entry       /usr/share/applications/okularApplication_pdf.desktop
exec        okular   report.pdf
```

The lines read as follows:

- `mime` is the file's type.
- `candidates` are the desktop ids of the applications that can open it, exactly as the tables
  write them, `.desktop` suffix included.
- `exec` is the command that would run. A path argument is passed on as typed, not made absolute.

The sample is the shipped machine, where `/usr/share/kdos/xdg/kde-mimeapps.list` names Okular's
PDF entry for PDF. The default comes first, and every other installed entry that claims the type
follows it. An installed boxed viewer adds its own launcher id to the candidates.

A `choose` line, `choose` and `portal`, appears when the chooser, the desktop's dialog that asks
which application to use, would be asked. It is followed by what a tree without the chooser would
run. With no handler at all there are no `candidates` or `default` lines, `entry` is `-`, and
`exec` names `/usr/bin/xdg-open`.

### catalogue

```sh
kdos-appbox catalogue
kdos-appbox catalogue --groups
kdos-appbox catalogue --chain
kdos-appbox catalogue --updates
kdos-appbox catalogue --selftest
```

`catalogue` lists what the catalogue offers and what is installed. The first four forms each
print a different view, and `--selftest` tests the catalogue parser.

**With no option** it prints one tab-separated line for each `app` and `data` row:

```text
<id> <name> <category> <bytes> <parent> <installed|available> <tagline>
    <box|proprietary>
```

The line is shown wrapped; it is one line. The separator is a tab because a tagline contains
spaces and every other table in this tree splits on tab. `<parent>` is `-` for a row with none.

The last field says how the row installs. It is `proprietary` when the row's `about` row's licence
is `LicenseRef-proprietary` (alone or as `LicenseRef-proprietary=<url>`), which its vendor's
licence governs, and `box` otherwise. Discover, the desktop's software centre, labels the first
*Box app · Proprietary* and the second *Box app*, and `kdos app` prints the same words. A program
that reads the line takes this field from the end of it, so a line whose tagline holds a tab
still gives the right answer.

**`--groups`** prints one line per named group instead: `<id>`, tab, `<description>`, tab, then the
member ids separated by spaces.

**`--chain`** prints one line per `base` and `runtime` row,
`<id>  <bytes>  <parent>  <built|absent>`. `built` means the engine lists the image `kdos/<id>`,
and a machine with no container engine reports every row `absent`. Discover adds the bytes of each
`absent` row up an application's chain to its estimate.

**`--updates`** prints one line per store box with any image of its chain out of date,
`<id>  <top image digest|->  <catalogue digest>`. A digest is a fingerprint computed from content,
so it changes when the content does. In this line:

- `<id>` is the catalogue id or `deb:<package>`;
- `-` stands for a top image that carries no digest;
- the catalogue digest is the top row's.

`--updates` asks what [update](#update) asks, row by row from the base up, so a box is listed when
any image under its own is out of date, even one whose own image carries today's digest. An install
builds its chain from the first out-of-date row up (see [install](#install-and-uninstall)), so an
application just installed is not listed. A box whose every image carries its row's digest is not
listed. A machine with no container engine lists nothing and exits 1. Discover shows each listed
application as having an update, and `kdos app list` shows its state as `update`.

This command is the only place that decides what is installed. Discover's KDOS backend and `kdos
app` both ask it, so they cannot disagree. `kinstall`, the installer, compiles the same catalogue
reader into itself to list the groups, and does not ask what is installed. A container that the
engine lists under a catalogue id *is* that application, because nothing else could be launched,
and a machine with no container engine reports everything as `available`.

**`--selftest`** runs the catalogue parser's own assertions against the file named by
`$KDOS_CATALOGUE`. It needs no daemon and no display, and it is checked before anything that
does, so it runs in a build container. `testing/selftest.sh` runs it against
`testing/fixtures/catalogue/catalogue` and then reads the shipped catalogue with and without
`--groups`. See [Testing](../05-developer/testing.md).

The shipped catalogue carries:

- 95 `app` rows and 2 `data` rows;
- 2 base rows (`alpine` and `base`) that they are built on;
- 8 runtimes (`rt-gtk`, `rt-qt`, `rt-kde`, `rt-media`, `rt-sci`, `rt-electron`, `rt-gaming`,
  `rt-wine`);
- 6 named groups: `office`, `graphics`, `multimedia`, `development`, `science` and `gaming`.

Every runtime sits on `base` except `rt-kde`, which sits on `rt-qt`, and `rt-wine`, which sits on
`rt-gaming`. No group is preselected anywhere, and none holds a proprietary application or one
that duplicates an application of the base system. Every group is also a native group
of `/ports/groups`, with the same title; see [Groups](../02-user-guide/applications.md#groups).

### update

```sh
kdos-appbox update <id|group|deb:package>... [--dry-run]
kdos-appbox update --all [--dry-run]
```

`update` brings an installed application up to date. It builds the application's images again from
today's catalogue and makes its box again over the new top image, keeping the box's profile.

An application's images form a chain, each built on the one below, with the base at the bottom.
For each application `update` walks the chain base-first and reads each image's `io.kdos.row`
label. It builds again the first row whose label is not that row's digest, and every row above it,
since each is built `FROM` the one below. An image with no label is out of date.

Whatever changes what a row's build does changes its digest and the digest of every row on it:

- its packages;
- its `deb`, `repo`, `bin`, `sha256`, `sig`, `entry` or `release` rows;
- its parent;
- the `snapshot` pin;
- the generator in `kdos-appbox` itself.

An `env`, `cmd`, `meta`, `about`, `grant` or `args` row changes nothing an image holds, and moves
no digest.

Some rows download whatever their publisher released last: a `deb github` row, a `deb url` or
`bin` row with no `sha256`, or a `repo` row. Such a row is the same row text from one release to
the next, so its digest cannot show that a newer release exists. `update` builds such an
application's own row again each time it is named, with podman's layer cache off for that row, so
the download is fetched again.

The update works in this order:

1. Every image is built before the box is touched. A build that fails leaves the box on its old
   image, which retagging does not move, and says
   `<id>: <row> did not build; the box is as it was`.
2. The box is then stopped, removed with its profile kept, and created again over `kdos/<id>`. The
   files the application wrote are under the box's home, outside the image, and stay.
3. The old images go last, top first, each removed only if podman allows it. An old runtime another
   box still runs on stays, and is released by that box's own update.

The room check counts every row it builds again, at the same rates as install, since the old images
stay until the new box exists.

An argument is one of three things:

- a catalogue id;
- a group, whose members that are not installed are each reported and skipped;
- `deb:<package>`, for a Debian-lane box.

A named application that is not installed is a failure. `--all` takes every store box the engine
lists (catalogue applications and `deb.<package>` boxes) whose image is out of date, and every one
whose download follows its publisher's newest release.

The lines it prints are install's:

- `    kdos/<row> is already here` for each row kept;
- `==> building kdos/<row>` for each built;
- then `==> <id> updated`, or `==> <id> is up to date` when nothing is out of date.

`--dry-run` prints which rows are current and which would be built again, and builds nothing.
`update` exits with the number of applications that did not update.

### install and uninstall

```sh
kdos-appbox install <id|group|deb:package>... [--dry-run]
kdos-appbox uninstall <id|group|deb:package>...
```

`install` builds an application on this machine and creates its box; `uninstall` removes it again.
Neither needs `sudo`: the images and the box are kept in your own container store, and the
launchers are written under your own home (see [Two trees](#two-trees)).

An argument is a catalogue id (`app.hugin`) or a group name (`graphics`). A group expands to its
members and duplicates are dropped. An argument that is neither, or that names a base or runtime
row, stops the command before anything is built.

An argument `deb:<package>` names one Debian package that no catalogue row describes. It is the
lane Discover uses for Debian's own packages. The install builds the image `kdos/deb.<package>`,
which is that package installed on top of the runtime its toolkit needs, and the box over it. The
image and the box are both named `deb.<package>`, with each `+` of the package name written as
`_`, since a box name cannot hold `+`. A name outside Debian's own package-name rule (a lower-case
letter or digit first, then lower-case letters, digits, `.`, `+` and `-`, at most 63 characters)
is refused before anything is built.

The runtime for a `deb:<package>` is chosen from what installing the package would pull in. Once
`kdos/base` is built, the install runs `apt-get update` and
`apt-get install -s --no-install-recommends <package>` in a throwaway container of it, every word
an argument of its own. `apt-get` is Debian's package installer, and `-s` makes it simulate: it
lists what it would install and installs nothing. The install reads the `Inst` lines of that list:

| The package pulls in | Built on | Why |
|---|---|---|
| a KDE Frameworks 5 library (`libkf5…`) | `rt-qt` | `plasma-integration` is Qt 6 only; a Frameworks 5 program, Okteta among them, takes the `gtk3` platform theme. One that also pulls a Frameworks 6 library through a helper is still one |
| a KDE Frameworks 6 library (`libkf6…`) | `rt-kde` | Breeze and the `kde` platform theme |
| Qt 5 or Qt 6 widgets | `rt-qt` | The `gtk3` platform theme and the Breeze GTK theme it reads. A Qt 6 program takes its palette from them; a Qt 5 program takes none and draws Qt's light palette, unless it applies the KDE colour scheme itself (see [Known gaps](../06-reference/known-gaps.md#a-boxed-qt-5-program-draws-qts-light-palette)) |
| GTK 3 or GTK 4 | `rt-gtk` | The Breeze GTK theme the session names |
| none of these | `base` | |

The runtime matters for how the program looks. Without the right runtime a Qt 6 program comes up
in Qt's built-in light palette and a GTK one in Adwaita under every accent. A Qt 5 program draws
the light palette on any runtime unless it applies the KDE colour scheme itself. A runtime the catalogue
does not carry is never chosen, and the package goes on the base.

When the simulation cannot run, the install says `<package>: apt could not say what it pulls in, so
it goes on the base` and builds on `base`. A dry run on a machine with no `kdos/base` previews
`base`. The choice prints `<package> is built on <runtime>`, and then that runtime's chain is built
like any other. The package's image is labelled `io.kdos.parent=<runtime>`, which is how the launch
environment and an uninstall find its chain again.

**How the images are built.** Install builds each application's chain bottom-up as a stack of
images, one per catalogue row, each `FROM` the one below: `kdos/base`, then `kdos/rt-gtk`, then
`kdos/app.hugin`. A second GTK application is therefore one apt pass rather than three, because the
base and the runtime images already exist, are current and are skipped. The image build context is
`/var/empty`, since nothing is copied in.

**What is already installed.** An application already installed, meaning a box of its id over
`image:kdos/<id>`, is reported as `==> <id> is already installed` and counts as installed. So
installing it again, or a group or `--pending` that names it, exits 0. `--pending` is the option of
`kdos app install` that builds the applications chosen in the installer. A `deb:<package>` box is
treated the same. A box of that name over any other base is somebody's own: the install stops for
that application, naming the box and its base and asking for `kdos-box remove <id>` first, and
builds nothing.

Install builds from the first row of the chain, base first, whose image is not current: absent, or
carrying no `io.kdos.row` label or one that is not the row's digest today (the label is described
below). A row under that one prints `kdos/<id> is already here` and is used as it is. A row at or
above it is built, and one whose image exists prints `kdos/<id> is out of date and is built again`
first. An image a KDOS update's catalogue has moved past, such as a base built from an older
snapshot, would otherwise carry the new application, which would then read `update` the moment it is
installed. When the builds end, built or not, each image a build replaced is offered to `podman
rmi`, top first. Podman refuses an image a box still uses; for one another image is built from, it
drops the image and keeps the layers that image uses. So an image nothing stands on, such as a base
kept after the last application on it was uninstalled, is freed, and one under an installed
application's box stays until that box moves to the new one with its own [update](#update).

**What each image holds.** Each image carries the label `io.kdos.row`, its row's digest. The digest
is the SHA-256 of two things: the digest of the row below it, and its own generated Containerfile,
written with the catalogue's `snapshot` as the file says it. SHA-256 is a standard checksum, a
short fingerprint of data that changes whenever the data does.

The generated Containerfile has an `ENV DEBIAN_FRONTEND=noninteractive` and a single `RUN`, so each
image adds exactly one content layer over its parent. Three details follow from that:

- A row with no packages, no vendor source, no download and no entry gets no `RUN` at all, which is
  what lets a non-Debian base such as `alpine` exist.
- A package list containing `:i386` enables that architecture first.
- An application row's `RUN` ends by writing its [engine record](#browser-engines).

**The licence line.** Before it builds anything for an application whose row has an `about`
licence, install prints that licence: `<id>: licence <licence>, from <author>`, or, for a
proprietary row,
`<id> is proprietary software. It is downloaded from <author> onto this computer under its licence,
<terms URL>; KDOS does not host or redistribute it.` The line is indented and not a `==>` line, so
Discover's meter does not count it. The box is then made with the row's
[`grant`](#the-catalogue-file) names, as `kdos-box create <id> base=image:kdos/<id>
grant=<names>`, and `kdos-box profile <id> grant=` takes them back.

**Data an application needs.** A data row an application needs comes with it. A
`needs <app> <data>` row makes installing the application build the data set too, as a box of its
own, unless its image already exists. The shipped catalogue has no `needs` row.

**Previewing.** `--dry-run` prints the generated Containerfiles and builds nothing. It tracks what
the same run has already covered, so a preview of two GTK applications shows the runtime once, as a
real install would build it.

**Downloads from a publisher.** A row with a `bin` row (see
[The catalogue file](#the-catalogue-file)) adds its publisher's download to the same `RUN`, in this
order:

1. The download URL is resolved and the file fetched.
2. A `sha256` row's checksum or a `sig` row's signature is checked.
3. apt installs the row's packages (and a `deb` download with them).
4. An archive is unpacked under `/opt/<id>` and given to uid 1000, the box's user under
   `--userns keep-id`, so an application that updates itself into its own directory can.
5. Each `entry` row writes `/usr/local/bin/<command>` and
   `/usr/share/applications/<command>.desktop` into the image, with its icon under
   `/usr/share/icons/hicolor`.

The store copies those out like any package's, so the launcher, the shim and the window rule come
from them. A catalogue word that would put a quote, a `$`, a backslash or a shell operator into the
`RUN` line makes no Containerfile, and the install says the row has none.

**Extra suites.** A row whose chain has a `release` row (`rt-gaming`'s `trixie-backports`) gets
that suite of the same archive, at the same snapshot, added to its sources, and its packages
installed with `apt-get -t <suite>`. Every row built on it does the same.

#### Is there room?

Building an application takes disk space, so install checks for room before it builds anything.
It estimates the disk space the build needs and compares it with the free space where podman keeps
its images (`$XDG_DATA_HOME/containers/storage`, or the nearest directory of it that exists). Every
row of the chain it builds counts, from the first one that is not current up:

- a row with a size counts twice its `meta` size, because the downloaded packages sit beside the
  unpacked ones and the commit writes a copy of the layer, plus 128 MiB for what the packages'
  maintainer scripts write and the caches the layer copies up from its parent;
- a row that carries no size counts 384 MiB.

A row's size is what its image adds on disk over its parent's, and for a base its whole image. The
sizes in the catalogue come from two measurements:

- The base and runtime sizes are `du` of each built image on Debian trixie.
- The application and data sizes are the summed `Installed-Size` of every package the row's chain
  installs and its parent's chain does not, as `apt-get install -s --no-install-recommends`
  resolves them at the catalogue's snapshot. A row with a `deb` source adds the package's own
  `Installed-Size`. A `repo` row's repository is added under its pinned key first, so apt sizes the
  vendor's packages with Debian's.

`testing/catsizes.py` computes them and, with `--write`, rewrites the application and data rows'
`meta` lines. A vendor package that carries no `Installed-Size` (Spotify's, Brave's keyring) is
downloaded and unpacked, and the `du` of its files is counted instead; a row with a package it
cannot size either way is reported, and `--write` leaves that row's figure as it stands.

When the estimate is more than the free space, install builds nothing for that application and
prints `<id>: not enough room — the build needs about <N> and <M> is free where podman keeps its
images`. On a live session, where that space is the memory overlay, the sentence adds that
everything the session writes shares it, and suggests installing on an installed system, on a live
session with a persistent store (`kdos persist`), or on a machine with more memory. A
`deb:<package>` install makes the same check for its base row, and again for the runtime chain it
chooses.

#### When a build fails

The room check is an estimate from sizes measured on one day's snapshot, so a build can still run
out of space, most often on a live session. To let you find the reason, each row's build writes
both of the container engine's output streams to `~/.cache/kdos-appbox/build-<id>.log` (under
`$XDG_CACHE_HOME` when that is set). The log holds the steps and every `RUN`'s output from standard
output, and podman's final `Error:` line, which names the reason, from standard error. The next
build of that row replaces it.

When a build fails, install prints, on standard error:

1. `the build's last lines (all of it: <log>)`;
2. the last eight lines of the log, which hold apt's or podman's own reason, such as a package with
   no installation candidate or `no space left on device`. A line longer than 300 characters is
   shortened to its first 100 and its last 180 characters, joined by `…`, because podman's
   `Error:` line repeats the whole `RUN` and puts its reason at the end;
3. `<id>: <row> did not build`.

Under `-v` the build draws on the terminal as it runs instead, and no log is written. When the log
cannot be created, install says so, with the reason, and runs the build on the terminal the same
way.

Nothing rolls back. Six applications where the fourth fails to build leaves the other five's images
built and names the fourth. What one application built is not harmed by a later one failing, and
undoing it would throw away a long apt run.

Progress is one flushed line per step (`==> building kdos/app.hugin`, `==> app.hugin installed`),
so a program showing install progress can read standard output without parsing the container
engine. Such a program should start `kdos-appbox` itself and read its output directly. A service
that `ksvc`, the service supervisor, runs cannot carry it: the supervisor sends a supervised
program's output to syslog and `/run/kdos-svc.<name>.log`, never to whoever started the service
(see [Supervision and logging](daemons.md#supervision-and-logging)).

#### Creating the box and the launchers

When the images are built, install creates the box with `kdos-box create <id>
base=image:kdos/<id>`. The image is the one just built, `localhost/kdos/<id>` in your own image
store. An `image:` create uses a stored image as it is, without asking a registry, a server that
images are downloaded from (see [kdos-box](#kdos-box)). The box is created by `podman create` over
that image with the flag set described under
[What a box is created with](#what-a-pack-box-is-created-with).

When the create fails, install prints `<id>: the image built and the box did not: <reason>`, where
the reason is the last line `kdos-box create` printed. It counts the application as failed and does
not regenerate the launchers for it. The images stay built, and `kdos-box remove <id>` deletes the
profile the failed create wrote.

Where a box is created, install regenerates your launchers before the command returns. A launcher
is the menu entry and icon that starts an application. Every regeneration (after `install`,
`uninstall` and `import`, and `genlaunchers --packs --user`) writes your tree from two sources
together. It has to, because each run writes the whole set and either source alone would delete
the other's launchers:

- **The store boxes.** For every container whose name is a catalogue `app` row and whose profile
  names no base other than `image:kdos/<id>`, it extracts `usr/share/applications`,
  `usr/share/icons/hicolor` and `usr/share/pixmaps` from the image `kdos/<id>`, so a store box's
  icons are exported under its launcher id as a pack's are. An entry in `usr/share/applications`
  that is a symbolic link is replaced by the file it names in the image (Discord's
  `discord.desktop` is `../discord/discord.desktop`); copied as a link it would point nowhere on the
  host, and the application would get no launcher. It also takes the row's catalogue `cmd`
  rows, which become shims and table rows like any command. A store box with either counts.
- **The installed app packs**, read as `--packs` reads them. The extraction above reads the image,
  not the container, so a pack box whose application was never built here yields nothing from it
  and is covered by this pack walk instead.

With no catalogue, or no answer from podman, the regeneration is the pack walk alone. The exit
status of `install` is the number of applications that failed.

#### What uninstall removes

`uninstall` first checks that there is something to remove. An id with no container and no
`kdos/<id>` image prints `==> <id> is not installed`, counts no failure and so exits 0. A group's
uninstalled members are skipped the same way. A profile alone does not make an id installed: the
first uninstall keeps the profile, so a second uninstall of the same id says `not installed` and
leaves that profile where it is. A `deb:<package>` uninstall follows the same rule over its box
`deb.<package>` and its image `kdos/deb.<package>`, printing `==> deb:<package> is not installed`.

Otherwise `uninstall` works in this order:

1. **The box.** A box with a container is stopped with the
   [`kdos-box stop`](#how-stop-ends-a-box) sequence, since a box outlives its application's last
   window, and then removed with `kdos-box remove`. As
   after any `kdos-box remove`, its profile and `~/.local/share/kdos/boxes/<id>` stay. A box
   installed and never started has a profile and no container, and `kdos-box remove` deletes that
   profile, which takes the box out of `kdos-box list`. When the stop leaves the box up or the
   remove refuses, the uninstall stops here, printing `<id> was not uninstalled` and counting a
   failure. A podman that cannot say whether the box has a container (`podman container exists`
   exits neither 0 nor 1) stops the uninstall the same way, before any image is touched.
2. **The images.** It removes the application's own image, then each runtime above the base, top
   down, stopping at the first one that a remaining container's chain still names. Which runtimes
   are still wanted is asked of the catalogue rather than of the engine, because a dangling-image
   sweep cannot tell a runtime nothing uses from one whose only application is mid-install.
3. **The launchers**, regenerated from what remains.

The base image is never removed: it is every chain's floor, and the next install would build it
again. A `deb:<package>` uninstall reads the row its image stands on from the image's
`io.kdos.parent` label before removing it. It then removes that runtime chain's images top down by
the same rule, and a `deb.<package>` box counts as standing on that chain.

When no remaining box stands on the base, the uninstall, a `deb:<package>` one included, says so
and shows the command that frees the space:

```text
kept kdos/base and debian:trixie-20261123-slim (about <size> together),
the floor of every store application; to give the space back:
podman rmi kdos/base debian:trixie-20261123-slim
```

The line names the image the catalogue's `base` row is built `FROM`, and the size podman gives the
base image, which counts the layers below it. The size is in MB or, from 1 GB up, in GB, and it is
left out when podman cannot say.

#### The Debian snapshot

A snapshot is a copy of Debian's package archive as it stood on one date. Two lines of the
catalogue fix that date: its `snapshot` line pins the Debian archive the packages come from, and
its `image base` row the Debian image the base is built `FROM`.

What ships names one date in both: `snapshot = 20261123T000000Z` and
`image base debian:trixie-20261123-slim`, the dated tag Debian built from that snapshot. The
packages installed on top therefore cannot disagree with the root filesystem under them, and every
machine builds what the release's sweep tested. A release moves both in one change, to Debian's
newest dated `trixie-<date>-slim` tag and the date its sources file names. `testing/selftest.sh`
fails while the two dates differ.

The proof of a pin is in two parts. The first is `testing/catcheck.py`, which reads the pinned
snapshot's indexes with no container and checks every row:

- that its chain resolves layer by layer as apt resolves it, i386 and the `release` suite
  included;
- that each `cmd` and desktop entry it relies on is shipped by its packages;
- that each vendor source it names answers, and each `repo` key holds its pinned fingerprints;
- that its toolkit has the runtime it needs.

The second is the store lane of `testing/appsweep.sh`. It builds each row on a booted machine with
`kdos app install` and launches it. It then records the window's look against the colour scheme,
its GPU driver, its PipeWire node, and whether the portal, the tray and notifications answer from
inside its box. See [catcheck.py](../05-developer/testing.md#catcheckpy) and
[The store lane](../05-developer/testing.md#the-store-lane).

The `snapshot` line has two other values:

- `snapshot = auto` runs the base image once per process and reads the date out of its
  `/etc/apt/sources.list.d/debian.sources`, from a comment line of the form shown below.
- `off` reads the live archive.

```text
# https://snapshot.debian.org/archive/debian/20261123T000000Z
```

With a pin, each `RUN` writes its own `debian.sources` naming
`http://snapshot.debian.org/archive/debian/` and `…/debian-security/` at that date. Three details
of that file and its use have reasons:

- It turns off `Acquire::Check-Valid-Until`, because a snapshot's release file is stale by
  definition.
- The URL is plain HTTP because the base row is the one that installs `ca-certificates`. The
  archive's integrity comes from its signature, not the transport.
- Both `apt-get` calls of the `RUN` pass `-o Acquire::Retries=3`, because `snapshot.debian.org` is
  one archive with no mirror and drops a busy client's connections.

If the comment line is missing or has a different form, `auto` cannot be resolved. The install
warns that it is building against the live archive and carries on unpinned rather than refusing to
install. That warning is the only way to tell an unpinned build from a pinned one afterwards.

### export and import

```sh
kdos-appbox export <file.ktar> <id|group>...
kdos-appbox import <file.ktar> [<id>...]
```

`export` writes a set of installed applications as packs in one file, and `import` installs
applications from such a file. An export is for a machine with no network or for keeping a
known-good set.

`export` needs a selection, a list of ids or groups, and skips, with a message, any id whose image
is not built here. `import` does not need one, because the archive carries its own; naming ids
narrows it.

The file is a plain tar archive, a single file that holds other files:

```text
apps.ktar
  SELECTION        what was picked, as text
  PACKAGES         the pack index: id, version, kind, size, sha256
                   and file name per pack
  PACKAGES.sig     present when a signing key was readable
  app.hugin.kpack
  app.scribus.kpack
```

Each pack is made in three steps: a throwaway container is created from `kdos/<id>`, it is
flattened with `podman export`, and the tree is packed with `kdos-pack build`.

The pack's metadata carries the row's id and kind, the catalogue name and tagline, and the export
time as its version. It also carries the rows the pack lane cannot ask the catalogue for:

- an application or runtime row's `env` chain, as `env =` lines;
- its `cmd` rows, as `command =` lines;
- its `needs` rows, as `needs =` lines;
- a data row's `graft` and `boxgraft` rows, as `graft =` and `boxgraft =` lines.

The index is written by `kdos-pack index`, with `--sign $KDOS_PACK_KEY` when that file exists.

Four choices shape the format:

- **Packs, not a container-engine save.** A store install is unchecked content from a package
  archive; a pack is checked by `kdos-packd` when it is installed into the pack store, against the
  payload hash in its own footer. An imported application therefore arrives intact or not at all,
  where a store-built one is taken as the image build left it.
- **`podman export`, not the overlay store.** An image's content is spread across its layers, and
  only an export flattens them. It also keeps overlay whiteouts (the files overlayfs uses to mark a
  deletion) and `trusted.overlay.*` extended attributes out of play, which is what lets this run
  without root.
- **`kdos-pack build`, not `mkfs.erofs` directly.** `mkfs.erofs` is the tool that writes
  [EROFS](../06-reference/glossary.md#erofs), the read-only filesystem a pack holds. The build
  command already carries the reproducible flag set, so there is one answer to how a pack is made.
  Its `--force-uid=1000` is what lets an export run unprivileged: a box runs with
  `--userns keep-id`, so the process inside is uid 1000, and a tree owned by real root is one it
  could create nothing in.
- **An unsigned index says so.** With no readable `KDOS_PACK_KEY` the set still indexes and imports,
  but the export prints that the index is UNSIGNED and that an import treats these packs as
  unsigned.

**How a set is signed.** The packs an export builds carry no signature block of their own; a signed
set is vouched for by its index. When the archive holds both `PACKAGES` and `PACKAGES.sig`, import
copies them into the daemon's staging directory as `<tag>.PACKAGES` and `<tag>.PACKAGES.sig`, names
that index in each `install` it sends, and removes both when the import ends. `<tag>` is the name of
the directory the import unpacks into (below). The daemon reads only
an index a request names, so another install running at the same time is judged on its own index
or none.

The daemon checks each pack's payload against the hash in its own footer. It then accepts a pack
whose hash a signed index it trusts lists, so a set signed with a key in `/etc/kdos/keys/packs`
imports as signed. An unsigned set's packs have only the footer hash, which does not catch a pack
whose payload and footer were rewritten together. The daemon accepts them as unsigned, and a daemon
started with `KDOS_REQUIRE_SIG` refuses every one of them. A pack in the store is not hashed again
when it is mounted.

**What import does.** Import unpacks only the members it needs: the archive's `SELECTION` when no
id is named, its `PACKAGES` and `PACKAGES.sig`, and the pack of each selected id. It reads their
names from the archive's listing and extracts them by name into a directory it makes, under a
random name, `kdos-import-XXXXXX`, inside the pack daemon's staging directory
(`$KDOS_PACK_STORE/staging`, by default `/var/lib/kdos/packs/staging`). That directory is on the
filesystem the packs are installed to, which on an installed machine is the one that holds `/home`,
so a set larger than the memory-backed runtime directory still imports. Import then moves each
selected pack into the staging directory itself as `<tag>.<id>.kpack`, `<tag>` being that
directory's name, and asks the daemon to install it by file name, never by path. That rule is what stops a request
reachable from the `wheel` group from turning into a mount of an arbitrary device.

For each pack the daemon accepts, import asks the daemon for its kind:

- A data pack is grafted (`graft <id>`, which prints `<id>: N graft(s)`) and gets no box, since the
  daemon never composes one into a root filesystem.
- Any other pack gets its box with `kdos-box create <id> base=pack:<id>`.

Three cases do not end in a new box:

- **A pack the daemon refuses** is named and skipped; the rest of the archive still imports.
- **An id whose box already exists**, whether a store box of that name or the box an earlier import
  made, is not staged. Import prints `<id>: already installed (box <id> exists — …)` and counts it
  apart from both the imported and the failed. `kdos-box remove <id>` and the import again moves
  the box onto the set's pack, and its launchers then come from the pack alone, though the store
  image `kdos/<id>` stays built until `podman rmi` removes it.
- **A box create that fails** prints `<id>: the pack installed and the box did not: <reason>`, asks
  the daemon to remove the pack it has just installed and says whether it did, and counts a
  failure.

The last line reports how many imported, how many were already installed (when any were) and how
many failed, and the exit status is 1 if any failed. An import that exits, including on an archive
that does not unpack or has no `SELECTION`, removes the directory it unpacked into and everything it
staged under its tag.

**A killed import.** An import that is killed, by Ctrl-C or by Discover's Cancel, removes nothing:
its directory and staged files stay in the staging directory, which is on disk and survives a
reboot. The next import by the same account removes them before it unpacks, and so does
`session restore` at every login. An import holds a lock on its directory while it runs, so
neither touches the directory of an import still running. Neither removes another account's
leftovers, which wait for that account's next import or login.

When at least one imported, import regenerates
your launchers the way install does, from the store boxes and the installed packs together. The
same limit applies on a machine that also holds store boxes: with no catalogue, or no answer from
podman, the regeneration is the pack walk alone, which leaves the store boxes' launchers out (see
[install and uninstall](#install-and-uninstall)).

**The selection file.** `SELECTION` is plain text and can be edited or compared. It is laid out
like this:

- It opens with `#` comment lines giving the export date and the catalogue's identity (its row
  count and byte length).
- A `group <name>` line records a group that was picked, and a bare line is an id.
- Under each `group` line the export writes the ids that group held in the catalogue at export.
  After the groups come the ids named directly on the command line.
- Each id is written once, under the first group that holds it when a group does.

Import reads only the bare id lines. A bare `import` therefore installs every member of every
picked group and every named id, whatever the catalogue on the importing machine says the group
holds. An id whose application was not built on the exporting machine is still listed but has no
pack; import prints `<id>: not in this archive` and counts it as a failure.

### list, apps, warmup, status

Three of these commands print what is on the machine, and `warmup` starts boxes.

| Command | Prints or does |
|---|---|
| `list` | Every container, its image, its state, and `custom` or `default` depending on whether a profile file exists |
| `apps` | Every row of both name-to-command tables: the name, `baked` (the system table) or `user`, then the command and, when the row has one, the pack it runs in |
| `warmup` | Composes and starts the boxes your favourites file names, each with its keeper. See [Warmup and collection](#warmup-and-collection) |
| `status` | What the pack daemon reports, then the state of one box or of every store box. See below |

`status` prints, in order:

1. **The pack daemon's report.** When the daemon refuses, the first line is its reason,
   `packd : <reason>`: a user who is neither root nor in `wheel` sees `packd : not permitted`, and
   a refusal with no reason prints `packd : refused`. `packd : not answering` means only that no
   daemon answered on the socket, or its reply could not be read.
2. **The boxes.** With `-b <box>`, the state of that box, as `box   : created (<state>)` or
   `box   : not created (first launch will) (absent)`, then the `state :` lines of the boundary its
   last launch recorded (see [Confinement](#confinement)). With no `-b`, every box made from a store
   image, one `store : <box> (<state>)` line each, or `store : none`, followed by the box line only
   when the placeholder box `kdos-apps` exists. When podman cannot be asked, it prints the
   placeholder's line as with `-b`.

### store --selftest

`kdos-appbox store --selftest` is a test of the program itself. It checks the Containerfile
generator, the row digests and the `SELECTION` writer and reader offline, against the catalogue
named by `$KDOS_CATALOGUE`. Among its checks:

- a download is fetched before apt and unpacked after it;
- a checksum or a signature is checked before the unpack;
- a URL with a shell character, or an entry whose program holds one, gets no Containerfile;
- a runtime's change moves its own digest and its children's and not its parent's.

Like the catalogue self-test, it needs no container engine.

`testing/selftest.sh` runs more checks over the shipped catalogue:

- It runs `install <every group> --dry-run`, and an `install --dry-run` of every `app` row, so a
  row the generator refuses fails the suite by name.
- It checks that the catalogue's `snapshot` and its `image base` name one date.
- It drives `update`, `catalogue --updates` and an install over an out-of-date base over a fake
  podman that keeps each image's label and ID in files, and checks that the install offers the
  base it replaced, and that alone, to `podman rmi`.

## The catalogue file

The catalogue is the text file that lists every application `kdos-appbox` can build, one row to a
line. You would read this section to understand a row, or to add an application. The file is
`src/system/kdos-appbox/catalogue` in the tree and ships unchanged. It is read in one pass, line by
line. A `#` starts a comment only as the first non-blank character of a line, so a tagline may
contain one.

The first word of a line says what kind of row it is:

| Row | Form | Meaning |
|---|---|---|
| Pack row | `<kind> <id> <parent> <apt packages …>` | `kind` is `base`, `runtime`, `app` or `data`. `parent` is the row this one is built on, `-` for a base. A package list of `-` means none |
| `meta` | `meta <id> <name>\|<category>\|<bytes>\|<tagline>` | What Discover and `kdos app` show. Optional: a row with none presents as its own id, category `Other`, size 0 and no tagline. See [Row details](#row-details) |
| `group` | `group <id> <description>`, then `group <id> <member ids …>` | The first line for a group is its description; later lines list members, recognised by the `app.` or `data.` prefix |
| `snapshot` | `snapshot = auto` \| `<date>` \| `off` | Which Debian archive the packages come from. See [The Debian snapshot](#the-debian-snapshot) |
| `image` | `image <base-id> <ref>` | A base built `FROM` that image instead of `debian:trixie-slim`. `base` is `debian:trixie-20261123-slim`, of the snapshot's date, and `alpine` is `alpine:3.24.1`. `snapshot = auto` reads its date from `base`'s image |
| `env` | `env <id> NAME=VALUE` | A variable for every launch of a store box whose chain contains this row, and an `env =` line in an exported pack's metadata. See [The environment a box gets](#the-environment-a-box-gets) |
| `needs` | `needs <app-id> <data-id> …` | Data rows installed together with the application |
| `deb` | `deb <id> github <owner>/<repo> <asset> [<tag-prefix>]` | A package Debian does not carry, attached to a GitHub release. `<asset>` is the file name, with `{tag}` standing for the tag and `{version}` for the tag less the prefix. Nine shipped rows are of this form, `deb app.vscodium github VSCodium/vscodium codium_{version}_amd64.deb` among them. See [Row details](#row-details) |
| `deb … url` | `deb <id> url <https-url> [<sha256>]` | A vendor's own `.deb`, by a URL that may redirect to its current release (`app.discord`, `app.zoom`, `app.steam`). A digest pins the bytes: any other download stops the build with `<id>: <url> is not the pinned download (sha256 <digest>)`. Without one the download is as good as the vendor's TLS, which is what a `latest` URL has to be |
| `repo` | `repo <id> <uri> <suite> <component\|-> <key-url> <fingerprint>[,<fingerprint>…]` | A vendor's apt repository, `-` for a flat one; eleven shipped rows. The row's packages are then the vendor's, resolved with the snapshot's, and the repository stays in the image's sources. See [Row details](#row-details) |
| `grant` | `grant <id> <name>[,<name>…]` | What the application's box is granted when the install makes it, every row's names joined into one `grant=` argument. `secrets` is the Secret Service, where Electron and Chromium keep their logins |
| `args` | `args <id> <program> <flags…>` | Arguments the program needs in a box, added to its launchers before their field code (and before a `--` that ends the options, as Discord's `--url -- %u` has) in place of the [browser-engine](#browser-engines) arguments, so the row names every flag the program needs |
| `bin` | `bin <id> <format> <url> [<tail>]`, `bin <id> <format> github <owner>/<repo> <asset> [<tag-prefix>]` | An application its publisher ships as an archive. `<format>` is `tar` (any compression GNU tar reads; zstd needs the row to name the `zstd` package), `zip` or `appimage`, unpacked under `/opt/<id>`; a `.deb` is a `deb` row. See [Row details](#row-details) |
| `sha256` | `sha256 <id> <hex>` | The checksum a `bin` download must have, checked with `sha256sum -c` before anything unpacks. A row with one is a download that never moves, so `update` treats it like a Debian row |
| `sig` | `sig <id> <fingerprint> <key-url>` | A detached signature check: `<download>.asc` is fetched, the key at `<key-url>` is imported into a keyring of the build's own, and the build stops with `<id>: the download is not signed by <fingerprint>` unless gpg reports a good signature whose primary key is that fingerprint (40 hex digits, either case) |
| `entry` | `entry <id> <command>\|<name>\|<program> [args]\|<icon>\|<categories>[\|<mime types>]` | The launcher a download does not ship, written into the image. `/usr/local/bin/<command>` runs `/opt/<id>/<program>` (or `<program>` when it is absolute) with the arguments, and `<command>.desktop` runs `<command> %U`. `<icon>` is a `.png` or `.svg` under `/opt/<id>`, an `https://` URL to one, or an icon-theme name. A file is placed under `hicolor/256x256` (`.png`) or `hicolor/scalable` (`.svg`) as `<command>`. The command is letters, digits, `.`, `_` and `-`. The program and its arguments may add `/`, `+`, `=`, `,`, `:` and spaces and nothing else |
| `release` | `release <id> <suite>` | A suite of the same Debian archive, at the same snapshot, added for this row and every row built on it, whose packages are installed with `apt-get -t <suite>`. The shipped row is `rt-gaming`'s `trixie-backports`. With `snapshot = off` the suite is a sources file of its own on `deb.debian.org` |
| `about` | `about <id> <licence>\|<author>\|<homepage>\|<description>` | What Discover shows on the page of an application no Debian component describes, such as a vendor row's; a component fills only the fields it leaves empty. The description is the rest of the line, as plain text. Read in any position. `kdos-appbox install` prints the licence and author before it downloads anything. The licence also decides the row's label; see [Row details](#row-details) |
| `cmd` | `cmd <id> <name>` | A command the application provides. Each becomes a shim and a table row when your launchers are regenerated from the store boxes, and a `command =` line in an exported pack |
| `graft`, `boxgraft` | `graft <id> <from> <to>`, `boxgraft <id> <from> <to>` | Where a data row's files land, on the host and inside a box. They travel as `graft =` and `boxgraft =` lines in the data row's exported pack, and `kdos-packd` lands them when `import` installs that pack; a data row the store builds is an image and is grafted nowhere |

### Row details

Five rows need more than a table cell.

**`meta`.** Two of its fields have rules.

- *The category.* A category written as `A;B;` shows as `A`. A category the catalogue writes is one
  main desktop-entry category, `AudioVideo`, `Development`, `Education`, `Game`, `Graphics`,
  `Network`, `Office`, `Science`, `Settings`, `System` or `Utility`, so Discover can show its icon
  for an application with none of its own. `testing/selftest.sh` refuses any other.
- *The tagline.* The tagline is the card's second line and the page's heading, under the name. An
  application's or data row's tagline therefore says what it does without repeating its name.
  `testing/selftest.sh` refuses one that holds the name anywhere or opens with the name's first
  word, each as a whole word. It also refuses one whose parenthesised aside spells the one to three
  words before it again (`VS Code (vscode)`).

**`deb … github`.** The build has to find which release to download, and it does so in these steps:

1. The tag is the one `https://github.com/<owner>/<repo>/releases/latest` redirects to.
2. When that tag does not start with `<tag-prefix>`, the tag is the newest one with the prefix in
   the repository's release feed (`releases.atom`). This picks one product of a repository that
   releases several, such as Bitwarden's `desktop-v`.
3. `https://github.com/<owner>/<repo>/releases/download/<tag>/<asset>` is fetched, checked with
   `dpkg-deb --info` and handed to apt.

No request goes to GitHub's API, which answers 60 unauthenticated queries an hour from one address.
No tag stops the build with `<id>: no release[ tagged <prefix>] of <owner>/<repo> could be read:
GitHub could not be reached, or it lists none`, which the build's last lines show. Owner,
repository and prefix may hold only letters, digits and `. _ -`, and the asset those and `+`,
ending in `.deb`; anything else makes no Containerfile.

**`repo`.** The build trusts a vendor's repository only through the keys the row pins:

1. It fetches the key over https into a throwaway keyring.
2. It stops with `<id>: the key at <key-url> does not hold the pinned key <fingerprint>` unless
   every pinned fingerprint is in it.
3. It gives apt a keyring of those keys alone, `/etc/apt/keyrings/kdos-<id>.gpg`, named by
   `/etc/apt/sources.list.d/kdos-<id>.sources`.

The repository may be `http`, as the snapshot is, since apt checks it against the key; the key URL
is `https`.

In the image of any row with a `deb` or `repo` source, every file the row's build adds under
`/etc/apt/sources.list.d` but the row's own `kdos-<id>.sources` is removed after the install. This
takes away the entry a vendor's own install script writes (Chrome's `google-chrome.list`) and keeps
what the parent images hold. The reason is that a second entry for the same repository under
another key is `Conflicting values set for option Signed-By` on the next apt pass.

The same images get `/usr/share/desktop-directories` before the vendor's package is installed. A
vendor's install script may place its launcher with `xdg-desktop-menu` (Spotify's does), and in an
image without that directory `xdg-desktop-menu` prints `No writable system menu directory found`
and installs nothing. The script carries on and the build succeeds, so the application would have
no launcher.

**`bin`.** The download is found in one of three ways:

- A `github` row finds its release and fills `{tag}` and `{version}` in `<asset>` exactly as a
  `deb github` row does, with no API query.
- Otherwise, with no `<tail>`, `<url>` is the download, redirects followed.
- A `<tail>` is a file-name tail: the download is the first quoted `https://` URL in `<url>`'s
  answer that ends in it, and an answer with none stops the build with
  `<id>: no download ends in <tail>. …`.

URLs must begin `https://` and hold only letters, digits and `: / . _ - ? = & % + ~ , @`. A row
with both a `deb` or `repo` row and a `bin` row makes no Containerfile.

**`about`.** The licence field decides the row's label. `LicenseRef-proprietary`, alone or as
`LicenseRef-proprietary=<url of the vendor's terms>` (AppStream's spelling), makes
`kdos-appbox catalogue` report the row `proprietary`, which Discover and `kdos app` label
*Box app · Proprietary*. The install and Discover's page both say it is downloaded from its vendor
under the vendor's licence and that KDOS does not host it. `kinstall` does not read the row, and
`kdos app install` shows the line because it runs `kdos-appbox install`.

### Order and limits

**Order.** Pack rows, `group`, `image`, `env`, `cmd`, `needs`, `deb`, `repo`, `bin`, `sha256`,
`sig`, `entry`, `release`, `grant`, `args`, `about`, `graft` and `boxgraft` rows may appear in any
order. The whole file is read before any chain is resolved, and a parent or a base is looked up by
id wherever it stands.

A `meta` row is the exception. It is applied as it is read, so it must come after the pack row it
describes. One placed above that row is dropped without a message, and the application presents as
its own id, category `Other`, size 0 and no tagline.

**Limits.** A chain cannot be closed when a row names a parent that is not in the file at all, or
when it runs past 16 rows, which is also where a cycle ends. The install then stops for that
application with `<id>: no chain — a parent is missing from the catalogue`, where `<id>` is the
application's, not the missing parent's.

The file holds at most 512 pack rows and 32 groups. A 513th pack row stops the catalogue loading at
all, with `more than 512 rows`, and a 33rd group is ignored.

## The launch path

This section follows one launch from the command to the running program. It is the place to look
when a boxed application is slow to start, or does not start at all, and you want to know which
step is responsible. Every launcher on the system and the login warmup depend on the order of
these steps, so they are given in order:

1. **Choose the storage driver, once.** The storage driver is the way the container engine keeps
   a container's files on disk. Every invocation, under any name including a shim's, checks this
   first; it settles only once per user. See [Storage drivers](#storage-drivers).
2. **Resolve the box.** The program works out which box the launch belongs to, in one of three
   ways:

   - A generated launcher for a pack application writes
     `Exec=kdos-appbox -b <pack> -l <launcher-id> run <exec>`, so the box and the launcher are
     named outright.
   - A shim looks its own name up in the name-to-command table and takes the box from the row.
   - Without either (a prompt, an entry naming no box) the box is resolved from the command as
     described under [run](#run).
3. **Resolve the launcher id.** The launcher id is the application id KWin gives the launch's
   windows. It decides the icon a window shows, the pinned task it lights and the window rule that
   colours it, so it must be the file name of a launcher `genlaunchers` wrote. It comes from one of
   three places:

   - `-l` names it.
   - A launch without one (a shim, a prompt, `kdos-box run`) asks the box's own launchers which of
     them runs this program. They are matched by the same key the name-to-command table is matched
     by. A program none of them runs takes the box's own name.
   - A throwaway box takes the launcher id of the box it was made from.
4. **Say that a box is starting**, if it is not already running. This is a desktop notification,
   "Starting app". It is sent in the background so it can never hold up the launch.
5. **Recover a stuck box.** A box can be left in the state *stopping*, and a box in that state
   cannot be started. Two things leave a box there:

   - A `podman stop` from outside KDOS that times out on a box sharing the host's PID namespace
     (see [kdos-box stop](#how-stop-ends-a-box)). A PID namespace is the kernel's separate
     numbering of processes for a container, and a box that shares the host's sees the host's
     processes. Asking the engine to start the box then fails with "container state improper",
     which names nothing a person can act on.
   - An application hung in uninterruptible I/O, which can leave a box there for good.

   The recovery runs the stop sequence with a three-second grace. It reaches the box's
   applications and its init but not the other launches waiting for the box, so two launches into
   a stuck box do not end each other. What happens to a box that is still stuck depends on where
   it keeps what it wrote:

   - A pack box still `stopping` after that is removed, with a "Resetting app container"
     notification. Nothing is lost: its packs are read-only and its writable layer is on disk
     outside the container, so the next step creates the container again over the same stack.
     Its scope goes with it when it is empty, as under
     [What remove keeps and deletes](#what-remove-keeps-and-deletes).
   - Any other box, a store box or one whose profile records no base, keeps its writable layer
     inside the container, so it is never removed here. It is left `stopping`. The launch stops
     with an "App container stuck" notification and exits 1. The warning names
     `kdos-box remove <name> --force`, which discards everything the box wrote. The profile is
     kept, so the launch after that creates the box again over its image.

   `kdos-box start` shares this recovery: it creates a removed pack box or store box again before
   starting it, and exits 1 for a box it left stuck.
6. **Create the box, if it does not exist.** How the box is made depends on its lane:

   - For a pack box this asks `kdos-packd` to compose the stack and runs `podman create --rootfs`
     over it.
   - A store box (`base=image:kdos/<id>`) whose container is gone is created again over its
     image, printing `==> Recreating '<box>' from <image>...`.

   Both take the flag set under [What a box is created with](#what-a-pack-box-is-created-with).
   Both are created under a lock (`$XDG_RUNTIME_DIR/kdos-appbox.create.lock`), so a launch and the
   login warmup cannot race to create the same container.

   A pack box's first launch prints `==> First launch: composing '<box>' from packs...`. If the
   daemon is not running, or refuses, the launch says which, and an image missing from your store
   is named as not present. Either failure stops the launch with
   `could not create box '<box>': <reason>` and an "App not started" notification carrying the
   same reason, which is podman's last line when podman refused.

   Boxes that already exist are handled at this step as well:

   - A stopped pack box, one whose profile's base is `pack:<id>`, is removed and created again
     over the same packs in three cases. The first is when its container shares the session's
     runtime directory. The second is when its cgroup scope belongs to a login session that has
     ended, whose recorded cgroup parent can never be made again, or to another login than the
     one starting it, whose scope the kernel refuses to move this login's processes into. The
     third is when it has no scope and the login starting it can hold one, so a box made from a
     login that could not gets its scope back. A cgroup, or control group, is the kernel's way of
     grouping processes so that limits can be set on the group.
   - A stopped pack box with another login's scope and a `memory`, `cpus` or `pids` limit is
     neither removed nor started from a login whose cgroup is root's, which can hold no scope:
     `crun` would refuse the limit there. The start fails, saying to start it from the login
     session that made it.
   - The removed container's scope goes with it as under
     [What remove keeps and deletes](#what-remove-keeps-and-deletes), when it is empty. A scope
     whose login has ended is gone already; another login's empty one is removed from its
     `delegated` subtree, which the user owns.
   - The state read, the remove and the new create run under the create lock, held through the
     `podman start`. A box another start has started or is stopping meanwhile is left alone, so
     two logins starting one box never remove the box the other has just started.
   - A box with no profile, such as a distrobox made with `distrobox create` (`kdos-fetch-app`'s
     among them), shares the session's runtime directory by design and keeps everything installed
     in it inside its container. It is never removed or composed, only started with
     `podman start`.
7. **Start it, composing first.** A pack box's merged root lives under `$XDG_RUNTIME_DIR`, which is
   a temporary filesystem, one held in memory. After a reboot the container therefore still exists
   but the root it was created over is gone. That is why a pack box is composed before every
   start. The daemon counts references, so composing is idempotent: repeating it changes nothing.
   A box that is already composed therefore costs one round trip. A store box has no pack base
   and is started as it is.

   A start that fails stops the launch the same way, with `could not start box '<box>': <reason>`
   and an "App not started" notification, so the "Starting app" notification is never the last
   word.
8. **Wait for readiness.** A box is ready when the user account inside it exists. The box's init
   prints `container_setup_done` at that moment: `kdos-boxinit` in a pack box or a store box,
   distrobox's init in a development box. If that line is not yet in the container's log, the
   launch waits for it, for at most 30 seconds. The wait matters because running a program in a
   box before that point runs it with no user. A box that is not running is not ready.

   Three details of the check decide whether the line is believed:

   - *Only this start's log counts.* The check runs `podman logs --since` with a point in time.
     That point is the later of two: the container's `FinishedAt`, which is the end of its
     previous run, and two seconds before its `StartedAt`. Both come from `podman inspect`.
     `StartedAt` alone would be too late. podman takes it after the runtime's start returns, when
     the init is already running, and conmon, the monitor process podman keeps beside each
     container, stamps each line as it reads it. So `kdos-boxinit`'s marker, printed within milliseconds, can carry an earlier
     stamp and be dropped. `FinishedAt` stops a marker that an earlier run wrote from answering
     for a restart whose init is still running. podman sets it only when a run exits, so after a
     reboot, whose last run never reached one, the two seconds below `StartedAt` do that job.
   - *The log is read whole and as bytes.* A box stopped during its setup and started again holds
     two inits' output and can pass 64 KiB before its marker, and a NUL (a zero byte) in a line
     must hide nothing after it. `--tail` is not used. podman's `k8s-file` tail reader gives up at
     the first line it cannot parse, such as the NULs an unclean shutdown leaves in the log file,
     where the forward reader skips the line and goes on. A marker in the output counts whatever
     podman's exit status.
   - *When the log cannot be read.* If `podman logs` fails with no marker in its output, the check
     asks whether `/.containersetupdone` exists in the box. Only distrobox's init creates that
     file, once its first package install is done, and it never removes it. For a development box
     the file therefore proves that an earlier init got that far, not that this start's init has
     finished. `kdos-boxinit` creates none, so a pack box or a store box whose log podman cannot
     read is never reported ready.

   While it waits, the launch holds a mark: the file
   `$XDG_RUNTIME_DIR/kdos/boxes/<box>.wait.<pid>`, which holds its start time.
   [`kdos-box stop`](#how-stop-ends-a-box) finds the waiting launch by that mark and ends it.
   `kdos-box enter` waits the same way.
9. **Prepare the boundary.** The boundary is what keeps a box's programs apart from the rest of
   your session; see [Confinement](#confinement). Three things happen, in this order:

   - The box's private runtime directory is refreshed.
   - The [keeper](#the-keeper) is started if none runs, and the launch waits for its filtered bus.
     When the box has a launcher whose application id the running proxy does not own, such as
     one `kdos-box export` wrote while the box ran, the launch asks the keeper for a proxy that
     owns it and waits up to five seconds for the answer.
   - `kdos-boxsock` is asked for the launcher's tagged socket and given five seconds to answer.

   A launch whose bus or socket cannot be had does not start its application: it records the
   reason in the box's state file, shows an "App not started" notification naming it, and exits
   with `the application was not started` in its message. The box, started in an earlier step,
   is left running. There is no fallback to the session's own socket.
10. **Build the environment.** See [The environment a box gets](#the-environment-a-box-gets).
11. **Execute.** The program is run with `podman exec --interactive --user=<uid>:<gid>
    --workdir=$HOME <box> env … <program>` in a box that shares the host's PID namespace. In a
    box with one of its own, which is every pack box and store box by default, it is `podman exec
    --interactive --user=0:0 --workdir=$HOME <box> /usr/libexec/kdos-boxinit --launch <uid> <gid>
    <pid>,<pid>,<pid>,<pid> env … <program>`, which starts the application at the first free one
    of the box's four tray pids (see [The tray pids](#the-tray-pids)). `--tty` is added when this
    process's input is a
    terminal and the process is in that terminal's foreground process group
    (`tcgetpgrp(0) == getpgrp()`). The same command therefore gives an interactive prompt at a
    shell and a plain execution from a launcher.

    A background job, such as `zathura report.pdf &`, takes neither `--interactive` nor `--tty`,
    and its input is `/dev/null`. The reason is that podman sets a terminal it is handed to raw
    mode, in which the terminal passes every key straight to the program. A process outside the
    foreground group that does so is stopped by `SIGTTOU`, the signal the kernel sends a
    background process that changes its terminal, before its window opens.

    A foreground launch whose output is also a terminal titles that terminal `<program> — KDOS
    box`. It does so with Konsole's OSC 30 and with OSC 0, which are terminal escape sequences, as
    `kdos-box enter` does (see [enter and the
    terminal window](#enter-and-the-terminal-window)). The launch then runs `podman` as its child.
    While it waits it ignores `SIGINT` and `SIGQUIT`, the signals `Ctrl+C` and `Ctrl+\` send,
    since they are the application's. It passes `SIGTERM` and `SIGHUP`, the signals that ask a
    program to end and that tell it its terminal has gone, on to `podman`.

    When the program ends, the launch writes Konsole's default tab format `%d : %n` back, because
    OSC 30 replaces the tab's title format, which would otherwise outlive the program. A terminal
    cannot be asked for its format. A Konsole profile with a tab title format of its own therefore
    shows Konsole's default in that tab after a boxed terminal program has run there.

    The launch writes its pid and launcher into the box's launch ledger,
    `$XDG_RUNTIME_DIR/kdos/boxes/<box>.apps`. A launch that set no title replaces itself with
    `podman`.

Stage timings are appended to `$XDG_RUNTIME_DIR/kdos-appbox.trace`, one line per stage with a
seconds-and-microseconds timestamp. `open` writes its decisions there too. The trace is therefore
where to read how long a launch takes on a given machine. A cold launch, with no container at all,
pays for composing, creating, the box's init and the program's own start, measured at about 18
seconds. A launch into a running box skips all of that.

None of those stages is visible to KWin. During a cold start you see the "Starting app"
notification and then nothing until the application connects, because there is no window to map
before that.

### What a pack box is created with

This is the full set of flags `podman create` receives for a pack box (`--rootfs <merged-root>`)
and a store box (the image). Each part is there because something breaks without it, and the
second column says what.

| Flags | Why |
|---|---|
| `--name <box>`, `--label manager=kdos-box` | Identity |
| `--hostname=<host>` | The machine's own host name. KWin shows an X11 window's client machine in its title whenever it differs from the machine's, so under any other name every Xwayland window of the box would end in `<@name>`. It is set when the container is created, and a container keeps it until it is made again |
| `--cgroup-parent <scope>` | A pack box only: a scope named `app-kdos-<box>-<n>.scope` in the current login's delegated cgroup subtree, so `memory`, `cpus` and `pids` are enforced. Omitted when the login has no subtree the box can be moved into. See [Memory and grants](#memory-and-grants) |
| `--user root:root --userns keep-id`, `--annotation run.oci.keep_original_groups=1` | Container uid 1000 is host uid 1000, so the files in `$HOME` belong to the box's user and the box runs as a real non-root account; applications that refuse to run as root start |
| `--security-opt label=disable`, `--security-opt apparmor=unconfined` | The host runs neither, and a profile that is not loaded is a denial rather than a policy |
| `--ulimit host`, `--pids-limit` | Host limits; the profile's `pids`, or no limit |
| `--network`, `--ipc`, `--pid` | From the profile. See [Box profiles](#box-profiles) |
| `--cap-add=CAP_CHECKPOINT_RESTORE` | With a PID namespace of its own (`processes = private`, the default here): the box's root may name the pid of a process it makes, which is how `kdos-boxinit --launch` starts an application at a tray pid (see [The tray pids](#the-tray-pids)). The capability counts only in the box's own user namespace. A process the box runs as your user holds it in no effective set, and one `kdos-boxinit --launch` starts has dropped it from its bounding set too, so not even a set-user-ID program of the box gains it. The box's `/proc/sys` stays read-only, as podman mounts it |
| `--memory`, `--cpus` | From the profile, when set |
| `--rm`, and `:O` on the root | From `persistence`: `ephemeral` gives both, `frozen` the `:O` overlay alone. A store box takes `--rm` only |
| `tmpfs` on `/run` and `/run/lock` | A pack is read-only and `/run` must be writable |
| `/tmp` bound in | Shared with the host, except for a throwaway box, which gets a `/tmp` of its own and the host's `/tmp/.X11-unix` read-only only when it is handed the X11 display |
| `$HOME` bound in | Your home at its own path; with `home = private`, the box's own directory bound at that path instead |
| `~/.local/bin` over a shared home | The box's own, the `bin` directory in `~/.local/share/kdos/boxes/<name>`. Your `~/.local/bin` holds the store's shims, links to `/usr/local/bin/kdos-appbox`, which the box does not have. A boxed program that writes its own command there would follow the link into the box's `/usr/local/bin` and fail (Logseq installs its command-line tool at `~/.local/bin/logseq` at every start, and opens on `EACCES`). One that writes where no shim stands would put a command that runs only in the box on your `PATH`, ahead of `/usr/bin`. `kdos-appbox` makes your `~/.local/bin` before the box is created, because a mount point the engine made would belong to the box's root, a subordinate uid, and no shim could be written into it again |
| The box's private runtime directory at `/run/user/<uid>` | `$XDG_RUNTIME_DIR/kdos/box/<box>`. Nothing else of the session's runtime directory is bound, the document portal's mount included: the portal mounts it without `allow_other`, so the box's root, a subordinate uid, cannot stat it and a box with that bind never starts, and the portal hands a box real paths, not `/run/user/<uid>/doc` ones |
| `~/.config/kdos/boxes` read-only | With a shared home, so a box cannot grant itself what its profile withholds |
| `/dev/shm` bound in, or `--shm-size` | With `ipc = shared`, the host's `/dev/shm`, the POSIX shared memory toolkits expect to share. With `ipc = private`, podman's own `/dev/shm` for the box instead, sized like the host's, so nothing the host's programs keep there is in reach |
| `/dev` and `/sys` bound in, or `/dev/dri` alone | Shared devices give the box the host's `/dev`; with private devices, `gpu = yes` binds the render nodes back |
| `devpts` on `/dev/pts` | With shared devices: a pty instance of the box's own over the shared `/dev`. The host's devpts belongs to the host's user namespace, so the engine cannot hand a pty there to the exec's user, and every `--tty` exec (a shim typed at a prompt, `kdos-box enter`) would fail with `chown /dev/pts/N: Operation not permitted`. A box with private devices gets the engine's own |
| `/run/cups` bound in | When the CUPS socket exists at create time, so a boxed application's own print dialog works |
| `/run/media` bound in, `rslave` | With a shared home, when the directory exists, which `16_run-media`, a service script of this package, makes at every boot (see [Mount points that must be right](../03-architecture/boot-and-init.md#mount-points-that-must-be-right)). The file dialog's portal hands a box the host's own path of a file on a USB stick or a second disk, under `/run/media/<user>/<label>`, and each mount udisks makes after the box was created reaches it through `rslave`, and leaves it when unmounted. The directory itself is bound, never one stick's mount: crun checks every bind source at each start, and a box whose source has gone never starts. A throwaway box and a box with `home = private` get none of it |
| `/var/lib/kdos/packs/mnt` bound in read-only | When it exists, so a data pack's grafted links resolve inside the box |
| `/usr/share/kdos/xdg` bound in read-only | KDOS's configuration defaults, which every launch puts on `XDG_CONFIG_DIRS` after the box's own `/etc/xdg` |
| `/usr/share/fonts` bound read-only at `/usr/local/share/fonts` | The host's fonts, where fontconfig's default configuration looks for local ones, so the faces the session names (the monospace face, colour emoji, the CJK faces a language group installs) are in the box. Bound at the host's own path it would hide the box's own `/usr/share/fonts` |
| `/usr/libexec/kdos/kdos-boxinit` bound to `/usr/libexec/kdos-boxinit`, as the entrypoint | The box's `/usr` is Debian's; a static init from the host runs there |
| `KDOS_BOX`, `KDOS_BOX_USER`, `KDOS_BOX_UID`, `KDOS_BOX_GID`, `KDOS_BOX_HOME`, `container=podman` | What `kdos-boxinit` needs to create the user |

The root filesystem path, or the image, comes last, because `create` treats everything after its
first positional argument as the container's command.

A development box over somebody else's image is made differently. It is created by
`distrobox create --name <box> --image <ref> --yes --no-entry`.

`--no-entry` stops distrobox writing a menu entry of its own for the box. `kdos-box remove` is a
`podman rm`, and it would leave that entry behind as a dead launcher. A box's launchers come only
from [`kdos-box export`](#kdos-box-export), and `kdos-box remove` deletes them with the box.
`kdos-fetch-app` creates its box the same way.

What distrobox prints is filtered, so that the only way into the box the create prints is
`kdos-box enter <box>`:

- distrobox's standard output, which carries its `distrobox enter <box>` and a pull's image id,
  goes to `/dev/null`.
- Its standard error is read line by line with the colour sequences taken out. Its closing
  `Distrobox '<box>' successfully created.`, `To enter, run:` and the blank line after it are
  dropped. Every other line, its errors included, reaches the terminal.
- `Creating '<box>' using image <ref>` is shown while the container is being made, and its
  `[ OK ]` follows when it is.

The create also adds:

- `--unshare-netns`, `--unshare-ipc`, `--unshare-devsys`, `--unshare-process`, `--init` and
  `--home <dir>`, as the profile asks;
- `/run/cups` bound in when its socket exists;
- `/usr/share/kdos/xdg` and the host's fonts bound in read-only as for a pack box;
- `/dev/dri` bound in for private devices with `gpu = yes`.

## Confinement

Confinement is what keeps a boxed application inside its box. Read this section when you want to
know what a box can reach, or why the title bar of a boxed window shows the badge it does.

A boxed window is drawn by KWin like any other. Three things keep it inside its box:

- the box's private runtime directory;
- its filtered bus;
- the tag KWin puts on its Wayland socket.

A runtime directory is the per-user directory, `/run/user/<uid>`, where the programs of a login
session keep their sockets. A socket is a file-like endpoint that two programs talk through, and
the Wayland socket is the one an application uses to reach the compositor, the program that draws
windows. The bus is D-Bus, the message system desktop programs use to call each other.

The security argument is in [The security model](../03-architecture/security-model.md#sandboxed-clients);
this section is what the program does.

**The private runtime directory.** A pack box and a store box see
`$XDG_RUNTIME_DIR/kdos/box/<box>` as their whole `/run/user/<uid>`, and what is in it is what the
box can reach:

| Entry | What |
|---|---|
| `wl[.<stem>]@<display>` | The tagged Wayland sockets, one per launcher, served by [`kdos-boxsock`](daemons.md#kdos-boxsock) |
| `dbus-proxy` | The box's filtered session bus, served by its [keeper](#the-keeper) |
| `pipewire-0`, `pulse/native` | Hard links to the session's audio sockets. A socket's inode is what a `connect()` reaches, so a link is the same socket, and the session's directory stays out of the box. Absent with `audio = no` |
| `at-spi/` | The accessibility bus, linked the same way, only when you have opted in (below) |
| `Xauthority` | The session's X11 cookie, only for a box whose `x11` resolves to yes |

The session's own Wayland socket (`wayland-1`) and `bus` are never in it. KWin's tag filters only
what reaches the tagged socket. A box that could open `wayland-1` would be one `connect()` away
from every global the tag denies, a global being one of the services a compositor offers its
clients. That is why no launch falls back to the session's socket.

The audio links have to be renewed. A restarted PipeWire binds a new socket and a link goes on
naming the old one, so the keeper watches the session's directory and links again, and every
launch links again too.

**Which boundary held** is recorded for every launch in `$XDG_RUNTIME_DIR/kdos/boxes/<box>.state`.
The Boxes settings page and `kdos-appbox status` read that file. A launch ends in one of three
states:

| State | Means | KWin engine |
|---|---|---|
| `confined` | Tagged, a private runtime directory, the filtered bus, and no X11 display in reach | `io.kdos.appbox+private` |
| `tagged` | Tagged, and the box has a way past the tag: it shares the session's runtime directory (a development box, or a box created before it had one), or it can reach the X11 display, whose windows reach KWin untagged | `io.kdos.appbox+tagged` |
| `unconfined` | No tag: the launch was refused, and the box did not start | — |

The file holds these keys:

- `confinement`;
- `launcher`;
- `socket` (`tagged` or `refused`);
- `runtime` (`private` or `session`);
- `bus` (`filtered` or `none`);
- `x11` (`reachable` or `no`);
- `engine`;
- `reason` (why it is not confined, in words for a person);
- `time`.

The engine string travels to the window decoration through the security context, the Wayland
record of which sandbox the clients of a socket belong to. KWin's badge on the title bar shows the
state.

**The filtered bus.** The keeper runs `xdg-dbus-proxy` with `--filter`. `xdg-dbus-proxy` is a
program that stands between a client and a D-Bus bus and passes on only what its rules allow. On
the bus, each service is known by a name such as `org.kde.KWin`. A box may do these things:

- talk to the [portals](../06-reference/glossary.md#portal) (`org.freedesktop.portal.*`);
- call and hear `org.freedesktop.Notifications`;
- register a tray icon with `org.kde.StatusNotifierWatcher`, and own the names
  `org.kde.StatusNotifierItem-<pid>-<n>` and `org.freedesktop.StatusNotifierItem-<pid>-<n>` for
  each of the box's four tray pids and the first four icons of each, in a box with a PID
  namespace of its own (see [The tray pids](#the-tray-pids));
- inhibit the screen saver through `org.freedesktop.ScreenSaver`;
- own `org.mpris.MediaPlayer2.*` names, so media keys and the media applet reach it;
- own its application's own reverse-DNS name (one written like an internet address backwards,
  such as `org.example.App`) and the names under it, which GApplication and KDBusService need to
  stay single-instance.

The accessibility bus is added when you have opted in, and `org.freedesktop.secrets` when the
profile grants `secrets`. No grant turns the filter off.

Everything else on the bus is hidden. Among it are `org.kde.KWin` (whose screenshot interface
answers any caller with the whole screen), `org.kde.kglobalaccel`, `org.kde.plasmashell`,
`org.kde.klipper`, `org.kde.krunner` and `org.kde.ksmserver`.

Some interfaces are owned by a desktop process beside everything else it serves. Those are reached
by scoped call rules, never by talk rights, because the proxy would otherwise hand the box every
name that process owns.

### The tray pids

A tray icon is a D-Bus service that the panel's system tray reads. Chromium's tray, and so every
Electron application's, registers its icon under the name
`org.freedesktop.StatusNotifierItem-<pid>-<n>`, where `<pid>` is the process's own process number
and `<n>` counts its icons from 1. When the bus refuses that name it registers no icon at all.
KDE's KStatusNotifierItem asks for the same name spelled `org.kde.StatusNotifierItem-<pid>-<n>`.
The proxy owns only names it was given in full, with no pattern for a number, so a box can own
these names only if it knows its applications' pids before they start.

A box with a PID namespace of its own knows them. A PID namespace is the kernel's separate
numbering of processes, and it is the default for a pack box and a store box (`processes =
private`). Each such box has four *tray pids*, 7936 apart:

- The first is `1024 + (h mod 7936)`, where `h` is the 32-bit FNV-1a hash of the box's name. The
  others are the first plus 7936, 15872 and 23808.
- The last is under 32768, the smallest process-number limit a kernel has.
- Two boxes running at once ask the one session bus for different names unless their names hash
  to the same first pid, one chance in 7936 for any two boxes. Then the box that registers second
  is refused, and its icon does not show.
- The keeper's proxy may own both spellings for each tray pid and for `<n>` from 1 to 4.
- `kdos-box profile <box>` prints them on its `processes` line.

The pids are spread out because an application's threads and child processes take the pids the
namespace hands out next, dozens of them as an Electron application starts. Those come from the
namespace's own count, which a pid chosen for the application does not move, so a tray pid stays
free for a second launch while the first application runs; neighbouring pids would fill.

A launch into such a box runs `kdos-boxinit --launch` as the box's root:

1. It makes the application's process with `clone3()` at the first tray pid that no process
   holds. The kernel takes the pid in the same call that makes the process, or refuses it while a
   process holds it, and the next tray pid is tried.
2. The kernel lets a process name a pid only when it holds `CAP_CHECKPOINT_RESTORE` in the user
   namespace that owns the PID namespace, which the box's root does (see
   [What a box is created with](#what-a-pack-box-is-created-with)). A box created without it is
   refused, as is a seccomp filter that answers `clone3()` with "not implemented", which Docker's
   does and podman's does not. The application then starts at an ordinary pid, with a warning
   that its tray icon may not show, as it does when every tray pid is taken.
3. The child drops `CAP_CHECKPOINT_RESTORE` from its bounding set, takes your gid and uid, checks
   it holds them, and runs the program. It exits 126 rather than run anything as root. The
   supplementary groups stay as podman gave them, which keeps the host groups (`audio`, `video`,
   `render`) a box reaches its devices through.
4. It stays as the application's parent, because `podman exec` waits for it. It passes `SIGTERM`,
   `SIGHUP`, `SIGUSR1` and `SIGUSR2` on, ignores `SIGINT` and `SIGQUIT`, which a terminal sends to
   the application as well, and exits with the application's status, or 128 plus the signal that
   ended it.

An application started through a script that does not `exec` it runs at an ordinary pid, and its
tray icon's name is refused. An icon registered under the connection's own unique name, as Qt 6's
`QSystemTrayIcon` and libayatana-appindicator register one, needs none of this and shows in any
box.

### The keeper

The keeper is the helper that stays running beside a box for as long as the box does. It is needed
because `kdos-appbox run` becomes `podman exec`, so nothing in it can hold a socket open for the
box.

The keeper, `kdos-appbox keeper <box>`, is one process per running box. The first launch or the
warmup starts it detached, and it is gone with the box's container. It does three jobs:

- **The bus proxy.** It runs `xdg-dbus-proxy` at `<private>/dbus-proxy` with the policy above,
  which names the application ids of the launchers the box has when the proxy starts. The proxy
  reads its policy once. A launch into the running box that finds a launcher the proxy does not
  own sends the keeper `SIGHUP`, and the keeper starts a proxy with the box's launchers as they
  are now and renames it over `dbus-proxy`. The proxy it replaces keeps the connections already
  made through it, so the box's open applications keep their bus; the keeper keeps up to eight
  such proxies and stops the oldest past that, whose applications then lose their bus. Every
  proxy exits when the keeper does, so no proxy outlives the box it served. The keeper writes its
  pid and the ids its newest proxy owns to `.<box>.keeper.owns` beside its lock, which is how a
  launch tells.
- **The socket links.** It watches the session's runtime directory and links the audio and
  accessibility sockets again when the daemon behind one restarts.
- **The launch ledger.** Every launch writes its pid into `<box>.apps`, and the keeper watches
  each one exit. When a launch closes while the session is logging out, its line is kept and
  marked, because KWin closes every window before the session's save runs. When it closes at any
  other time, the line goes.

The keeper ends when the container's `conmon` does. `conmon` is the one process whose life is
exactly the box's: `kdos-box stop`, `kdos-box gc` and the user services' stop at the last logout
all end there. A second keeper for the same box exits at once. Once its proxies have stopped, the
keeper of a pack box that podman has removed, an ephemeral or throwaway box made `--rm` or one
whose container is gone, removes the box's scope the way
[remove](#what-remove-keeps-and-deletes) does: no `kdos-box remove` runs for an ephemeral box, and
each run would otherwise leave one more empty scope behind. A kept box's scope stays, because its
container starts in it again.

### Throwaway boxes

```sh
kdos-appbox throwaway [--pack <id>] <file>
```

A throwaway box opens one file and is then destroyed. The command opens the file in a boxed
application, in a fresh box made only for it. The application is the boxed handler of the file's
type, or the one in `--pack`.

Dolphin's **Open in a Throwaway Box** runs this command. It is a service menu, an entry in
Dolphin's right-click menu, which `genlaunchers` writes on the types a boxed application opens.

The box is made with this profile:

| Profile | Effect |
|---|---|
| `network = none` | No interface but loopback |
| `home = private` | An empty home inside the box, not yours, and no `/run/media`, so no USB stick or second disk |
| `persistence = ephemeral` | Whatever the application writes is destroyed with the container: `--rootfs …:O --rm` over the stack of a pack box, `--rm` over the image of a store box, which `kdos-packd` composes nothing for |
| `devices`, `processes`, `ipc = private` and a `/tmp` of its own | No camera, no view of the session's processes or of what the host keeps in `/tmp` and `/dev/shm`. Its root holds `CAP_CHECKPOINT_RESTORE`, as a pack box's does, and the application starts at one of its [tray pids](#the-tray-pids) |
| The file, read-only | Bound into the box at its own path and nothing beside it, so a document cannot reach its folder |

The box is named `<launcher-id>.tw<pid>`. Its windows therefore take the application's own
launcher id, its icon, its pin and its box's title-bar colour. KWin's grant check, meanwhile,
finds the throwaway's own profile, which grants nothing. When the application exits, the box is
stopped and removed, and its profile, its private runtime directory, its socket holder and its
layer directory go with it.

Four cases need a note:

- **A path containing `:` or `,`.** Such a path cannot be bound, because the container engine's
  `--volume` splits on the one and `--mount` on the other. The file is copied into the throwaway's
  runtime directory under a name without them, and the copy is what the application opens.
- **The same application already running.** A throwaway is refused, with a notification, while
  the same single-instance application (one whose desktop id is reverse-DNS) runs in its own box.
  A second launch would hand the file over the bus to the running copy, with the network and the
  home the throwaway exists to withhold.
- **No boxed application for the type.** The notification says so and nothing opens.
- **Any other failure.** A failure such as no pack to compose, or a create podman refuses, posts
  a "Not opened in a throwaway box" notification with the reason and removes whatever of the
  throwaway was made.

### Session save and restore

```sh
kdos-appbox session save
kdos-appbox session restore
```

These two commands bring your boxes back after you log out and in again. `save` records what was
running and `restore` starts it. You do not run them yourself: the logout and the login do.

They cover only what KDE misses. KDE's own session restore brings back every window whose desktop
entry it recorded. A boxed window's entry is its launcher, whose `Exec` starts the box, so a boxed
application with a launcher comes back through KDE. What KDE cannot see comes back from here:

- a box that was running with no window open;
- an application that runs in a box under no launcher of its own (`kdos-box run`, an exported
  entry).

**Saving.** `save` is run at Log Out, Restart and Shut Down by plasma-shutdown, from
`/usr/share/kdos/xdg/plasma-workspace/shutdown/kdos-boxes.sh`. By then KWin has closed every
window, so the record is the launch ledger, not the windows. `save` takes the launches the keeper
marked as closed during the logout and those still running. It writes them to
`$XDG_STATE_HOME/kdos/session-boxes`, one line each, `box<TAB><name>` or
`app<TAB><box><TAB><launcher-id><TAB><argument>…`.

**Restoring.** `restore` is run at login by the autostart entry
`/etc/xdg/autostart/kdos-boxes-restore.desktop`. Before anything else, and whatever the login mode,
it removes what a killed import of this account left in the pack staging directory (see
[a killed import](#export-and-import)). It follows the login mode KDE's own restore
follows:

- only `loginMode=restorePreviousLogout` in `ksmserverrc` restores;
- an application in its `excludeApps` is never started;
- every launcher KDE's own record names is skipped.

A recorded box is started the way `kdos-box start` starts it, keeper and all. A box with no
profile, such as `kdos-fetch-app`'s `kdos-debian`, is given a plain `podman start` and is never
removed or recomposed.

### Window rules

Window rules are how a boxed window's title bar gets its box's colour. A box's colour is its
security domain, so `genlaunchers` writes one KWin window rule per box into `kwinrulesrc`, in a
group named `kdos-box-<box>`, and asks KWin to reconfigure.

The rule matches the window class `<box>` or `<box>.<stem>`, which is what KWin gives every window
of the box's launchers. It forces the title bar's colour scheme to `KDOS<Accent>` of the box's
`accent`, or `KDOSBox` for a box with none, a grey title bar lighter than any accent's (see
[The box colour](kwin.md#the-box-colour)). A window that draws its own title bar takes no
decoration colour.

Only groups named `kdos-box-<box>` are this program's. They are dropped and written again whole.
Every other group and key is kept as it was, and the `[General]` order lists keep your own rules
where they were with the boxes' after them.

The rules are written again by:

- `kdos-box create`, and `clone` and `import … as <name>`, which create;
- `kdos-box remove`;
- `kdos-box profile <name> accent=<scheme>`;
- a launch that makes a kept box again.

A new box's title bar therefore takes its accent at once, and a removed box's group leaves
`kwinrulesrc`.

A rule is written for every box an exported or generated launcher names and every box with a
profile. The one exception is a profile `kdos-box remove` kept (its first line is the kept mark)
whose box has no container.

## The environment a box gets

This section lists the environment variables every boxed program is started with. Environment
variables are named settings a program reads when it starts. Look here when a boxed application
picks the wrong display, theme, language or time zone.

A program run with `podman exec` inherits neither the caller's environment nor what the box's init
sets for the programs it starts itself, so every variable below is set explicitly. The reasons
behind each one are in
[The session](../03-architecture/session.md#the-environment-a-box-receives).

| Variable | Value |
|---|---|
| `WAYLAND_DISPLAY` | The launcher's tagged socket, by its path inside the box; empty with `wayland = no`, so a toolkit that would guess `wayland-0` finds no display to guess at |
| `PATH` | `/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:/usr/games:/usr/local/games`; the games directories are where Debian puts its games |
| `XDG_RUNTIME_DIR` | `/run/user/<uid>`, which in a pack box or a store box is its private directory |
| `DBUS_SESSION_BUS_ADDRESS` | `unix:path=` the keeper's proxy |
| `XDG_SESSION_TYPE` | `wayland` |
| `HOME`, `USER`, `LOGNAME` | Yours |
| `LANG` | `C.UTF-8`, whatever yours is: the one UTF-8 locale a Debian userland has without generating one |
| `TZ` | Your time zone, the name `/etc/localtime` points to under `zoneinfo/` (`Europe/Berlin`), read at every launch; unset when the link is missing or does not name a zone path, and the box then keeps its image's UTC |
| `XDG_CONFIG_DIRS` | `/etc/xdg:/usr/share/kdos/xdg`: the box's own defaults first, then KDOS's, the order the host session has |
| `GSETTINGS_BACKEND` | `keyfile`, because no dconf service is reachable over the filtered bus |
| `NO_AT_BRIDGE`, `GTK_A11Y` | `1` and `none`, unless you opt in to accessibility (below) |
| `GTK_USE_PORTAL`, `XDG_CURRENT_DESKTOP` | `1` and `KDE`, so toolkits use the KDE file dialog and the colour preference through the portals |
| `GTK_THEME` | The theme `gtk-theme-name` names in your `~/.config/gtk-3.0/settings.ini` (`$XDG_CONFIG_HOME` when set), with `:dark` when `gtk-application-prefer-dark-theme` is true; unset when the file names none, or a name that is not one word of letters, digits, `.`, `_` and `-`. The settings portal answers no theme name and the box's GSettings holds none, so without it GTK draws Adwaita. A running program keeps the theme it started with |
| `CUPS_SERVER` | `/run/cups/cups.sock`, when that socket exists |
| `QT_IM_MODULE` | `wayland`: input methods reach a box through KWin, which relays to the input method it started. `GTK_IM_MODULE` is left unset, because GTK on Wayland chooses correctly without it |
| Qt theming and anything else a runtime needs | From the pack's metadata (below) |
| `LIBGL_ALWAYS_SOFTWARE` | `1` only when the profile's `render` key resolves to software. See [render](#render) |
| `QT_QPA_PLATFORM`, `SDL_VIDEODRIVER` | `wayland;xcb` and `wayland,x11`: Wayland first and X11 as the fallback, since Qt 5 and SDL 2 would otherwise take `DISPLAY` over `WAYLAND_DISPLAY`. Set before the catalogue's and the pack's `env` rows, so a row that forces X11 wins |
| `DISPLAY`, `XAUTHORITY` | Unless the profile says `x11 = no`: yours, and the cookie in the box's own runtime directory. A launch with no `DISPLAY` (from a prompt outside the session, or `su -`) takes the session's display and cookie from your `kwin_wayland`'s command line, its `--xwayland-display` and `--xwayland-xauthority`; the KWin whose `--socket` is your `WAYLAND_DISPLAY` wins, then the lowest process id. The sockets cannot say which display is the session's: `kwin_wayland_wrapper` keeps a second display, the one Xwayland starts on, whose socket sits beside the real one, owned by you, and answers no client. With no KWin of yours running, the lowest-numbered socket in `/tmp/.X11-unix` you own is the display, with no cookie. A box with `x11 = no` gets an empty `DISPLAY`, so a toolkit with an X11 fallback does not reach for a display it would be refused |

**Accessibility.** Accessibility in a box is a default you can change, not a policy. The
accessibility bus, which screen readers and other assistive tools use, is not linked into a box
unless it is wanted. Without it every boxed GTK application is told not to look for one, because
the probe could only time out. It is wanted, and linked in, when any of these holds:

- `~/.config/kdos/a11y` exists (an empty file is enough): an opt-in for good.
- The screen reader is switched on in System Settings (`Enabled=true` in `[ScreenReader]` of
  `kaccessrc`).
- The session's accessibility bus says it is enabled (`org.a11y.Status` `IsEnabled`, which an
  assistive tool or a test harness sets).

`KDOS_A11Y` overrides all three for one launch: `1` opts in and `0` out. The file path resolves
from `$HOME/.config`, the same way the box profiles do; `kaccessrc` from `$XDG_CONFIG_HOME` when it
is set. The bus proxy's policy is set when a box's keeper starts, so a screen reader switched on
later reaches a box from its next start.

**Per-runtime variables.** Qt theming and other per-runtime variables come from the software, not
from a list in this program, so the variable and the package that makes it work cannot drift
apart. Every launch exports variables from one of three sources, chosen in `box_env()` in `main.c`
by the box's base.

*A pack box* gets the `env =` lines in the metadata of one pack and of every pack it requires, up
to eight packs in all. The nearest pack wins, so an application can override its runtime. The pack
is the one named by the box's `pack:` base, or, for a box with no `image:` base, the installed
pack whose id is the box's name.

*A store box* (`base=image:kdos/<id>`, named after its catalogue row) has no vendor label to carry
the fact, so it gets the catalogue's `env <row> NAME=VALUE` rows for its whole chain, base first.
The shipped rows are these:

- `rt-qt` sets `QT_QPA_PLATFORMTHEME=gtk3` and `QT_STYLE_OVERRIDE=Fusion`.
- `rt-kde` sets `QT_QPA_PLATFORMTHEME=kde`.
- `app.heaptrack` and `app.okteta` set the `rt-qt` pair again. They are the Qt 5
  programs on `rt-kde`, whose Qt 6 `plasma-integration` they cannot load. The pair gives a Qt 5
  program the Fusion style and no palette: Okteta applies the KDE colour scheme
  itself, and heaptrack draws Qt's light one (see
  [Known gaps](../06-reference/known-gaps.md#a-boxed-qt-5-program-draws-qts-light-palette)).
  `base` carries the Breeze GTK theme the `gtk3` platform theme reads; without it a Qt 6 program
  falls back to a light palette.
- `rt-media` and `app.sonicpi` point `LD_LIBRARY_PATH` at PipeWire's JACK library. `app.sonicpi`
  is a Qt 5 program on `rt-qt` whose SuperCollider server is a JACK client.
- `rt-electron` sets `ELECTRON_OZONE_PLATFORM_HINT=auto`.
- `app.surf` sets `GDK_BACKEND=x11`.
- `app.arduino` sets `_JAVA_AWT_WM_NONREPARENTING=1`. Without it the Arduino IDE's first window,
  its Permission Checker, maps under Xwayland and stays empty.

A Debian-lane box, `deb.<package>`, takes the chain of the row its image is built on. The image's
`io.kdos.parent` label names that row, which costs one podman question per launch of such a box.
An image without the label is on `base`.

*Any other image box* is themed from its image's labels: `QT_QPA_PLATFORMTHEME=kde` when it
carries `kdos.qt-kde-theme`, otherwise `QT_QPA_PLATFORMTHEME=gtk3`, with `QT_STYLE_OVERRIDE=Fusion`
added when it carries `kdos.qt-gtk-theme`. The `kde` platform theme reads the `kdeglobals` Plasma
writes into the home the box shares, so a KDE application in a box paints in the session's
colours.

A value may begin with `$HOME`, which is replaced with your home directory, because the catalogue
cannot know your user name.

## Launcher generation

```sh
# every installed pack, into the system tree
kdos-appbox genlaunchers --packs <fs-root>
# every installed pack and store box, into your tree
kdos-appbox genlaunchers --packs --user
# extracted packs, one per subdirectory
kdos-appbox genlaunchers --packs-dir <dir> <fs-root>
# one applications directory
kdos-appbox genlaunchers <desktop-dir> <fs-root>
```

`genlaunchers` is what makes a boxed application appear in the Start menu and work as a command.
A desktop entry is the small `.desktop` file that tells a desktop an application's name, icon and
command. `genlaunchers` reads applications' own desktop entries and writes everything the host
needs to present them as native. You rarely run it by hand: installing and uninstalling run it for
you.

The forms above differ in where the entries are read from:

| Source form | Reads |
|---|---|
| `--packs` | Every pack of kind `app` that `kdos-packd` lists as `installed` or `mounted`, mounted through the daemon. Available packs are skipped: mounting one to read it is what installs it. With `--user` it also reads every store box, as the [install's regeneration](#install-and-uninstall) does |
| `--packs-dir <dir>` | `<dir>/<pack-id>/usr/share/applications` for each subdirectory. The directory name is the box the launchers dispatch to |
| `<desktop-dir>` | One applications directory. Its entries name no box |

A pack or directory with no `usr/share/applications` contributes nothing; such an application is
reached with `kdos-appbox -b <pack> run <command>`.

An extra argument to `--packs` is refused, not ignored. The `--packs` and two-argument forms
differ by one argument. If both a directory and a root were accepted, the command would read the
directory as the root, write the whole set underneath it, exit 0, and leave the real table
untouched.

A table that cannot be written stops the run with the path that could not be written. A run
without permission for the tree it targets therefore never reports a launcher set it did not
write.

The summary on standard error reads `<n> launchers, <n> command-only, <n> mime types, <n> shims`.
The two pack forms print how many packs they read before it. Only the `genlaunchers` command
prints the summary and the pack counts. The regeneration an `install`, `uninstall` or `import`
runs is quiet, and prints only its warnings.

### What it writes

Each output is listed with what goes wrong on the host when it is absent:

| Output | Without it |
|---|---|
| A desktop entry per launcher, `<launcher-id>.desktop`, marked `X-KDOS-Alien=true` | No launcher, and no entry for KWin to match a boxed window to |
| The application's icon, copied out of its pack, or out of a store box's image, to `icons/hicolor/<size>/apps/<launcher-id>.<ext>` | A generic icon: the pack's `/usr/share/icons` is inside the box, and nothing on the host reads it |
| `mimeinfo.cache` beside the entries | No type association is ever consulted, so no boxed application appears in Open With |
| The name-to-command table, `alien-apps` | A shim cannot find what to run |
| A shim per application | The application is not a command |
| One window rule per box in `kwinrulesrc` | Boxed title bars in the session's colours rather than the box's. See [Window rules](#window-rules) |
| Dolphin's throwaway-box service menu, `kio/servicemenus/kdos-disposable.desktop` | No **Open in a Throwaway Box**. See [Throwaway boxes](#throwaway-boxes) |

Some of these outputs need a few more words:

- **The MIME cache.** A MIME type is the standard name for a kind of file, such as
  `text/html`, and `mimeinfo.cache` records which applications open which types. It is written
  here because this directory is not `/usr/share/applications`, whose cache `kpkg`'s shared-index
  trigger writes, and no package install touches it.
- **The service menu.** Its `MimeType` is the union of every boxed launcher's, and it is removed
  when there are none. It is written mode 0755, because KIO runs a service menu from a user's own
  data directory only with its execute bit set.
- **The table.** It is tab-separated: `name`, `command`, an optional third field naming the pack
  and an optional fourth naming the launcher id, under a `#` header line. Readers split at the
  tabs, so a two-field row still parses.
- **The cache refresh.** The user's tree is followed by `kbuildsycoca6`, when it is installed, so
  the Start menu, KRunner and the Task Manager see the new launchers before the command returns.
  Without it they see them when kded, KDE's background service daemon, next rebuilds its cache.

### Two trees

`genlaunchers` writes into one of two places: the system tree, or a tree in your own home.

| Tree | Entries and icons | Table | Shims | Written by |
|---|---|---|---|---|
| System | `<fs-root>/etc/skel/.local/share/applications`, `…/icons` | `<fs-root>/usr/share/kdos/alien-apps` | `<fs-root>/usr/local/bin`, relative links | The image build, and `--packs <fs-root>` as root |
| User | `$XDG_DATA_HOME/applications`, `$XDG_DATA_HOME/icons` | `$XDG_DATA_HOME/kdos/alien-apps` | `~/.local/bin`, absolute links to `/usr/local/bin/kdos-appbox` | `install`, `uninstall`, `import`, and `--packs --user`, as you |

The window rules go to `<fs-root>/etc/skel/.config/kwinrulesrc` in the system tree and
`~/.config/kwinrulesrc` in yours.

`$XDG_DATA_HOME` is `~/.local/share` when the variable is unset; the writer and every lookup
resolve it the same way. Every reader looks in your tree first:

- the Start menu reads your applications directory;
- the dispatcher reads your table before the system one;
- `/etc/profile.d/10-wayland.sh` puts `~/.local/bin` on the `PATH`.

That is why an install needs no root.

**The system tree at image build.** The system tree is reconciled at image-build time, in the
[image phase](../05-developer/how-kdos-is-built.md#packaging-70_image), by
`script/phases/70_image/030_launchers.sh`. The script runs
`kdos-appbox genlaunchers --packs-dir "$KDOS_PACK_EXTRACT" /` (default
`/var/tmp/kdos-pack-extract`, created empty when absent). It then fails the build if alien desktop
entries survive a run whose table has no rows.

The step exists because the alien desktop entries, the table and the `/usr/local/bin` shims are
not under `fs/`, so nothing else would remove them, and the image carries none unless a pack is
baked. It runs before `070_user.sh`, which copies `/etc/skel` into every home. A skeleton cleaned
after that step would leave stale launchers in `/home/kdos`, which the Start menu reads first.

**Reconciling, not appending.** `genlaunchers` reconciles: each run replaces its earlier output
instead of adding to it. It removes every `.desktop` carrying `X-KDOS-Alien=true`, every icon it
exported and every shim it recognises as its own, then rewrites the table, the MIME cache, the
service menu and its window rules whole. One call is therefore the whole clean-up. A
`<command>@<box>` shim that `kdos-box export` wrote is not one of its own and is left alone; the
`kdos-box unexport` and the box's removal take it.

A launcher can still outlive its application when the application is removed by a path that does
not run `genlaunchers`, such as a pack removed through `kdos-packd` directly. The next
regeneration removes it.

### What is read

Not every desktop entry in a box becomes a launcher. An entry is skipped when any of these is
true:

- it is `NoDisplay=true`;
- it is not `Type=Application`;
- it has no `Name` or no `Exec`;
- it carries the `Settings` category without `System`.

The `SKIP_*` tables below remove more by name.

A skipped `NoDisplay=true` application entry still lends its `MimeType` to the visible launcher of
the same directory whose `Exec` runs the same program. Zathura shows why: Debian ships zathura's
launcher with no type and each of its plugins as a hidden entry with `Exec=zathura %U` and the
type it opens, so without the loan boxed Zathura claims nothing. A hidden entry that matches no
visible launcher lends nothing, and none gets a launcher or a shim of its own.

A generated entry carries:

- upstream's `Name`, `Categories`, `GenericName`, `MimeType` and `Terminal`;
- upstream's `Keywords` with `box` added, so the boxed copy of a program the host also carries can
  be told apart in KRunner;
- an `Icon` naming the exported icon, or upstream's own name when no icon file could be copied;
- a `Comment` of `<generic name> — in the box <pack>`;
- the rewritten `Exec`;
- a `StartupWMClass` (see the naming rules);
- for a pack application, `X-KDOS-Box=<pack>` and `X-KDOS-Upstream=<upstream desktop id>`.

### Naming rules

These rules decide the name of each launcher file, each shim and each window class. They matter
when a boxed window shows the wrong icon, or when a command you expected is missing.

- **The launcher carries its box and its id.** An application belonging to a pack gets
  `Exec=kdos-appbox -b <pack> -l <launcher-id> run <exec>`; one with no pack gets
  `Exec=kdos-appbox run <exec>`. The pack id is also the box name and the stem of the box profile,
  so anything reading the command line learns the box's policy key directly, and `run` skips the
  table lookup.
- **The launcher's file name is its launcher id.** That is the box itself for a pack with one
  launcher, and `<box>.<stem>` for each launcher of a pack with several. The stem is the shim name
  with every character an application id cannot carry turned into `_`. It is never upstream's own
  desktop id, for two reasons:

  - KWin replaces every tagged window's application id with the launcher id `kdos-boxsock` tagged
    its socket with, and sets the window's class and desktop file name from it. The Task Manager,
    KWin's rules and the window's icon therefore all look for a desktop entry of exactly that
    name. Under upstream's id every boxed window would show a generic icon beside a pin that never
    lights.
  - It keeps a boxed copy and a host copy of one program apart, which the Start menu and Open
    With need.
- **`StartupWMClass` names the class an X11 window of the program has.** An X11 application under
  [Xwayland](../06-reference/glossary.md#xwayland) carries no socket tag, and the Task Manager
  matches its window to an entry by its `WM_CLASS`. The value is the `WMCLASS` table's class for
  the program, otherwise upstream's own `StartupWMClass`, otherwise the launcher id. A tagged Wayland window is matched by its launcher
  id whatever this says. A box answers to the machine's own host name, so KWin adds no client
  machine to an X11 window's title: it shows one only when it differs from the machine's.
- **A shim is named after the program its entry runs.** The name comes from the one function that
  decides which program a command line runs (it skips an `env` prefix and looks inside an `sh -c`
  wrapper). A reverse-DNS entry therefore gets a shim named after the real program. The `RENAME`
  table wins where upstream's name is not the one people use, matched against the desktop id and
  then against the program. A program name that is empty, reserved, or has characters outside
  `A-Z a-z 0-9 . _ + -`, falls back to the lower-cased desktop id.
- **A shim never takes a name the host already answers to**, whatever name is chosen. A name in
  `RESERVED`, or one a host program in `/usr/bin` carries, gets no shim at all, with a warning. A
  shim in `/usr/local/bin` or `~/.local/bin` would come ahead of `/usr/bin` on the `PATH` and send
  the native program's name into a box. The boxed copy keeps its launcher, and
  [`kdos-box export`](#kdos-box-export) can still give it a `<command>@<box>` shim.
- **A terminal entry stays one.** The generated launcher keeps upstream's `Terminal=` flag, and
  the opener wraps such an entry in a terminal. Written as false, such a program would start with
  a pipe for input and exit on a usage error, with no window and no message.

### The tables

The generator's fixed lists of names live in `launchers.c`. Each table and what it holds:

| Table | Holds |
|---|---|
| `COMMANDS` | `wine`, `winecfg`, `winetricks`: programs used as commands, which get a table row and a shim but deliberately no desktop entry, because a launcher for `wine` with no arguments opens nothing. Written only where `usr/bin/<name>` exists three directories above the applications directory being read |
| `ENTRIES` | Applications that ship no desktop entry at all, with the entry written here: `surf`, which then claims `text/html`, `application/xhtml+xml`, `http` and `https`. A browser with no launcher claims no URL scheme, so installing it would change nothing about what opens a link. Written only where the binary is present, by the same rule, or, for a store box, where the catalogue row's own package list names the package that installs it (`surf`) |
| `RENAME` | 60 upstream ids or programs people do not use, mapped to the names they do: `firefox-esr` → `firefox`, `org.inkscape.Inkscape` → `inkscape`, the program `codium` → `vscodium`, and 57 more |
| `WMCLASS` | The X11 class of a boxed program whose entry does not name it, by shim name: `imagej` → `ij-ImageJ`, `jmol` → `org-openscience-jmol-app-jmolpanel-JmolPanel`, `pymol` → `PyMOL`, `surf` → `Surf` |
| `RESERVED` | Names no shim may take and the sweep must not delete: shell and system tools, `kdos`, `konsole`, the native `git`, `gnuplot` and `mpv`, SoX's `sox`, `soxi`, `play` and `rec`, the package tools, several KDOS commands, and this program's own three names |
| `ENGINE_CHROMIUM`, `ENGINE_ELECTRON` | The arguments a program on a browser engine needs in a box, inserted before any field code and before a `--` that ends the options; see [Browser engines](#browser-engines) |
| `SKIP_HOST_ONLY` | `org.kde.spectacle`. Spectacle captures through KWin's screenshot interface on the session bus, which a box's bus filter hides, so a boxed copy opens on an error; the host's Spectacle is the screenshot tool |
| `SKIP_ROOTLESS_INERT` | GParted, GSmartControl, GNOME Disks, TestDisk, Baobab-as-root and Timeshift: they need raw block devices, which a rootless container cannot give. Use the native recovery tools instead |
| `SKIP_PREFIXES`, `SKIP_BASENAMES` | Entries that are not applications: settings panels, helpers, URL handlers (VSCodium's `com.visualstudio.CodeOSS.UrlHandler`), secondary tools of a suite, and KDE's own daemons' entries; the entries a dependency drops into the image (`debian-xterm` and `debian-uxterm` from xterm under Grace and GRASS, `tkcon-console` under DS9); a second entry for one program (ParaView's plain `paraview`, ZynAddSubFX's ALSA, OSS and multi-channel variants); and the 185 `in.lsp_plug.*` entries, one JACK host per LSP plugin |
| `X11_FORCING` | `GDK_BACKEND=x11`, `CLUTTER_BACKEND=x11`, `QT_QPA_PLATFORM=xcb`, `SDL_VIDEODRIVER=x11`, `MOZ_ENABLE_WAYLAND=0`, `ELECTRON_OZONE_PLATFORM_HINT=x11`, stripped from an `env` prefix on an `Exec` line. The catalogue's `env` rows are where an application that has a Wayland backend but must not use it records so (`app.surf` sets `GDK_BACKEND=x11`); see [Box profiles](#box-profiles) |

**A store box and the two binary-probing tables.** Both `COMMANDS` and `ENTRIES` need the binary
in the tree being read, as an installed pack has it. A store install copies only
`usr/share/applications`, the icons and the engine record out of the image, so a store box has no
`usr/bin` to probe. Two things follow:

- A store box gets an `ENTRIES` entry when its catalogue row's own package list names the entry's
  package. That is how `app.surf` gets its launcher, shim and URL handler.
- A store box never gets the `wine` shims, which would shadow the host's own `wine` on the path.

**Reserved names and the sweep.** `RESERVED` is consulted when shims are swept as well as when
they are written. The sweep removes every symbolic link in the shim directory whose target is
relative (the system tree) or is `/usr/local/bin/kdos-appbox` (your tree), unless its name is
reserved. `kdos-box` and `xdg-open` are such links. Without the reserved check a regeneration
would delete `kdos-box` and `xdg-open`, two of this program's own three names.

### Exec lines

The `Exec=` line of a desktop entry holds the command that starts the application. This
subsection explains how that line is taken apart and put back together, which every launch and
every generated launcher depends on.

An `Exec=` line is not a whitespace-separated list, for two reasons:

- It carries the desktop-entry format's quoting, as in `Exec="/usr/bin/gsmartcontrol-root"`, or
  in `sh -c "wesnoth-1.18 >/dev/null 2>&1"`, whose shell argument must reach the shell in one
  piece.
- It carries field codes such as `%f`. A field code is a placeholder that stands for the file or
  address being opened. It must disappear when no file was selected, or a media player tries to
  open a file literally named `%f`.

`kxdg_exec_split()` in `libkxdg` is the single implementation. It does five things:

- it decodes the string escapes (`\s`, `\t`, `\n`, `\r` and `\\`) first, as Plasma's
  configuration reader does before Plasma splits the line;
- it removes the quoting: inside double quotes a backslash before `"`, `` ` ``, `$` or `\` is
  taken off and any other backslash is kept, which is how Plasma reads the same line;
- it substitutes the single-file and multiple-file codes;
- it drops the codes that carry no argument;
- when asked to, it keeps every code verbatim, for a tool that rewrites a line instead of running
  it.

`kxdg_exec_quote()` is its inverse, so what the generator writes reads back as the same arguments,
both here and in Plasma. A word is left bare unless it is empty, starts with `NAME=`, or holds a
shell metacharacter or a reserved character, and a bare word is what keeps `%U` a field code. A
quoted word escapes `"`, `` ` ``, `$` and `\` for the quoting and then doubles each backslash for
the string escapes, so `$HOME` is written `"\\$HOME"`; a newline, tab or return is written `\n`,
`\t` or `\r`. Every backslash in the result is one Plasma's configuration reader decodes, because
an escape it does not know makes it stop decoding and keep the rest of the line mangled.
Every launch path goes through it, and `testing/selftest.sh` checks both directions against the
real Debian lines quoted above and checks that no word it quotes leaves a metacharacter bare.

When `genlaunchers` rewrites a line it keeps `%f`, `%F`, `%u` and `%U` and drops every other field
code. A shim run from a terminal expands the field codes to nothing and appends your own arguments
after the command.

### Browser engines

Some applications are built on a browser engine: a Chromium build, or an Electron application.
In a box, such a program needs arguments on its command line that it would not need on the host,
and its desktop entry does not say what it is. The image says instead.

**How the image records its engines.** Every application row's build ends by writing
`/usr/share/kdos-appbox/engines`. The build works in three steps:

1. It looks for Chromium's setuid helper (`chrome-sandbox`, or Edge's `msedge-sandbox` and Opera's
   `opera_sandbox`) and `resources/app.asar` up to four levels under `/opt`, `/usr/lib` and
   `/usr/share`. A setuid program is one that runs with its owner's rights, not those of the user
   who starts it.
2. It takes each directory that holds one as an engine: Electron when it also holds
   `resources/app.asar` or `resources/app`, Chromium otherwise.
3. It writes one line per executable in that directory or its `bin/`, and per `/usr/bin` entry
   that resolves into it: `chromium <name>` or `electron <name>`.

An image with no engine gets an empty file. The store copies the file out with the desktop
entries, and an exported pack carries it in its tree.

**How the record is used.** `genlaunchers` matches each entry's program, by its file name, against
that record and adds, before the field code and before a `--` that ends the options:

| Engine | Arguments | Why |
|---|---|---|
| Chromium | `--password-store=gnome-libsecret` | Under Plasma Chromium picks KWallet's own D-Bus interface for its saved logins, which a box's bus does not carry, and keeps them unencrypted; the Secret Service it names instead is what the `secrets` grant hands a box. Not yet measured on a Chromium browser in a box |
| Electron | `--ozone-platform-hint=auto --disable-gpu-compositing --password-store=gnome-libsecret` | Wayland for an Electron older than 38, and no GPU compositing: without it an Electron renderer in a box dies with `create_immed failed and produced an invalid wl_buffer`. The password store as for Chromium: without it Element opens on "encryption is not available on your keyring kwallet". With it Element reaches the Secret Service's first-run dialog; no Electron program has yet been seen storing a password through it |

Neither gets a sandbox flag. Chromium takes its namespace sandbox whenever its user may create user
namespaces, which a rootless box allows, and then never runs its setuid helper: its renderers run
in user and PID namespaces of their own: measured for Brave's renderers, and for Joplin's
sandboxed zygote and one of its four renderers. `--disable-setuid-sandbox` would change nothing but
put Chromium's "unsupported command-line flag" bar over every browser window, and `--no-sandbox`
would turn the sandbox off.

A catalogue `args <id> <program> <flags…>` row replaces the engine's arguments for that program,
so it names every flag the program needs; with no flags after the program it gets none. Three rows
have one:

- `app.discord`. Discord's package is a launcher that fetches the Electron client into the home
  directory when it first runs, so its image has no engine to record, and the row names the
  Electron arguments.
- `app.joplin`. Joplin parses its own command line and stops at any flag its list does not
  name, in an error window ("Unknown flag: <flag>") that maps like a working
  one. Its row passes no flag, and Wayland comes from `ELECTRON_OZONE_PLATFORM_HINT`. Joplin
  draws in a box with its GPU on.
- `app.bruno`. Bruno's renderer gets no GPU context in a box (`Failed to send
  GpuControl.CreateCommandBuffer`) and Bruno maps no window at all, so its row passes
  `--disable-gpu` in place of `--disable-gpu-compositing`, beside the other Electron arguments.

`rt-electron` also sets `ELECTRON_OZONE_PLATFORM_HINT=auto` for a program started from a prompt or
a script.

## The open path

This section explains what happens when something asks the system to open a file or a link: how
the type is worked out, how the application is chosen, and how it is started. Read it when a file
opens in an application you did not expect.

`xdg-open` is the standard command desktop programs run to open something, and on KDOS it is this
binary. Everything that opens a link says that word (a mail client's open-link command, a portal,
anything reading `$BROWSER`) and means "whatever this machine opens it with". The xdg-utils script
stays installed at `/usr/bin/xdg-open` and is the last resort. It is reached by absolute path,
because calling it by name would find this binary again and loop.

Resolution runs in four steps:

1. **What the argument is.** `kxdg_mime_for_arg()` decides the argument's type:

   - An argument that names an existing file is a path, whatever characters it contains.
   - Otherwise an argument with a scheme, such as the `mailto:` at the front of a mail address, is
     typed as `x-scheme-handler/<scheme>`, and `file:` is unwrapped to the path it names.
   - Anything else is a path. A directory is `inode/directory`, and a file is typed from the
     shared MIME database's glob table (longest matching suffix wins, then an exact file name,
     then `application/octet-stream`).

   The scheme is looked at before the file name for a reason. Deciding by the basename alone
   would type `mailto:a@b.c` by its `*.c` glob and offer a mail address to a C editor. The chooser
   asks the same function, so both sides agree. The first argument's type is used for all of them.
2. **Who handles that type.** The search, in order:

   | Order | File | Section |
   |---|---|---|
   | 1 | `~/.config/kde-mimeapps.list` | Default Applications |
   | 2 | `~/.config/mimeapps.list` | Default Applications |
   | 3 | `~/.config/kde-mimeapps.list`, then `~/.config/mimeapps.list` | Added Associations |
   | 4 | `kde-mimeapps.list`, then `mimeapps.list`, in each `$XDG_CONFIG_DIRS` directory in order | Default Applications |
   | 5 | `applications/mimeinfo.cache` in `$XDG_DATA_HOME`, then each of `$XDG_DATA_DIRS` | MIME Cache |

   Some notes on reading the table:

   - `~/.config` is `$XDG_CONFIG_HOME` where that is set, and `$XDG_DATA_DIRS` defaults to
     `/usr/local/share:/usr/share`.
   - The `kde-` prefix is the first name in `XDG_CURRENT_DESKTOP`, lower-cased, as the
     specification asks; it is `KDE` in and out of a Plasma session.
   - Only entries that are installed count, and each is counted once.
   - A match in row 1 or 2 ends the search; the rows after it are consulted only without one.
   - A match in rows 1, 2 or 4 is a *default*.
   - The MIME cache in row 5 is the file `genlaunchers` writes, so a boxed application is found by
     exactly the same lookup as a native one.

   The search is libkxdg's `kxdg_handlers()`. It reads the same `mimeapps.list` chain KDE's own
   resolution reads, so the handler System Settings' Default Applications page shows is the one
   that opens.
3. **Ask, or open.** The desktop's own application chooser is asked in two cases: with
   `--choose`, or with more than one candidate and no default. Otherwise the first candidate
   opens.

   Asking is one call per argument with `ask` set, made through `gdbus`: a file or directory goes
   to `org.freedesktop.portal.OpenURI.OpenFile` with a descriptor open on it, and a URL to
   `OpenURI.OpenURI`. The portal refuses a `file://` URI on `OpenURI` from every caller, and
   refuses it after the call has returned, so a file sent that way would put up nothing. The call
   puts up `xdg-desktop-portal-kde`'s chooser and launches what is picked through its desktop
   entry, a boxed application's generated launcher included.

   The chooser's list of every application, and its search, leave out entries marked
   `NoDisplay=true` (helpers and settings pages) unless one handles the file's type or is among
   the request's choices (`xdg-desktop-portal-kde`'s `hidden-entries.patch`).

   Where `gdbus` is missing or the portal refuses, the first candidate opens, because losing a
   dialog is a worse desktop and losing the click a broken one.
4. **Run it.** The entry's `Exec` line is split by `kxdg_exec_split()` with field codes
   *substituted*, since the code is the document and dropping it opens the application with
   nothing. A line with no `%f`, `%F`, `%u` or `%U` gets the documents appended, the same decision
   KIO's launcher makes. At most four documents are passed. The process then replaces itself
   with the application.

With no handler at all, the arguments are passed unchanged to `/usr/bin/xdg-open`, which decodes a
`file://` URL itself. If that is missing too, the command fails with "nothing on this machine opens
<type>".

Every file opened by absolute path is added to the recent-files store under the entry's name
(`kxdg_recent_add()`). A failed write is ignored: a convenience list is no reason to refuse to open
a file.

**The shipped defaults** are in two files:

- `/usr/share/kdos/xdg/kde-mimeapps.list` names the desktop application for each role.
- `/etc/xdg/mimeapps.list` holds the few handlers that are not a desktop application's.

A type's default is named in one of them and never both, because the first directory read would
win. `/etc/xdg/mimeapps.list` also carries the removed associations, which KService and GLib read
only from a list of that name: Ark off the OpenDocument and Office Open XML types, and Kate and
Okular's text viewer off `text/calendar`.

A new home's `~/.config/mimeapps.list` is copied from the skeleton with an empty
`[Default Applications]` section, so every default comes from those two until you choose one. Your
own choice in `~/.config`, which System Settings and Open With write, is searched before it, so
what they show as current is what the opener would run.

**The MIME database** is compiled on the target. The `shared-mime-info` port is built with
`update-mimedb=false`, and the install trigger of `kpkg`, the package manager (see
[Packaging](../03-architecture/packaging.md)), runs `update-mime-database`, which only works on
the target because the compiler is a target binary.

### Terminal entries

Some programs have no window of their own and need a terminal to run in. Their desktop entries
say so with `Terminal=true`. This subsection says which terminal such a program gets.

A `Terminal=true` entry is wrapped in the desktop's terminal, run as `<terminal> -e <command>`. The
terminal is what `kb_terminal()` names: `konsole` whenever `WAYLAND_DISPLAY` is set. Konsole draws
sixel, iTerm2 and kitty pictures, so a terminal program that shows pictures needs nothing of its
entry but `Terminal=true`.

On a bare virtual terminal the entry is not wrapped at all. `Ctrl+Alt+F2`, a serial console and an
ssh login have no session for an emulator to open in, and you are already at a terminal, so
`kb_terminal()` answers nothing and the program runs in place.

**Entries started through GLib.** A `Terminal=true` entry started through GLib's GIO, and not
through this program, is wrapped by GLib itself. GLib uses the first of `xdg-terminal-exec`,
`gnome-terminal`, `mate-terminal`, `xfce4-terminal` and further names that it finds on the `PATH`.
That is the path `xdg-desktop-portal` takes when a boxed GTK application opens a link.

`/usr/local/bin/xdg-terminal-exec`, a shell script shipped under `fs/`, is the first name GLib
finds. It does two things:

- It drops a leading `-e`, `--` or `-e --`, because callers pass any of them and a separator that
  reaches Konsole is taken for the program to run.
- It runs `konsole -e` with the rest, so it names the same terminal as `kb_terminal()`.

Unlike `kb_terminal()` it does not look at `WAYLAND_DISPLAY`, so it runs `konsole` on a bare
virtual terminal too, where Konsole has no session to open in.

## Box profiles

A box's profile is the file that says what the box is made of and what it may share with the rest
of the machine: the network, your home directory, the graphics card, and so on. Read this section
when you want to tighten or loosen what one box can reach, or to learn what a key in the file does.

The profile is `~/.config/kdos/boxes/<name>.conf`. It holds flat `key = value` lines, with `#`
comments. Three things about the file itself:

- It is read from `$HOME/.config` and not from `$XDG_CONFIG_HOME`. KWin's sandbox policy reads the
  same file for the same box's `grant`, and the two must never resolve it differently.
- The Boxes page of System Settings edits the same file.
- `kdos-box create` and `kdos-box profile <name> key=value` write it, atomically, with every known
  key spelled out. A box with no file behaves exactly like one with the defaults.

An application box and a development box differ in `base`, which chooses the
[lane](../06-reference/glossary.md#lane) (the route by which the box is made), and in two keys that
only describe the box, `persistence` and `export`. They do not differ in kind, which is what lets
one manager serve both.

The table lists every key. The last column names the container-engine flag, or the KDOS mechanism,
that applies the setting. A namespace, which several rows mention, is the kernel's way of giving a
container its own separate view of one resource, such as the network or the list of processes.

| Key | Values | Default | What enforces it |
|---|---|---|---|
| `base` | `pack:<id>`, `image:<ref>` | none (the first compose records the pack) | Which lane creates the box. `kdos-box create` also takes `box:<name>`, which it resolves to that box's own `pack:` or `image:` base and saves in its place; see [create with a box base](#create-with-a-box-base) |
| `image` | an image reference | none | Shown by `kdos-box list` for a box with no `base`. No launch consults it. `create` with an `image:` base takes the reference from `base`, not from this key |
| `persistence` | `persistent`, `ephemeral`, `frozen` | `persistent` | Pack lane: `ephemeral` is `--rootfs …:O --rm`, a throwaway overlay over the composed root and the container removed when it stops; `frozen` is `:O` alone, the container kept and its writes not. Store lane: `ephemeral` is `--rm`, and `frozen` is not enforced |
| `network` | `host`, `private`, `none` | `host` | Pack and store lanes: `--network host`; no flag, which is podman's rootless private namespace; `--network none`. Development box: `--network host`, `--unshare-netns`, and `--unshare-netns` with `--network none`. `none` leaves the box no interface on any lane |
| `ipc` | `shared`, `private` | `shared` | Pack and store lanes: `--ipc host` and the host's `/dev/shm` when shared, podman's own IPC namespace and a `/dev/shm` of the box's own when private; with `devices = private`, a shared IPC namespace is given the host's `/dev/mqueue`, which this package's `16_mqueue` service script mounts at every boot. Development box: `--ipc host`, or `--unshare-ipc` |
| `devices` | `shared`, `private` | `shared` | Pack and store lanes: `/dev` and `/sys` bound in when shared, podman's own when private. Development box: the same binds, or `--unshare-devsys` |
| `processes` | `shared`, `private` | `private` for a pack box and a store box, `shared` for a development box | Pack and store lanes: `--pid host` when shared; when private, podman's own PID namespace, with the capability that lets a launch start its application at the box's tray pids (see [The tray pids](#the-tray-pids)). Development box: `--pid host`, or `--unshare-process` |
| `home` | `shared`, `private` | `shared` | Pack and store lanes: shared binds your own `$HOME` in, with the box's own `bin` directory over `~/.local/bin`, and `/run/media` `rslave` (see [What a pack box is created with](#what-a-pack-box-is-created-with)); private gives the box its own home, the `home` directory inside `~/.local/share/kdos/boxes/<name>` (or `$XDG_DATA_HOME/kdos/boxes/<name>`), bound at your home's own path so every launch's working directory exists, and neither your home nor `/run/media` is bound. Development box: your own `$HOME`, or `distrobox --home`; distrobox binds `/run/media` in at every start either way, and `private` gets a `!` line saying so |
| `init` | `yes`, `no` | `no` | `--init` on a development box. A pack box and a store box always run `kdos-boxinit` as their init |
| `wayland` | `yes`, `no` | `yes` | No tagged socket in the box's private runtime directory, and an empty `WAYLAND_DISPLAY`. Not enforced on a development box, which shares the session's runtime directory |
| `audio` | `yes`, `no` | `yes` | No PipeWire or PulseAudio socket linked into the private runtime directory. Not enforced on a development box |
| `x11` | `yes`, `no` | `yes` | Whether the box is handed the X11 display and the session's cookie. `yes` lets a program written for X11 alone (Tk, Java's AWT and Swing, Motif, FLTK, GTK 2, Xt) open its window; `no` withholds the display, and such a program finds none and exits while the box stays running. A box handed X11 is at most `tagged`. See below |
| `gpu` | `yes`, `no` | `yes` | With private devices, binds `/dev/dri` back into the box |
| `render` | `auto`, `gpu`, `software` | `auto` | Which renderer the box's applications use. See [render](#render) |
| `memory` | a size in podman's spelling of at least 6 MiB, podman's floor, such as `512m`, `1.5g` or `4G` (a number, then `b`, `k`, `m`, `g` or `t` with an optional `b`, in either case; a number with no unit is bytes), or `unlimited` in any case for none; any other value is refused | unlimited (stored empty) | `--memory` on both lanes; a cgroup limit for a box started in a login the user owns, and a victim preference for `kdos-oomd` everywhere. See [Memory and grants](#memory-and-grants) |
| `cpus` | a number of cores above zero, such as `2` or `1.5`, or `all` in any case for every core; any other value is refused | every core (stored empty) | `--cpus` on both lanes |
| `pids` | a number | unlimited | `--pids-limit` on both lanes; unset, `--pids-limit=-1`, which podman records as no limit. A container that records a limit starts only from a login whose cgroup is the user's (see [Known gaps](../06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)) |
| `accent` | an accent name, or `none` (also `session`) for none | none (stored as `session`, printed `none`) | The box's colour: its windows' title bars, through a KWin window rule (see [Window rules](#window-rules)), and the Konsole profile `kdos-box enter` opens |
| `autostop` | `90s`, `30m`, `2h`, or seconds | `0` (never) | `kdos-box gc` stops the box once it has been running this long, counted from when it started, and has no window open |
| `grant` | comma- or space-separated names | none | KWin lets this box's clients bind the protocols those names open, and `secrets` adds the password store to its bus. See [Memory and grants](#memory-and-grants) |
| `export` | `auto`, `manual` | `manual` | Nothing: recorded only. See below |
| `display` | free text | `window` | Nothing: carried through untouched |

**Limits on a development box.** distrobox, the tool that makes a development box, has no flags of
its own for `memory`, `cpus`, `pids` or `network = none`. A development box therefore passes them
to podman through `distrobox create --additional-flags`. distrobox evaluates the command it builds
through a shell, so a `memory` or `cpus` value made of anything but letters, digits and dots is
refused with a warning naming it and is not applied. `kdos-box profile` prints the podman flag for
each of these keys, which is the same on every lane.

**The spellings each key accepts.**

- The sharing keys: `private`, `yes`, `on`, `1` and `true` all mean private (or yes), and
  `shared`, `no`, `off`, `0` and `false` mean shared (or no). For `wayland`, `audio` and `gpu`,
  `shared` means yes.
- `network` takes `host` or `shared` for the host's, `none`, and `private` or `yes`, `on`, `1` and
  `true` for a namespace of its own. It refuses `no`, `off`, `0` and `false`, which could mean the
  host's or none.
- `x11` takes the four yes and the four no spellings.
- `persistence` takes its three words.
- `export` takes `auto` or `manual`.
- `pids` takes a whole number.
- `autostop` takes `0` or a number with an optional `s`, `m` or `h`.

**A value outside these** is never read as the key's default. What happens depends on where it
came from:

- On a command line, `kdos-box create` and `kdos-box profile <name> key=value` refuse it with one
  line such as `'network=maybe': network takes host, private or none — nothing was written`, exit 1
  and write nothing.
- In a hand-edited file the line is ignored, so the key keeps the value an earlier line gave it or
  its default. The line is named on a `!` line under the profile, as is an unknown key. Neither is
  written back when the profile is rewritten.

### How the profile reports itself

`kdos-box profile <name>` shows you what a box's settings really do. It prints each key beside the
mechanism that enforces it on the box's own lane. Under any setting it cannot deliver it prints a
line that starts with `!`, so a setting that has no effect is never shown as if it had one.

The mechanisms shown depend on the lane:

- A pack or store box shows podman's mechanisms (`--network host`,
  `a network namespace of its own (podman's rootless default)`, `--ipc host`,
  `podman's own /dev and /sys`, `its layer directory's home, bound at $HOME` and so on), never a
  distrobox flag.
- A development box shows distrobox's (`--unshare-netns`, `--unshare-ipc`, `--unshare-devsys`,
  `--unshare-process`, `--home`).

Which keys cannot be delivered depends on the lane too: a pack box and a store box see their own
runtime directory as `/run/user/<uid>`, and a development box shares the session's.

#### The lines that start with !

Each of these settings gets a `!` line, in the case described:

- **`wayland = no`, `audio = no` and `x11 = no` on a development box.** These three are enforced by
  what is left out of a private runtime directory. A development box shares the session's
  directory, and the session's socket, PipeWire's socket and the X11 cookie are in it. `x11 = no`
  also gets a `!` line wherever the session's cookie sits somewhere the box can read without being
  handed it, under `/tmp` or a home it shares.
- **`home = shared`, always.** A program that can write `~/.config/autostart` or a shell's profile
  decides what the next login runs, outside every box. Only `home = private` keeps its writes
  inside the box.
- **`home = private` on a development box.** distrobox binds `/run/media` in at every start
  whatever the home, so the box still reaches every mounted USB stick and second disk. On a pack
  box and a store box a private home leaves `/run/media` out, and the `home` line says
  `no /run/media`.
- **`persistence = ephemeral` or `frozen` on a development box, and `frozen` on a store box.**
  Those boxes keep their writes inside their container, and nothing discards them short of
  `kdos-box remove`.
- **`memory`, `cpus` and `pids`, whenever the profile sets one.** A cgroup, or control group, is
  the kernel's way of putting a set of processes under shared limits, and the note names the one
  that holds the box to them. A pack box created in a login the user owns has its scope in that
  login. Any other box, a store box, a development box, or a pack box made in a login whose
  cgroup cannot take it, runs in a cgroup `crun` makes beside the `session` cgroup of the login
  it starts in, and does not start from a login whose cgroup is root's. Either note also says that
  a launch into the running box from another login runs outside the box's cgroup and is not held
  (see [How stop ends a box](#how-stop-ends-a-box)).
- **A `grant` word that is no name in the vocabulary**, so a typo is never read as a permission.
  An `accent` that is no KDOS accent gets one too, and its title bars stay the neutral `KDOSBox`
  scheme. No accent prints as `none`.
- **`export = auto`**, which triggers nothing. `genlaunchers` writes launchers for every installed
  pack and every store box at once, and `kdos-box export <box> <app>` is the per-application route.
- **`audio = no` or `gpu = no` with `devices = shared`**, which cannot be enforced through the
  device nodes. A shared `/dev` cannot have a hole cut in it, and no container flag grants a
  speaker while denying a camera. `gpu` is enforceable in one direction only: with
  `devices = private` the box has no `/dev`, and `gpu = yes` binds `/dev/dri` back.

**Writes that live in memory.** A box whose kept writes are in a live session's memory gets a `!`
line, worded by lane:

- A persistent pack box whose layer directory is on an overlay or in memory gets `! the writes are
  in this live session's memory and end with it — a pack box keeps them only on an installed
  system`. It gets this line with or without a [`kdos persist`](kdos-command.md#kdos-persist)
  store, because `kdos-packd` puts the box's upper (its writable layer) in the runtime directory's
  memory and only an installed system keeps it.
- A store or development box whose podman storage is in memory gets ``! the writes are on this live
  session's memory overlay and end with it — a `kdos persist` store keeps them from its next
  boot``. A session whose persistence store is in use (mounted at `/mnt/persist`) keeps that
  storage, and gets no line.

#### The created line

Some keys take effect only when the container is created, so a profile can say one thing while the
running container was made with another. The `created` line tells you whether the two agree.

A box with a container gets a `created` line, right after `base` or `image`, saying what the
container was made from:

- `created = matches` when its label holds the profile's create-time values;
- `created = differs` when it does not;
- `created = unrecorded` for a container with no label.

A box with no container gets no `created` line.

Under `created = differs`, a `!` line names the keys: ``! the profile was written after this box
was created: <keys> differ — they apply once `kdos-box remove <box>` has run and the box is made
again`` (`differs — it applies` for one key). So a namespace or `home` change is never shown as in
force when the container predates it.

The comparison works through a label on the container. Every create labels the container
`io.kdos.profile=<digest>`. The digest is `v1.` and eight hexadecimal digits of a SHA-256 of
`<key>=<value>` for each create-time key, in the order `base`, `image`, `persistence`, `network`,
`ipc`, `devices`, `processes`, `home`, `init`, `gpu`, `memory`, `cpus`, `pids`. The profile is
compared with that label key by key.

The keys a launch reads (`accent`, `grant`, `x11`, `autostop`, `wayland`, `audio`, `render`,
`display`, `export`) are not in the digest, so changing one raises no line.

A box with no container, and a container with no such label, such as one `distrobox create` made
by itself, never gets the `!` line. The settings page reads `matches` and `differs` as the whole
account of a labelled container, and keeps its own memory of a change only for an `unrecorded` one.

#### Keys that are only carried

`display` means nothing to a container flag and nothing on this desktop reads it, but the profile
writer carries it through a rewrite unchanged. A profile writer that kept only the keys it acted on
would delete everybody else's, and a setting that disappears when an unrelated one changes is worse
than no setting.

#### What a profile write prints

Namespaces and volumes apply at create time, because a namespace or a volume cannot be changed on a
running container. `kdos-box profile <name> key=value` therefore writes the file and then tells you
when each key you wrote takes effect.

**A box that has a container.** The write names the create-time keys that differ from what the
container was created with, and tells you to `kdos-box remove <name>` and create it again for them
to take effect. It finds them from the digest in the container's `io.kdos.profile` label, the same
comparison `kdos-box profile <name>` and the settings page make. Three details:

- A key an earlier write changed is still named, even by a write that touched only launch-time
  keys.
- A key this write set back to its created value is in effect now:
  ` <keys> is what the box was created with, so it is in effect now.` (`are` and `they are` for
  several) follows the CREATE-time sentence, or stands alone after `<name>: written —` when no
  create-time key differs.
- Either way the line ends with ` The rest applies at the box's next launch.` when the write also
  changed a key a launch reads, so one line accounts for every key written.

A container with no `v1.` label, one distrobox made by itself, records nothing to compare with, so
the keys named are those the write changed.

**A box with no container yet.** The write says the profile applies when the box is created. It
does not suggest `remove`, which would delete the profile just written.

**A change only to keys a launch reads**, on a box whose create-time keys all match its container,
prints `<name>: written — it applies at the box's next launch.`

**The accent.** `accent` is a KWin rule, written again at once, and a change of the accent alone
prints `<name>: written — the title-bar colour changes now.`

**Nothing to change.** A write whose every value is one the profile already holds (`accent=none`
over a stored `session` among them) writes nothing, prints
`<name>: unchanged — it already holds those values.` and then the profile. A profile file with a
value its load refused or a key it did not know is written all the same, since the rewrite drops
them, and so is a box with no profile file yet.

### render

`render` decides whether a box's applications draw with the graphics card or on the processor. Set
it when you want one box to stay off the card.

The card is the default. The render nodes, the device files a program draws through, are in every
box that shares devices, and the drivers and `libva` are in the base pack. A box drawing with
llvmpipe, Mesa's software renderer, on a machine with a working card would be paying for nothing.

| Value | Resolves to |
|---|---|
| `auto` (and an absent key) | The card if a `/dev/dri/renderD*` node with 3D behind it opens for you, otherwise software |
| `gpu` | The same as `auto`: a request, not a guarantee |
| `software` (also `pixman`, `no`, `off`, `0`, `false`) | Software, whatever is plugged in |

**How the card is found.** The node is *opened*, not only looked for. It is owned by the `render`
group, and a node you cannot open is the same dead end as no card. Under QEMU, the emulator that
`make run` boots KDOS in, virtio-gpu publishes a render node even when the host draws nothing for
it. A node whose virtio device lacks feature bit 0, which is virgl, QEMU's GL passthrough, is
therefore passed over, so `make run` resolves to software.

**What the answer sets.** The software answer becomes `LIBGL_ALWAYS_SOFTWARE=1` in the launch
environment. Nothing is set for the hardware answer, because Mesa already loads the right driver
and falls back by itself, and a variable pinning hardware would take that fallback away.

The variable governs GL and EGL only. VA-API and Vulkan find the render node on their own, and
denying those is the `gpu` key's job. The variable is advisory, since an application may unset it,
and `kdos-box profile` says so.

**A box with no card inside it.** A box with `devices = private` and `gpu = no` has no `/dev/dri`
inside it, so the profile answers software without probing: the host's node is a path that does
not exist in the box.

`kdos-box profile` prints the `render` line in one of these three shapes:

```text
render      = auto        /dev/dri/renderD128
render      = software    LIBGL_ALWAYS_SOFTWARE=1 (advisory) — <why>
render      = auto        LIBGL_ALWAYS_SOFTWARE=1 (advisory) — <why>
```

`<why>` is one of three texts:

- `no /dev/dri inside this box` for a box with `devices = private` and `gpu = no`, whatever
  `render` says;
- otherwise `the profile refuses the card` when a render node opens but `render` is `software`;
- and `no 3D graphics on this machine` when no node with 3D behind it opens.

### Memory and grants

This subsection covers two groups of keys. `memory`, `cpus` and `pids` cap what a box may use.
`grant` lets a box's windows do things the desktop otherwise refuses a boxed application.

**The limits.** `memory`, `cpus` and `pids` are passed to the container engine, and the kernel
enforces them only in a cgroup the engine may write. Whether a box gets such a cgroup depends on
its lane:

- **The login's cgroups.** [elogind](../06-reference/glossary.md#elogind), configured with
  `DelegateSessionCgroups=yes`, runs each login in `/sys/fs/cgroup/<session>/session` and gives the
  user `/sys/fs/cgroup/<session>/delegated`. That is the one subtree in which a rootless podman can
  create cgroups and enable the memory, cpu and pids controllers.
- **A pack box** is created with a cgroup parent there, a scope named `app-kdos-<box>-<n>.scope`
  (the box's dashes escaped as `\x2d`), which is the shape System Monitor and the desktop portal
  read an application id out of. The box's first process starts in the login's own cgroup and has
  to be moved into that scope. That needs the user to be able to write
  `/sys/fs/cgroup/<session>/cgroup.procs`, the common ancestor of the login and its subtree, which
  the user can in the graphical session and the session of the user's services and cannot in a
  login of root's. There the box is created under podman's default instead.
- **A store box** takes no session's cgroup, because its writes are in its container and a
  container whose cgroup parent went with an old session could never start again.
- **A box under podman's default** started in a login the user owns runs in a cgroup `crun` makes
  beside the login's `session` cgroup, where the kernel enforces the limits too. A box with a limit
  does not start from a login of root's (see
  [Known gaps](../06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)).

In every case `kdos-oomd`, the memory daemon, reads the profiles. Under memory pressure it picks a
box that is over its own declared budget first, ahead of its general preference for boxed
processes.

**The grants.** `grant` opens what KWin's sandbox policy otherwise refuses a box's clients. A
client is a program connected to KWin to show windows, and a global is one feature KWin offers its
clients, which a client binds to use. Every client of a tagged socket gets the globals an ordinary
application window needs, and none of those that reach past its own windows. A box's profile names
the sets it may bind beyond that.

KWin reads the `grant` key of `~/.config/kdos/boxes/<instance-id>.conf`, the instance id being the
box, once per client, for the engine `io.kdos.appbox` and no other:

| Name | Opens |
|---|---|
| `window-list` | Listing and acting on every window (`org_kde_plasma_window_management`) |
| `fake-input` | Typing and clicking into other windows (`org_kde_kwin_fake_input`) |
| `screencast` | Recording the screen without asking (`zkde_screencast_unstable_v1`) |
| `data-control` | Reading and setting the clipboard at any time (`ext_data_control_manager_v1`) |
| `layer-shell` | Drawing panels and overlays (`zwlr_layer_shell_v1`) |
| `output-management` | Changing the screens' modes and layout (`kde_output_management_v2`) |
| `dpms` | Switching the screens off and on (`org_kde_kwin_dpms_manager`) |
| `plasma-shell` | Placing its windows as the shell does (`org_kde_plasma_shell`) |
| `input-method` | Passes KWin's filter for the input-method globals, which KWin still offers only to the input method it started, so it opens nothing |
| `secrets` | The password store: `org.freedesktop.secrets` on the box's filtered bus, added by the keeper |

Four more points apply to every grant:

- A name not in this table grants nothing, and `kdos-box profile` says so.
- The security-context manager and the lock screen's overlay are never granted.
- A client that is already connected keeps what it bound. A changed `grant` applies to the box's
  next client.
- The globals each name maps to are in KWin's carried `sandbox-policy.patch`, described in
  [The security model](../03-architecture/security-model.md#sandboxed-clients).

## kdos-box

`kdos-box` is the command for working with boxes directly: making one, opening a shell in one,
stopping it, copying it, removing it. It is the same binary as `kdos-appbox` under a second name.
Use it when you want a development box, or when you want to look after an application's box by
hand.

**Names.** A box name, and a snapshot tag, is 1 to 63 characters from `A-Z a-z 0-9 . _ -`, the
first a letter or a digit (libkbase's `kb_name_ok`, the rule podman applies to a container name).
Any other name is refused with a one-line message stating the rule.

**Help.** `kdos-box --help` (or `-h`, or `help`) prints the usage on standard output and exits 0.
So does `kdos-box <verb> --help` (or `-h`) whatever the first word, a verb or not, since no box
name starts with `-`. No verb, or an unknown one without `--help` or `-h` after it, prints the
usage on standard error and exits 2.

**A name that is no box.** A verb of the launch path given a name that is no box (`enter`, `run`,
`export`, `clone`'s source, `start`, `stop`) is refused with `there is no box named <name>` before
anything is written, so a typo leaves no profile behind. `start` and `enter` of a box whose
profile records its base and that has no container say instead that it is not created and that `kdos-box create <name>`
makes it again (see [start and restart](#start-and-restart)).

The table lists every verb. The longer ones have a subsection of their own below.

| Command | Does |
|---|---|
| `list`, `ls` | Every box with its base, state, persistence, disk use and accent; `--json` for programs. See [What list shows](#what-list-shows) |
| `create <name> [key=value ...]` | Writes the profile and creates the box. A base is required: `base=pack:<id>`, `base=image:<ref>` or `base=box:<name>`. See [What create checks](#what-create-checks) |
| `enter <name> [command ...]` | Starts the box and runs a login shell (`/bin/bash -l`) or the command inside it, in a new Konsole window or in the terminal it was typed in. `--window` opens the window even with no terminal, which is how KRunner opens a box's shell. See [enter and the terminal window](#enter-and-the-terminal-window) |
| `run [-l <launcher-id>] <name> <app> [args ...]` | The launch path, in this box, with its windows under the launcher id `-l` names. A name that is neither a container, a profile nor an installed pack's id is refused with `there is no box named <name>` before the launch path composes, creates or records anything |
| `apps <name>` | Refuses a name that is no box, as `export` does (`there is no box named <name>`, exit 1, nothing started); otherwise starts the box and lists the desktop ids in its `/usr/share/applications` |
| `export <name> <app>` | Refuses a name that is neither a container, a profile nor an installed pack's id, the names `run` accepts (`there is no box named <name>`, exit 1, nothing written), and an `<app>` the box has no entry or command for. A launcher `$XDG_DATA_HOME/applications/<name>.<stem>.desktop` (`~/.local/share/applications` when the variable is unset) whose command is `kdos-box run -l <name>.<stem> <name> <command> %U`, and a shim `~/.local/bin/<command>@<name>`. `<app>` is a desktop id that `kdos-box apps` lists, or a command. See [kdos-box export](#kdos-box-export) |
| `unexport <name> <app>` | Removes the launcher, the icons `export` copied for it, and the shim, both `<app>@<name>` and `<command>@<name>` |
| `freeze <name> [out.kpack]` | The writable layer as one pack. See below |
| `import <file.kpack> [as <name>]` | Installs a pack through `kdos-packd`, and with `as` creates a box on it |
| `clone <src> <dst>` | A new box on the same base, with a copy of the source's writable layer |
| `snapshot <name> [tag]` | Copies the writable layer to `snapshots/<tag>`. The default tag is the UTC time, `YYYYMMDD-HHMMSS`; an existing tag is refused |
| `snapshots <name>` | Lists them with their sizes |
| `rollback <name> <tag>` | Replaces the writable layer with a copy of a snapshot, swapped in only once the copy is whole. Refused while the box is running or stopping; a pack box's root is released first |
| `start`, `restart <name>` | Start the box as the launch path would, recovering it first if it is stuck. Restart is stop, then start. See [start and restart](#start-and-restart) |
| `stop <name> ...` | Ends every application in the box, then the box: SIGTERM, up to 10 seconds, then SIGKILL. Never `podman stop`. See [How stop ends a box](#how-stop-ends-a-box) |
| `remove <name> [--force] [--purge]` | Removes the container and releases its composed stack. Keeps the box's directory always, and the profile unless `--purge` is given. See [What remove keeps and deletes](#what-remove-keeps-and-deletes) |
| `profile <name> [key=value ...]` | Prints the profile, or sets keys and then prints it |
| `gc [--dry-run] [--session-end]` | Stops boxes past their `autostop` with no window open. See [Warmup and collection](#warmup-and-collection) |

When the box cannot be started, `enter` and `apps` print the start's `<name>: <reason>` line and
then `could not start <name>`.

### What list shows

`kdos-box list` shows you every box you have and how much disk each one uses. It prints one row
per box: its base, state, persistence, disk use and accent. Boxes that have a profile but no
container are listed too, with the state `not created`. The accent reads `none` for a box with
none. Any option but `--json` is a usage error (exit 2).

**The disk use** is the sum of two figures:

- What `~/.local/share/kdos/boxes/<name>` holds: a pack box's writable layer, snapshots and
  private home, and a box's own `~/.local/bin`.
- For a box whose base is not `pack:`, what the container itself has written, which is where a
  store box and a development box keep what they install. This figure comes from one
  `podman ps --all --size` per listing (`{{.ListContainer.Size.RwSize}}`).

A pack box is a `--rootfs` container, whose figure podman takes by walking the whole composed
stack, so its row counts only its directory, where its writable layer is. When podman cannot give
a figure, the directory's figure stands alone.

**For programs.** `--json` prints the same as one JSON document, for the Boxes settings page and
Discover's KDOS backend. Each box also carries:

- `confinement`: what its last launch recorded (see [Confinement](#confinement));
- `manager`: the container's `manager` label, `distrobox` for any container distrobox made;
- for a store box (base `image:kdos/<id>`), `image`: `present` when its image is in the local
  store and `absent` when its application's uninstall released it. This comes from one `podman
  images --format {{.Repository}}` per listing and is left out of every row when that call fails.

The accent in `--json` is the stored token, `session`, for a box with none.

The containers come from one `podman ps --all` whose format reads the label with
`{{.Label "manager"}}`. `index .Labels` cannot be used, because `podman ps` formats a row through
a reporter whose `Labels` is one comma-joined string.

**When podman fails.** When `podman ps` fails, the complete rows it printed before the failure are
still listed and the row it stopped inside is not. podman's error goes to standard error, a last
line says the list is incomplete (a box with no profile is missing and a state may be wrong), and
the exit is 1.

The Boxes settings page treats a non-zero exit as an error and does not use the rows. With no
earlier listing it shows that last line as the error. After a good listing it keeps the last good
one on screen under an error banner naming that line.

### What create checks

`kdos-box create <name> base=… [key=value ...]` makes a new box. It writes the profile, creates the
box, then prints `<name> created — enter it with: kdos-box enter <name>` and the profile.
distrobox's own closing instruction is not printed. The command fails if a container of that name
exists.

Before it makes anything, `create` checks what you typed and whether the base is there to build
on. The rest of this subsection goes through those checks.

**Nothing is written until the command line is known good.** Each of these is refused with one line
ending `nothing was written`, before podman is asked anything:

- a word with no `=`, an unknown key, or a value its key does not take (see
  [Box profiles](#box-profiles));
- no base, a base that is not one word, `base=image:` with no reference, `base=pack:` with no id,
  or `base=box:` naming a box with no pack or image base.

**A store base must already be built.** A store base is `base=image:kdos/<id>`, an image that
`kdos app install` builds on the machine. One whose image is not in the local store is refused
the same way after one `podman image exists`:

- when `<name>` is `<id>`, the application's own box: ``<name>: its application is not installed —
  `kdos app install <id>` builds its image and makes the box — nothing was written``;
- for a box of any other name: ``<name>: its image kdos/<id> is not installed — `kdos app install
  <id>` builds it, then this create can run — nothing was written``, since the install makes only
  the box `<id>` and the named box is created afterwards from the image it built. For a `deb.` box
  the command named is `kdos app install deb:<package>`, each `_` of the box name written back as
  the package's `+`;
- a `podman image exists` that fails rather than answering "absent" is refused with `podman could
  not look for kdos/<id> in the local store (exit <n>)` instead.

A `kdos/` image is only ever built on the machine by that install, so no registry is asked and
nothing reaches the network.

**Any other `image:` base may be fetched.** A `create` with an `image:` base first asks `podman
image exists <ref>`:

- An image already in your image store is used as it is, with no network.
- Otherwise the create prints that it reaches the network and fetches unsigned content, runs
  `podman pull <ref>`, and stops if the pull fails.

It then creates the box: with `podman create` for a store image (`kdos/<id>`), and with
`distrobox create` for any other. `KDOS_REQUIRE_SIG`, the pack daemon's strict signature setting,
does not cover an `image:` base. `pack:` is the offline, verified base.

**A failed create leaves nothing behind.** `create` lets the container engine print its errors,
since its message is the diagnosis. A pack-lane create that fails reports the engine's exit status.
When your home is on overlayfs, it says instead that a box's writable layer has nowhere to go and
that a persistent box needs an installed system.

A create that fails after the profile is written puts the profile back as it found it: deleted, or
the text of a profile `remove` kept. So neither a refusal nor a failure leaves a `not created` box
behind.

**A create that succeeds** labels the container with its create-time keys (see
[How the profile reports itself](#how-the-profile-reports-itself)) and writes the boxes'
[window rules](#window-rules) again.

### start and restart

`kdos-box start <name>` brings a box up without running anything in it. It does what the launch
path does before it runs a program:

- it recovers a stuck box;
- it creates again a pack box or store box whose container that recovery removed;
- it composes a pack box first, which means asking the pack daemon to assemble its root filesystem
  from its packs;
- it makes a pack box again whose container has neither its own `~/.local/bin` nor, for
  `home = private`, its own home bound in.

A pack box whose root the daemon does not compose is not started: the reason is
`kdos-packd is not running — no pack can be mounted` when the daemon does not answer, and
`its packs could not be composed: <the daemon's reason>` otherwise. The container is never started
over whatever root an earlier compose left mounted. It exits 1 for a removed box whose profile
records no base. A box with no profile at all, such as
a distrobox made with `distrobox create`, is never removed, recreated or composed: it is given a
plain `podman start`.

A name with no container is refused before anything starts. A box whose profile records its base,
the one `list` shows as `not created`, is refused with ``<name> is not created — `kdos-box create
<name>` makes it again from its profile``; any other name, one with no profile or with a profile
that holds no base, with ``there is no box named <name> — `kdos-box create <name> base=...` makes
one``. `kdos-box enter` refuses both the same way.

A start that fails prints `<name>: <reason>` and exits 1, and the Boxes settings page shows that
line after "did not start:". The reason is podman's last line, or, when the box has no container
yet (as `restart` of a profile-only box finds), ``it has no container yet: its application's first
launch, or `kdos-box create <name>`, makes it``.

`restart` is stop, then start, and does not start a box that would not stop.

### How stop ends a box

`kdos-box stop <name> ...` shuts a box down, together with every application running in it. This
subsection explains how, for readers who are debugging a box that will not stop or changing the
code that stops one.

In short: stop asks every process of the box to exit by sending it SIGTERM, the signal that asks a
program to finish. It waits up to 10 seconds. Then it sends SIGKILL, the signal that ends a
program at once, to whatever is left. A pack box that is then down has its stack released
(`decompose`), and so does one the box's keeper sees stop however it was stopped, so an install,
`remove` or `rollback` of a pack under it is accepted and its next start composes the packs
installed then.

**Why it never runs `podman stop`.** Take a box that shares the host's PID namespace and is
created with no `--cgroup-parent`: a store box whose profile says `processes = shared`, or such a
pack box created in a login with no delegated subtree. Started in a login the user owns, it gets a
cgroup that `crun` makes beside the login's `session` cgroup. Started anywhere else, it gets none
and sits in its caller's cgroup. Without a cgroup, podman's stop reaches the box's init, the first
process in the box, and the init's descendants (crun's `kill-all-without-cgroup.patch` finds them
through the parent links in `/proc`). It leaves running every application the box's launches
started: each is a `podman exec` that descends from its own `conmon` and outlives the init. With a
cgroup it reaches what is in it, which leaves out a launch made from another login: crun's
`exec-outside-cgroup.patch` keeps that one in the cgroup of the login it came from (see
[Boxes are measured by their processes](../06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)).

**What a conmon is.** A *conmon* is the small monitor process podman keeps beside each container
and each exec session. An exec session is one command that podman runs inside a container that is
already up. A conmon is the container's when its process name is `conmon` and its command line
carries the container's full ID after `-c` or `--cid`. With `-e` or `--exec` it serves an exec
session, and without it is the container's main conmon.

**What is signalled.** Stop sends SIGTERM to five groups of processes:

- **Every application the box's launches started.** That is each process in the init's mount
  namespace, or with the box's `KDOS_BOX` once the init is gone.
- **Every process of any of the container's exec sessions, whoever started it.** That is each
  process whose parent chain reaches an exec conmon. A `distrobox enter`, or a distrobox
  application's exported launcher, carries no `KDOS_BOX` and under `--pid host` is no descendant of
  the init. Every such process is sent SIGHUP first. SIGHUP is what a closed terminal sends, and it
  is what ends an interactive shell such as `kdos-box enter`'s, which ignores SIGTERM.
- **Every process under the main conmon but the init.** This is how the processes a dead init left
  behind are reached: the main conmon is the container's subreaper, the process that adopts
  orphaned descendants, so distrobox's `sleep 15` becomes its child. The conmon's own exit command
  and OCI runtime are spared. Those are the program named by its `--exit-command` or its first
  `-r`. A value given to an option, such as each `--exit-command-arg`, is never read as an option.
- **Every launch of yours still waiting for the box to be ready.** That is a `kdos-box run <name>`,
  a launcher's `kdos-appbox -b <name> … run` or a `kdos-box enter <name>`. Each is found by the
  wait mark it holds, `$XDG_RUNTIME_DIR/kdos/boxes/<name>.wait.<pid>`, whose start time must still
  name the process. Ending it means it does not go on to launch into the box after the next start.
- **The box's init**, with `podman kill`.

A waiting `kdos-box enter` is told about the stop. It catches the SIGTERM, prints
`kdos-box: <name> was stopped before it was ready` and exits 1, so the calling shell reports an
exit status rather than `Terminated`. When that `enter` is a window's re-entry, the `enter` that
opened the window prints the line again in the shell that typed it and exits 1 as the window
closes.

**The wait.** Stop waits up to 10 seconds by the clock for the box to be down and its applications,
waiting launches, exec conmons and main conmon gone. Then it sends SIGKILL to what is left, the exec
sessions' conmons included, and waits 3 seconds more.

The init leaves orphans under the main conmon as it dies, after the pass that sent it SIGTERM:
distrobox's `sleep 15`, or a setup command of an entrypoint stopped within seconds of its start. So
every check of the wait, one each 200 ms or so, sends the wait's own signal again (SIGTERM through
the 10 seconds, SIGKILL in the 3 after) to each process under the main conmon whose parent chain
does not go through the living init. Such an orphan is ended at the next check rather than waited
out.

**Why it watches `/proc`, not podman.** `/proc` is the kernel's live listing of every running
process. The stop asks podman for the container's ID and its init once, as it starts, and
afterwards tells from `/proc` whether that init lives (its pid and start time). Each check reads
`/proc` first and runs `podman inspect` for the box's state only when nothing of the box is alive
there. The reason is a lock: every `podman inspect` and `podman kill` takes the container's lock,
which the exit command holds while it cleans the box. No conmon is matched by its mount namespace
or its environment, and the main conmon is never signalled.

**The main conmon's cleanup.** As soon as the init has exited, the main conmon runs podman's exit
command, `podman container cleanup`. It then waits for that command and for every child it still
has, the dead init's orphans among them, before it exits. Two consequences follow:

- The box's storage stays busy while any process in the container's mount namespace is alive, so
  the stop ends the orphans and returns only once the main conmon is gone. A SIGKILLed main conmon
  would run no cleanup at all.
- The main conmon stops being a subreaper as it starts its exit command, so a process whose parent
  was one of the orphans and has died is reparented past it. While the init is gone, the stop
  therefore remembers the mount namespace of every process it found under the box's conmons (never
  its own, nor the one podman runs its conmons in) for its whole length, and ends every process in
  one of them in each later pass.

**A box whose cleanup did not run.** A box left `stopped` with nothing of it alive is one whose
conmon died without that cleanup, and the stop runs `podman container cleanup <name>` itself. A box
whose cleanup ran is `exited` and is not given one.

A box left with an exec session, or with its storage still mounted, makes the next `podman start`
fail with "device or resource busy". `podman stop` itself refuses a box with an exec session ("has
active exec sessions"), which is podman's own behaviour.

**The result.** Several boxes named together are stopped in one grace period. The exit is 0 when
every box is down. Otherwise each box still up is named with its state and the exit is 1. A box
with a profile and no container is down already. A name with neither is refused with `there is no
box named <name>` and makes the exit 1. The box's [keeper](#the-keeper) ends with it.

### What remove keeps and deletes

`kdos-box remove <name>` removes the container and releases its composed stack, the mounted packs
that made up its root filesystem. It keeps some of what belonged to the box. This subsection says
what stays and what goes.

**What stays.**

- The profile, `~/.config/kdos/boxes/<name>.conf`, is kept unless `--purge` is given.
- `~/.local/share/kdos/boxes/<name>`, which holds a pack box's writable layer, its snapshots, a
  private home and the box's own `~/.local/bin`, is kept in every case.

A store box's writes are inside its container and go with it.

Without `--purge` the confirmation is `<name> removed — its profile is kept in <path>`. With or
without it, a second line, `  and its writable layer, snapshots and home in <dir>`, follows when
that directory exists.

**What goes.** Every launcher, icon and shim [`export`](#kdos-box-export) wrote for the box:

- each `<name>.*.desktop` entry marked `X-KDOS-Export=true` whose `X-KDOS-Box` is the box;
- the icons named after its launcher id;
- each `~/.local/bin/*@<name>` linked to `kdos-appbox`.

`kbuildsycoca6` then rebuilds the menu's cache. Another box's exports stay. The confirmation ends
with `<name>: N exported launchers and commands removed` (`1 exported launcher or command`) when
there were any. A remove that took anything writes the boxes' [window rules](#window-rules) again,
so the removed box's rule leaves `kwinrulesrc`.

**A running box.** Stop the box before removing it. A running box is refused without `--force`.
The steps are:

1. Under `--force`, and for a box that is not running, remove runs the stop sequence first, so no
   application a stopped box still runs holds an exec session that `podman rm` would refuse over.
2. It runs `podman rm`, with `-f` under `--force`. Nothing podman prints reaches the terminal.
3. When podman refuses, remove prints one line, `<name> was not removed: <podman's last line>`,
   with every container or image id in podman's line replaced by the box's name, and, without
   `--force`, ``— a running box needs `kdos-box stop` first, or --force`` after it. It then
   releases nothing and exits with podman's status.
4. Once the container is gone, a pack box's cgroup scope, read from the container before
   `podman rm`, is removed: its empty child cgroups, such as the bus proxy's `kdos-dbus-proxy`
   leaf, then the scope. podman leaves the scope it was given, and a scope left behind would be a
   second scope of the box when it is made again, read by System Monitor beside the new one. The
   keeper ends after the container, so remove waits up to two seconds for its proxy to leave. A
   scope that still holds a process after that is left as it is, and nothing in it is signalled.
   An ephemeral box, which podman removes itself when it stops, has its scope removed the same
   way by its [keeper](#the-keeper).

When `podman container exists` cannot tell (status 125), remove releases nothing and exits with
that status.

**The kept mark.** A remove that keeps the profile marks it with a first line, `# kept by kdos-box
remove; remove --purge deletes it`, which changes no setting. The mark is how a later remove knows
the profile was kept on purpose. Three things touch it:

- A `kdos-box create` of the name drops the mark.
- So does a launch that makes the box again (`kdos-box run`, `start`, or a launcher), which writes
  the profile once its create has succeeded.
- `kdos-box profile` keeps the mark on a box with no container.

**`--purge`** deletes the profile as well and prints `<name> removed, and its profile <path>
deleted`. It also releases the box's image when its base is `image:<ref>` (a development box's
distribution image, or a store box's `kdos/<id>`):

| Case | What it does and prints |
|---|---|
| No other profile names the same base | Runs `podman rmi <ref>`: `  and its image <ref>, which no other box uses, is released` |
| Another profile does | `  its image <ref> is kept: the box <other> is made of it too` |
| podman refuses, because a container made outside `kdos-box`, or a running one, still uses the image | `  its image <ref> is kept: <podman's reason>`, ids replaced by `another container` |

A store application's runtime images are released by its uninstall, `kdos app remove`.

**A box with no container.** What remove does then depends on what is left of the box:

- With a profile carrying the kept mark: it keeps the profile, deletes the exports, releases any
  composed stack, prints ``<name> has no container; its profile is kept in <path>; `kdos-box remove
  <name> --purge` deletes it`` and exits 0, so repeating a remove never deletes what the first said
  it kept.
- With an unmarked profile, such as the one a store install whose create failed leaves, or any box
  under `--purge`: the profile and the exports are deleted and any composed stack released; it
  prints `<name> had no container — its profile is removed` and exits 0, releasing the image as well
  under `--purge`.
- With neither a container nor a profile: any composed stack is released and any exports deleted
  the same way; it exits 0 when there were exports, and otherwise prints `there is no box named
  <name>` and exits 1.

### enter and the terminal window

`kdos-box enter <name>` gives you a shell inside a box. Typed at a prompt with no command, it opens
that shell in a new terminal window. In the other cases it runs the shell, or the command you gave,
where it is. This subsection gives the exact rules, and then what `enter` does while a box is still
being set up.

#### The three courses

`enter` takes one of three courses, by what runs it.

**Typed at a shell in a terminal: a new window.** This course is taken with no command and without
`KDOS_BOX_NOTERM` in the environment. It is also taken when `enter` is given `--window`, which
needs no terminal at all and is how KRunner opens a box's shell.

- It opens a new Konsole window with `konsole --separate`, so the window is a process of its own
  started with this environment.
- The window uses the box accent's Konsole profile, `KDOS-<Accent>.profile` from
  `/usr/share/konsole` when it exists.
- Its tab is titled `<name> — KDOS box`.
- It runs `kdos-box enter <name> --shell` inside, which runs in place.
- Konsole is started with its standard output and standard error on `/dev/null`. The window's
  terminal output stays in that window, and nothing Konsole prints, such as Qt's warnings as the
  window closes, reaches the calling terminal.
- When Konsole cannot be run, `enter` prints `konsole: not found` on the caller's standard error.

**As a terminal's own program: in place, with a title.** An example is
`konsole -e kdos-box enter <name>`, with no command. It runs in place, in that terminal, and first
titles it `<name> — KDOS box`.

To set the title it writes two escape sequences, which are short codes a program prints to give
the terminal an instruction:

- Konsole's OSC 30 (`ESC ] 30 ; <title> BEL`), which replaces the session's tab title format. The
  tab and the window caption then show the name, where Konsole's default format (`%d : %n`) would
  keep showing the directory and `podman` whatever OSC 0 says.
- Then OSC 0 (`ESC ] 0 ; <title> BEL`), which titles other terminals, since they ignore OSC 30.

`enter` tells this case from the first by a property of the process. A terminal's `-e` program is
the leader of the session the terminal made for it (`getsid(0)` is its own pid), where a command
typed at a shell is the shell's child and never its session's leader. A new window here would
leave the calling terminal open and empty behind it.

The shell inside the box may set its own OSC 0 title afterwards, which a terminal other than
Konsole shows instead. Konsole's tab keeps the name.

**In every other case: in place, with no title.** That is when its input is not a terminal, when a
command is given, or when `KDOS_BOX_NOTERM` is set to any value (only whether the variable exists
is checked).

#### Waiting for a box that is still being set up

A new `image:` box's first start runs distrobox's init, which creates the user and installs
packages and can take a minute. `enter` waits for that to finish before it runs anything in the
box.

**Which box counts as not yet set up.** It is one whose container log for its current start does
not yet hold `container_setup_done`, checked as in [the launch path](#the-launch-path), step 8.

**Which course waits.** Only the in-place courses wait. The window course opens its Konsole at
once, and the window's `--shell` re-entry, an in-place course, waits there.

**How long.** Each in-place course writes its title first, when it writes one. It then waits up to
120 seconds, or the seconds `KDOS_BOX_SETUP_WAIT` gives (1 to 3600; any other value is ignored).
It holds the wait mark described in [the launch path](#the-launch-path), step 8, for the whole
wait. A person is watching the wait and can stop it, and a first setup over a slow mirror runs
past half a minute.

**What it prints while waiting.** The first 3 seconds, by the monotonic clock, print nothing: a
restart of a box set up before, including the first start after a reboot, is ready in about half a
second. A box still not ready then gets one line on standard error. Its whole container log, read
without the current-start bound, picks the line:

- with `container_setup_done` anywhere in it, the line is `kdos-box: waiting for <name> to start`;
- without it, `kdos-box: setting up <name> for its first use; this can take a minute`.

A wait shorter than 3 seconds prints its line as its time runs out.

`/.containersetupdone` answers only when `podman logs` fails without the marker (a log driver it
cannot read back). distrobox's init creates the file after its first package install, well before
its marker, so a log that reads back without one is a first setup still running. A pack or store
box, which never creates `/.containersetupdone`, reads as never set up when its log holds no
marker.

**When the wait runs out.** It ends with ``kdos-box: <name> did not finish setting up in
<seconds> s — its init's output is in `podman logs <name>` `` and exit 1, and nothing runs in the
box. In the window's `--shell` re-entry, with a terminal as its input, it then prints
`press Enter to close` and holds the window until a line is read, since Konsole closes the
window as the command exits.

**When the box is stopped during the wait.** A `kdos-box stop` of the box while it waits ends it
with `kdos-box: <name> was stopped before it was ready` and exit 1, so a shell that ran it reports
the status, not `Terminated`.

**How the calling shell hears the result of a window's wait.** The window course runs Konsole
(`--separate`, which returns when its window closes) and waits for it rather than replacing itself
with it, with Konsole's output sent to `/dev/null` and its own kept. So the shell that typed the
bare `enter` hears how the wait ended too:

1. The calling `enter` sets `KDOS_BOX_ENTER_STATUS` to
   `$XDG_RUNTIME_DIR/kdos/boxes/<name>.enter.<pid>`.
2. The window's re-entry writes `stopped` or `timeout <seconds>` there before it exits 1.
3. The calling `enter` prints the same line on its own standard error, removes the file and
   exits 1.

With no such file it exits with Konsole's status.

**Signals during the wait.** The wait catches the stop's SIGTERM, removes its mark and puts back
the handling it found. The two kinds of waiting launch differ:

- `enter` ignores SIGTERM around its wait and is told, then puts back the SIGTERM handling it was
  started with before it runs anything in the box.
- A waiting `kdos-box run` or launcher leaves SIGTERM at its default and dies of it, never going
  on into the box.

#### The command enter runs

The in-place form is `podman exec --interactive [--tty]
--user=<uid>:<gid> --workdir=$HOME [--env=DBUS_SESSION_BUS_ADDRESS=<proxy>] --env=KDOS_BOX=<name>`;
it sets no other variable. The bus address is the box's keeper's `xdg-dbus-proxy`, the filtered
session bus a launch gets, so `xdg-open` and the portals work from the shell. It is set only when
the session's own bus is there to proxy; from a console login with no session the shell gets
none.

`--tty` is added, with `--interactive`, only when the input is a terminal of which this process is
in the foreground group. A background job gets neither and `/dev/null` as its input, for the reason
given in [the launch path](#the-launch-path), step 11.

`KDOS_BOX` carries the box's name for a prompt to show. The shipped `starship.toml` does not read
it, and its `container` module names the container by its own means.

### create with a box base

Use `create` with `base=box:<name>` when you want a second box with the same software as an
existing one and none of its work. It makes a box on another box's software with an empty writable
layer.

It reads the other box's profile, replaces `box:<name>` with that box's own `pack:` or `image:`
base, saves the new profile with it, and creates the box from that base as if it had been named on
the command line. A box whose profile has neither base is refused with `<name> has no pack or image
base to clone`. `kdos-box clone` is the verb that copies the work as well as the software.

### freeze, import and clone

These three commands save, bring back and copy the work you have done inside a box. They, like
snapshots, work on the writable layer, the directory that holds everything a box has changed on
top of its read-only packs. `kdos-packd` keeps it for a pack box at
`~/.local/share/kdos/boxes/<name>/upper`.

**On a store box they do less.** A store box keeps its writes inside the container engine's own
store and has no such directory. So on a store box:

- `snapshot` stops with `<name> has nothing written to snapshot`;
- `freeze` stops with `<name> has no writable layer to freeze`;
- `clone` creates the new box on the same image but copies none of the source's work, while still
  printing `<src> cloned to <dst>`.

`freeze` packs the box's writable layer, which is only what you changed, into one pack with
`kdos-pack build`. The box's `pack:` base is recorded in `requires` so an import knows what it sits
on. The pack is described like this:

- its id is `box.<name>`;
- its kind is `app`;
- its version is the time of the freeze in seconds;
- the default output is `<name>.kpack` in the current directory.

When the box runs on a temporary writable layer, which is the case on a live session, `freeze`
warns and packs `/run/user/<uid>/kdos/boxes/<name>/upper` instead. The result is a difference, and
it can be compared against a previous freeze like any other pack.

Freezing is the way to capture a pack box's state. A pack box is created over an exploded root, an
unpacked directory tree rather than an image, so the container engine has no image to commit it
to. Sign the result with `kdos-pack sign <file> <key>` and bring it back with `kdos-box import`.

`import` copies the pack into the daemon's staging directory and asks the daemon to install it.
The daemon checks the pack's hash and any signature as it installs it, because a check made by the
client would prove nothing to the daemon that mounts the pack. With `as <name>` it then runs
`create` with `base=pack:<id>`, taking the id from the daemon's reply.

`clone` creates the new box with the source's `base` and then copies the source's writable layer
into it, so it copies the software *and* the work. The copy is `podman unshare cp -a`, made inside
the box's own user namespace like a snapshot's, after `kdos-packd` has released the new box's stack
so no overlay reads the layer while it is written. A copy that fails ends the clone with an error,
and the partial copy is removed, so the new box starts with an empty writable layer, never with
part of the work. To start from the same software with an empty workspace, use
`kdos-box create <dst> base=box:<src>`.

### Snapshots and rollback

A snapshot is a saved copy of a box's work, and a rollback puts the box back to one.

Snapshots exist for pack boxes only, for the reason given under
[freeze, import and clone](#freeze-import-and-clone). A snapshot is a full copy of the writable
layer, so on an ordinary filesystem it costs as much space as the box has written. It is copied
with `podman unshare cp -a`, inside the box's own user namespace, where the files the box's root
wrote can be read; a snapshot whose copy fails is removed.

A snapshot is not a pack. Writing a pack back into a writable layer needs it mounted, and a
rollback that needed the daemon would fail exactly when a box is broken. A rollback refuses a box
that is running or stopping, and asks `kdos-packd` to `decompose` the stopped box so no overlay
still reads the layer; a box the daemon does not hold is no obstacle, and one it holds and cannot
release stops the rollback. It then copies the snapshot to `upper.rollback` beside the writable
layer, moves the layer to `upper.old`, moves the copy into its place and removes `upper.old`. A
copy that fails leaves the writable layer as it was.

### kdos-box export

`kdos-box export` puts one application of one box in the Start menu and on your command line. It
writes two things: a launcher, which is a desktop entry the menu reads, and a shim.

This is unrelated to `kdos-appbox export`, which writes packs to a `.ktar` file.

#### The launcher

The launcher is named by a launcher id of the box, `<box>.<stem>`, where the stem is the command it
runs, so its windows match it the way a generated launcher's do. It carries the category
`X-KDOS-Box`, `X-KDOS-Box=<box>` and `X-KDOS-Export=true`. `StartupWMClass` is the launcher id.

The launcher is written to `$XDG_DATA_HOME/applications`, or `~/.local/share/applications` when the
variable is unset, which is the directory `genlaunchers --user` writes and the Start menu reads.

**Exporting into a running box.** The box's bus proxy lets it own the application id of each of
its launchers, and its first launch of a new one has the keeper start a proxy that owns that id
(see [The keeper](#the-keeper)). An application exported into a box that is already running, such
as a GApplication that must own its id to start, therefore starts with no restart of the box.

**What `<app>` may be.** `<app>` is a desktop id that `kdos-box apps` lists, such as
`org.gnome.TextEditor`, or a command. An `<app>` that starts with `-` is an option, not an
application, and is a usage error for both `export` and `unexport`.

**The box is checked first.** A name that is neither a container, a profile nor an installed
pack's id (the names `kdos-box run` accepts) is refused first, with `there is no box named <box>`,
exit 1, before anything is started or written.

**An `<app>` that names a desktop entry.** Export starts the box and reads
`/usr/share/applications/<app>.desktop` inside it. When that entry exists and has an `Exec`, its
`Exec`, `Name`, `Comment` and `Icon` are taken from it. The launcher:

- runs `kdos-box run -l <launcher-id> <box>` followed by the entry's own command words and `%U`
  (the entry's field codes are dropped);
- is named `<Name> (<box>)`;
- carries the entry's `Comment`.

**An `<app>` that names no entry.** A word that names no entry is the command itself. Export asks
the box whether it has it, running `sh -c 'command -v -- "$1"'` inside it with the word as `$1`.

- A box that answers no is refused with `the box <box> has no command or application named <app>`,
  exit 1, and nothing is written.
- A box that cannot be started or asked is exported unchecked, with a warning.

The launcher of a bare command is named after it, runs in a terminal (`Terminal=true`), takes the
terminal's icon (`utilities-terminal`) and the subtitle `<app> in the box <box>`, since a command
has no window or icon of its own.

#### The icon

The icon is copied out of the box under the launcher id's name, since the host's icon themes do not
hold an icon that is installed only inside the box. The copy goes like this:

1. The box is asked, with the icon name as the shell's `$1` and never part of its script, which
   files of that name it has under `/usr/share/icons/hicolor/<size>/apps/` and
   `/usr/share/pixmaps/`.
2. Each is read out with `podman exec <box> cat`, which follows the symbolic links icon themes are
   made of, into a scratch directory under `$XDG_RUNTIME_DIR`.
3. The files are laid out as a generated launcher's icons are:
   `$XDG_DATA_HOME/icons/hicolor/<size>/apps/<launcher-id>.<ext>` for every size, or
   `$XDG_DATA_HOME/pixmaps/<launcher-id>.<ext>` when the box has no hicolor copy (`~/.local/share`
   when the variable is unset).

An absolute `Icon=` path is copied as it is. The entry then says `Icon=<launcher-id>`. When
nothing could be copied it keeps the box's icon name, which a theme on the host may have.

`unexport`, and `kdos-box remove` for every export of the box, delete those icon files with the
launcher.

#### The shim

The shim is a command that starts the application from a prompt. It is
`~/.local/bin/<command>@<box>`, where `<command>` is the program the entry runs (for
`org.gnome.TextEditor`, `gnome-text-editor`), or `<app>` itself when it named no entry. It is an
absolute link to `/usr/local/bin/kdos-appbox`, which dispatches on its own name.

That name is looked up in the name-to-command tables like any shim. `export` writes no row for it,
so the lookup misses and the name is split at its last `@` into a command and a box. The shim then
runs what `kdos-box run <box> <command>` runs, with its own arguments appended. The box part must
be a box name (1 to 63 of `[A-Za-z0-9._-]`, the first a letter or a digit) and the command part
must be non-empty; any other miss answers "unknown alien app".

The shim is also a link the launcher sweep recognises as its own, so the next
`kdos-appbox install`, `uninstall` or `import` deletes it. The desktop entry, which carries no
`X-KDOS-Alien` key, is kept.

#### unexport

`unexport` removes the launcher, the `<app>@<box>` shim and the `<command>@<box>` shim. It takes the
command from the box's entry when the box is already running, and otherwise from the `Exec` line of
the launcher export wrote, so it does not start a stopped box to learn which shim to delete.
`kdos-box remove` deletes every export of the box it removes, so no launcher outlives its box.

## Warmup and collection

Two background jobs keep boxes ready when you want them and out of the way when you do not. The
[warmup](../06-reference/glossary.md#warmup) starts your favourite applications' boxes at login,
so their first launch does not wait for a container to start. Collection, `kdos-box gc`, stops
boxes that have run past a time you set and have no window open.

**The warmup.** At login, before Plasma starts, `kdos-session-wrapper` (SDDM's session command)
runs `nice -n 10 kdos-appbox warmup` in the background. `nice -n 10` runs it at a lower priority
than ordinary programs. With one box per application, starting a single shared box would help
nothing. So the warmup reads your favourites, `~/.config/kdos/favorites`, and composes and starts
the box behind each line, up to eight. Each is started with its [keeper](#the-keeper), so the
first launch finds the bus proxy up too.

**The favourites file.** A line's first word is a desktop-entry id (the file name under
`~/.local/share/applications` or `/usr/share/applications`, without `.desktop`) or a box's name.
Anything after it is a note, except a `code=XX` word, which the KDOS runner reads. The warmup
finds the box behind the word like this:

- A generated launcher names its box with `X-KDOS-Box`.
- An entry without that key, written by hand, names it through its `Exec`: `-b <pack>` where it is
  named before `run`, otherwise the command after `run`, resolved as `run` resolves it, or a shim
  the table knows.
- A word that is no entry but has a box profile is a box by name.
- A host application's entry names no box and is skipped without counting towards the eight.

The shipped file lists the applications the desks pin, so a fresh account whose pinned application
is boxed starts that box warm. The panel's pinned launchers are Plasma's own and are not read from
this file.

A lock (`$XDG_RUNTIME_DIR/kdos-appbox.warmup.lock`) makes a second warmup a no-op rather than a
queue.

**Collection.** `kdos-box gc` gives idle boxes back. Its rules are:

- It looks only at running boxes, and stops only those whose profile sets `autostop`. The default
  is never.
- The time is counted from when the box started, not from when its last window closed, because the
  engine keeps no record of when a box was last used.
- A box past its time is stopped only after asking KWin, through `kdos hey boxes`, whether the box
  has a window open, matching each box name the list gives whole.
- A box with a window is left alone, and so is every box when there is no session to ask, because
  "cannot tell" is not "no window".

Each box it acts on is printed as `<box> up past <N>s, no window — stopping`, or `— would stop`
under `--dry-run`. A run that stops nothing prints `nothing to stop`.

It runs at two moments:

- **Every ten minutes**, from the `box-gc` row of `/etc/kdos/user-services/timers.d/40-box-gc.timer`,
  at `nice -n 10`, under your own user services rather than a root service, because the boxes are
  yours and so is the question asked about their windows.
- **At the end of a session**, from `/usr/share/kdos/xdg/plasma-workspace/shutdown/kdos.sh`, which
  plasma-shutdown runs at Log Out, Restart and Shut Down after KWin has closed every window. It runs
  `kdos-box gc --session-end`, which does not ask about windows: every window is closed by then,
  and a desktop that is quitting may not answer.

**With the defaults, a warmed box keeps running.** Boxes that a launch or the warmup creates get a
default profile with no `autostop`, so with the defaults a warmed box keeps running past a Log
Out. Every container of yours stops at your **last** logout, when
[turnstile](../06-reference/glossary.md#turnstile) stops your user services
(`/etc/kdos/user-services/40_boxes.sh`), unless you linger.

To have warmed boxes given back sooner, set `autostop` on your favourites' boxes, for example
`kdos-box profile app.hugin autostop=30m`. The box is then stopped once it has been up longer than
that since it started and has no window, however recently it was last used.

## Storage drivers

A storage driver is the method the container engine uses to stack a container's layers into one
filesystem. KDOS picks between two, and this section says which one you get and why it cannot be
changed later without removing your containers.

The choice governs the container engine's own store: the store lane's images and containers, and
development boxes with an `image:` base. Pack boxes are composed by `kdos-packd` and are not in it.

| Situation | Driver |
|---|---|
| A live session | `overlay` through `fuse-overlayfs`, pinned in `/etc/containers/storage.conf` by the `containers-common` port |
| An installed system whose home is on ext2, ext3, ext4, btrfs, xfs or f2fs | The kernel's native overlay |

**A live session** is KDOS running from the installation medium without being installed. It needs
the userspace driver, `fuse-overlayfs`, because the home directory sits on the boot overlay, and
the kernel refuses to stack an overlay's writable layer on an overlay. The engine does not fall
back: the container fails to mount.

**On an installed system** the native driver is much faster, so the first run writes
`~/.config/containers/storage.conf` with `driver = "overlay"` and no mount program. It does so only
when all three of these hold:

- that file does not exist;
- the store's `containers.json` lists no container;
- the filesystem holding your home is one of those above.

**Changing the driver.** The two drivers write incompatible deletion markers into container layers,
so the choice must never change once a container exists. To change it, remove every container
first.

## Files and variables

These two tables list the files and directories this program reads or writes, and environment
variables that change what it does. An environment variable is a named setting a program inherits
from whatever started it.

| Path | What |
|---|---|
| `/usr/share/kdos/appstore/catalogue` | The catalogue |
| `/usr/share/kdos/alien-apps`, `$XDG_DATA_HOME/kdos/alien-apps` | The name-to-command tables, system and yours. Yours is under `~/.local/share` when `XDG_DATA_HOME` is unset; `genlaunchers` writes it and every lookup reads it at the same path |
| `~/.config/kdos/boxes/<name>.conf` | Box profiles |
| `~/.local/share/kdos/boxes/<name>/` | A pack box's writable layer (`upper`), its snapshots, a private home (`home`), and the box's own `~/.local/bin` (`bin`) when it shares your home |
| `/run/user/<uid>/kdos/boxes/<name>/` | A pack box's merged root (`root`), and its writable layer when the home cannot hold one |
| `$XDG_RUNTIME_DIR/kdos/box/<name>/` | The box's private runtime directory, seen inside it as `/run/user/<uid>` |
| `$XDG_RUNTIME_DIR/kdos/boxes/<name>.state` | Which boundary held for the box's last launch |
| `$XDG_RUNTIME_DIR/kdos/boxes/<name>.apps` | The box's launch ledger, kept by the keeper |
| `$XDG_RUNTIME_DIR/kdos/box/.<name>.keeper.lock`, `.<name>.keeper.owns` | The keeper's lock, held while it runs, and its pid with the application ids its bus proxy owns |
| `$XDG_STATE_HOME/kdos/session-boxes` | What `session save` recorded for the next login |
| `~/.config/kwinrulesrc`, groups `kdos-box-<name>` | The boxes' window rules |
| `$XDG_DATA_HOME/kio/servicemenus/kdos-disposable.desktop` | Dolphin's throwaway-box menu |
| `~/.config/kdos/favorites` | What the warmup starts |
| `~/.config/kdos/a11y` | Opts boxes in to accessibility; a switched-on screen reader or an enabled accessibility bus does too |
| `~/.config/containers/storage.conf` | The storage driver choice |
| `$XDG_RUNTIME_DIR/kdos-appbox.trace` | Launch stage timings |
| `$XDG_RUNTIME_DIR/kdos-appbox.create.lock`, `kdos-appbox.warmup.lock` | Serialise the warmup, and box creation and the remove-and-create of a stopped box |
| `/run/kdos-packd.sock` | The pack daemon |
| `/var/lib/kdos/packs` | The pack store, and its `staging` directory |

| Variable | Effect |
|---|---|
| `KDOS_CATALOGUE` | Read this catalogue instead of the shipped one |
| `KDOS_PACKD_SOCKET` | Talk to the pack daemon on this socket |
| `KDOS_PACK_STORE` | The pack store, default `/var/lib/kdos/packs` |
| `KDOS_PACK_KEY` | The key `export` signs its index with |
| `KDOS_A11Y` | `1` opts one launch in to accessibility, `0` out |
| `KDOS_BOX_NOTERM` | Set to any value (even `0`): make `kdos-box enter` run in the current terminal |
| `KDOS_BOXSOCK` | Run this program in place of `kdos-boxsock`, which is how the test suite drives the launch path without a compositor |
| `KDOS_LOCALTIME` | Read the time zone from this link instead of `/etc/localtime` |
| `KDOS_RUN_MEDIA` | Bind this directory at `/run/media` in a box it creates, instead of the host's `/run/media` |
| `KDOS_PACK_EXTRACT` | Build time only: where `030_launchers.sh` looks for extracted packs |

## See also

- [Applications](../02-user-guide/applications.md): using all of this day to day
- [Packs and boxes](../03-architecture/packs-and-boxes.md): the pack format, the daemon and composition
- [The daemons](daemons.md): the pack daemon, the memory daemon and `kdos-boxsock`
- [The session](../03-architecture/session.md): the environment and what a box shares
- [The security model](../03-architecture/security-model.md#sandboxed-clients): what a box is and
  is not, and KWin's sandbox policy that `grant` extends
- [The kdos command](kdos-command.md): `kdos app`, the everyday front end
- [How KDOS differs](../01-philosophy/how-kdos-differs.md): boxed applications against Flatpak,
  Snap and distribution packages

<!-- book-nav -->
---

*Part IV — Programs, chapter 25.* Previous: [24. Discover](discover.md) · [Contents](../README.md) · Next: [26. The daemons](daemons.md)
