# kdos-appbox

`kdos-appbox` installs and runs applications in [boxes](../06-reference/glossary.md#box). It builds them
from KDOS's catalogue, starts them, puts them in the menu, and decides which program opens a file.

To install and use applications, read [Applications](../02-user-guide/applications.md) first. This chapter
is the reference behind it: every command, every setting of a box, and what happens at a launch. What a
box is made of is in [Packs and boxes](../03-architecture/packs-and-boxes.md).

One program answers to three names:

| Name | Use it to |
|---|---|
| `kdos-appbox` | Install, launch and update applications |
| `kdos-box` | Look after boxes: make, enter, copy, stop and remove them |
| `xdg-open` | Open a file or a link, in a box or on the host |

It also answers to the name of each installed application. Those names are
[shims](../06-reference/glossary.md#shim), links to `kdos-appbox`, so `scribus poster.sla` starts Scribus in
its box as the menu would.

## Quick start

```sh
kdos-appbox catalogue                        # what can be installed, and what is
kdos-appbox install app.scribus              # build it and put it in the menu
scribus poster.sla                           # run it
kdos-box enter app.scribus                   # a shell inside its box
kdos-box profile app.scribus                 # what the box may use
kdos-box profile app.scribus network=private # change one setting
kdos-appbox open report.pdf                  # open a file with its program
```

`kdos app install` and the other `kdos app` commands run `kdos-appbox` for you
([kdos app](kdos-command.md#kdos-app)). None of this needs `sudo`. Boxes belong to your account.

## Synopsis

```text
kdos-appbox [-b BOX] [-l LAUNCHER] [-v] run <app> [args...]
kdos-appbox open [--print] [--choose] <path|uri>...
kdos-appbox throwaway [--pack <id>] <file>
kdos-appbox throwaway [--sha256=<hex>] <file.AppImage>
kdos-appbox catalogue [--groups | --chain | --updates | --selftest]
kdos-appbox install <id|group|deb:package>... [--dry-run]
kdos-appbox install [--sha256=<hex>] [--home=private|shared]
                    appimage:<path>
kdos-appbox update <id|group|deb:package|appimage:id>... [--dry-run]
kdos-appbox update --all [--dry-run]
kdos-appbox uninstall <id|group|deb:package|appimage:id>...
kdos-appbox appimage info <file> | icon <file> | list
kdos-appbox export <file.ktar> <id|group>...
kdos-appbox import <file.ktar> [<id>...]
kdos-appbox list | apps | warmup | status
kdos-appbox session save | restore
kdos-appbox store --selftest
kdos-appbox genlaunchers --packs <fs-root> | --packs --user
kdos-appbox genlaunchers --packs-dir <dir> <fs-root>
kdos-appbox genlaunchers <desktop-dir> <fs-root>

xdg-open <path|uri>...
<app-name> [args...]
```

The forms of `kdos-box` are under [The kdos-box commands](#the-kdos-box-commands).

### What each kdos-appbox command does

| Command | Does |
|---|---|
| `run` | Starts a program in its box |
| `open` | Opens a file or a link in the application that handles it; `--choose` asks which, `--print` only says |
| `throwaway` | Opens a file in a box that is deleted afterwards |
| `session` | Saves which boxes are running, or starts the saved ones |
| `catalogue` | Lists what can be installed, and what is out of date with `--updates` |
| `install`, `update`, `uninstall` | Build, bring up to date or remove an application; `--dry-run` only says what would happen |
| `appimage` | Says what an [AppImage](#appimages) is, or lists the installed ones |
| `export`, `import` | Carry installed applications to another machine in one `.ktar` file |
| `list`, `apps`, `status` | Show the boxes, the applications that can be launched, and the pack daemon's state with the boxes' |
| `warmup` | Starts the boxes of your favourites ahead of use |
| `genlaunchers` | Writes the desktop entries and shims |

### Options

Put these before the command:

| Option | Does |
|---|---|
| `-b NAME`, `--box NAME` | Runs in the box `NAME` and not the application's own |
| `-l ID`, `--launcher ID` | Gives the windows this launcher id, `<box>` or `<box>.<name>`. Menu entries pass it |
| `-v`, `--verbose` | Shows what podman prints, and a build's output on the terminal |
| `-h`, `--help` | Prints the usage |

A wrong option or a missing argument exits 2.

### Where it is installed

The program is `/usr/local/bin/kdos-appbox`. `kdos-box` and `xdg-open` beside it are links to it.
`/usr/local/bin` comes before `/usr/bin` on the `PATH`, so this `xdg-open` is used and not the script of
xdg-utils. That one stays at `/usr/bin/xdg-open`, for what this one cannot open.

The source is `src/system/kdos-appbox`.

## Commands

### run

```sh
kdos-appbox run scribus poster.sla
kdos-appbox -b app.gromacs run gmx mdrun -h
```

Without `-b`, the box is found from the command's name. `kdos-appbox apps` lists the names it knows. Use
`-b` for a program that has no name of its own there.

### catalogue

`kdos-appbox catalogue` prints one line for each application, with a tab between the fields:

```text
<id> <name> <category> <bytes> <parent> <installed|available> <tagline> <box|proprietary>
```

| Option | Prints |
|---|---|
| `--groups` | `<id>`, the group's title, and its members |
| `--chain` | Each base and runtime: `<id> <bytes> <parent> <built\|absent>` |
| `--updates` | Each installed application that is out of date, with the digest it has and the one it should have |
| `--selftest` | The result of a test of the file named by `KDOS_CATALOGUE` |

`--updates` exits 1 on a machine with no podman.

### install and uninstall

```sh
kdos-appbox install app.scribus
kdos-appbox install graphics              # a group
kdos-appbox install deb:gnome-mines       # any Debian package
kdos-appbox install app.scribus --dry-run # print the build files only
kdos-appbox uninstall app.scribus
```

An install builds the images the application stands on, makes its box, and writes its menu entry and its
command. Images that are already there and current are used again. An application that is already
installed is left alone.

**`deb:<package>`** is for a Debian package the catalogue does not name. Its box is `deb.<package>`, with
each `+` written as `_`. The package is installed as it is, so it works only if it can run in a box.

**Room.** An install that would not fit on the disk is refused before it starts. On a live session the room
is memory. A `kdos persist` store or an installed system gives more.

**If a build fails**, the last lines of its output are printed. All of it is in
`~/.cache/kdos-appbox/build-<id>.log`. The other applications you named are still installed. The exit status
is the number that failed.

**A proprietary application** has its licence printed first. Your computer downloads it from the vendor.

**Uninstalling** closes the application and removes its box, its image, and each runtime nothing else
uses. Your files stay, and so does the box's profile. The Debian base stays too. When no box uses the base any
more, the command prints how to remove it.

How the images are built, and what each download is checked against, is in
[The store lane](../03-architecture/packs-and-boxes.md#the-store-lane).

### update

```sh
kdos-appbox update --all --dry-run   # what would be built again
kdos-appbox update --all
kdos-appbox update app.scribus
```

An update builds the application again from today's catalogue and makes its box again with the same profile.
The new images are built first, so a build that fails leaves the application as it was. The old images are
then removed, unless another box uses them.

**What a store box's program wrote outside your home directory is lost**, because it was in the old box.

A program that comes from its publisher's newest release, such as Signal, is downloaded again each time you
name it or use `--all`. KDOS cannot tell whether there is a newer one. If such a program updated itself
inside its box, the fresh download replaces that.

### export and import

```sh
kdos-appbox export ~/apps.ktar app.scribus graphics
kdos-appbox import ~/apps.ktar               # all of it
kdos-appbox import ~/apps.ktar app.scribus   # one application
```

An export turns installed applications into packs and writes them to one `.ktar` file, which is a tar
archive. An application that is not built on this machine is skipped with a message. Importing needs an
account in `wheel`.

Set `KDOS_PACK_KEY` to a key file to sign the export. Without it the export says that its index is unsigned.
The other machine accepts an unsigned set, unless its `kdos-packd` was started with `KDOS_REQUIRE_SIG`.

An import does not replace an application you already have. To move a box to the newer pack in a set, run
`kdos-box remove <id>` and import again.

The names in the set are in its file `SELECTION`, one to a line, which you can read and edit. An import
that was interrupted leaves files in `/var/lib/kdos/packs/staging`. Your next import or login removes them.

The exit status is 1 if any application failed. What the file holds is in
[What an install carries](../03-architecture/packs-and-boxes.md#what-an-install-carries).

### AppImages

Double-click an `.AppImage` file, or type:

```sh
kdos-appbox install appimage:./Tool.AppImage
# with your home directory:
kdos-appbox install --home=shared appimage:./Tool.AppImage
# run it once, and keep nothing:
kdos-appbox throwaway ./Tool.AppImage
kdos-appbox appimage list
kdos-appbox uninstall appimage:<id>
```

After `appimage:`, a path needs a `/` in it; without one the word is an id. `appimage list` prints the
installed ones as JSON. What the window asks is in
[Applications](../02-user-guide/applications.md#appimages). **Nobody has checked the file, and it never runs
on the host.** How it is read is in
[The security model](../03-architecture/security-model.md#opening-an-appimage).

Each gets a box, `appimage.<id>`, over a runtime that all AppImages share. The id comes from the application's
menu entry or from the file's name.

| The box | |
|---|---|
| Has | The network through podman, the screen with X11, the graphics card, sound and the microphone |
| Does not have | Your home directory, sticks and other disks, the host's devices and shared memory, any `grant` |

Change that in its [profile](#box-profiles), like any box's. With a private home it cannot read a file you
pick in its Open dialog, or one you open with it in Dolphin.

**An update is a newer file.** Install it, and it replaces the old one and keeps the settings and files. Close
the old one first: an open one is not replaced.
`kdos-appbox update appimage:<id>` only builds the box again when the shared runtime has changed.

**Trying one** builds a box with no network, no home and no grant, and deletes it with its image when the
program closes. A program that needs a terminal opens in Konsole. Trying is refused while the installed copy
is open.

| Option | Does |
|---|---|
| `--sha256=<hex>` | Refuses the file if its hash is another |
| `--home=private\|shared` | For a first install. `private` is the default |

`appimage info <file>` prints what the file is as JSON, and `appimage icon <file>` its picture. Both exit 1 on
a file KDOS does not run: an older type 1 AppImage, one for another processor, or a damaged one. `icon` also
exits 1 when it can read no picture. A file packed with DwarFS runs, but its own name and picture can be read
only once it is installed.

### list, apps, status

| Command | Prints |
|---|---|
| `kdos-appbox list` | Every container, its image, its state, and whether it has a profile |
| `kdos-appbox apps` | Every command the menu entries and shims use, and its box |
| `kdos-appbox status` | What [`kdos-packd`](daemons.md#kdos-packd) reports, then every store box. With `-b <box>`, that box and [how closed it is](#confinement) |

`packd : not permitted` means that you are not in `wheel`. `packd : not answering` means that the daemon
is not running.

### Throwaway boxes

```sh
kdos-appbox throwaway suspicious.pdf
kdos-appbox throwaway --pack app.scribus poster.sla
```

This opens one file in a new box that is deleted when the program closes. In Dolphin it is **Open in a
Throwaway Box**. The program sees only that file, and cannot change it. It has no network, no home directory
of yours, no devices, and nothing of the session's processes.

It needs a boxed application that opens the type, or one you name with `--pack`. It is refused while the
same application is open in its own box, if that application only ever runs once. The file would open there.

### Session save and restore

Log Out runs `kdos-appbox session save`, and login runs `session restore`. Plasma itself brings back the
boxed windows it knows. These two bring back the rest: boxes that were running with no window, and programs
started with `kdos-box run`.

Nothing is restored unless System Settings is set to restore the previous session.

## The catalogue file

`/usr/share/kdos/appstore/catalogue` lists what can be installed. Its source is
`src/system/kdos-appbox/catalogue`, one line for each fact. A whole application can be three lines:

```text
app app.example rt-gtk example-gtk
meta app.example Example|Graphics|52428800|Draws examples
cmd app.example example-cli
```

What each kind of line does is under
[The catalogue](../03-architecture/packs-and-boxes.md#the-catalogue). This is how to write the ones that
have rules of their own.

### Order and limits

- A `meta` line stands below the row it describes. Anywhere else it is dropped without a message.
- The file holds at most 512 rows and 32 groups. A chain is 16 rows at most.
- A `#` starts a comment only at the beginning of a line.

### Row details

**`meta`.** The category is one of `AudioVideo`, `Development`, `Education`, `Game`, `Graphics`,
`Network`, `Office`, `Science`, `Settings`, `System` or `Utility`. The tagline says what the program does
and does not repeat its name. The self-test checks both. `testing/catsizes.py --write` fills in the sizes.

**`deb … github` and `bin … github`.** `{tag}` in the file name stands for the release's tag, and
`{version}` for the tag without the prefix you give. The newest release is used. With a prefix, it is the
newest whose tag begins with it.

**`deb … url`.** With a sha256, any other file stops the build. Without one, the file is as good as the
publisher's web server.

**`repo`.** Give the whole fingerprint of each key. The build stops if the key at the address does not have
them. Use `-` as the component of a flat repository.

**`bin`.** `tar`, `zip` or `appimage` is unpacked in `/opt/<id>`. With `<tail>`, the address is a web page,
and the download is the first `https://` link on it that ends so. Add a `sha256` row, or a `sig` row with
the key's 40-digit fingerprint and the key's address.

**`entry`.** This is the menu entry of a download that has none:

```text
entry <id> <command>|<name>|<program> [args]|<icon>|<categories>[|<mime types>]
```

The icon is a `.png` or `.svg` in `/opt/<id>`, an `https://` address, or an icon's name.

**`about`.** Its licence is what the install prints. `LicenseRef-proprietary=<address of the terms>` labels
the program proprietary.

**`grant`.** `secrets` lets a program keep passwords in KWallet. Electron and Chromium programs need it to
stay signed in.

**`args`.** These flags are used in place of the ones for [browser engines](#browser-engines), so name every
flag the program needs.

**`needs`.** The data row is installed with the application.

After a change, run `testing/selftest.sh` and `testing/catcheck.py`. The second asks the Debian snapshot and
the publishers whether every package and download is there
([Testing](../05-developer/testing.md#catcheckpy)).

## The launch path

A launch from the menu, a shim or a prompt goes through the same steps:

1. The box is found, from the menu entry, the command's name or `-b`.
2. If the box is not running, a notification says "Starting" and the application's name.
3. The box is made, if it does not exist. For a pack box, `kdos-packd` puts its packs together.
4. The box is started, and the launch waits up to 30 seconds until it is ready.
5. The box gets its private runtime directory, its filtered bus and its own Wayland socket.
6. The program starts inside it.

The first launch after a login can take many seconds. The notification goes when the program starts, and the
panel shows the application as starting for up to 30 seconds
([`klaunchrc`](../06-reference/configuration.md#plasmas-files-kdos-ships)). A launch into a running box is
quick. Each step is written with its time to `$XDG_RUNTIME_DIR/kdos-appbox.trace`, so
look there when an application is slow to start.

**When it fails**, a notification says "App not started" and why. A launch that cannot get its own Wayland
socket or bus does not start the program, because the session's own would give it every right the desktop
has.

**The window comes to the front** because the launch hands the program the activation token it was started
with. A launch from a script has none, so an application that is already open only asks for attention in the
panel.

**A box that is stuck** in the state `stopping` is stopped again at the next launch. If that does not help,
a pack box is made again and loses nothing. Any other box is left alone, and a notification gives the
command that frees it. **That command deletes what the box wrote outside your home directory:**

```sh
kdos-box remove <name> --force
```

**In a terminal**, the program uses that terminal, and the tab is named after it. Put `&` after the command
and the program gets no input from it.

### What a pack box is created with

Pack boxes and store boxes are made by `podman create` with these settings. Those marked *profile* follow
the box's [profile](#box-profiles).

| What | How |
|---|---|
| User | You. Your uid is the same inside and outside, so files in your home have one owner |
| Host name | The machine's own |
| Network, IPC, processes | `--network`, `--ipc`, `--pid`: *profile* |
| Limits | `--memory`, `--cpus`, `--pids-limit`: *profile*. A pack box gets a cgroup of its own in your login |
| Open files | The limit of the login that makes the box |
| `CAP_CHECKPOINT_RESTORE` | For the box's own root only, so that a [tray icon](#the-tray-pids) works. Your programs do not hold it |
| Your home directory | At the same path, or a private one: *profile* |
| `~/.local/bin` | The box's own, so that a program in a box cannot add commands to your `PATH` |
| `~/.config/kdos/boxes` | Read-only, so that a box cannot change its own profile |
| `/run/user/<uid>` | The box's private runtime directory |
| `/tmp` | The host's. A throwaway box has its own |
| `/dev`, `/sys`, `/dev/shm` | The host's or podman's: *profile* |
| `/run/media` | Sticks and other disks, also those you plug in later. Not with a private home |
| `/run/cups` | If CUPS is running when the box is made. Without it the box cannot print |
| `/usr/share/kdos/xdg`, the host's fonts, its GTK themes, the accents' Qt 5 palettes, `/var/lib/kdos/packs/mnt` | Read-only |
| First process | `kdos-boxinit` |

These are fixed when the box is made. `kdos-box remove <name>` and a launch make it again with new ones.

**A development box**, which is one made from any other image, is made by `distrobox create`. It shares the
session's whole runtime directory, so it is never closed in the way the next section describes.

### The tray pids

A program in a box can show a tray icon only if the box may own the icon's name on the bus, and that name
contains the program's process number. So each pack box and store box starts its programs at one of four
process numbers that are worked out from the box's name. `kdos-box profile <box>` prints them.

This is why an Electron or Chromium icon may be missing when:

- the box has `processes = shared`, or is a development box;
- more than four programs of the box run at once;
- a script starts the program and stays running itself;
- another running box has the same numbers, which is rare.

Programs that use Qt 6's own tray icon, or libayatana-appindicator, do not depend on this.

### The keeper

Each running box has a helper process, `kdos-appbox keeper <box>`. A launch starts it and it ends with the
box. It filters the box's access to the session bus, connects the box to the sound server again after
PipeWire restarts, and remembers which programs are open for the next login. You do not run it yourself.

## Confinement

Three things keep a boxed program away from the rest of your session: its private runtime directory, its
filtered bus, and the tag KWin puts on its windows. What is in the private directory is listed in
[The box](../03-architecture/packs-and-boxes.md#the-box).

Every launch records how closed the box is:

| State | Means |
|---|---|
| `confined` | All three hold, and the box has no X11 display |
| `tagged` | There is a way round them: the box has the X11 display, or it is a development box |
| `unconfined` | The program was refused and did not start |

`kdos-appbox status -b <box>`, the badge in the title bar and the Boxes page show it. **A box has the X11
display by default, so it is `tagged`.** To close it, turn that off. A program that only knows X11 then
cannot open a window:

```sh
kdos-box profile app.scribus x11=no
```

**On the bus** a box can use the [portals](../06-reference/glossary.md#portal), show notifications and a tray
icon, keep the screen awake, be controlled by media keys, and own its application's name. It sees nothing
else there. The accessibility bus is added while a screen reader is in use, and the password store with
`grant=secrets`.

A box shares your home directory unless you change that. It is
[not a security boundary against you](../06-reference/known-gaps.md#a-box-is-not-a-security-boundary-against-you).
The argument behind all this is in
[The security model](../03-architecture/security-model.md#sandboxed-clients).

### Window rules

Each box's windows have the box's colour in the title bar. It is the accent in its profile, or a neutral
grey. `kdos-appbox` writes one KWin rule for each box in `~/.config/kwinrulesrc`, in a group named
`kdos-box-<box>`. It writes those groups again when a box changes, so do not edit them. Your own rules stay
as they are.

## The environment a box gets

A program in a box does not inherit your shell's variables. `kdos-appbox` sets each one, and the full list is
in [The session](../03-architecture/session.md#the-environment-a-box-receives). These are the ones that
surprise people:

- `LANG` is `C.UTF-8`, whatever your language is.
- `PATH` is the box's own and not yours.
- `TZ` is your time zone, read at each launch.
- `GTK_THEME` is read at each launch, so a running GTK program keeps its colours until it is started again.

**The software in a box can set more.** A store box takes the `env` rows of the catalogue for the
application and everything it stands on, and the application's own row wins. A pack box takes the `env =`
lines of its packs in the same way. This is how Qt programs get their theme, and how a program that must
run on X11 is made to.

To set a variable for one launch:

```sh
kdos-box run app.scribus env LANG=C scribus
```

**Accessibility.** A box reaches the accessibility bus while the screen reader is on, or if the file
`~/.config/kdos/a11y` exists. `KDOS_A11Y=1` or `0` decides for one launch. A box that was already running
gets it the next time it starts.

## Launcher generation

```sh
kdos-appbox genlaunchers --packs --user
```

This writes the menu entries, icons, file types and commands of every boxed application again. Installing,
updating and removing do it for you. Run it yourself if a launcher is missing or left over.

It removes what it wrote before and writes the whole set new, so there is nothing to clean up. It prints how
many launchers, types and shims there are.

| Form | Reads |
|---|---|
| `--packs --user` | Every installed application, for your account |
| `--packs <fs-root>` | Every installed pack, for the whole system. Needs root |
| `--packs-dir <dir> <fs-root>` | Unpacked packs, one in each subdirectory of `<dir>`. The image build uses it |
| `<desktop-dir> <fs-root>` | One directory of desktop entries |

### Two trees

| | For your account | For the system |
|---|---|---|
| Menu entries and icons | `~/.local/share/applications`, `~/.local/share/icons` | `/etc/skel/.local/share/…`, copied to new accounts |
| The list of commands | `~/.local/share/kdos/alien-apps` | `/usr/share/kdos/alien-apps` |
| File types | `~/.local/share/mime/packages/kdos-<box>-*.xml`, listed in `~/.local/share/kdos/launcher-mime` | None |
| Shims | `~/.local/bin` | `/usr/local/bin` |
| Window rules | `~/.config/kwinrulesrc` | `/etc/skel/.config/kwinrulesrc` |

Yours is read first. `$XDG_DATA_HOME` replaces `~/.local/share` when it is set.

### Naming rules

- **A menu entry is named after its box**: `app.scribus.desktop`, or `<box>.<name>.desktop` when the box has
  several programs. It is not the name the application's author chose, so a boxed copy and a native copy of
  one program never get mixed up. The entry says "in the box" in its comment, and typing `box` in KRunner
  finds it.
- **A command is named after the program it runs**, or after the name people use, such as `vscodium` for
  `codium`.
- **A command never replaces one of the host's.** If `/usr/bin` has the name, the box gets no shim and a
  warning says so. Start it from the menu, or [export](#kdos-box-export) it as `<command>@<box>`.
- **A notification finds its application** by the `X-Flatpak-RenamedFrom=` line, which holds the id the
  author chose.
- **An X11 window is matched by its class.** The entry's `StartupWMClass` names it. If a boxed X11 program
  shows a generic icon in the panel, its class is missing. Add it to the table `WMCLASS` in `launchers.c`.

Some entries are left out on purpose: settings pages, helpers, and programs that need whole disks, such as
GParted and Timeshift. The lists are at the top of `launchers.c`.

An entry keeps the program's translated names and up to 12 of its jump-list actions, each run in the box. An
action whose command cannot be read whole is left out.

### File types

A boxed application can bring file types KDOS does not know, such as Scribus's `.sla`. They are added for your
account, so that Dolphin names such a file and offers the application. They go when the box goes.

- Such a type is known by the file's name only, never by its contents.
- A type or a name pattern that KDOS has already is left out.
- The types of an AppImage are not added, nor those of an application imported from an archive.

### Exec lines

A desktop entry's `Exec=` line has quoting rules and field codes of its own, such as `%f` for the file to
open. `libkxdg` reads and writes these lines for every KDOS program: `kxdg_exec_split()` and
`kxdg_exec_quote()`. Use them, and never split such a line at the spaces. The generator keeps `%f`, `%F`,
`%u` and `%U` and drops the other codes.

No shell ever runs a name from a desktop entry or a command line on the host. A word that a shell could
take for something else is quoted when the entry is written.

### Browser engines

Programs built on Chromium or Electron need flags in a box that they do not need on the host. The build
finds out which programs these are, and the menu entry and shim add the flags:

| Engine | Flags |
|---|---|
| Chromium | `--password-store=gnome-libsecret` |
| Electron | `--ozone-platform-hint=auto --disable-gpu-compositing --password-store=gnome-libsecret` |

If such a program opens an empty window or none at all, try it with `--disable-gpu`. An `args` row in the
catalogue sets the flags for one program.

Do not add `--no-sandbox`. Chromium's own sandbox works in a box, and that flag turns it off.

## The open path

```sh
xdg-open report.pdf
xdg-open https://kdos.dev
kdos-appbox open --print report.pdf    # say what would happen
kdos-appbox open --choose report.pdf   # ask which program
```

Everything that opens a file or a link on KDOS comes here, unless it asks Plasma itself. Both read the same
settings, so both choose the same program.

**What the argument is.** A name that exists is a file, and its type comes from its name. Anything else that
starts like `https:` or `mailto:` is a link.

**Which program opens it.** The first of these that names an installed program wins:

1. your choice, in `~/.config/kde-mimeapps.list` or `~/.config/mimeapps.list`. System Settings' Default
   Applications and "Open With" write it;
2. programs you added for the type, in the same files;
3. KDOS's defaults: `/etc/xdg/mimeapps.list`, and `/usr/share/kdos/xdg/kde-mimeapps.list`;
4. any installed program that says it opens the type, boxed ones included.

If several can and none is a default, KDE's chooser asks you. If nothing can, `/usr/bin/xdg-open` is tried,
and then the command fails with "nothing on this machine opens <type>". At most four files are passed at
once.

`--print` shows the type, the candidates, whether there is a default, and the command:

```text
mime        application/pdf
candidates  okularApplication_pdf.desktop   …
default     yes
entry       /usr/share/applications/okularApplication_pdf.desktop
exec        okular   report.pdf
```

### Terminal entries

A program whose desktop entry says `Terminal=true` opens in a new Konsole window. On a text console or over
ssh it runs where you are.

Programs that use GLib look for `xdg-terminal-exec` instead. KDOS's own, `/usr/local/bin/xdg-terminal-exec`,
runs the same Konsole. It works only inside the desktop.

## Box profiles

A box's profile says what the box is made of and what it may use. Read it, and change it, with one command:

```sh
kdos-box profile app.scribus                        # every setting, and how it is enforced
kdos-box profile app.scribus network=none memory=2G
```

The [Boxes](kdos-settings.md#boxes) page in System Settings edits the same file,
`~/.config/kdos/boxes/<name>.conf`, which holds `key = value` lines. That path does not follow
`XDG_CONFIG_HOME`. A box with no file has the defaults.

| Key | Values | Default | Does |
|---|---|---|---|
| `title` | One line, up to 80 bytes | none | The name people see |
| `base` | `pack:<id>`, `image:<ref>` | none | What the box is made from |
| `image` | An image | none | Shown for a box with no `base`. Set `base` instead |
| `persistence` | `persistent`, `ephemeral`, `frozen` | `persistent` | `ephemeral` deletes the box when it stops. `frozen` keeps the box and not what it writes |
| `network` | `host`, `private`, `none` | `host` | `private` reaches the network through podman. `none` has no network |
| `ipc` | `shared`, `private` | `shared` | Shared memory and message queues |
| `devices` | `shared`, `private` | `shared` | `/dev` and `/sys` |
| `processes` | `shared`, `private` | `private`; `shared` for a development box | Whether it sees your other processes |
| `home` | `shared`, `private` | `shared` | `private` is a home of its own, in `~/.local/share/kdos/boxes/<name>/home`, with no sticks or other disks |
| `init` | `yes`, `no` | `no` | A development box only: run an init |
| `wayland` | `yes`, `no` | `yes` | `no`: it cannot open Wayland windows |
| `audio` | `yes`, `no` | `yes` | `no`: no sound server |
| `x11` | `yes`, `no` | `yes` | `no`: no X11 display. The box can then be [`confined`](#confinement) |
| `gpu` | `yes`, `no` | `yes` | Gives a box with private devices the graphics card |
| `render` | `auto`, `gpu`, `software` | `auto` | Who draws. See [render](#render) |
| `memory` | `512m`, `1.5g`, `4G`, `unlimited` | unlimited | At least 6 MiB |
| `cpus` | `2`, `1.5`, `all` | `all` | How many processors' time it may use |
| `pids` | A number | unlimited | The most processes |
| `accent` | An accent, or `none` | `none` | The colour of its title bars, and of its Konsole window |
| `autostop` | `90s`, `30m`, `2h`, seconds | `0`, never | See [Warmup and collection](#warmup-and-collection) |
| `grant` | Names, separated by commas | none | See [Memory and grants](#memory-and-grants) |
| `export`, `display` | | `manual`, `window` | Nothing. They are only recorded |

`yes`, `on`, `1` and `true` mean the same, and so do `no`, `off`, `0` and `false`. For `ipc`, `devices`,
`processes` and `home`, `yes` means private. `network` refuses the second set, because it could mean two
things.

A wrong key or value is refused, and nothing is written. In a file you edit by hand, a wrong line is ignored,
and `kdos-box profile <name>` names it.

**When a change applies.** The command says so each time:

| Keys | Apply |
|---|---|
| `title`, `accent` | At once |
| `wayland`, `audio`, `x11`, `render`, `grant` | To the next program you start |
| `autostop` | At the next check |
| All others | When the box is made again: `kdos-box stop <name>`, `kdos-box remove <name>`, then start it |

**Making a store box or a development box again deletes what it wrote outside your home directory**,
including packages you installed in it.

### How the profile reports itself

`kdos-box profile <name>` prints what enforces each setting. Two kinds of line need your attention.

**A line that starts with `!`** names a setting that does not do what it says for this box. The common ones:

- `wayland=no`, `audio=no` and `x11=no` do nothing for a development box, which shares the session's runtime
  directory.
- `gpu=no` and `audio=no` do not hold with `devices=shared`, because the box sees the devices themselves.
- `persistence=frozen` does nothing for a store box, and neither `frozen` nor `ephemeral` for a development
  box.
- `home=private` does not hide sticks and other disks from a development box.
- With `home=shared`, a program can write files that the next login runs, such as those in
  `~/.config/autostart`. Only `home=private` prevents that.
- On a live session, what the box writes is in memory.

**The `created` line** says whether the box was made with the settings the file has now. After
`created = differs`, a `!` line names the keys that wait for the box to be made again. `unrecorded` means a
box made outside `kdos-box`.

### render

`auto` draws with the graphics card if your account can open one that does 3D, and with the processor if
not. `gpu` is the same. `software` always uses the processor.

`software` sets `LIBGL_ALWAYS_SOFTWARE=1`. A program can ignore that, and Vulkan and video decoding do. To
keep a box off the card, use `devices=private gpu=no`.

### Memory and grants

`memory`, `cpus` and `pids` are enforced by the kernel in a login you own, such as the desktop. A box with one
of them does not start from a login of root's. See
[Known gaps](../06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns).
When the machine runs out of memory, [`kdos-oomd`](daemons.md#kdos-oomd) looks first at a box that is over its
`memory`.

`grant` gives a box something that KWin refuses to every other box:

| Name | Allows |
|---|---|
| `window-list` | Listing every window, and acting on it |
| `fake-input` | Typing and clicking in other windows |
| `screencast` | Recording the screen without asking |
| `data-control` | Reading and changing the clipboard at any time |
| `layer-shell` | Drawing panels and overlays |
| `output-management` | Changing the screens' modes and layout |
| `dpms` | Turning the screens off and on |
| `plasma-shell` | Placing its windows as the desktop shell does |
| `input-method` | Nothing at present. KWin offers it only to the input method it started |
| `secrets` | Using the password store |

`grant=` with nothing after it takes them all back. A program that is already open keeps what it had, and
`secrets` changes only after the box is stopped and started. The
risks of each are in
[Granting a box past the allowlist](../03-architecture/security-model.md#granting-a-box-past-the-allowlist).

## kdos-box

Use `kdos-box` for a box of your own, such as one for development, and to look after an application's box by
hand. The [Boxes application](kdos-settings.md#the-boxes-application) does most of this in a window. The steps
for common jobs are in [Boxes](../../kfs/16-wiki/boxes.md#usage).

### The kdos-box commands

```text
kdos-box list [--json]
kdos-box bases [--json]
kdos-box create <name> [base=pack:<id>|image:<ref>|box:<name>]
                [key=value ...] [--dry-run] [--wait] [--progress=json]
kdos-box clone <src> <dst> [key=value ...] [--dry-run] [--wait]
                [--progress=json]
kdos-box import <file.kpack> [as <name> [key=value ...] [--wait]
                [--progress=json]]
kdos-box enter <name> [command ...] | --window
kdos-box run [-l <launcher-id>] <name> <app> [args ...]
kdos-box install <name> <package> ...
kdos-box apps <name> [--json]
kdos-box export <name> <app>
kdos-box unexport <name> <app>
kdos-box start <name> [--wait [--progress=json]]
kdos-box stop <name> ...
kdos-box restart <name>
kdos-box profile <name> [--json] [key=value ...]
kdos-box snapshot <name> [tag]
kdos-box snapshots <name> [--json]
kdos-box snapshot-remove <name> <tag>
kdos-box rollback <name> <tag>
kdos-box freeze <name> [out.kpack]
kdos-box remove <name> [--force] [--purge [--data]]
kdos-box gc [--dry-run] [--session-end]
```

| Command | Does |
|---|---|
| `list` | Lists every box with its base, state, persistence, disk use and accent |
| `bases` | Lists what a new box can be made from |
| `create` | Makes a box |
| `clone` | Makes a second box like another one |
| `import` | Installs a pack, and with `as` makes a box from it |
| `enter` | Opens a shell in the box, or runs a command in it |
| `run` | Starts a program of the box, with its windows on the desktop |
| `install` | Installs packages in the box with its own package manager |
| `apps` | Starts the box and lists the applications in it |
| `export`, `unexport` | Puts an application of the box in the menu, or takes it out |
| `start`, `stop`, `restart` | Starts or stops the box |
| `profile` | Prints or changes the box's profile |
| `snapshot`, `snapshots`, `rollback`, `snapshot-remove` | Saves what a pack box wrote, lists the copies, goes back to one, or deletes one |
| `freeze` | Writes what a pack box changed to a pack |
| `remove` | Removes the box |
| `gc` | Stops idle boxes |

The name of a box, and a snapshot's tag, has 1 to 63 characters from `A-Z a-z 0-9 . _ -` and starts with a
letter or a digit. `kdos-box help` prints the usage. An unknown command exits 2, and most other errors
exit 1.

A box in the state `not created` has a profile and nothing else. `kdos-box create <name>` makes it again.

### Making a box

```sh
kdos-box bases
kdos-box create work base=image:quay.io/fedora/fedora-toolbox:44 --wait
kdos-box install work gcc gdb
kdos-box enter work
```

`bases` offers six distributions, with the size of each download: Debian 13, Ubuntu 26.04 LTS, Fedora 44,
Arch Linux, openSUSE Tumbleweed and Alpine 3.24. It also lists the packs, images and boxes you have. You may
name any other image of any registry. **KDOS does not sign or check these images**, and `KDOS_REQUIRE_SIG`
does not change that. To work without a network, use `base=pack:<id>`.

| Option | Does |
|---|---|
| `--dry-run` | Checks everything and makes nothing |
| `--wait` | Also starts the box for the first time, and returns when it is ready. That can take minutes |
| `--progress=json` | Prints one JSON object a line, for programs |

If the create fails, or you press `Ctrl+C`, nothing is left but the layers podman already downloaded. If only
the first start fails, the box stays. Run `kdos-box start <name> --wait` to try again.

On a live session, what a box on an image writes is in memory until you set up a `kdos persist` store. What a
box on a pack writes is [lost at logout](../06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box)
even then.

To put one program of another distribution in the menu, [`kdos-fetch-app`](kdos-command.md#kdos-fetch-app-and-kdos-fetch-static)
makes the box, installs the program and exports it in one step.

**`install`** uses the box's own `apt-get`, `dnf`, `pacman`, `zypper` or `apk`. Give it package names, not
files. In a box that belongs to an application, the packages are lost when the application is updated or
removed, and the command warns you.

### create with a box base

```sh
kdos-box create clean base=box:work    # the same software, with the default settings
kdos-box clone work copy               # the same software and settings
```

`create` with `base=box:<name>` makes an empty box from what the other box was made from.

`clone` copies the settings too, except `title`, so a copy of a closed box is as closed. Add `key=value` to
change some. A pack box's own writes are copied. What you installed in any other kind of box is not, and
the command says so. A private home is never copied and starts empty.

`clone` refuses a name under which a removed box left its profile or files. To delete what it left, run
`kdos-box remove <name> --purge --data`.

### enter and the terminal window

Typed in Konsole with no command, `kdos-box enter <name>` opens a new window in the box's colour. Give it a
command, or set `KDOS_BOX_NOTERM=1`, and it runs in the terminal you are in. `--window` always opens one.

The first time, a development box installs packages before it is ready. `enter` waits up to 120 seconds for
that. Set `KDOS_BOX_SETUP_WAIT` to another number of seconds, up to 3600. If the time runs out, look at
`podman logs <name>`.

### kdos-box export

```sh
kdos-box apps work                            # what can be exported
kdos-box export work org.gnome.TextEditor
gnome-text-editor@work notes.txt              # from a prompt
kdos-box unexport work org.gnome.TextEditor
```

This writes a menu entry, `~/.local/share/applications/<box>.<command>.desktop`, and a command,
`~/.local/bin/<command>@<box>`. You can also name a command. If a menu entry of the box runs it, that entry
is exported; if none does, it opens in a terminal. An application whose file name has a line break or another control character is refused.

The program is also in Open With for the types it names. An export never changes a default, but for a type
that has none, Plasma takes the first application by file name, and that can be the exported one.

The next `kdos-appbox install`, `uninstall` or `import` removes the command and keeps the menu entry. Export
it again if you use the command.

### start and restart

`start` brings the box up and runs nothing in it. A failure prints podman's reason. For a pack box,
"kdos-packd is not running" means that the pack daemon has to be started first.

### How stop ends a box

`kdos-box stop` asks every program in the box to close, waits up to 10 seconds, and then ends what is left.
It exits 1, and names the box, if one is still running.

**Do not use `podman stop`.** It can leave programs of the box running, and the box then stays in the state
`stopping`.

### What remove keeps and deletes

```sh
kdos-box remove work                          # the box; its settings stay
kdos-box remove work --purge                  # its settings and its image too
kdos-box remove work --purge --data           # and everything it wrote
```

| | `remove` | `--purge` | `--purge --data` |
|---|---|---|---|
| The box, its exported menu entries and commands | Deleted | Deleted | Deleted |
| What a store or development box wrote | Deleted | Deleted | Deleted |
| The profile | Kept | Deleted | Deleted |
| Its image, if no other box uses it | Kept | Deleted | Deleted |
| `~/.local/share/kdos/boxes/<name>`: a pack box's writes, its snapshots, a private home | Kept | Kept | Deleted |
| Files in your home directory | Kept | Kept | Kept |

A running box is refused. Stop it first, or add `--force`, which stops it for you. `--data` needs `--purge`.
You can run `--purge --data` later, to delete what an earlier remove kept.

If `--purge --data` exits 1, it kept the directory it names. For a pack box that also happens when
`kdos-packd` is not running: start it and run the command again.

### Snapshots and rollback

```sh
kdos-box snapshot app.scribus before-plugin
kdos-box snapshots app.scribus
kdos-box stop app.scribus
kdos-box rollback app.scribus before-plugin
kdos-box snapshot-remove app.scribus before-plugin
```

A snapshot is a full copy of what the box wrote, so it takes as much room. With no tag it is named after the
time. Files in your home directory are not in it.

**Only pack boxes have snapshots.** A store box or development box keeps its writes inside podman, and
`snapshot` and `freeze` refuse it. A rollback is refused while the box is running. It replaces what the box
holds now, so take a snapshot first if you want to come back.

### freeze and import

```sh
kdos-box freeze app.scribus ~/scribus-work.kpack
kdos-pack sign ~/scribus-work.kpack <key>          # if you have one
kdos-box import ~/scribus-work.kpack as scribus2
```

`freeze` writes what a pack box changed to one pack, which needs the packs the box was made from.
`import` gives the pack to [`kdos-packd`](daemons.md#kdos-packd), which checks it. That needs an account in
`wheel`.

## Warmup and collection

**Warmup** starts the boxes of your favourite applications at login, so that the first launch is quick. List
them in `~/.config/kdos/favorites`, one to a line, by the name of the menu entry without `.desktop` or by the
name of the box. Anything after the first word is a note, except `code=XX`: those two letters, typed alone in
KRunner, open the application. At most eight boxes are started. The file begins with the applications that
KDOS pins.

**Collection** stops boxes you are not using. It does nothing until you set `autostop`:

```sh
kdos-box profile app.scribus autostop=30m
kdos-box gc --dry-run      # what would stop now
kdos-box gc                # stop them now
```

Every ten minutes, a box that has been up for longer than that, and has no window open, is stopped. The time
counts from when the box started, not from when you last used it. If KDOS cannot ask KWin about windows, it
stops nothing.

Without `autostop`, a box runs until your last logout, where all your boxes stop
([Ending a session](../03-architecture/session.md#ending-a-session)).

## Storage drivers

podman keeps store boxes and development boxes in `~/.local/share/containers`. It can stack their files in
two ways:

| Where | Driver |
|---|---|
| A live session, or a home directory on another file system | `fuse-overlayfs`, set in `/etc/containers/storage.conf` |
| An installed system with your home on ext2, ext3, ext4, btrfs, xfs or f2fs | The kernel's own overlay, which is faster |

`kdos-appbox` chooses the second the first time it runs, by writing `~/.config/containers/storage.conf`. It
does so only if that file does not exist and you have no container yet.

**Do not change the driver while you have containers.** The two do not read each other's files. Remove every
container first.

## Files and variables

| Path | What |
|---|---|
| `/usr/share/kdos/appstore/catalogue` | The catalogue |
| `/usr/share/kdos/appstore/bases` | The distributions `kdos-box bases` offers: id, title, bytes and image, with tabs between |
| `/usr/share/kdos/alien-apps`, `~/.local/share/kdos/alien-apps` | Which command runs in which box, for the system and for you |
| `~/.config/kdos/boxes/<name>.conf` | A box's profile |
| `~/.local/share/kdos/boxes/<name>/` | What a pack box wrote (`upper`), its snapshots, a private home (`home`), and the box's own `~/.local/bin` (`bin`) |
| `~/.config/kdos/favorites` | What warmup starts |
| `~/.config/kdos/a11y` | If it exists, boxes reach the accessibility bus |
| `~/.config/containers/storage.conf` | The storage driver |
| `~/.cache/kdos-appbox/build-<id>.log` | The output of the last build |
| `~/.local/state/kdos/session-boxes` | What the last logout saved |
| `$XDG_RUNTIME_DIR/kdos/box/<name>/` | The box's private runtime directory |
| `$XDG_RUNTIME_DIR/kdos/boxes/<name>.state` | How closed the last launch was |
| `$XDG_RUNTIME_DIR/kdos-appbox.trace` | The time of each step of each launch |

| Variable | Does |
|---|---|
| `KDOS_CATALOGUE`, `KDOS_BASES` | Read another catalogue, or another list of distributions |
| `KDOS_PACK_KEY` | The key that `export` signs with |
| `KDOS_PACKD_SOCKET`, `KDOS_PACK_STORE` | Another pack daemon's socket, or another pack store |
| `KDOS_A11Y` | `1` or `0`: with or without the accessibility bus, for one launch |
| `KDOS_BOX_NOTERM` | Set to anything: `enter` uses the terminal you are in |
| `KDOS_BOX_SETUP_WAIT` | Seconds to wait for a box's first start, 1 to 3600. The default is 120 for `enter` and 600 for `--wait` and `install` |
| `KDOS_BOXSOCK`, `KDOS_LOCALTIME`, `KDOS_RUN_MEDIA`, `KDOS_HOST_MIME` | For tests: another `kdos-boxsock`, time zone link, `/run/media`, or file type tables |

## For programs

`list`, `bases`, `apps`, `snapshots` and `profile` take `--json`. They print one JSON document on standard
output, and sentences for people on standard error. Show those sentences, and do not parse them.

`create`, `clone`, `import … as` and `start --wait` take `--progress=json` and print one object a line:

| Line | Means |
|---|---|
| `{"stage":"pull"}` | The download began. With `"layer":N`, its Nth layer. No total is known |
| `{"stage":"create"}`, `{"stage":"copy"}` | The box is being made, or a clone's files copied |
| `{"stage":"created",…}` | It is made. The last line without `--wait` |
| `{"stage":"setup",…}` | The first start, with a `step` when there is one |
| `{"stage":"ready",…}` | The last line with `--wait` |
| `{"stage":"checked",…}` | The only line of `--dry-run`: `pull` says whether it would download, `bytes` how much, and 0 is unknown |
| `{"error":"<code>","text":"…","kept":true}` | The last line of a failure. `kept` says whether a box of that name is there now |

The codes are `name`, `value`, `base`, `exists`, `not-found`, `store-image`, `no-space`, `offline`, `packd`,
`live-session`, `setup-timeout`, `setup-failed`, `cancelled` and `failed`. Ignore a stage or a field you do
not know.

| Exit | Means |
|---|---|
| 0 | Done |
| 2 | Wrong usage. No JSON is printed |
| 69 | `install`: the box has no package manager it knows |
| 70 | The box was made, and its first start did not finish |
| 128 + signal | Cancelled |
| Other | It failed |

To cancel, send `SIGTERM` and wait for the program to exit. It removes what it made and puts an earlier
profile back.

## See also

- [Applications](../02-user-guide/applications.md) — using all of this day to day
- [Boxes](../../kfs/16-wiki/boxes.md) — step by step, and troubleshooting
- [Packs and boxes](../03-architecture/packs-and-boxes.md) — the pack format, the store lane and composition
- [The security model](../03-architecture/security-model.md#sandboxed-clients) — what a box protects and what it does not
- [The root daemons](daemons.md) — `kdos-packd`, `kdos-oomd` and `kdos-boxsock`
- [The kdos command](kdos-command.md#kdos-app) — `kdos app`

<!-- book-nav -->
---

*Part IV — Programs, chapter 25.* Previous: [24. Discover](discover.md) · [Contents](../README.md) · Next: [26. The daemons](daemons.md)
