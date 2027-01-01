# The kdos command

`kdos` is the command you type in a terminal to look after a KDOS machine. With it you can:

- find out what the machine is and what is wrong with it;
- set the accent and Phosphor mode, and lay out the panels;
- manage applications and backups;
- keep a live session across reboots;
- update the system;
- give scripts a handle on the desktop.

The same binary (the program file) also answers to eleven other names. Among them are the service
supervisor `ksvc`, the boot-slot tool `kdos-bootctl` and the screenshot tool `kdos-shot`. This
chapter is the reference for all of them.

The chapter is for anyone working at a KDOS prompt, whether you are diagnosing a fault, changing
the look of the desktop or scripting it. If you are new to KDOS, run `kdos help`, then
`kdos status` and `kdos doctor`. Those three say what the machine is, what is running and what is
wrong. Everything else here is something you reach for with a specific job in mind.

Terms such as *box*, *pack*, *accent*, *desk* and *binhost* are defined in the
[glossary](../06-reference/glossary.md). The user-facing tour of the same commands, arranged by
task, is [Administration](../02-user-guide/administration.md).

## Synopsis

Every use of `kdos` has the same shape: the word `kdos`, then a subcommand that names the job,
then whatever that subcommand takes.

```sh
kdos <subcommand> [arguments...]
kdos help [--pager | --keys]
kdos version
```

Asking for help works the same way everywhere:

- `kdos` with no subcommand is `kdos help`.
- `-h` and `--help` are accepted as spellings of `help`, and `--version` and `-V` of `version`.
- `kdos <subcommand> -h` and `kdos <subcommand> --help` print that subcommand's usage on standard
  output (the channel a program prints its ordinary output on) and exit 0, for every subcommand.
  Asking for help is not a usage error, so a script can test a subcommand's presence by its
  status.
- Only the first argument after the subcommand is looked at, so `--help` further along the line
  is an ordinary argument.
- An unknown subcommand, with or without `--help`, prints
  `kdos: unknown command '<name>' — try: kdos help` on standard error (the separate channel a
  program prints its errors on) and exits 1.

Colour is used only when standard output is a terminal, so output piped into another program is
plain text.

When a command finishes it leaves a number behind, its exit status, which a script can read.
Most subcommands follow one exit-status convention, so a script can test the answer without
parsing text:

| Exit | Means |
|---|---|
| 0 | Nothing to report: clean, up to date, done |
| 1 | Something was found (a warning, a stale process, a vulnerable package), or the action failed |
| 2 | The command was used wrongly, or could not run at all; never for `-h` or `--help`, which exit 0 |
| 127 | The program this subcommand hands over to is not installed |

Where a subcommand differs, its section says so.

The other KDOS command lines keep the same split between 0, 1 and 2, with no exception for an
unknown command: to them it is a usage error like any other. They are `kpkg`, `ksvc` and
`service`, `kdos-pack`, `kdos-appbox` and `kdos-box`, and `kdos-boxsock`:

- For `help`, `--help` and `-h` they print their usage on standard output and exit 0.
- For a usage error they print on standard error and exit 2. A usage error is no command, an
  unknown command or option, or a missing operand.
- An unknown command is one line naming it and the way to the usage, `kpkg: unknown command 'x' —
  try: kpkg help`, rather than the whole usage, which would bury it.
- Every error goes to standard error, so a script reading a program's output reads only its
  answer.

Four commands differ. `kpkg`'s `install`, `remove`, `fetch` and `binhost` keep exit 1 for a
missing operand: an installed machine's `kdos update` runs those four, and the statuses it reads
stay as that release knows them. `testing/clicheck.py` holds every one of these programs to the
convention ([Testing](../05-developer/testing.md#clicheckpy)).

Every subcommand that changes the desktop does it through the program that owns the setting:

- Plasma's own command-line tools and `kwriteconfig6` for configuration;
- KWin, plasmashell, KRunner and kglobalaccel over the session bus, the message channel the
  programs of one login use to talk to each other;
- `kdos-settingsd`, `kdos-sysupdated` and `kdos-powerd` for what is root's.

A command that wrote the settings files itself would be a second way in with its own rules, and
the settings page that shows the value would show something else.

## Finding a subcommand

This table lists every subcommand in alphabetical order, with the job it does. Each name links to
its section.

| Subcommand | Answers |
|---|---|
| [`app`](#kdos-app) | Install, launch, remove, export and import containerised applications |
| [`appid`](#kdos-appid) | Does every open window have the launcher it claims? |
| [`backup`](#kdos-backup) | One restic snapshot, as `~/.config/kdos/backup.conf` says |
| [`checklist`](#kdos-checklist) | The first-run checklist, which ticks itself |
| [`clone`](#kdos-clone) | Copy this boot medium onto another, verified by read-back |
| [`cve`](#kdos-cve) | Offline vulnerability tracking against a vendored database |
| [`desk`](#kdos-desk) | Lay the panels out as one of the three desks, or put them back |
| [`doctor`](#kdos-doctor) | Check the machine for the faults KDOS is known to have |
| [`explain`](#kdos-why-and-kdos-explain) | Browse the recorded reasons behind the system's design |
| [`firmware`](#kdos-firmware) | Install the vendor firmware this machine's hardware asks for |
| [`hardware`](#kdos-hardware) | Each device of this machine, its driver, and whether it works |
| [`help`](#kdos-help) | The command list and the global shortcuts |
| [`hey`](#kdos-hey) | Ask KWin about windows, screens and boxes |
| [`hostname`](#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print or set the machine's name |
| [`image`](#kdos-image) | Make, verify and write signed slot images |
| [`in-vm`](#kdos-timezone-hostname-locale-keymap-and-in-vm) | Is this a virtual machine? |
| [`keymap`](#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print or set the console keymap |
| [`locale`](#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print or set the locale |
| [`march`](#kdos-march) | Measure whether a processor tuning flag is worth keeping |
| [`menu`](#kdos-menu) | Open KRunner on a named route |
| [`notify`](#kdos-notify) | Raise a notification |
| [`oracle`](#kdos-oracle) | One recorded lesson, picked for today |
| [`panel`](#kdos-panel) | Hide the panel and bring it back |
| [`persist`](#kdos-persist) | Keep a live session's writes across a reboot |
| [`phosphor`](#kdos-phosphor) | Phosphor mode: the CRT pass, its motion and its accent |
| [`places`](#kdos-places) | Dolphin's Places, and the way to add to them |
| [`privacy`](#kdos-privacy) | Who has the microphone, the camera and the screen |
| [`rebuild`](#kdos-rebuild) | Rebuild KDOS from the sources on this machine, offline |
| [`remind`](#kdos-remind) | Schedule a notification for later |
| [`report`](#kdos-report) | One redacted file to attach to a bug report |
| [`restarts`](#kdos-restarts) | Which running processes still use code an upgrade replaced |
| [`sandbox`](#kdos-sandbox) | Run a native program under a Landlock profile |
| [`search`](#kdos-search) | Find a port, a group or a boxed application by word, offline |
| [`season`](#kdos-season) | The holiday look: winter wallpaper, sounds and snow, on and off |
| [`settings`](#kdos-settings) | System Settings, at a page |
| [`share`](#kdos-share) | Send a file to another machine over one code word |
| [`speech`](#kdos-speech) | Transcribe, read aloud, and manage the models |
| [`status`](#kdos-status) | What this machine is and what it is running |
| [`theme`](#kdos-theme) | Set and audit the accent |
| [`thumb`](#kdos-thumb) | A file's thumbnail in the shared cache |
| [`tiling`](#kdos-tiling) | Auto-tiling on or off |
| [`timezone`](#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print or set the time zone |
| [`toggle`](#kdos-toggle) | Stay-awake, night light, do-not-disturb and reduced motion |
| [`trash`](#kdos-trash) | The desktop's trash, from a prompt |
| [`update`](#kdos-update) | Check for and apply system updates across the A/B slots |
| [`verify`](#kdos-verify) | Check a file against its checksum files and its KDOS signature |
| [`version`](#kdos-version) | Release and build, kernel, C library, userland, session and accent; also `--version` and `-V` |
| [`webapp`](#kdos-webapp) | Web sites as applications: list, add, remove |
| [`why`](#kdos-why-and-kdos-explain) | What provides a path or a port, and why it is that way |

The other names on the binary (the service supervisor, the boot-slot tool, the screenshot tool
and the rest) are covered in [The other names on this binary](#the-other-names-on-this-binary).

### Tab completion

Tab completion saves typing and shows what a command accepts. Press `Tab` after `kdos` in bash
or zsh and it offers the 48 subcommands in the table above. The completion files are
`/usr/share/bash-completion/completions/kdos` and `/usr/share/zsh/site-functions/_kdos`. After
the first word they complete what each subcommand takes:

- the accents after `theme`, the presets after `phosphor preset`, the desks after `desk`, the
  four switches after `toggle`, the window actions after `hey run`, the checklist items after
  `checklist dismiss`, the page words after `settings`, and the zone names under
  `/usr/share/zoneinfo` after `timezone`;
- `check`, `fetch`, `apply`, `install`, `remove`, `removable`, `prune`, `groups`, `notes` and
  `theme` after `update`, then the options of the verb given:
  - `--json`, `--fetch` and `--out` (then a file) after `check`;
  - `--from` (then a directory) and `--binhost-only` after `fetch`;
  - the lane, half, `--mount`, `--dry-run`, `--root`, `--in-place` and `--progress` options after
    `apply`;
  - `--prebuilt`, `--source`, `--build-deps=` (then `prebuilt` or `source`), `--root`,
    `--dry-run`, `--pending`, `--dev` and `--deps` after `install`, or a port of `/ports` or a
    group of `/ports/groups`;
  - `--dry-run` or an installed package after `remove`;
  - `--dry-run` after `prune`;
  - `--json` after `removable`, `groups` and `notes`;
- `--json` and `--all` after `hardware`;
- `--out` and `--root`, each then a path, after `report`;
- `--ports`, `--groups` and `--apps` after `search`;
- `list`, `search`, `info`, `groups`, `install`, `launch`, `remove`, `update`, `export`, `import`
  and `tui` after `app`, with `--all` after `app list`, `--dry-run` and `--pending` after `app
  install`, `--all` and `--dry-run` after `app update`,
  `add`, `rm` and `ls` after `app tui`, and file names after `app export` and `app import`;
- `make`, `verify`, `unpack` and `carry` after `image`, then directories;
- after `why`, the installed packages (the files of `/var/lib/kpkg/db`), or absolute paths once
  the word starts with `/`. Relative file names are never offered, because `kdos why` looks up any
  word that does not start with `/` as a port.

The same file completes [`kdos-shot`](#kdos-shot)'s five modes and gives `kdos-share` file names
plus its `--clipboard` flag. Those two have a catch. bash-completion loads a completion file on
demand, by the name of the command being completed, and there is no file named `kdos-shot` or
`kdos-share`. So those two complete only after `kdos` has been completed once in the same shell.

The other KDOS commands have a file each beside it. Every one completes the verbs and options of
the program's own usage text, and then the names a verb takes:

| File | Completes |
|---|---|
| `ksvc` | `ksvc` and `service`: the verbs (`list`, `status`, `start`, `stop`, `restart`, `enable`, `disable`, `help`) and `--user`, plus `supervise`, `stop-supervised` and `check` under the name `ksvc`; then the service names, `/etc/init.d/NN_<name>.sh` without the number and the `.sh` (`/etc/kdos/user-services` after `--user`); after `supervise`, its options, a name, then a command |
| `kpkg` | The commands and the options before them; installed packages after `remove`, `info`, `check`, `facets` and `needs`; ports (the `kpkgbuild` directories under `/ports`, where the trees are, and the installed packages) after `install`, `fetch`, `meta`, `verify` and `binhost`; directories after `--root`, `index`, `verify-index` and `store gc`; files after `sign`, `verify-pkg`, `delta` and `apply-delta` |
| `kdos-box` | The verbs; box names (the profiles under `~/.config/kdos/boxes` and the containers `podman ps --all` lists, which is where `kdos-box list` reads them) after the verbs that take one; the profile keys as `key=` after `create <name>` and `profile <name>`; `--window`, `--force` and `--purge`, `--dry-run` and `--session-end` where those verbs take them |
| `kdos-appbox` | The commands and `--box`, `--launcher`, `--verbose`; the commands `kdos-appbox apps` lists after `run`; store ids and groups from `kdos-appbox catalogue` after `install`, `export` and `import`, the installed ones after `uninstall`; files after `open` and `throwaway`; box names after `--box` |
| `kdos-bootctl` | The commands; `a` and `b` after `select`, `set-slot`, `try`, `unfill` and `deploy <root>`; `short`, `pretty` and `off` after `list --json=`; the accents after `palette` and `theme`; `phosphor`, `snow` and `modern` after `splash` |
| `kinstall` | Its options; `probe`, `plan`, `apps`, `resolve` and `look` after `--dump`, the accents after `--theme`, files after `--config` and `--save` |

`service` needs one extra step. bash-completion ships its own `service` completion, written for
SysV init: it expects the name before the verb and skips every `*.sh` script, so it would offer
nothing useful on KDOS. The startup file `/usr/share/bash-completion/startup/ksvc.bash`, which
bash-completion runs after loading its own completions, therefore sources the `ksvc` file, and
`service` gets KDOS's verbs and names. The other files load on demand by name.

zsh has completion files for `kdos` (with `kdos-shot` and `kdos-share`), `kpkg`, and `ksvc` with
`service`. They are in `/usr/share/zsh/site-functions`, a directory on zsh's default `fpath`
(the list of directories zsh searches for such files). They offer the same words as the bash
files, and the subcommands with a line saying what each does. zsh's completion system is off
until a startup file turns it on, and the `zsh` port's `/etc/zsh/zshrc` does not, so add these two
lines to `~/.zshrc`:

```sh
autoload -Uz compinit
compinit
```

zsh is a port and not on the base image: `sudo kdos update install zsh` installs it.

fish, the other shell that is a port, has no completion file for any of these commands.
`fish_update_completions` writes completions for it from the manual pages.

A check keeps the completions honest. `testing/clicheck.py` compares:

- the verbs of `kdos`, `kdos update`, `kdos app`, `kpkg`, `ksvc`, `kdos-appbox`, `kdos-box` and
  `kdos-bootctl` with what their bash and zsh files offer;
- the subcommands of `kdos` with the table above;
- each `kdos update` verb's options and `kinstall`'s with the options their source parses.

So a verb or an option added to a program and not to its completion fails the check
([Testing](../05-developer/testing.md#clicheckpy)).

### Keyboard shortcuts

Some of these commands can be run from the keyboard without opening a terminal. Keys reach them
through kglobalaccel, KDE's global-shortcut service, like every other shortcut on the desktop.
KDOS adds two of its own:

| Key | Runs | Declared in |
|---|---|---|
| `Meta+Shift+T` | `kdos tiling toggle` | `/usr/share/kglobalaccel/org.kdos.tiling.desktop` |
| `Meta+Ctrl+Shift+N` | `kdos toggle night-light` | `/usr/share/kglobalaccel/org.kdos.nightlight.desktop` |

The screenshot keys belong to Spectacle, and the media keys to Plasma's media controls, which
reach mpd through [`kdos-mpctl mpris`](#kdos-mpctl). Every chord, and how to change it, is in
[KWin](kwin.md#shortcuts).

---

## Orientation

### kdos help

```sh
kdos help            # print the sheet
kdos help --pager    # the same, through $PAGER (default less)
kdos help --keys     # the global shortcuts alone
```

`kdos help` prints a sheet of the everyday commands and the global shortcuts. The sheet has three
blocks:

- **WHERE THINGS LIVE** names the three places software lives:
  - `kdos update install` for the host system (a prebuilt package from the binhost, or built
    here);
  - `kdos app` for applications (a box over a pack, offline, or built on this machine over a
    network);
  - `kdos-box` for environments.

  Most questions of the form "how do I install X" start with which of the three X belongs to.
- **COMMANDS** lists the everyday verbs, each as it is typed. It includes those that belong to
  other programs: `kdos-power`, `kdos-energy`, `kdos-doc`, and `sudo kinstall`. That last one is
  listed on the live medium only, whose root is an overlay (a writable layer over a read-only
  image); an installed machine has no live image to install. Every line fits 80 columns.
- **KEYS** lists the global shortcuts as the keyboard has them on this login. They are read from
  the same files kglobalaccel reads:
  - `kglobalshortcutsrc` along the configuration cascade (the ordered list of directories KDE
    reads a configuration file from, yours first), where every program that ever registered a
    shortcut left its actions with the chord in force;
  - the desktop entries under `kglobalaccel/` along `$XDG_DATA_DIRS`, which declare a program's
    launch key before it has ever run.

  A shortcut you rebound in System Settings is in your own file and wins.

  How the block reads:

  - The keys are grouped by the key card's own table, `/usr/share/kdos/keycard-groups.conf`, so
    `Meta+F1` and this sheet put each key under the same heading. A key the table places in no
    group is listed under `other`; unless it is a launch key, its component follows in
    parentheses, `(kwin)`, to say whose shortcut it is.
  - An action with several keys prints them joined by ` / `. A list wider than the 28-column key
    field takes a line of its own, with the description on the next line.
  - A description that would run past column 80 wraps at a space, and its next line starts under
    the description column, so a long description fits an 80-column console.
  - A program's launch key reads `Start <Name>` (`Print`, `Start Spectacle`). For a launch key you
    bound in System Settings to a program with no `kglobalaccel/` entry, the name comes from the
    program's entry under `applications/`, or else its desktop id without `.desktop`. KDOS's own
    entries read as the action they take (`Toggle Auto-Tiling`).
  - A `$`-named subgroup such as `[kwin][$InverseAction]`, which pairs an action with its opposite
    and holds no keys, is skipped.
  - On a machine where no Plasma session has run yet, the block says that kglobalaccel writes the
    shortcuts at the first login.

`--keys` prints the KEYS block alone. Nothing in it needs a session: the sheet is most useful where
none is running, at a console or over ssh.

`--pager` shows the sheet through a pager, a program that lets you scroll through long text. It
renders the sheet into memory and feeds it to `$PAGER` on standard input. It adds `-R` only when
the pager is `less`, because another pager may not accept the flag. If the pager is not installed
or fails, the sheet is printed to standard output instead. The **KDOS Help** menu entry runs
`kdos help --pager` in a terminal.

### Manual pages and the book

You can read the documentation on the machine itself, without a network. This book is on every
image, as HTML under `/usr/share/doc/kdos`. The Help Center lists it first where KHelpCenter is
installed (it comes with the `kde-system` group, not with the base image). `kdos-doc` opens it at
a page:

```sh
kdos-doc                                    # the title page
kdos-doc 04-programs/kdos-command           # a chapter
kdos-doc 04-programs/kdos-command#kdos-theme
```

A page is named as the book's own links name it, with or without `.md` or `.html`. Where it opens
depends on where you are:

| Where | Opens in |
|---|---|
| A graphical session (`WAYLAND_DISPLAY` or `DISPLAY` set) | KHelpCenter where it is installed; otherwise, as on the base image, the desktop's browser through `xdg-open` |
| No graphical session, with standard input and output both a terminal (a text console, ssh) | `lynx`, or `w3m` where `lynx` is absent, at the anchor's heading |
| Anything else, or no viewer installed | Nothing: the page's file path is printed, so `kdos-doc page \| cat` at a console, and a script, get the path |

The name may hold only letters, digits and `._-/`, in the page and the anchor alike, and no `..`,
so it can only name a page under the book's directory. Its exit status is:

- 1 when the page is not in the book;
- 2 on bad usage;
- 0 when it printed the path;
- otherwise the viewer's status.

The same text is available as manual pages, which the `man` command shows in a terminal:

- `man kdos` is this chapter, as `kdos(1)`.
- `man 7 kdos` says where the book is and lists its chapters.
- Every `kdos-*` command has a manual page, `man kdos-appbox` for example.
- So do the commands of ours without the prefix: `kpkg` and its four other names, `ksvc` and
  `service` (section 8), `kinstall` and `xdg-terminal-exec`.
- `apropos kdos` lists the `kdos-*` pages.

The manual pages are generated from this book, so a page and the book cannot disagree:

- A page's description is the section of the book that documents the command.
- Its one-line summary, the line `whatis` and `apropos` print, is the command's description in the
  [command index](../06-reference/command-index.md). It is written as plain ASCII, with `--json`
  and `$XDG_RUNTIME_DIR` kept as typed. It is cut at a clause boundary within the 150 bytes of
  roff (the markup manual pages are written in) that `makewhatis` stores, so `apropos` prints it
  whole
  ([A page's one-line description](../../kfs/15-image/080-whatis.md#a-pages-one-line-description)).
- A link to another page of the book reads as its text followed by the command that opens that
  page: `Installation (kdos-doc 02-user-guide/installation)`.

The `kdos-doc` port writes all of it from `docs/kdos` at build time; see
[Developing](../05-developer/developing.md#rebuilding-one-thing).

The second book, *KDOS from Scratch*, builds KDOS phase by phase and package by package. It is
not on the image: `sudo kdos update install kdos-kfs` installs it. It arrives as
`/usr/share/doc/kfs/index.html`, and the whole of it as `/usr/share/doc/kfs/kfs.pdf`, and the Help
Center then lists it second. The `kdos-kfs` port writes both from `docs/kfs` and the recipes.

### kdos status

`kdos status` is a quick summary of the machine. Run it when you want to know what you are
sitting at.

```sh
kdos status
kdos status --bar      # one line: running boxes, exported applications
```

It prints what this machine is and what it is running:

| Line | From |
|---|---|
| `KDOS  Linux <release>` | The running kernel |
| `Accent` | The accent in force |
| `Packages` | Entries in `/var/lib/kpkg/db` |
| `Exported apps` | `.desktop` files in `~/.local/share/applications` |
| `Alien apps` | Non-comment lines in `/usr/share/kdos/alien-apps`, the table baked at build time |
| `Session` | elogind's answer for this process: `Plasma <version> (Wayland)` for a Plasma session, with a note when it is not the active one on its seat; the session type (`tty` on tty2); or `none (no elogind session)` for an ssh login or a shell outside any login |
| BOXES | `podman ps -a`: every container, its status and image |
| EXPORTED APPS | The exported entries by name |

The alien application count reads the baked table rather than asking the container engine, so it
answers on a machine where no box has ever been created.

`--bar` prints `N box · M app`: the number of running containers and of exported entries.

### kdos version

`kdos version` says which release of KDOS this is, with its kernel, C library, userland, session
and accent.

```sh
kdos version
kdos --version
kdos -V
```

```
KDOS — Kool Desktop Operating System
  release  0.3
  kernel   7.3.9
  libc     musl
  userland GNU
  session  Plasma 6.8.4 (Wayland)
  accent   bone
```

The figures above are an example of the shape.

The release is `VERSION` in `/etc/kdos-release`. This is the form the boot menu, the splash, the
installer, the greeter and What's New give: `0.3` on a release build and `0.3+<BUILD_ID>` on
any other. So a `-dirty` development image and the release it is not print different lines.

A root with no record gives `/etc/os-release`'s `VERSION_ID`, with `+<BUILD_ID>` when the image
was stamped with its commit. The line is left out when neither names a release.
`KDOS_UPDATE_SYSROOT` stands in for the root, as it does for `kdos update notes`. The session line
is the same answer `kdos status` gives.

### kdos doctor

`kdos doctor` looks for what is wrong with the machine and, where there is a fix, names it.

```sh
kdos doctor [--json]
kdos doctor --cve [...]      # hands the rest of the line to kdos cve
```

It checks the faults that are known to occur on KDOS rather than running a generic health sweep.
Each check reports one of three levels:

- `ok`: checked and fine;
- `warn`: checked and wrong, with the fix where there is one ("start with: service start
  powerd");
- `skip`: could not be checked here, with the reason. Much of the hardware section cannot be
  answered in a virtual machine (no SOF audio device, no wireless, no NVIDIA GPU, no boot
  medium). A green line for something never tested would be as misleading as a warning that
  made every virtual machine look broken.

The checks are grouped into sections:

| Section | Checks |
|---|---|
| Kernel | The Landlock ABI level (and whether Landlock is compiled out or merely disabled), and whether the initramfs carries microcode for this processor's vendor |
| Hardware | The wireless regulatory database, its signature and the regulatory domain; SOF audio firmware and topologies; NVIDIA GSP firmware when `nouveau` is bound, naming `sudo kdos firmware sync` when it is absent; whether the calling user can open each attached serial, camera and instrument device (`/dev/ttyUSB*`, `/dev/ttyACM*`, `/dev/video*`, `/dev/usbtmc*`), naming the owning group of any it cannot; and, on a live session, whether the boot medium is reachable at `/mnt/iso` |
| Boxes | Whether erofs is available to the kernel, whether `kdos-packd` answers and by which mount route, whether the user is uid 1000 (packs are built for it), whether the home directory's filesystem can hold a container's writable layer, whether every mounted pack still has a file behind it; then the box plumbing (`kdos-boxsock`, `kdos-boxinit`, `xdg-dbus-proxy`) and each box's confinement as its last launch recorded it |
| Boot | Whether `rcS` finished, whether this boot is confirmed or still a trial nobody blessed, and whether `kdos-dm` has given tty1 to a console password prompt: after three SDDM exits within a minute, when the warning in text mode is followed by the last ten lines of `/var/log/sddm.log`, or because it could not run SDDM at all |
| Session | Whether the Wayland socket exists (not only whether `WAYLAND_DISPLAY` is set), `XDG_RUNTIME_DIR`, turnstile and the supervised session bus, whether `DBUS_SESSION_BUS_ADDRESS` names its socket `$XDG_RUNTIME_DIR/bus` (only the `unix:path=` value is compared, so the `,guid=…` dbus-daemon appends for the services it activates, KRunner among them, is the same bus), elogind and whether this session is the active one on its seat, and whether `kwin_wayland`, `plasmashell` and the polkit agent are running and the KDE portal, the session manager (`ksmserver`) and the secret service own their bus names; a wallet switched off (`kwalletrc` `[Wallet] Enabled=false`, as the live medium ships it) makes the secret-service line a skip |
| Services | `kdos-powerd`'s socket and `io.kdos.Power1`, `kdos-settingsd`, udisks2, `tlp-pd` when it is installed, `kdos-sysupdated` and the last update check's problem, `kdos-energyd` (a `skip` on a machine with no RAPL energy counter, most virtual machines among them), `kdos-oomd` and the protected names it lists that are not running |
| Containers | That the mount-namespace root is `/`, the `/etc/subuid` and `/etc/subgid` entries rootless containers need, and, when podman is installed, that `podman info` opens this account's store: `ok` with the store's path, or a warning with podman's own first line of complaint; run as root, a warning instead |
| Desktop | The accent and its global theme `org.kdos.<accent>.desktop`, Xwayland (its socket when `DISPLAY` is set; otherwise the binary, and `/tmp/.X11-unix` root-owned and mode 1777, without which KWin cannot start it), the lock screen's PAM stack and setuid `unix_chkpwd`, the setuid helpers (below), `fcitx5` when installed, and `~/.local/bin` on `PATH` |
| Security | Whether the `kdos` password is still the shipped default, and, when it is, whether `sshd` is enabled (`/etc/init.d/70_sshd.sh` executable and no `/etc/service.disabled/sshd`), which turns the warning into one that anyone who can reach the machine can log in. The section appears only when `/etc/shadow` is readable, so an ordinary user gets no section rather than a check that pretends it looked |

The Session and Services checks follow two rules, each for a reason:

- The session check looks for the socket because a session that died leaves `WAYLAND_DISPLAY` set
  in every shell that inherited it. A doctor that reported that as fine would send you looking
  everywhere but at the dead compositor (the program that draws the desktop, KWin here).
- A name on a bus is asked, not a process listed, wherever there is a name. A daemon (a
  background program) that is running and owns nothing answers nobody.

On a live session the box check is a skip, `[skip] $HOME is on overlayfs (a live session): a box's
writes end with the session, and an installed system keeps them`, in `--json` too. That is the live
medium working as made, so it does not make doctor exit 1, and the Health page shows it as a grey
skipped row. Nothing in the session keeps a pack box's writes: `kdos-packd` puts its writable
layer in the runtime directory's memory, so only an installed system keeps them.
[`kdos persist`](#kdos-persist) keeps the podman storage of store and development boxes, not a
pack box's layer.

The Desktop section checks the setuid helpers. A setuid bit is a file permission that makes a
program run with its owner's rights, here root's, whoever starts it. Losing a setuid bit is
silent, and each of these fails differently:

| Helper | Without its bit |
|---|---|
| `unix_chkpwd` | Every password at the lock screen is refused, and the session locks you out |
| `newuidmap`, `newgidmap` | The container engine exits 125 and no box starts |
| `dbus-daemon-launch-helper` (also needs group `messagebus`) | No D-Bus system service is ever activated: the Wi-Fi supplicant, fingerprints and firmware updates among them |

| Exit | Means |
|---|---|
| 0 | No warnings |
| 1 | At least one warning |
| 2 | Unknown option |

The exit status is the same in text and JSON mode. `--json` prints the report in JSON, a text
format programs can read:
`{"checks": [{"section", "level", "message"}, …], "warnings": N}`, one record per line of the
text report.

`--cve` hands the rest of the arguments to [`kdos cve`](#kdos-cve), and the exit status is
`kdos cve`'s. The vulnerability report is kept separate because it is a table with its own exit
code and database date. Folding it into doctor's lines would flatten "17 packages are behind a
recorded fix" into one warning.

---

## The desktop

### kdos theme

```sh
kdos theme                    # the accent in force; also show, current
kdos theme <name>             # phosphor amber ice bone norton borland
                              #   perfect paper
kdos theme list | next | prev
kdos theme style <file>
kdos theme --audit [accent]   # also: audit
kdos theme --account <accent>
kdos theme --from-plasma [--account] <accent>
```

`kdos theme` shows or changes the accent, the colour set the whole system wears
([glossary](../06-reference/glossary.md#accent)). One command recolours the desktop, the
terminal programs and, where it is allowed to, the boot menu and the login screen.

KDOS has eight accents, compiled into `libkcolor`. `bone` is the default: a machine with no
accent file uses it. `list` marks the one in force with `*` and prints each accent's theme name
beside it. `next` and `prev` step through the table and wrap around. The user-facing guide is
[Theming](../02-user-guide/theming.md).

#### What setting an accent does

Everything Plasma wears was generated from `libkcolor`'s table when the image was built. Each
accent has a colour scheme, a Konsole profile, a qt5ct palette, a wallpaper and a global theme,
`org.kdos.<accent>.desktop`. A switch is therefore a choice between files that exist. What is
generated here is only what no package can ship: the configuration of the terminal programs in
your home. The steps, in this order:

1. **The accent**, written first and atomically to `~/.config/kdos/accent`. Atomically means the
   file is never seen half-written. `kded-kdos`, the KDOS module of KDE's background service,
   compares the Global Theme page against exactly this file, and a half-written word would read
   as a foreign scheme.
2. **The global theme**, applied with `plasma-apply-lookandfeel -a org.kdos.<accent>.desktop -k`.
   That sets colours, Plasma style, icons, cursor, window decoration, splash and fonts in one
   call. `-k` keeps the automatic light and dark switch, and no layout reset is asked for, so the
   panels are not touched. The light and dark pairing is moved with it: a dark accent pairs with
   Paper, but only while the dark half is still a KDOS theme.
3. **The wallpaper**, in two places:
   - the desktop's, over the session bus, because a global theme does not change a running
     desktop's picture;
   - the lock screen's, in `~/.config/kscreenlockerrc`, because no global theme carries that one
     at all.

   Only a desktop showing a KDOS wallpaper, or the theme's default, is moved, and only a lock
   screen whose picture is a KDOS one or none. While the [holiday look](#kdos-season) is on, the
   winter pictures it placed, and the one behind Snowfall, move to the new accent's winter
   picture.
4. **Konsole**: the profile a new tab opens in, and every open tab whose profile is one of KDOS's.
   A tab on a profile you made keeps it. QMLKonsole's colour scheme (`colorScheme` in
   `~/.config/qmlkonsolerc`) moves to the accent's `KDOS-<Title>` scheme while it names a KDOS one.
5. **The terminal programs**: bat, micro, helix, neovim, delta, newsboat, aerc, fzf, tmux, btop, mc,
   yazi, starship and `LS_COLORS`. A running tmux server re-reads its configuration.
6. **qt5ct**, for Qt 5 applications.
7. **Phosphor mode's tint**, when the effect is loaded: KWin re-reads it, and the screen degausses
   once.
8. **The machine's half**: `kdos-power accent <name>` asks [`kdos-powerd`](daemons.md#accent) to
   recolour the boot menu, the splash, the text console and the login screen, which are root's
   files. The daemon accepts the request from root and `wheel`, and from the active session where
   polkit grants it, which the shipped policy does. Sometimes this half cannot be done: the
   daemon is not running or refuses, or the boot menu cannot be written (the live medium). Then
   the last line says what stayed as it was, and the accent is still applied everywhere else.

Every step leaves alone what you chose yourself. A wallpaper, a Konsole profile, a dark-theme
pairing or a qt5ct palette is moved only while it still names a KDOS file. An accent switch that
took your own wallpaper with it would be a switch nobody could use twice.

**Outside a Plasma session** (at a console, over ssh, or the installer's `--account` run into a
new home) there is no running desktop to change:

- Step 2 and the desktop's half of step 3 become one write of `LookAndFeelPackage` to
  `~/.config/kdeglobals`, which startplasma applies at the next login, and the command says so.
  KConfig, KDE's configuration library, writes no key whose value `/etc/xdg/kdeglobals` already
  gives. So when you pick the
  accent the machine already names, the key is left out and startplasma reads the machine's.
- The lock screen's wallpaper is written as in a session, because the global theme the login
  applies does not carry it. There is one exception: a configuration cascade in which no
  directory gives the lock screen a picture at all. That is a cascade without
  `/usr/share/kdos/xdg` on it, as in the image build's run into `/etc/skel`. A write there
  would give every new home a copy of the key that shadows the shipped `kscreenlockerrc`.

The command prints `<accent> (<theme name>)` and, from step 8, a line when the machine's half was
not reached. It exits 0 when the session wears the accent, even when the machine's half was
refused. It exits 1 when a session step failed, with the reason as the last line.

Two options run part of the sequence, for the programs that call `kdos theme` themselves:

- `--account <accent>` is `kdos theme <accent>` without step 8. It does your home's half alone,
  leaving `/etc/kdos/accent`, the greeter, the boot menu and the splash on the machine's accent.
  The installer runs it, with a cleared environment and the new home's `HOME` and XDG
  directories, into the target's `/etc/skel` and the new account's home. So a text console or an
  ssh login before any Plasma login already wears the chosen accent ([kinstall](kinstall.md)).
- `--from-plasma <accent>` is what `kded-kdos` runs after the Global Theme page has applied a
  KDOS theme. It does every step but the second, which
  Plasma has just done. On an account's first login (no `$XDG_STATE_HOME/kdos/accent-synced` yet)
  it passes `--from-plasma --account`, which also leaves out step 8 without mentioning it. So a
  new account's default scheme brings the account's own files into step and leaves the machine's
  accent as it is.

#### Style files

A style file lets you pass a look to someone else, or to another machine.
`kdos theme style <file>` applies a shareable look: an accent and Phosphor mode's tuning, in one
flat `key = value` file.

```ini
accent = amber
crt = 55
crt_scanlines = 60
crt_curve = 30
crt_fullscreen = true
```

| Key | Goes to |
|---|---|
| `accent` | The accent, applied as `kdos theme <name>` applies it; without one, the accent in force is kept |
| `crt`, `crt_scanlines`, `crt_curve` | `kwinrc [Effect-kdos_crt] Strength`, `Scanlines` and `Curve`, numbers |
| `crt_fullscreen` | `kwinrc [Effect-kdos_crt] Fullscreen`, `true` or `false` |
| Anything else | Ignored, with a warning naming the key |

The tuning is written whether Phosphor mode is on or not, and the effect re-reads it at once when it
is loaded. An unknown key gets a warning because a key that silently did nothing would be a look
that differs on the second machine with nobody told.

#### Auditing

An audit tells you whether the accent's files are still as KDOS made them. `--audit` checks three
things and writes nothing outside a temporary directory:

- **The installed schemes still meet the contrast floors.** `kdos-theme contrast` is the gate the
  build ran. Run again here, it catches a scheme file edited or replaced after the image was made.
- **The accent's installed files are all there**, found the way KDE finds them, along
  `$XDG_DATA_DIRS`. A global theme whose colour scheme is missing applies Breeze's colours under the
  KDOS name, which looks like a broken accent rather than a missing file.
- **Your terminal programs' generated files are what the palette makes.** It runs the same
  generators with `$HOME` and the XDG directories pointed at a temporary directory. It copies in
  your `starship.toml` and `mc/ini` first, because those two are merged rather than written whole.
  Then it compares each terminal program's file (bat, micro, Helix, Neovim, delta, Newsboat, aerc,
  fzf, tmux, btop, Starship, `LS_COLORS`, Midnight Commander and Yazi) with yours byte for byte.
  Anything that differs, differs from what this machine's palette produces now. The Plasma,
  Konsole and qt5ct files are not compared.

Give it an accent (`kdos theme --audit amber`) to see what would change if you switched to that
accent, before you switch.

| Exit | Means |
|---|---|
| 0 | Everything matches |
| 1 | Something has drifted |
| 2 | The audit could not run |

### kdos phosphor

```sh
kdos phosphor on [--preset subtle|retro] [--terminus | --no-terminus]
kdos phosphor off
kdos phosphor status [--json]
kdos phosphor preset subtle|retro
kdos phosphor terminus on|off
kdos phosphor fullscreen on|off
kdos phosphor collapse | unfold | degauss
```

`kdos phosphor` is the one switch for Phosphor mode, the look that makes the screen read as an
old CRT monitor ([glossary](../06-reference/glossary.md#phosphor-mode)). Turning it on does four
things:

- It turns on KWin's `kdos_crt` effect, the CRT pass over the whole screen, and the three motion
  effects that replace KWin's own login and log-out animations.
- It puts the `phosphor` accent in place of `bone` or `paper`, the two accents that do not read
  as a CRT.
- With the Terminus option, it sets the fixed font and a Terminus Konsole profile.
- It sets the boot splash's motion through [`kdos-powerd`](daemons.md#splash).

It is off by default for every new user, and no key is bound to it. What the effect draws is in
[KWin](kwin.md#phosphor-mode), and what it costs in
[Theming](../02-user-guide/theming.md#phosphor-mode).

**Off puts back what on found, key for key.** Before it changes anything, `on` writes
`~/.config/kdos/phosphor`. That file holds the raw value of every key it is about to change as
your own file had it, under `[Saved]`, or the key's name under `[Unset]` when the file had none.
`off` writes each back through `kwriteconfig6`, and deletes each `[Unset]` key, so a file KConfig
last wrote comes back byte for byte; a file left with no key is removed. Pairing bone or paper
switches the global theme, which writes the whole colour scheme into `kdeglobals`, so `on` also
records every key of both accents' `KDOS<Accent>.colors`, and `off` writes the records back after
it has switched the paired accent back. When you picked another accent while the mode was on,
`off` keeps your accent and drops the pairing's records, the colour scheme's among them, and the
Konsole keys follow the accent in force. The tuning is the one exception: the `[Effect-kdos_crt]`
keys of `kwinrc` (`Strength`, `Scanlines`, `Curve`, `Fullscreen`) that `on --preset`, `preset`
and `fullscreen` write are never recorded, so `off` keeps them and the next `on` starts from them.

**Software rendering is refused before anything is written.** Software rendering means the
processor draws the screen with no graphics card helping. The effect is unsupported on a software
renderer, where a full-screen pass per frame would be the desktop's whole budget. So KWin is asked
first, and a refusal of `on` leaves no state file and no key behind. The option verbs (`preset`,
`terminus`, `fullscreen`) refuse nothing. Each records its option, which takes effect at once
while the mode is on and at the next `on` while it is off.

| Verb | Does |
|---|---|
| `on` | Turns the mode on with the preset (default `subtle`) and the Terminus option as asked; on a mode already on, only the options move. Prints `phosphor mode on (<preset>)` |
| `off` | Puts every key back but the tuning and prints `phosphor mode off`, or `phosphor mode is already off` |
| `status` | `phosphor`, `supported` (with the reason when not), `preset` with its strength, scanlines and curve, `fullscreen`, `terminus`, `accent` (and the one before the mode), and the effect's phase |
| `preset` | `subtle` (strength 55, no scanlines, no curve) or `retro` (strength 55, scanlines 60, curve 30); a preset whose values were edited by hand reports as `custom`. Applied at once while the mode is on, recorded for the next `on` while it is off |
| `terminus` | The Terminus option alone: the font changes at once while the mode is on, and is recorded for the next `on` while it is off |
| `fullscreen` | Whether a fullscreen window is drawn through the pass (`drawn`) or exempt from it; recorded in `kwinrc` whether the mode is on or off |
| `collapse`, `unfold`, `degauss` | Plays one of the effect's motions now, through `io.kdos.Crt1` at `/io/kdos/Crt1` on KWin |

`status --json` prints one object with these fields:

- `state`, `on` and `supported`;
- `reason` (`null` when supported);
- `refusal` (`"session"` or `"gpu"`, the refusals of exit statuses 2 and 3, or `null`);
- `preset`, `strength`, `scanlines`, `curve`, `fullscreen`, `terminus`, `accent` and
  `previous_accent`;
- `loaded` (whether each of `kdos_crt`, `kdos_unfold`, `kdos_login` and `kdos_quit` is loaded);
- `phase`.

The Look settings page and the welcome tour read it. `reason` is the command's own sentence, and
`refusal` is for a front end that says it in its own words.

| Exit | Means |
|---|---|
| 0 | Done |
| 1 | A key could not be written or put back, or the state file could not be written |
| 2 | Bad usage, or no Plasma session to ask (`phosphor mode needs a running Plasma session`) |
| 3 | The session renders in software (`phosphor mode needs GPU rendering (this session renders in software)`) |
| 4 | A motion was asked for while the mode is off |

When `kdos-powerd` does not answer, the mode still turns on and a line says
`boot splash unchanged (kdos-powerd did not answer)`. `off` sets the splash back to Modern, or to
`snow` while [`kdos season`](#kdos-season) holds it.

### kdos season

```sh
kdos season on [--snow] [--splash]
kdos season off
kdos season status [--json]
```

`kdos season` is the switch for the holiday look: winter wallpaper, sounds and snow. It is off on
every machine, nothing turns it on by date, and the December page of the welcome tour only offers
it. `on` changes only values that are KDOS's own:

| What | Moved when | To |
|---|---|---|
| Each desktop's wallpaper | It shows a `KDOS-<Title>` accent picture, or none (the theme's default) | The accent's winter picture, `org.kdos.winter.<accent>` from [kdos-addons](../06-reference/ports-catalogue.md); with `--snow`, the Snowfall wallpaper over that picture |
| The lock screen's picture | It is a `KDOS-<Title>` picture | The accent's winter picture |
| The sound theme (`kdeglobals [Sounds] Theme`) | It is `kdos`, or unset | `kdos-winter`, sleigh bells for the login, the log-out and notifications |
| The boot splash and the login screen | `--splash` was given | `kdos-power splash snow`: snow behind the mark while the machine starts, and the winter picture behind the login. See [kdos-powerd](daemons.md#splash) |

A wallpaper, lock screen or sound theme you chose yourself is left as it is.

**Off puts back what on found.** How depends on where the value lives:

- The configuration keys are recorded in `~/.config/kdos/season` before the first change, as
  `kdos phosphor` records its own, and written back raw. So `kdeglobals` and `kscreenlockerrc`
  come back byte for byte. A sound theme or lock-screen picture you changed again while the look
  was on is yours, and is kept.
- The desktops live in plasmashell's own file, which plasmashell rewrites, so they are moved
  through its scripting interface. `on` records each desktop it moved and the picture it had.
  `off` gives each one back its wallpaper unless you have since picked another there.
- A desktop that had an accent picture gets the accent in force, so an accent picked while the
  look was on is kept. [`kdos theme`](#kdos-theme) moves the winter pictures to the new accent
  while it is on.

`on` with other options than the ones in force takes the look off and puts it on again.

**Falling snow needs GPU rendering.** On a software renderer, where the processor draws the
screen, Snowfall's flakes are a full repaint of the desktop every frame in both plasmashell and
KWin, which keeps several processor cores busy for as long as the desktop shows. So `on --snow`
asks KWin first, the way [`kdos phosphor`](#kdos-phosphor) does: KWin's answer for Phosphor
mode's effect is the test. On a software renderer it refuses with `falling snow needs GPU rendering
(this session renders in software)` before anything is written. The same refusal follows when KWin
cannot be asked, or when it says the effect is unsupported on a GPU it does render on. `on`
without `--snow` is offered everywhere.

**Phosphor mode's CRT splash comes first.** With [Phosphor mode](#kdos-phosphor) on, `--splash` is
recorded and the splash stays the CRT. Phosphor mode's `off` then sets `snow` rather than Modern.

**After the season you are asked once.** On 7 January, or any later day before December, a
machine still wearing the look gets one notice, "Put the holiday look away?". Its Put Away
button runs `kdos season off`, and a click on the notice's text runs nothing (see
[kdos-notice](plasma-shell.md#kdos-notice)). Dismissed, it is not asked again that year.

| Verb | Does |
|---|---|
| `on` | Turns the look on, prints `the holiday look is on`, or `the holiday look is already on` |
| `off` | Puts everything back and prints `the holiday look is off`, or `the holiday look is already off`. Outside a Plasma session the keys go back, the desktops keep the winter picture, the record stays for an `off` in a session, and it exits 1 |
| `status` | `holiday look: on` or `off`, and while on whether Snowfall and the splash are, and how many desktops moved |

`status --json` prints `{"on", "snow", "splash", "desktops", "accent", "snow_supported"}`. `accent`
is the one the winter pictures are in (`null` while off), and `snow_supported` is whether `on
--snow` would be taken (`null` with no KWin to ask). The welcome tour's page and kdos-notice read
it, and the page offers falling snow unless it is `false`.

| Exit | Means |
|---|---|
| 0 | Done |
| 1 | A key or the wallpaper could not be written or put back |
| 2 | Bad usage, or `on` with no Plasma session (`the holiday look needs a running Plasma session`) |
| 3 | `on --snow` on a software renderer (`falling snow needs GPU rendering (this session renders in software)`); nothing was changed |

Snowfall is a Plasma wallpaper of its own, `org.kdos.snowfall`, also offered on the Wallpaper page
all year. Its flakes are drawn in the colour scheme's text colour on a dark ground and in its
highlight on a light one, and they fall over the winter picture of the accent it names. With
reduced motion on (`AnimationDurationFactor=0`) the picture stands still. While a maximised or
full-screen window covers the screen the snow is paused. The Wallpaper page does not ask about the
renderer, so Snowfall picked there on a software renderer keeps the processor as busy as the
switch refuses to.

### kdos desk

```sh
kdos desk                          # kdos, dock or tiling
kdos desk status --json
kdos desk kdos | dock | tiling     # lay the panels out again
kdos desk undo                     # put the last panels back
```

`kdos desk` lays the panels out as one of the three desks, the ready-made arrangements of panels
KDOS ships ([glossary](../06-reference/glossary.md#desk)), or puts your last panels back.

A desk is a Plasma layout template, `org.kdos.desk.<name>`, applied by plasmashell's own scripting:
every panel goes and the template lays the new ones out. The three desks are described in
[Plasma's shell](plasma-shell.md#the-desks).

Because a desk throws away whatever you arranged, the panels file is copied to two places first:

- the undo set in `~/.config/kdos/desk-undo`, with `plasmashellrc`, the auto-tiling key and the
  desk it replaced, which `kdos desk undo` puts back whole;
- a dated copy under `~/.local/share/kdos/desk-backup/<UTC time>/`, which nothing removes.

The backup's path is the last line printed. The desk's name is written to `~/.config/kdosrc` as
`[Desk] Layout`.

A desk is the whole arrangement: the tiling desk turns auto-tiling on and the other two turn it
off. Outside a session the name is recorded and the command prints
`desk <name> is laid out at the next login`. `undo` with nothing recorded prints
`nothing to undo`, and after a restore the undo set is emptied.

`status --json` prints `{"desk", "panels_edited", "undo"}`: the desk in force, whether the panels
were changed by hand since it was laid out, and the undo set's path or `null`. The welcome tour
asks it before offering a desk.

`panels_edited` is `true` when the panels differ from the digest in `[Desk] LaidOutPanels`; it is
always `false` outside a session. A digest is a short fingerprint computed from the data, so two
arrangements can be compared by comparing their digests. This one covers:

- each panel and where it sits;
- its applets in their order;
- the settings every desk writes into them: Start's icon and label, the task manager's pinned
  launchers and each meter's face.

Each of those settings is a value its applet writes back unchanged when it loads. That is why the
digest can be taken straight after the template runs, before the applets have loaded. A desk that
has lost those settings (a Start with no icon, a task manager with no launchers, a meter with no
face) reads as edited, so `kdos desk <name>` is the repair it points to. `undo` puts back the
digest of the desk it restores.

### kdos tiling

```sh
kdos tiling [status] [--json]
kdos tiling on | off | toggle [--only <desktop>[,<desktop>...]]
```

`kdos tiling` turns auto-tiling on or off. With auto-tiling on, windows are arranged side by side
for you so that they fill the screen without overlapping.

Auto-tiling is Krohnkite, a KWin script. It is switched by its `kwinrc [Plugins] krohnkiteEnabled`
key and KWin's reconfigure, which loads or unloads scripts to match. It is off by default.
`Meta+Shift+T` runs `kdos tiling toggle`.

`toggle` prints the new state. `status --json` prints `{"tiling", "loaded"}`, the key and whether
KWin has the script loaded. Outside a session the key is written for the next login and the
command exits 0.

`--only` names the virtual desktops to tile, by the names KWin gives them, and leaves the rest
floating. Krohnkite tiles every desktop except those in its `ignoreVDesktop` key, so the list
written there is every other desktop's name. That is why `--only` needs a running session to read
the names from.

### kdos toggle

```sh
kdos toggle                  # list them and their state
kdos toggle <name>           # flip it
kdos toggle <name> on|off    # set it
```

`kdos toggle` flips four switches: stay-awake, night light, do-not-disturb and reduced motion.
Each is the Plasma surface's own state, so the applet that shows it shows what this command set,
and a click there undoes it here:

| Name | Is |
|---|---|
| `stay-awake` | An inhibition of sleep and of the screen locker, held by a process of ours for as long as the switch is on; the battery applet lists it as blocking. PowerDevil drops an inhibition the moment its holder leaves the bus, so the holder is the state, and its pid file says where it is |
| `night-light` | `kwinrc [NightColor] Active`, the key System Settings' Night Light page writes and KWin watches. On also writes `Mode=Constant`, so the screen warms at once and stays warm all day, in place of the page's schedule; off writes `Active=false`. It reads as on while KWin reports Night Light enabled and not suspended; on lifts a suspension made with KWin's own *Suspend/Resume Night Light* action, and fails, putting the suspension back, when another program is holding Night Light off. `Meta+Ctrl+Shift+N` runs `kdos toggle night-light` |
| `dnd` | `plasmanotifyrc [DoNotDisturb] Until`, the key the notification applet's own switch writes, set far ahead; deleted to switch it off |
| `reduced-motion` | `kdeglobals [KDE] AnimationDurationFactor=0` in your own file, which stops every animation KWin, Plasma and Phosphor mode draw; off deletes the key, so the shipped factor applies again |

The list prints each name, `on` or `off`, and what it is. An unknown name, or a second argument
other than `on` or `off`, exits 2.

How the new state is reported depends on where the command ran:

- Typed at a prompt, the new state is printed (`night-light on`).
- Run from a key binding or a menu, where standard output is not a terminal, it is shown as a
  notification instead, because a silent keystroke cannot be told from a broken one.

The notification is titled with the switch's name, `Stay Awake`, `Night Light`, `Do Not Disturb` or
`Reduced Motion`, then `on` or `off` (`Night Light on`). Its body says what the new state does:
`the screen is warmed now and all day` for Night Light on,
`the screen is back to its normal colours` for off, and the like for the other three. It is
raised through `kb_notify()`, so it stays in the history like the others below.

### kdos notify

`kdos notify` shows a desktop notification, the small message the desktop pops up on the
screen.

```sh
kdos notify <summary> [body]
kdos notify --time | --battery | --dnd
```

With a summary, this raises a notification, which is useful at the end of a long job:

```sh
make && kdos notify "the build finished"
```

It is a `Notify` call on the session bus, sent and answered. So a command typed at a prompt waits
the moment it takes, and says so when no notification server answered. It carries the
`sound-name` hint `message-new-instant`, so Plasma plays the sound theme's new-message voice with
it, unless Do Not Disturb is on or the Notifications page has sounds off. A program that must
never wait (a terminal's OSC 9 notification, a screenshot's) uses the same call fire-and-forget,
meaning it does not wait for an answer, through `kb_notify()` in `libkbase`, with no sound.

Both carry the hint `x-kde-appname=kdos`, which names `/usr/share/knotifications6/kdos.notifyrc`,
installed by `kdos-tools`. With that file behind it, Plasma:

- draws the notification with the KDOS mark and a Configure button;
- keeps it in the history after the popup closes;
- lists the sender as **KDOS Tools** on System Settings' Notifications page, where its popups,
  history and Do Not Disturb behaviour are set.

A notification with no notifyrc behind it would be filed under "other applications", which
Plasma keeps out of the history, so a reminder that fired while nobody looked would be lost. The
same hint is sent by `kdos remind`, the toggles, `kdos verify --notify`, `kdos speech`,
`kdos-shot`, `kdos-share`, every `kdos-notice` notice and a failed verb started from KRunner.

`--time` and `--battery` exist for keyboard shortcuts. They compute their text, which a shortcut
cannot do: a shortcut runs a fixed command.

- `--time` shows the time as `%H:%M`, with the full date as the body.
- `--battery` shows the charge and state, plus wear when the kernel reports it (for example
  `Battery 90%` / `Discharging, 70% of its original capacity`). A battery at 90% charge can hold
  only 70% of what it held new, and someone deciding whether to unplug wants both numbers. With
  no battery it says `On mains` or `No battery`. The figures come from the kernel through
  `libkproc`.

`--dnd` is `kdos toggle dnd`. The notification centre's own verbs (dismissing, raising, counting and
listing) belong to Plasma's notification applet. Asking `kdos notify` for one is a usage error
that says so.

### kdos remind

```sh
kdos remind in 20m tea
kdos remind at 15:30 call back
kdos remind tomorrow 9 stand-up
kdos remind ls | clear
kdos remind fire ID
kdos remind --ask            # a dialog asks for the whole line
```

`kdos remind` schedules a notification for a later time. Everything after the time is the text; a
`--` before it is optional.

| Form | Means |
|---|---|
| `in N<s\|m\|h\|d>` | That long from now, at most 300 days |
| `at HH[:MM]` | The next time the clock reads that; a time already past today means tomorrow |
| `tomorrow HH[:MM]` | That time tomorrow |

`in` is capped because a timer pattern carries a month and a day but no year, so past a year the
same pattern would mean a different date. Any other form is refused rather than guessed at.

Each reminder is a row in your personal timer table,
`~/.config/kdos/timers.d/remind-<id>.timer` (see
[Configuration](../06-reference/configuration.md#etckdostimersd-and-configkdostimersd)), so it
survives a logout and comes back with your user services. `snooze`, a program that runs a
command at a given time, does the waiting.

Your user services read the timer table when they start, so a reminder set now would wait for the
next start. `kdos remind` therefore starts its own `snooze` as well, and the next start runs another
from the same file. Only one delivers, because `kdos remind fire` removes the file before it returns
and the other then finds nothing: the file is the reminder. With no session bus when the time comes,
nothing is delivered and the file stays. A delivered reminder is filed under **KDOS Tools**
([above](#kdos-notify)), so one that fired while you were away waits in the notification history.

The text is a comment line in the file. Both timer parsers split a row into words with no
quoting, so `"make tea"` would arrive as two broken words if it were part of the row.

`ls` reads the text back from there. It prints each reminder's id, the time it is due and its
text, soonest first. The due time reads `due Wed 18 Nov 04:00`: the first moment at or after the
file's modification time that its row names. A row `kdos remind` did not write is listed by the
time its file was written instead, as `set <time>`, after every row with a due time.

`snooze -t` counts from the file's modification time, the moment the reminder was set, with a day
of slack, so a reminder due while the machine was off fires when it comes back.

`clear` removes every reminder file. An armed `snooze` is left running. When it wakes it finds no
file and delivers nothing, by the same test `fire` applies.

`--ask` opens a one-line `kdialog` input and takes what you type (`in 20m tea`) as the whole
argument. It exists because a shortcut runs one command with no shell.

`ls` (when there is at least one reminder) and `clear` answer with a notification when standard
output is not a terminal, because the shortcuts that run them have nowhere to print. The `ls`
notification shows the four that are due soonest, in the same order. With no reminders, `ls`
prints `no reminders` to standard output wherever it goes.

### kdos panel

```sh
kdos panel toggle
```

`kdos panel toggle` hides the first panel, or brings it back. It does this through plasmashell's
own scripting, so the panel's settings dialog shows the same state afterwards. When plasmashell
does not answer it says so and exits 1. Any other argument exits 2.

### kdos menu

```sh
kdos menu summon <route>     # KRunner on a named place
kdos menu toggle [<route>]   # the same; with no route, KRunner's toggle
```

`kdos menu` opens KRunner, Plasma's search-and-run box, on a named route.

A route is a name for a place in the system, such as `setup.network`. Routes are defined in
`/etc/kdos/menu.conf` and your own `~/.config/kdos/menu.conf`; see
[Configuration](../06-reference/configuration.md#etckdosmenuconf-merged-under-configkdosmenuconf).
A script holds a route rather than a chord (a key combination), because chords can be rebound and
menu rows move.

Both verbs open [KRunner](plasma-shell.md#krunner-and-the-kdos-runner) showing the KDOS runner alone
with `route:<route>` as its query, so the one row it answers is the place and Enter goes there.
`toggle` with no route is KRunner's own show-or-hide. When KRunner does not answer the command says
so and exits 1; a missing or unknown verb exits 2.

### kdos settings

`kdos settings` opens System Settings, at the page you name if you name one.

```sh
kdos settings              # System Settings
kdos settings network      # straight to a page
kdos settings kcm_kscreen  # or a module by its id
```

It replaces itself with `systemsettings`, given the module the word names. The words are a fixed
map:

| Words | Module |
|---|---|
| `appearance` | `kcm_lookandfeel` |
| `look`, `accent` | `kcm_kdos_look` |
| `colors`, `fonts` | `kcm_colors`, `kcm_fonts` |
| `network`, `wifi` | `kcm_networkmanagement` |
| `bluetooth` | `kcm_bluetooth` |
| `sound`, `audio` | `kcm_pulseaudio` |
| `display`, `screens` | `kcm_kscreen` |
| `nightlight` | `kcm_nightlight` |
| `power` | `kcm_powerdevilprofilesconfig` |
| `keyboard` | `kcm_keyboard` |
| `shortcuts`, `keys` | `kcm_keys` |
| `mouse`, `touchpad` | `kcm_mouse`, `kcm_touchpad` |
| `time`, `date` | `kcm_clock` |
| `region` | `kcm_regionandlang` |
| `users` | `kcm_users` |
| `printers` | `kcm_printer_manager` |
| `notifications` | `kcm_notifications` |
| `accessibility` | `kcm_access` |
| `firewall` | `kcm_kdos_firewall` |
| `dns` | `kcm_kdos_dns` |
| `boxes` | `kcm_kdos_boxes` |
| `health`, `about` | `kcm_kdos_health` |
| `system`, `updates` | `kcm_kdos_system` |
| `backup` | `kcm_kup` |
| `autostart` | `kcm_autostart` |
| `defaults` | `kcm_componentchooser` |

A word with no row opens System Settings at its start, which is a better answer to a typo than an
error. A word that is itself a module id (`kcm_` and lower-case letters, digits and `_`) is passed
through. KDOS's own pages are described in [KDOS's settings pages](kdos-settings.md). When
`systemsettings` is not installed the command says so and exits 127.

### kdos places

`kdos places` lists Dolphin's Places, the bookmarked folders in the file manager's side panel,
and adds a folder to them.

```sh
kdos places                  # the places, one per line
kdos places add DIR [NAME]   # keep one
```

With no argument it prints Dolphin's Places: `$XDG_DATA_HOME/user-places.xbel`, which Dolphin's
Places panel, every KDE file dialog and Kickoff's Places tab show. Each line is the name and the
path.

`add` keeps a folder there. It inserts a bookmark before the file's closing tag, in the shape KDE
writes its own, and touches nothing else in the file:

- The name defaults to the folder's own name.
- The path is made absolute before it is stored, so `kdos places add .` means the directory you
  are in.
- A folder that is already a place is reported and not added twice.
- A home with no `user-places.xbel` yet is refused rather than given one. KIO lays out the
  default places (Home, Downloads, Trash and the rest) only into a file that does not exist, so a
  file created here holding one folder would be a Places panel without them for good.

`F2` in `mc` runs this command, because `mc` cannot drag a folder into Dolphin's panel.

### kdos thumb

`kdos thumb` finds the thumbnail, the small preview picture, that the desktop has already made
for a file.

```sh
kdos thumb <file>...          # the cached thumbnail of each
kdos thumb --path <file>      # where its thumbnail is or would be
```

It reads the shared freedesktop thumbnail cache, where Dolphin, Gwenview, a GTK file chooser and a
script all find each other's work. A thumbnail lives at
`$XDG_CACHE_HOME/thumbnails/<size>/<md5>.png`, where the hash is taken over the file's escaped
`file://` URI. The escaping and hashing come from `libkbase`, because one character escaped
differently makes a thumbnail nothing else can find.

It writes nothing: KDE's thumbnailers fill the cache the first time a file manager or a viewer
shows a file. A thumbnail carries the file's modification time in a `Thumb::MTime` text chunk. One
whose time differs from the file's is reported as missing rather than handed out. `--path` names
where the thumbnail of a file that exists is, or would be once one is made; a file that does not
exist has no such name and is reported as `kdos thumb: <file>: no such file`. Exit 0 when every
file had a current thumbnail, 1 when any had none or does not exist, 2 on bad usage.

### kdos trash

`kdos trash` moves files to the trash instead of deleting them, and lets you list, restore and
empty it.

```sh
kdos trash <file>...          # move to the trash
kdos trash --list             # what is in it (also -l)
kdos trash --restore <name>   # put one back where it came from
kdos trash --rm <name>        # delete one for good
kdos trash --empty [-y]       # delete all of it
```

It manages the freedesktop trash at `~/.local/share/Trash` from a prompt, the same trash Dolphin
shows at `trash:/`. `--list` shows each entry with its size, deletion time and original path,
newest first. `--empty` is the only irreversible verb that acts on everything, and it asks first
unless given `-y`. With no terminal to ask on, it refuses rather than assume yes.

The implementation is `libkbase`'s, and it guarantees:

- The record is written before the file moves. A file in the trash with no record cannot be
  restored; a stale record with no file is harmless.
- A name is never overwritten. A second `notes.txt` becomes `notes.txt.1`, up to `.999`, then a
  name derived from the clock. If even that is taken the call fails with `EEXIST` rather than
  destroy the earlier file and its restore record.
- The recorded path is absolute, so a file trashed by a relative name can be put back.
- Restoring never overwrites. When something already exists at the original path, `--restore`
  says so and leaves both files where they are.
- A move across filesystems is refused by name. A rename cannot cross filesystems, and a copy
  followed by a delete would have no undo, so you are told which problem you have.

### kdos verify

```sh
kdos verify [--notify] [--] FILE...
```

`kdos verify` checks a file, such as a download, against its checksum files and its KDOS
signature. A checksum is a number computed from a file's bytes, which changes if any byte
changes. A signature is proof that the holder of a particular key vouched for those bytes. The
command checks each file against what is beside it, with nothing fetched:

| Check | Where it looks | Against |
|---|---|---|
| Checksum | `<file>.sha512`, `<file>.sha256`, then `SHA512SUMS` and `SHA256SUMS` in the file's directory | The file's SHA-512 or SHA-256. A per-file sidecar's first hash line is the file's whatever name it carries, since a download renamed afterwards keeps its sidecar; a list's line must name the file. GNU (`<hash>  name`, `<hash> *name`), BSD (`SHA256 (name) = <hash>`) and a bare hash are read |
| A pack's signature | A `.kpack`'s own signature block | `/etc/kdos/keys/packs` (`$KDOS_KEYS`), after the pack's bytes are shown to hash to its own digest |
| A signature sidecar | `<file>.sig` in KDOS's `kdos-sig-1` form, which kpkg writes beside a package and a release's `SHA256SUMS` | `/etc/kdos/keys` (`$KPKG_KEYRING`). A checksum list with such a `.sig` is verified with it |

A sidecar is a small file that sits beside another and describes it. A `.sig` in any other form,
such as a GPG signature, is named and not checked. Each file gets one line:

- `verified` and every check that passed;
- `FAILED` and the check that did not;
- `not verified` and why (no sidecar, an unsigned pack, a signature checked against a keyring that
  holds no key at all).

A signature that none of the keyring's keys verifies is `FAILED` whatever key id its line names,
because the id is the signer's own claim and a forger writes it too. The line names that claimed
id and whether the keyring holds it:

- `a signature by key <id>, which <keyring> does not hold` for a signer never trusted;
- `a signature by key <id> that does not verify against that key in <keyring>` for a trusted
  key's signature over changed bytes or a damaged line.

`--notify` also posts the verdict as a notification, which is how Dolphin's **Verify** action
(`/usr/share/kio/servicemenus/kdos-verify.desktop`, on every file) reports.

| Exit | Means |
|---|---|
| 0 | Every file passed at least one check and failed none |
| 1 | A check failed for at least one file |
| 2 | A file could not be read, or the command was used wrongly |
| 3 | Nothing vouches for at least one file, and none failed |

Several files answer with the worst of them, in the order 1, 2, 3, 0. A file that nothing vouches
for exits 3, never 0: unverifiable is not verified.

### kdos share

```sh
kdos share FILE...
kdos share --clipboard
kdos share                   # a file dialog asks for a file
```

`kdos share` sends files to another machine, paired by one code word. `croc` does the transfer;
this command is the desktop around it. There is no account and no server: the two ends derive a
key from the code word.

- The other machine receives with `CROC_SECRET=<code> croc --local` in a terminal, the command
  the sending window and its notification show. On Linux and macOS croc refuses a code given on
  its command line, where every other process could read it, and takes it from the `CROC_SECRET`
  variable; `croc --local` alone asks for the code. For a Windows machine the window also shows
  `croc --local <code>`, the form croc accepts there.
- A machine that is not KDOS needs `--local`: the sender is found only on the local network, and
  croc without it also tries the public relay. On KDOS the `croc` wrapper passes it anyway.
- It has to be another machine: croc's local discovery ignores its own machine's announcements,
  so a receive on the machine that is sending finds no sender.
- Up to 32 files go in one transfer.
- A `file://` URI is accepted wherever a path is.
- With no file, KDE's own file dialog (`kdialog`) asks for one.

**The local network.** On KDOS, `/usr/bin/croc` is a wrapper that always passes `--local`, so a
transfer stays on the local network and reaches no relay. `croc-relay` is the same
binary with upstream's default, for when you mean to use the public relay. The `getcroc.com`
link upstream's croc prints beside the code word finds the sender through that relay, so croc is
patched (`local-no-web-link.patch`) to leave it out of a `--local` send, and the sending window
shows the receive commands alone. Upstream's croc prints `croc <code>` as the receive command,
which croc on Linux and macOS refuses, so croc is also patched (`receive-command.patch`) to print
`CROC_SECRET=<code> croc --local`, with `croc --local <code>` under it for Windows.

**The firewall.** The sender announces itself by multicast on UDP port 9999, and the receiver
then connects to the sender on TCP ports 9009 to 9013. The shipped firewall accepts both from
private and link-local addresses, so two KDOS machines on one local network find each other with
no rule added; a firewall on the other machine has to let the same traffic in.

Two more build choices keep a transfer from making any connection but its own:

- croc is built with upstream's `croc_no_tailcat` tag, which leaves out the Tailscale transport
  and `croc ssh`, because they run over Tailscale's public servers and take no `--local`.
- croc is also patched (`disable-update-check.patch`) so that a send or a receive makes no request
  to `api.github.com` for the latest release, which `--local` alone would not stop. `croc update`
  answers, with no request, that the system package manager updates croc, and only
  `croc update --check` asks GitHub.

**Where it runs.** Started without a terminal (from KRunner's `share.file` route, Dolphin's
**Send with a Code Word** action or a menu), the command opens a Konsole window titled **Share**
and runs itself inside it. That way croc runs in the foreground where its own progress output is
visible unchanged. At the end that window waits for `Enter`, so the result stays on screen. Typed
at a prompt, it runs where it was typed. Outside a Plasma session there is no terminal emulator
to open, so it also runs in place.

**The code word.** When croc prints the receive command, the command also raises a notification
naming it (`on the other machine: CROC_SECRET=<code> croc --local`) and draws the code word as a
QR code, in full blocks, so a phone can scan it. The QR is drawn only
when it fits the window whole, because a partial QR cannot be read. The code is fed to `qrencode`
on standard input rather than as an argument, because it is the transfer's whole secret and a
process's command line is readable by every other process.

**The clipboard.** `--clipboard` sends the clipboard as `clipboard.txt`. croc sends files, so the
text is written to `$XDG_RUNTIME_DIR/kdos/clipboard.txt` with mode `0600` (readable and writable
by you alone) rather than beside your documents, and it is read once, before any window opens.

`kdos-share` is a link to this binary, and `kdos share` is the same program under the spelling a
person types. KRunner's `share.file` and `share.clipboard` routes and `mc`'s `F2` menu run
`kdos-share`.

### kdos hey

```sh
kdos hey list [--json]
kdos hey boxes
kdos hey run <action> <id>
kdos hey outputs [--json]
```

`kdos hey` asks KWin, the window manager, about the desktop, so a script can find a window and act
on it.

The window list is KWin's `org_kde_plasma_window_management` Wayland global, an interface a
compositor offers to the programs connected to it. It names every window by a uuid and reports
its title, application id, process id, state and resource name. `kdos-tools` speaks that protocol
itself rather than through `libwayland-client`. KWin offers it to clients outside a sandbox and
refuses it to a box, so `kdos hey` works on the host and never from inside a box.

The Wayland socket is `$WAYLAND_DISPLAY`, else the first of `$XDG_RUNTIME_DIR/wayland-0` to
`wayland-32` that accepts a connection. So it answers from a timer service with no
`WAYLAND_DISPLAY` too; KWin's socket is `wayland-1`. A box's own sockets are in subdirectories of
the runtime directory and are never tried.

| Verb | Prints or does |
|---|---|
| `list` | Every window: a row number (the id), `ws` (always `-`, kept as a column), state letters (`F` active, `m` minimised, `M` maximised, `X` fullscreen, `a` kept above, `-` none), app id, box and title (cut to 60 characters) |
| `boxes` | The boxes that have a window on screen, one a line |
| `run <action> <id>` | `close`, `activate`, `minimize`, `unminimize`, `maximize`, `unmaximize`, `fullscreen`, `unfullscreen`, `keep-above` or `no-keep-above` on the window with that row number or uuid |
| `outputs` | The screens, from `kscreen-doctor -o` (or `-j` with `--json`); into a pipe or a file, without the colour codes `kscreen-doctor` writes regardless |

`list --json` prints every window with its `uuid`, `pid`, `app_id`, `resource`, `box` (`null` for
a host window), `title` and the four state flags.

A window's box comes from its process. Three sources are tried in turn:

1. A box's cgroup scope (`app-kdos-<box>-<n>.scope`) names the box where it has one. A cgroup is
   a named group of processes that the kernel keeps.
2. Otherwise the `KDOS_BOX=<box>` in the process's environment does, when the process runs in a
   mount namespace other than the caller's. A mount namespace is one set of processes' own view
   of the mounted filesystems. `kdos-appbox` sets the variable in every box's
   container and podman passes it to every launch. A Chromium or Electron process writes its
   process title over its environment, so `/proc` shows none for it; such a process takes the box
   of another process in the same mount namespace whose environment carries the variable. Without
   that, Chrome's first-run terms window, which has no app id, would have no box.
3. Failing both, a window whose app id is a running container's name, or begins with it and a
   dot, is that box's. The longest such name wins, so `app.x` does not claim `app.xyz`'s windows.

The box column is never truncated, because a box is named after its pack and a cut name would read
as a window with no box. `kdos-box gc` uses `boxes` to ask whether a box still has a window before
stopping it.

To close a window, list the windows first and then name the one you want by its row number:

```sh
kdos hey list                  # find the id
kdos hey run close 3
```

The exit status is:

- 0 on success, an empty answer included;
- 1 when there is no Plasma session to ask
  (`kdos hey: there is no Plasma session to ask`), no such window, or the window closed before it
  was reached;
- 2 for an unknown action or bad usage.

---

## Applications

### kdos search

```sh
kdos search [--ports | --groups | --apps] [--] <word>...
```

`kdos search` finds software this machine can install. You give it one or more words, and it
looks in the three places that hold installable software: the ports, the groups and the boxed
applications. A [port](../06-reference/glossary.md#port) is one piece of software built for the
system itself, and a boxed application runs in a [box](../06-reference/glossary.md#box), a
container of its own. Each kind of result is printed under its own heading, with the command that
installs it:

| Heading | Read from | Installed with |
|---|---|---|
| `PORTS` | The recipes of the ports tree at `/ports`: each port's name, its `description`, its version and whether it is installed | `sudo kdos update install <port>` |
| `GROUPS OF PORTS` | The tree's `groups` file: each group's id and title, and how many ports it names | `sudo kdos update install <group>` |
| `BOXED APPLICATIONS` | The boxed catalogue, through `kdos-appbox catalogue`: id, name, category and tagline | `kdos app install <id>` |
| `GROUPS OF APPLICATIONS` | The catalogue's groups, through `kdos-appbox catalogue --groups` | `kdos app install <group>` |

```text
$ kdos search postscript interpreter
PORTS                      sudo kdos update install <port>
  ghostscript        10.08.0    installed PostScript and PDF interpreter
$ kdos search molecular dynamics
BOXED APPLICATIONS         kdos app install <id>
  app.gromacs        Science    available Molecular dynamics simulation
$ kdos search --groups office
GROUPS OF PORTS            sudo kdos update install <group>
  office             Office and documents (4 ports)
```

Each row is the name, then the version or category and whether it is installed, then the whole
description, however wide the terminal.

**How words match.** Every word must appear, ignoring case, in a row's name or description, so
each further word narrows the answer. A word after `--` is a word even when it starts with `-`.

**The order of ports.** Ports are listed in four bands, alphabetically within each:

1. the exact name;
2. names that start with the first word;
3. names that hold any word;
4. ports that match only by description.

**Limiting the search.** `--ports`, `--groups` and `--apps` limit the search to one place each,
and may be combined. `--apps` covers both the catalogue's applications and its groups.

**Nothing is fetched.** The search reads only what is already on the machine:

- The ports are the tree already on the machine, read through the repositories `kpkg.conf` names.
  `$PORT_REPO` overrides them, as it does for `kpkg`.
- The groups are that tree's `groups` file, read the way `kdos update install` reads it.
- A tree that has not been updated lists the ports of the release this machine came from.
  `kdos update fetch` brings the newest.

A place that cannot be read is said to be missing rather than left empty:

- `no ports tree at /ports` without a tree;
- `no groups file at /ports/groups` without its groups;
- `no catalogue on this machine` when `kdos-appbox catalogue` reads none.

The command exits 0 when anything matched, 1 with `nothing matches '<word>'` when nothing did, and
2 on bad usage. [`kdos app search`](#kdos-app) searches the boxed catalogue alone.

### kdos app

```sh
kdos app list [--all]
kdos app search <text>
kdos app info <id>                # also: show
kdos app groups
kdos app install <id|group|deb:package>... [--dry-run]
kdos app install --pending
kdos app launch <id>
kdos app update <id|group|deb:package>... [--dry-run]
kdos app update --all [--dry-run]
kdos app remove <id|group|deb:package>...
kdos app export <file.ktar> <id|group>...
kdos app import <file.ktar> [<id>...]
kdos app tui add <name> <command> [--icon NAME] [--category X]
kdos app tui rm <slug>
kdos app tui ls
```

`kdos app` installs, runs, updates and removes boxed applications from a terminal. It is the
command-line half of the application
[catalogue](../06-reference/glossary.md#catalogue), the shipped list of every application KDOS
knows how to build. Discover, the graphical software centre, reads the same catalogue through its
KDOS backend. The file is `/usr/share/kdos/appstore/catalogue`, asked through
`kdos-appbox catalogue`.

Three other pages cover the rest of the subject:

- [Applications](../02-user-guide/applications.md) is the user's guide.
- [kdos-appbox](kdos-appbox.md) describes the program that does the work.
- [Discover](discover.md) describes Discover's side.

Each verb does one job:

| Verb | Does |
|---|---|
| `list` | What is installed: the catalogue's installed rows, then each `deb.<package>` box Discover's Debian lane built (category `Debian`, from `kdos-box list --json`; a box described and not yet created is left out). An installed application whose image the catalogue would build differently today shows the state `update` (from `kdos-appbox catalogue --updates`). `--all` lists the whole catalogue: 97 entries, the 95 applications and 2 datasets, which would bury the handful you have, and the Debian boxes after it. The `METHOD` column is the label Discover gives each row, `Box app`, or `Box app · Proprietary` for a row its vendor's licence governs |
| `search` | Entries whose id, name, category or tagline contain the text, ignoring case; exit 1 when none do, with the line ``a port by that name: `kdos update install --dry-run <text>` shows what installing it takes``, because a native program is a port and not in this catalogue |
| `info` | One entry: name, category, method (`Box app` or `Box app · Proprietary`, as Discover labels it), state, the row it is built on, and its size labelled an estimate. For an application not installed, the size also gives the total with the base and runtime rows its install would build first, and names them: `8.6M (an estimate), 595M with rt-gtk and base, which this computer has not built`. An unknown id gets the same port line as `search` |
| `groups` | The catalogue's named groups, which `install`, `remove` and `export` accept in place of an id. Each is the boxed half of the native group of the same id, which `kdos update install <group>` installs ([Groups](../02-user-guide/applications.md#groups)) |
| `install` | Builds the application on this machine, which needs a network. `--dry-run` shows what would be built. An application whose catalogue row names its licence says it before anything is downloaded, `<id>: licence <licence>, from <author>`; a proprietary one says instead that it is proprietary software, downloaded from its vendor onto this computer under the vendor's licence (the terms' URL), and that KDOS does not host or redistribute it. Installing an application that is already installed rebuilds nothing, prints `==> <id> is already installed` and counts as installed, exit 0; a box of that name over another base, one you made yourself, stops that application with a line naming it. `deb:<package>` builds a Debian package the catalogue does not name into a box of its own, `deb.<package>` ([kdos-appbox](kdos-appbox.md#install-and-uninstall)). A newer build is `update`'s |
| `update` | Builds an installed application again from today's catalogue and makes its box again over the new image, keeping its profile and the files it wrote; a running copy is closed first. Only the rows whose image is out of date are built, and the application's own row every time when its download follows its publisher's newest release (a `deb github` row, a `deb url` or `bin` row with no `sha256`, or a `repo` row). A group updates its installed members and skips the rest; `deb:<package>` names a Debian-lane box; `--all` updates every store box that is out of date or follows a publisher's release. `--dry-run` says which rows would be built again. Runs `kdos-appbox update`; see [kdos-appbox](kdos-appbox.md#update) |
| `install --pending` | Builds the boxed applications chosen in the installer, which records them and builds none, listed in `/var/lib/kdos/apps-pending`. After a clean run the command clears the file: it removes it when run as root, and otherwise empties it, which it can because the installer hands the file to the account it creates; an empty file is nothing pending. After a failure the file is kept, and a second run installs the rest, reporting the applications already there as installed. On an OEM install the file stays root's and `sudo rm` clears it |
| `launch` | Installs the application if needed, then runs it from the rows of `~/.local/share/kdos/alien-apps` whose pack column is the id. A row with a launcher column runs as its Start-menu entry does, `kdos-appbox -b <pack> -l <launcher> run <command>`, the command split as a desktop entry's `Exec` (a quoted word stays one argument, field codes such as `%F` dropped), so its window takes the launcher id; of several, the one whose launcher id is the pack id or whose name is the id less `app.` goes first, the two names compared without their `-` and `_` (`sonic-pi` is `app.sonicpi`'s own). An application with only command rows runs its shim from `~/.local/bin`. A `deb.<package>` id that no catalogue row names is a Debian-lane box and is never installed by `launch`: it runs the `Exec` of `$XDG_DATA_HOME/applications/deb.<package>.desktop` (`~/.local/share/applications` when `XDG_DATA_HOME` is unset) as `kdos-appbox` with that entry's arguments, refuses an entry whose `Exec` does not run `kdos-appbox`, and with no entry exits 1 with ``deb.<package> is not installed — `kdos app install deb:<package>` installs it`` |
| `remove` | Uninstalls. An id with no box, no profile and no image prints `==> <id> is not installed` and exits 0, and a group's members that are not installed are skipped the same way. `deb:<package>` removes the Debian-lane box `deb.<package>` |
| `export` | Writes the named applications into one `.ktar` set for another machine |
| `import` | Installs from a `.ktar` set, offline, verified by kdos-packd as it installs each pack; name ids to take only some |

**One program does the work.** Every verb that builds, removes, exports or imports runs
`kdos-appbox` as a child process, so the command line and Discover cannot disagree about what
installing means.

**Sizes are always labelled estimates**, for two reasons. What apt, Debian's package installer,
resolves on the day depends on the snapshot. And shared runtime layers are counted once on disk
however many applications use them.

**Only `import` needs [`kdos-packd`](../06-reference/glossary.md#kdos-packd)**, the daemon (a
background program) that mounts packs, because `import` is the only one of these verbs that
mounts anything. The others work when the daemon is down.

The path you give is never passed to the daemon. The set is copied into the daemon's own staging
directory and only a file name inside it is handed over. That way a member of `wheel`, the group
of accounts that may use `sudo`, cannot use `import` to mount an arbitrary device on an arbitrary
directory.

#### kdos app tui

`tui` turns a terminal program into a menu entry, so you can start it from the menu without
editing a file by hand:

```sh
kdos app tui add "Disk usage" ncdu --icon disk-usage-analyzer
kdos app tui ls
kdos app tui rm disk-usage
```

**`add`** writes a desktop entry, the small file that describes one item of the menu. The file is
`~/.local/share/applications/kdos-tui-<slug>.desktop`, where the slug is the name in lower case
with every run of other characters turned into one dash.

- The entry has `Terminal=true`, `X-KDOS-TUI=true`, `Icon=` (default `system-run`) and
  `Categories=` (default `Utility`), so the menu opens it in Konsole.
- The `Exec` line is written one quoted field at a time, so a path with a space in it survives.
- Every `%` in the command is written doubled, because a single `%` starts a field code in a
  desktop entry.
- An entry added this way opens its program; it is not a file handler.

**`ls`** lists the entries `add` wrote, one per line as the file name without `.desktop` and the
entry's name. With none it says so and prints the `add` command, since the `setup.tui` route (a
named place that [`kdos menu`](#kdos-menu) opens) runs `ls` in a Konsole window that has no shell
to type into.

**`rm`** accepts the slug with or without the `kdos-tui-` prefix. It deletes an entry only if it
carries `X-KDOS-TUI=true`, so it cannot delete an application the image shipped.

The prefix keeps new entries from shadowing shipped ones. A file in your data directory with the
same name as one in `/usr/share/applications` would take the shipped entry off the menu.

`tui` writes only in your own data directory and needs neither `kdos-packd` nor membership of
`wheel`.

### kdos webapp

`kdos webapp` makes a web site an application with its own window, icon and menu entry. The
[Web Apps](plasma-shell.md#web-apps) window is a front end over it.

```sh
kdos webapp                                    # the web apps there are
kdos webapp known                              # the sites it suggests
kdos webapp add WhatsApp                       # one of those, by name
kdos webapp add --name Tickets https://help.example.com/
kdos webapp remove whatsapp
```

| Subcommand | What it does |
|---|---|
| `list` | Each web app's id, name and address. The default |
| `known` | The suggested sites, from `/usr/share/kdos/webapps.tsv` |
| `add URL\|NAME` | Read the page for its name and icon, then write the web app. Prints the new id on standard output |
| `remove ID` | Delete the menu entry, the profile and with it the logins. Refused while its window is open |

| Option of `add` | What it does |
|---|---|
| `--name NAME` | The name in the menu, instead of the page's own |
| `--icon FILE` | A PNG, SVG, JPEG, WebP or ICO file, instead of the page's own icon |
| `--category CATEGORY` | The menu category |
| `--no-fetch` | Do not read the page: the name is the address's, unless `--name` gives one |

The page is asked for as a browser asks for an address typed into it, because some sites refuse
anything else. A site that sends on to another site to sign in, as Gmail does, gives its own
`/favicon.ico` before that page's icon. If it has none, as Google Calendar and Google Keep do not,
the sign-in page's icon is used. A site that has moved to a new address gives the icon of the new
one. A site with no icon gets a plain globe.

`list` and `known` take `--json`. An address without a scheme is taken as `https://`; anything but
`http` and `https` is refused. The page is somebody else's text, so its title is cleaned of control
characters before it becomes a name, and an icon is taken only if it is an image. A page or icon over
4 MiB, or over 32 MiB once unpacked, is not read, and the web app is added without it.

A web app is a directory, `~/.local/share/kdos/webapps/<id>/`, with a Firefox profile in it, and the
entry `io.kdos.webapp.<id>.desktop`. The entry runs `firefox-esr` in its Taskbar Tabs mode on that
profile. `kdos webapp` exits 0 on success, 1 on a failure and 2 for a wrong argument or address.

### kdos sandbox

```sh
kdos sandbox [profile] [--read P] [--write P] [--no-network]
             [--tcp PORT] -- <cmd> [args...]
kdos sandbox [profile] [options] --explain
```

`kdos sandbox` runs a native (not boxed) program with limits on which files it can reach and
whether it can use the network. Use it when you want to run a program without giving it the run
of your files.

The filter is built with [Landlock](../06-reference/glossary.md#landlock), the kernel's
unprivileged access-control interface. It needs no container and no root. Every option maps onto
a Landlock access right; confinement Landlock cannot enforce is not offered as an option.

| Option | Allows |
|---|---|
| `--read P` | Reading under `P` |
| `--write P` | Reading and writing under `P` |
| `--no-network` | No TCP bind or connect at all (needs Landlock ABI 4) |
| `--tcp PORT` | With `--no-network`, still allow outgoing TCP connections to `PORT`; without it the network is not restricted and this has no effect |
| `--explain` | Print what would be allowed and what Landlock cannot police (UDP, unix sockets by path, processes and IPC), and run nothing |

Everything else is refused, except a fixed base:

- `/usr`, `/lib`, `/lib64`, `/bin`, `/sbin`, `/etc` and `/proc` are readable.
- `/dev/null`, `/dev/zero`, `/dev/full`, `/dev/random`, `/dev/urandom`, `/dev/tty`, `/dev/ptmx`
  and `/dev/pts` are writable. The rest of `/dev` is not, because that would hand over every disk
  and input device.

A base path this system lacks is skipped. A path you name that does not exist is an error. At
most 64 paths of each kind are accepted.

**Profiles.** A profile saves a set of options under a name, so you do not retype them. It is the
file `~/.config/kdos/sandbox/<profile>.conf`, with one `key = value` per line. The file is parsed
and never executed, and a key it does not know is reported and skipped. See
[Configuration](../06-reference/configuration.md#configkdossandboxprofileconf).

```ini
read = /home/kdos/Music
write = /home/kdos/.cache/cmus
network = off
tcp-connect = 6600
```

The command is executed directly, never through a shell.

**When the kernel cannot confine the program.** `kdos sandbox` refuses to run rather than run
unconfined:

- With no Landlock in the kernel it exits with
  `no Landlock (<reason>) — refusing to run unconfined`.
- `--no-network` on a kernel below ABI 4 exits with `--no-network needs Landlock ABI 4, kernel has
  <n> — refusing to run with the network open`. The ABI number is the version of Landlock the
  kernel offers.

`--explain` reports the same conditions instead of running. It exits 1 when Landlock is
unavailable, and marks the network `REQUESTED OFF BUT NOT ENFORCED` below ABI 4. A Landlock
ruleset cannot be inspected from outside the process, so `--explain` describes what will be asked
for, not what a running program holds.

### kdos appid

```sh
kdos appid
```

`kdos appid` checks that every open window has the launcher it claims. It finds a fault that
nothing else reports.

The Task Manager, the row of running applications on the panel, matches a window to its launcher
by file id. The window's app id must be the basename of an installed `.desktop` entry. KWin
reports the app id as the desktop file name the application set, or else its resource class.

A window whose app id names no entry shows as a second, unnamed icon beside the launcher it came
from, with no pin and no name. Nothing reports it, because the window works.

The command asks KWin for every window open now, as [`kdos hey`](#kdos-hey) does. For each it
looks for `<app id>.desktop` in the applications directory of `$XDG_DATA_HOME` and of each
`$XDG_DATA_DIRS` entry, and prints one line per window:

```text
<app id>	OK|MISMATCH	<title>
```

Three rules decide what counts as a match:

- `NoDisplay=true` is a match. It keeps an entry out of the menu, not out of the Task Manager,
  which resolves a window to it all the same.
- `Hidden=true` is the specification's "this entry is deleted" and matches nothing.
- A boxed window's app id is its box's launcher id, which `kdos-appbox` names its launchers by,
  so a box's windows match by construction; see [Naming rules](kdos-appbox.md#naming-rules).

The fix for a host mismatch is to name the `.desktop` file after the app id. The file name is
what is matched, not `Name` and not `StartupWMClass`.

The command exits 0 with no mismatch, 1 with any, and 2 when there is no session to ask.

---

## Diagnosis

### kdos why and kdos explain

```sh
kdos why <path|port>
kdos explain [topic]
```

These two commands tell you why the system is set up the way it is. `kdos why` answers for one
file or one port, and `kdos explain` lets you browse by topic.

Both read the reasons corpus: 52 short documents installed under `/usr/share/kdos/reasons`, each
stating a constraint in the system and its consequence. Each document starts with a header of
`title:`, `cite:`, `path:` and `port:` lines. `$KDOS_REASONS` names another directory, which is
how the corpus is read from a checkout (a copy of the source repository).

**`why`** answers what provides a path or a port and why it is configured that way.

Given an absolute path (one that starts with `/`), it prints two things:

1. The owning package and version, from the package database's own file list, and the recipe it
   was built from. A path no package owns is reported as `none — provided by fs/ or 10_bootstrap,
   or not installed`. That is a common answer, for two reasons: files from the base filesystem
   tree under `/etc` are placed by an install hook, which keeps a file you edited, and
   `10_bootstrap` writes a few straight into the root.
2. In full, every reason whose `path:` names the path or a directory above it, or whose `port:`
   names the port.

Any other word is looked up as a port and a package. `why` prints the installed package's version
and the recipe when there is one, and every reason whose `port:` names it.

A word that is no port, no installed package and no reason's subject prints `no such port or
package, and no recorded reason names it.` and exits 1, so a typo is not taken for a port that
needs no explaining.

**`explain`** browses the corpus:

- With no topic it lists every reason's title.
- With a topic it prints in full each reason that mentions the topic anywhere, ignoring case, so
  `kdos explain musl` finds the reasons that mention musl in passing.
- It exits 1 when no reasons are installed.

A reason cannot describe a file or a port that has gone. The tree's checks
(`testing/preflight.sh`) fail when a reason's `path:` or `port:` names something the tree does
not have.

### kdos oracle

```sh
kdos oracle [--plain]
```

`kdos oracle` prints one reason from the same corpus, as a single line of the form
`title · citation`.

- The choice is keyed on the day combined with the boot's identifier, so the line stays the same
  all day and changes after a reboot.
- On a terminal it is printed in the accent's secondary colour. `--plain` prints it without
  colour, which is also what happens when the output is not a terminal.
- It exits 1 when no reasons are installed.

### kdos restarts

```sh
kdos restarts [--quiet] [--json]
```

`kdos restarts` lists running processes that still use code an upgrade has replaced or removed.
Run it after an update to see which programs you need to restart before the update takes effect
for them:

```
These are running code that has been replaced or removed.
They keep the old version until they restart:

  pipewire         (pid 2841)  pipewire, alsa-lib
  plasmashell      (pid 3122)  plasma-workspace

2 processes. Restarting them puts the new code in effect.
```

**Why a process keeps old code.** A running program loads its code, and the shared libraries it
uses, into memory; the kernel calls each loaded piece a mapping. After an upgrade, a process that
had the old shared library mapped keeps running it until it restarts. That is what makes
upgrading a running system safe, and it also means a security fix is not in effect for that
process yet.

**Where the answer comes from.** This command joins two exact sources:

- `/proc/<pid>/maps`, where the kernel marks a mapping whose file was deleted;
- `kpkg`'s file manifest, which says which package owned it.

**What counts.** Only an executable mapping (its permissions contain `x`, such as `r-xp`) of a
deleted file under `/usr`, `/lib*`, `/bin`, `/sbin` and `/opt` is considered. Two kinds of deleted
mapping are left out:

- A deleted shared-memory mapping (a memfd, `/SYSV`, `/dev/zero`) is normal.
- A cache or data file mapped for reading (`icon-theme.cache`, the MIME and font caches, a locale
  archive) is not code. Every install's index triggers rewrite those files under every running
  program.

So installing an application lists nothing. A replaced library or program, which always maps its
text executable, is still reported, and `kdos-notice` raises its log-out notice only for that.

Two cases have their own handling:

- A mapping no installed package owns is reported as `no installed package owns it` rather than
  guessed at.
- A process whose maps cannot be read (another user's, or one that exited during the scan) is
  skipped.

**Replaced or removed.** A process is told as running replaced code or removed code by the paths
of its deleted mappings. Each path is looked up in the process's own root (`/proc/<pid>/root`, so
a boxed process is looked up in its box's tree):

- The code is *replaced* when one of the paths names a file again, or a library's versioned name
  (`libssl.so.3.0.15`) does with a trailing version taken off (`libssl.so.3`).
- The code is *removed* when none does, as after `kdos update remove` of a program still open.
- A root that cannot be looked into counts as replaced.

A removed one is listed with `removed, no newer version` in place of its packages. `kdos-notice`
raises no notice for it, since there is nothing newer to restart into. The closing line asks for
a restart only of the replaced ones, and a list of removed programs alone ends by saying there is
no newer version to restart into.

A program whose update moved its files to another path, such as a new Python's
`/usr/bin/python3.13` beside a running `python3.12`, reads as removed.

**Options and limits.**

- The list stops at 256 processes and says so.
- `--quiet` (`-q`) prints nothing.
- `--json` prints
  `{"truncated", "processes": [{"pid", "comm", "exe", "replaced", "packages"}], "count"}`,
  `replaced` `true` or `false` as above, every listed process counted.

| Exit | Means |
|---|---|
| 0 | Nothing is running replaced code: no process is listed, or every listed one runs a removed program |
| 1 | At least one listed process runs replaced code, the list stopped at 256, or `/proc` is not mounted |
| 2 | Bad option |

### kdos privacy

```sh
kdos privacy                    # who has what, for a person
kdos privacy --json             # one line, now
kdos privacy --watch --json     # that line, and again at every change
kdos privacy mute|unmute <id>   # a microphone stream
kdos privacy stop <id>          # a camera or screen capture
```

`kdos privacy` says which programs have the microphone, the camera and the screen. It can also
mute a microphone stream and stop a camera or screen capture. The answer comes from PipeWire, the
service that carries sound and video between programs and devices, plus the kernel for a camera
opened without it:

| Device | In use when |
|---|---|
| Microphone | A running `Stream/Input/Audio` node exists, named by the process that owns it |
| Camera | A camera source (`v4l2` or `libcamera`) has an active link, named by the stream at the other end; or a process holds a `/dev/video*` open itself, which PipeWire never sees |
| Screen | A KWin screencast stream (a `Stream/Output/Video` node whose application, by binary or name on the node or its client, is `kwin_wayland`) has an active link, one entry per link, named by the stream that reads it, whether Spectacle, OBS or the desktop portal asked for it; or any other video source has an active link. A KWin stream read by the Plasma shell itself, the task manager's hover thumbnail, is left out (below). Another program's video output stream is not listed |

**Who is named.** Each user of a device is named with the box it runs in, taken from its cgroup
(the kernel's grouping of the processes that belong together) or, where the box has none, from the
`KDOS_BOX` its box's container sets, as `kdos hey` finds a window's box. The box matters because
"Firefox has the microphone" is a different sentence when Firefox is a box kept for one website.

Both need the process's pid on the host, and a node's `application.process.id` is not always it.
That is the pid the client gives of itself, and in a box with a PID namespace of its own, the
default for a pack box and a store box, it is the pid inside the box, which on the host belongs to
another process. So the process is found this way:

- By the client's `pipewire.sec.pid`, which the PipeWire server takes from the socket and the
  kernel gives as a host pid. That pid names the client itself only for a program that opened its
  own connection, so it is passed over in three cases:
  - it runs the PipeWire server's own executable (`/usr/bin/pipewire`, which `pipewire-pulse`
    links to). Every PulseAudio client reaches PipeWire through `pipewire-pulse`, so for those the
    server's pid is all it says;
  - the client is one the desktop portal opened (`pipewire.access` is `portal`).
    `xdg-desktop-portal` opens the connection for a screen cast or the camera and hands it to the
    application, so the pid is the portal's for every application it serves;
  - the process cannot be inspected: it has exited, or its `/proc` entry cannot be read.
- Otherwise by the pid the client claims, translated: the process whose `NSpid` line in
  `/proc/<pid>/status` ends in that number and that runs the binary the client names
  (`application.process.binary`, against its executable's name or its process name).

Where two processes match, or none does, the capture is listed with no box and a `pid` of 0 rather
than under a wrong one. The `pid` in the JSON is the host pid.

**Watching for changes.** `--watch` prints the line again at every change. The tray's privacy
lamps read it (see [Privacy lamps](plasma-shell.md#privacy-lamps)). It waits to be told about a
change where it can:

- It follows `pw-dump --monitor` rather than polling it.
- It runs the camera's file-descriptor scan on inotify, the kernel interface that tells a program
  when a file it watches is opened, closed, created or changed. An open or close of a
  `/dev/video*` node, or one appearing in `/dev`, rescans. The scan runs again a quarter second
  later for an opener whose descriptor was not yet listed.
- Where inotify cannot be set up the scan runs every half second instead.
- With no `/dev/video*` node the scan returns at once, so a machine with no camera never walks
  `/proc`.

**Window thumbnails are not screen captures.** The task manager's window thumbnails are KWin
streams read by `plasmashell`, and they are not a screen capture. So hovering a task does not
light the screen lamp and `stop` cannot target one.

The reader is taken to be the shell only on values the PipeWire server sets, never on what a
client says about itself. Its node's `client.id` must name a PipeWire client whose
`pipewire.sec.pid` (from the socket's peer credentials) runs the same file, by device and inode,
as `/usr/bin/plasmashell`, in no box.

These are all listed as screen captures under the name they give:

- a program that only names itself plasmashell (`application.name`,
  `application.process.binary`, `PIPEWIRE_PROPS`);
- a box's own plasmashell;
- a reader whose pid or executable cannot be read.

Other video sources, KWin's screencast source and cameras among them, are listed whoever reads
them, the shell included.

**Stopping a capture.** What `stop` does depends on the device:

- *A screen capture.* `stop` destroys KWin's stream node for it. KWin closes the screencast, so
  the program that asked is told: Spectacle stops and reports that the stream closed, and a
  program sharing the screen through the portal sees its session end.
- *A camera, or any other video source.* The source is shared, so `stop` destroys only the link
  that feeds the one stream. Its frames stop, and the program is not told.
- *A camera opened without PipeWire* cannot be stopped from here.

**Exit status.** The command exits 0. It exits 1 when PipeWire cannot be read or an action
failed, with the reason on standard error. It exits 2 on bad usage, which the tray takes as "stop
retrying".

### kdos cve

```sh
kdos cve [--json] [<port>]
```

`kdos cve` tells you which installed packages have a known security hole that a newer version
fixes. A CVE is the public identifier given to one known vulnerability. The check is offline
vulnerability tracking: nothing is scanned and nothing is fetched.

**What is compared.** Every installed package is compared against a pruned copy of the Alpine
security database. The copy is vendored into the image, which means it ships inside it, at
`/usr/share/kdos/secdb.txt` (override with `$KDOS_SECDB`). Alpine is the proxy because it also
builds on [musl](../06-reference/glossary.md#musl) from the same upstream releases.

**When a package is behind.** The comparison uses `kpkg`'s version comparator. A package is
behind in either of two cases:

- its version is older than the one Alpine records as fixing a CVE on the version's own branch;
- for a CVE that branch has no row for, its version is older than every recorded fix.

A CVE that a later branch also fixed is not counted against a version whose own release already
closed it. Details are in [Packaging](../03-architecture/packaging.md#vulnerability-tracking).

**Checking one port.** Name a port to check only that one. One name at most: a second, or an
option other than `--json`, prints the usage line and exits 2 rather than checking only the last
name given. On a system with no package database, the recipes in the ports tree are checked
instead.

**The report** gives:

- the database's date and age;
- each package that is behind a recorded fix, with the first three CVEs and a count of the rest;
- a summary line.

A database more than 180 days old is flagged, with the reminder that a newer one arrives with
`kdos-tools` (through `kdos update`) or that `KDOS_SECDB` can name another.

**Unknown is not clean.** A package is looked up under its own name, or under the name its recipe
gives in `secdb =`. One the database does not carry is **unknown**, never clean, and the summary
says how many are in that state. `--json` prints every finding with all its CVEs.

**Bundled copies.** A library a port compiles into its own binary is in no package database. So a
second file, `/usr/share/kdos/bundled.txt` (override with `$KDOS_BUNDLED`), lists each one as
`<port> <crate> <component> <version>`. Every row whose port is checked is looked up under the
component's name:

- a version behind a recorded fix is a finding named `<port>/<component>`;
- every row is listed under *bundled copies*, with the ones the database does not carry marked.

`--json` gives them as the `bundled` array.

| Exit | Means |
|---|---|
| 0 | Nothing known-vulnerable |
| 1 | At least one package is behind a recorded fix |
| 2 | No database at the expected path, a second port name, or an unknown option |

### kdos hardware

```sh
kdos hardware [--json] [--all]
sudo kdos hardware
```

`kdos hardware` lists the devices of this machine, each with its driver and whether it works. Run
it in a live session to see whether KDOS suits a computer before you install, or when a part of
an installed machine does nothing.

```text
  [ ok ] Wi-Fi: Intel Wi-Fi 6 AX200, driver iwlwifi
         wlan0 is on.
  [skip] Sound: AMD Audio Coprocessor
         It carries no sound of its own here; another device does.
```

It only reads. It asks nothing over the network and sends nothing.

**What counts as working.** A loaded driver proves nothing: a driver takes a device that it then
fails to start. So a device is said to work only when the kernel shows what it makes once the
device answers:

| Device | Works when |
|---|---|
| Wi-Fi | It has a wireless interface that is up and not switched off |
| Bluetooth | The controller has given its address, which it does only once its firmware is loaded |
| Ethernet | It has a network interface; the row says whether a cable is connected |
| Graphics | It has a render node, the file programs draw through. In a virtual machine with `virtio-gpu`, the host must also offer 3D |
| Sound | It has a card with a stream to play or record, or a MIDI port |
| Camera | A USB camera has a video node |
| Touchpad, touchscreen, keyboard, mouse | It has an input device |
| Storage | A drive is behind the controller |
| Battery | Its charge can be read; the row adds how much of its first capacity is left |

Everything else is not checked, and the row says so:

- a camera on the processor's own bus, which makes video nodes whether or not a picture can come
  from them;
- a mobile-broadband modem, which needs a SIM card;
- a VMware or VirtualBox VMSVGA virtual machine's graphics, whose driver does not say whether the
  host offers 3D;
- a fingerprint reader, which `libfprint` drives and not the kernel. The row says whether
  `libfprint` supports it.

**The verdicts.** Each is drawn at one of four levels, `doctor`'s three and `note`:

| Verdict | Level | Means |
|---|---|---|
| `works` | `ok` | Measured, as in the table above |
| `limited` | `note` | It works in part: a graphics card with a screen and no render node, or a virtual machine without 3D, where the processor draws |
| `off` | `note` | The radio is switched off, by software or by a key |
| `firmware` | `warn` | Its firmware is not installed; the row names the package |
| `no-driver` | `warn` | No driver runs it. The row says whether the kernel has none, or has one that is blocked or failed to start |
| `fault` | `warn` | Its driver is loaded and the device did not start |
| `unchecked` | `skip` | Nothing measured says either way |

**Missing firmware** is named only beside other evidence, because a driver lists the files of every
chip it supports. Either the kernel log says a load for this device failed, or the device does not
work and its driver lists files of a package that is not installed. The last line of the report
then says how to get it. With a network it is
[`sudo kdos firmware sync`](#kdos-firmware). With none it says to connect an Ethernet cable, or a
phone by its USB cable with USB tethering turned on, first.

**With and without root.** `kernel.dmesg_restrict` keeps the kernel log from a user, so without
`sudo` a failed load is not seen. The command says so on standard error, and a graphics card whose
driver may need a missing package is then not checked rather than working. The installation medium's
NVIDIA firmware (`firmware-nvidia-live`) counts as that package there.

PCI bridges, sensors, security keys and other parts with nothing to measure are left out; `--all`
lists them too. A device's own name is printed with any control character or invalid byte as `?`.

`--json` prints `{"devices":[…],"kernel_log":bool,"network":bool,"advice":text or null}`. Each
device has `kind`, `label`, `bus`, `id`, `ids`, `name`, `driver`, `verdict`, `level`, `detail` and
`port`; `ids`, `driver` and `port` are null when there is none. Four places read it:

- the Health page of System Settings, as its Devices section
  ([KDOS settings](kdos-settings.md#health));
- the This Computer page of the live medium's [welcome tour](plasma-shell.md#the-welcome-tour);
- the graphical installer's Welcome page ([kinstall](kinstall.md));
- [`kdos report`](#kdos-report).

| Exit | Means |
|---|---|
| 0 | A report, whatever it says |
| 1 | No device could be read |
| 2 | An unknown option |

A fault does not change the exit status: Welcome Center gives a page a failed command's error and
not its output, so the page would lose the report. A script reads `level` instead.

`$KDOS_FIRMWARE_SYSROOT` and `$KDOS_FIRMWARE_KVER` stand in for the machine in the self-test, as
for [`kdos firmware`](#kdos-firmware); here the first moves every path the command reads.

### kdos report

```sh
kdos report [--out FILE] [--root DIR]
sudo kdos report
```

`kdos report` gathers what a developer needs to look into a fault and writes it as one text file
to attach to a bug report.

- The file is written into your home as `kdos-report-<date>-<time>.txt`, with mode `0600`
  (readable and writable by you alone). `--out` names another path.
- Either name is always made new. A file already there under it is refused and left as it was
  (exit 1), so a link left in the home is never written through and `sudo kdos report --out`
  truncates nothing.
- The command's one line on standard output is the path it wrote. Everything said to you goes to
  standard error.

Each part of the file is under a `==== <title> ====` line. The parts are:

- `/etc/os-release`, `kdos version`, `kdos doctor --json` and `kdos hardware --json`;
- `kinstall --dump probe`, `kdos-bootctl status --json` and `/run/kdos/slot.json`;
- the kernel command line, `lspci -nnk` and `lsusb`;
- the last 400 lines of `dmesg` and of `/var/log/messages`, the last 200 of `/var/log/sddm.log`
  and the last 300 of your session's `~/.local/share/sddm/wayland-session.log`;
- for a failed install, the last 400 lines of the installer's `/var/log/kinstall.log`. Only the
  live session the install ran from has the log, so a report about an install is made there,
  before it restarts; on an installed system the part says so;
- for a failed update, `/var/lib/kdos/update.state` (the last outcome of each `kdos update`
  step), `kdos update check --json`, and the last 200 lines of the slot check's
  `/var/log/kdos-update-check.log` and of every failed source build's log in
  `/var/log/kdos-build/`;
- for a failed app install or launch, the last 200 lines of the newest store build log,
  `~/.cache/kdos-appbox/build-<id>.log`, then `podman ps --all` and the last 200 lines of
  `podman logs --latest`, run as you;
- the last 50 lines of every system service's `/run/kdos-svc.<name>.log` and every user service's
  log under `$XDG_RUNTIME_DIR/ksvc`;
- `kdos firmware sync --dry-run`.

Four rules apply to every part:

- A part that cannot be read says why in its place.
- A command that has not finished in 60 seconds is stopped and its part says so.
- Each part keeps at most its last 256 KiB.
- The whole file stays under 20 MiB, below the 25 MB an issue's attachment may be. A part that
  would take it past that is left out, with the line `(left out: <n> bytes would take the report
  past 20 MiB)`. The service logs come last because they are as many as the machine has, so they
  are the parts left out, and the install, update and app records are kept.

**Redaction.** A report is meant to be shared, so personal details are taken out. Before anything
is written, every part, its title included, has these replaced:

| Replaced | By | Found in |
|---|---|---|
| The user names and full names of the people in `/etc/passwd` (uid 1000 to 59999), your own, and sudo's caller | `<user>` | `/etc/passwd`, `$USER`, `$SUDO_USER` |
| Their home directories | `<home>` | the same |
| The host name | `<host>` | `/etc/hostname`, `uname` |
| MAC addresses | `<mac>` | any `aa:bb:cc:dd:ee:ff` or `aa-bb-…`, and any longer run of such pairs, such as a firewall log's `MAC=` field |
| IPv4 and IPv6 addresses, except `127.x`, `0.0.0.0` and `::1` | `<ip>`, `<ip6>` | any address, an IPv6 one ending in an IPv4 address (`::ffff:192.0.2.1`) included |
| Wi-Fi network names | `<ssid>` | NetworkManager's connection files (root only); from `nmcli`, the connection names, the network each Wi-Fi connection joins, and the networks in range from its last scan; and any value a line labels `ssid` |

Two kinds of name are treated differently:

- The shipped user and host name, `kdos`, are not replaced, since they say nothing about anybody.
- A name shorter than three letters is replaced only inside a home path.

Read the file before you attach it. A secret in a form not on this list, a password typed into a
log, say, is not recognised.

**With and without root.** Some logs can be read only by root, the administrator account, so the
report is fuller when you run it with `sudo`:

- **Without root**, a log only root can read is named with the advice to run `sudo kdos report`,
  and `dmesg` may be refused.
- **Under sudo** the report adds those parts, runs `kdos version` and `kdos doctor` as you against
  your session, reads your session's logs, and writes the file into your home, owned by you.

The Health page's Save Bug Report button runs it ([KDOS settings](kdos-settings.md#health)).

`--root DIR` reads the system's files under `DIR` instead of `/`, which is how the self-test runs
it on a fixture with planted secrets.

| Exit | Means |
|---|---|
| 0 | The file was written |
| 1 | The file could not be written |
| 2 | An unknown option |

---

## The system

### kdos update

```sh
kdos update [check [--json] [--out PATH] [--fetch]]
kdos update fetch [--from URL|DIR] [--binhost-only]
kdos update apply [--image | --binhost | --source]
                  [--acquire | --arm] [--mount] [--dry-run] [--root DIR]
                  [--in-place] [--progress FD]
kdos update install [--dry-run] [--prebuilt | --source]
                    [--build-deps=prebuilt|source] [--keep MiB]
                    [--root DIR] <port|group>
kdos update install [--dry-run] [--prebuilt | --source] --pending
kdos update install [--dry-run] --dev [--deps] [--root DIR]
                    <port|group>...
kdos update remove [--dry-run] <port>
kdos update removable [--json]
kdos update prune [--dry-run]
kdos update groups [--json]
kdos update notes [--json]
kdos update theme
```

`kdos update` updates the system, and installs host software that the image does not carry. This
section is long because the command does a lot. Most people need three things from it:

- `kdos update` on its own lists what is out of date.
- `sudo kdos update fetch` and then `sudo kdos update apply` take a newer release. On a freshly
  installed machine with two root slots the second command is `sudo kdos update apply --mount`
  ([Applying](#applying) says why).
- `sudo kdos update install <port|group>` adds one program, or a named set of them.

The commands that change the system need root, the administrator account, which is why they are
shown with `sudo`.

**Where newer software comes from.** Every package is built from a
[recipe](../06-reference/glossary.md#recipe), and a recipe pins its version: it names one exact
version. So what is newer arrives with the **ports tree**, the collection of every recipe, and
nowhere else. Every image carries the tree at `/ports`. It holds recipes only, with no source
tarball (the archive of a program's source code):

- every recipe and patch, and KDOS's own programs under `src/`;
- `shelves`, `sources.idx`, `buildonly`, `buildheaders` and `groups` (the groups `kdos update
  install` and the installer offer);
- the two books under `docs/` and their renderer under `script/book`;
- the stamp `TREE`, which names the commit and, for a release, its tag, and the release notes
  `RELEASE`.

**An update is two steps.**

*`fetch`* brings the newer tree and the lists of what the release offers:

- The tree arrives as one signed tarball, is verified against `/etc/kdos/keys/tree` and replaces
  `/ports` whole.
- The release's signed [release index](../03-architecture/packaging.md#the-release-index),
  `kdos-update.idx`, says where every file of its updates is.
- Through that index alone, two more things are fetched: the signed binary-host index (`PACKAGES`,
  `PACKAGES.sig`) into `/var/lib/kdos/binhost`, and the slot image manifest into
  `/var/lib/kdos/image/offer`. A [binary host](../06-reference/glossary.md#binhost), binhost for
  short, is a directory of prebuilt packages with a signed index.
- Each of the two is kept only with the size and hash the index gives, and only once its own
  signature verifies against `/etc/kdos/keys`, as the index's must.

*`apply`* puts the newer release into the inactive A/B slot. An installed disk with room for them
has two [root slots](../06-reference/glossary.md#root-slot), A and B, each a whole root filesystem.
One is running, and the update is written into the other. `apply` works in one of three lanes:

- The **image** lane writes the signed [slot image](../03-architecture/packaging.md#slot-images) of
  the release, when one newer than the running system is published.
- The **binhost** lane installs the prebuilt packages the
  [binary host](../03-architecture/packaging.md#the-binary-host) index names, for every package
  whose recipe now pins something newer.
- The **source** lane, only with `--source`, builds them on this machine.

The image lane comes first, because a slot image is the release as it was built and tested, written
whole. `--image`, `--binhost` and `--source` pick a lane by name.

A machine with one root, or the live medium (KDOS started from a USB stick or disc without
installing it), never takes the image lane, and `check` offers no image there:

- On an install with one root, a disk too small for two slots, `apply` prints `a slot image is on
  offer, but this machine has one slot; installing from the binhost` and installs into the running
  root from the binary host.
- On the live medium `apply` is refused unless `--in-place` is given. With it, as with `--in-place`
  anywhere, it prints `a slot image is on offer, but --in-place updates the running root;
  installing from the binhost`.

Discover drives the same two steps through [`kdos-sysupdated`](daemons.md#kdos-sysupdated), and
[Discover](discover.md#system-updates) is the graphical side.

**Where a port is looked for.** `/etc/kpkg.conf`'s default `PORT_REPO` names `/ports/core` and the
four areas of `/ports/src`. `PORT_REPO` can point at a checkout (a copy of the source repository)
instead.

- Each directory `PORT_REPO` names is searched for a port at `<name>/` and one shelf down at
  `<shelf>/<name>/`.
- The first directory holding a name wins.
- A tree that files one name twice inside one directory, or nests a port below its shelf, stops
  `check`, `apply` and `kdos cve` with both paths named, because either recipe could be the one
  that counts.

**The verbs.** The word after `kdos update` picks the job:

| Verb | Does |
|---|---|
| `check` | What is behind, what is offered and what went wrong; the default verb, read from what the last fetch left |
| `fetch` | Takes the newest signed ports tree, the binary-host index and the slot image manifest from the network |
| `apply` | Fills the inactive slot and makes it the next boot's candidate ([Applying](#applying)) |
| `install` | Puts one port, or a group, and what it lacks into the running root |
| `remove` | Takes out a port somebody installed, with the packages it brought |
| `removable` | Lists what `remove` would take, and what it would keep and why |
| `prune` | Empties the binary-host cache of the packages this root has installed |
| `groups` | Lists the tree's groups and what installing each would add |
| `notes` | Prints the release notes of the version running, and the `/etc` files an update kept from this machine |
| `theme` | Applies the accent in force again |

The rest of this section takes each verb in turn, then the detail of applying, of installing and
of development files.

**`check`** reports where the machine stands. It is the default when no argument is given; name it
to pass an option. It prints:

- each installed package whose version, then release, is older than its recipe's, and whether the
  binary host covers it (a package newer than its recipe, such as a local rebuild with a higher
  release, is not listed);
- a count of installed packages with no recipe here;
- the tree in place: `tree <commit> (<version>), <date> at <root>` for a tree that names its
  release, `tree <commit>, <date> at <root>` for one that does not;
- what is offered, and from which lane;
- the recorded problem, if any.

`check` asks no server: it reads what the last fetch left. With no `fetch` line in `update.state`,
as on a machine that has never fetched, it says so before the counts: ``no fetch is recorded yet:
`sudo kdos update fetch` (or `sudo kdos update check --fetch`) asks the release server``.

*When there is no binary-host index.* With no binary-host index on the machine, the `binhost:`
line names the one step that would get one. It takes the first of these that applies:

1. Something is behind and this is not the live medium. `kdos update apply --source` builds it,
   after the keys step of case 4 when the keys are why there is no index.
2. `update.conf` or `$KDOS_UPDATE_BINHOST` names an `http://` binhost. The line
   reads ``` `binhost =` in
   /etc/kdos/update.conf or $KDOS_UPDATE_BINHOST names an http:// URL, which kdos update refuses
   (curl --proto =https,file); name an https:// URL or a directory ```, because the fetch would be
   refused the same way.
3. The last fetch of the base named now found no binhost there. The line reads ``the last fetch
   found no binhost published at <base>; publish one there or name another with `binhost =` in
   /etc/kdos/update.conf``, because the fetch would find none again.
4. The keys are why there is no index. That is so when `/etc/kdos/keys` holds no key, when the last
   fetch of the base named now was refused over a signature, or when the index in place does not
   verify against the ring, the set of trusted keys (a `no-key` refusal once the ring holds keys
   again is left to the fetch). The line reads ``the
   keys in /etc/kdos/keys verify no signed index of this release; put this release's public keys
   there (kdos-release.pub, on the release page, and kdos-binhost.pub; /etc/kdos/keys on its ISO
   holds both), then `sudo kdos update fetch --binhost-only` ``, because the fetch alone would be
   refused the same way.
5. `update.conf`, `$KDOS_UPDATE_BINHOST` or the tree names a binhost. `sudo kdos update fetch
   --binhost-only` takes the release's signed index.
6. Otherwise the tree names no release, and `sudo kdos update fetch` takes a published tree that
   does. When the last fetch refused the published tree as older than this machine's, the line
   names only `binhost =` in `update.conf` instead.

*When the keys are the problem.* A recorded problem that is a refusal over the keys ends with the
same kind of step:

- A tree fetch refused for want of a key, or over its signature, ends with ``the keys in
  /etc/kdos/keys/tree verify
  no tree of this release; put this release's public key there (kdos-release.pub, on the release
  page and in /etc/kdos/keys/tree on its ISO), then `sudo kdos update fetch` ``.
- A `binhost-no-key` or `binhost-unverified` problem over a signature, when an index is in place
  and the `binhost:` line has not named the step, ends with the binary-host keys step of case 4.
  It ends with `sudo kdos update fetch --binhost-only` instead when the ring now holds keys and the
  refusal was `no-key`.

*When the index is from another address.* The index in place can come from another base: its
`ORIGIN` is not the base named now, as after `binhost =` changes and the fetch of the new base
found nothing. A warning line then says so:
`binhost: the index in place is from <origin>, not <base> that <update.conf, $KDOS_UPDATE_BINHOST,
the boot medium or this tree's release> names; the last fetch of <base>: <detail>; installs still read the index in
place`, where the detail is `the last fetch of <base> found no binhost there` or `no fetch of <base>
is recorded`. The index is kept, and `install` and `apply` keep reading it: it is signed by a
trusted key, and each package is still checked against this tree's recipe hashes.

*When there is one slot.* A machine with no inactive slot is offered no image. Its `image:` line
reads `slot image <version> is on offer, but this machine has one slot` (`but this is the live
medium` on the live medium), and the document's `offer`, `lane` and `image` describe the binary
host alone.

| Option | Does |
|---|---|
| `--json` | Prints the same as one document, the update document below |
| `--out PATH` | Writes that document atomically to `PATH`; implies `--json` |
| `--fetch` | Runs `fetch` first |

`check` exits 0 when the system is up to date, 1 when something is behind or an image is offered to
this machine, and 2 when nothing could be surveyed.

**`fetch`** downloads the newest published tree, checks its signature and installs it as `/ports`.
It then fetches the release index and, through it, the binary-host index and the slot image
manifest.

`--binhost-only` fetches only the release index and the binary-host index of the tree in place. It
takes neither a newer tree nor the image manifest, because a newer tree's packages are built
against a newer base than this one runs. The live medium and the installer fetch this way.

Each part checks its key before it touches the network:

- With no key in `/etc/kdos/keys/tree` the tree is not downloaded and `fetch` records `no-key`.
- With none in `/etc/kdos/keys` neither the binary-host index nor the image manifest is
  downloaded, and each records `no-key` on its own line.

When no binary host is named, or none is published at the address, `--binhost-only` exits 1 and
says why on standard error. A full `fetch` prints the same line with its own exit status:

- ``kdos update: no binhost is named: <root>/TREE names no release and /etc/kdos/update.conf has no
  `binhost =` line; `sudo kdos update fetch` takes a published tree that names its release``;
- ``kdos update: no binhost is named: <root>/TREE names no release, and the published tree is older
  than this machine's; name one with `binhost =` in /etc/kdos/update.conf``, when the published
  tree was just refused as older, so a full fetch would be refused again;
- `kdos update: no binhost is published at <base>`.

A release index or binary-host index that cannot be taken exits 1 and says why on standard error as
it happens. The text is the one `check` later reports on its `binhost-<code>` line:

| Message | Code | Means |
|---|---|---|
| `kdos update: the release index at <base> could not be downloaded` | `fetch-failed` | The download failed |
| `kdos update: the server at <host:port> did not answer` | `fetch-failed` | The connection was refused or timed out, on a machine with a default route |
| `kdos update: the download from <host:port> stalled: less than 1024 bytes a second arrived for 60 seconds` | `fetch-failed` | The server answered and then stopped. Every download of `kdos update` ends a transfer that slow, after curl's `--retry 2` has started it again twice |
| `kdos update: the network could not be reached for the release index at <base>` | `no-network` | A name that did not resolve, or a refusal or timeout with no default route in `/proc/net/route` or `/proc/net/ipv6_route` |
| the reason, followed by ` — it was not kept` | `unverified` | The index does not verify |
| `kdos update: no trusted key in /etc/kdos/keys can verify a release index` | `no-key` | No key to check it with |

An `http://` base is refused by curl, the program that does the downloads, before any connection,
because curl runs with `--proto =https,file`. The refusal is followed by `kdos update: binhost
takes an https:// URL or a directory; curl runs with --proto =https,file`. The state line `check`
reports carries the reason followed by `; binhost takes an https:// URL or a directory`, the
reason cut short where the two would pass 255 bytes.

The slot image manifest's outcome is printed last, as one of three lines:

- `slot image: <version>, signed by key <id>`;
- `slot image: none published; updates come from the binary host` when the release publishes none,
  which is not a failure;
- on standard error, `kdos update: slot image: <reason>` for a manifest that could not be fetched,
  was offline or had no key, with ` — it was not kept` after one that does not verify.

`fetch` exits 0 when the tree was installed or is already current, 1 when it was refused or failed,
and 2 when it was not attempted (not root, another update running, or `/ports` inside a git
checkout).

**`apply`** fills the inactive slot (the acquire) and makes it the next boot's candidate (the arm).
[Applying](#applying) below describes it in full.

One point belongs here. The world set is the list in `/var/lib/kdos/world` of the ports somebody
installed on purpose. A prebuilt apply (the binhost lane, and the world step after a slot image)
carries what the world packages run with, not what they were built with. Their dependencies are
cut by the index's `N:` lines from every package it installs at once, as a prebuilt `install` cuts
one port's, keeping every edge of a package built here. An edge is one "depends on" link between
two packages. `--source` keeps every edge.

**`install <port|group>`** puts one port and every package it lacks into the running root. It works
by one of two routes, `--prebuilt` (download a package that is already built) or `--source` (build
it on this machine). [Install routes and groups](#install-routes-and-groups) says which is the
default and what each records. Discover's ports helpers run it through `pkexec`, the program that
runs one command as root once the user is authorised. It exits 0 when the port was installed or
already was, 1 when it was refused or failed, and 2 on bad usage.

*The prebuilt route and its index.* `--prebuilt` takes the packages from the release binary host
that `fetch` keeps. A machine that has no index yet, such as a fresh install or the live medium,
fetches its release's index first, as `fetch --binhost-only` does. A dry run, which changes
nothing, names that command instead. With still no index the install is refused with `kdos
update: no signed binhost index is on this machine` and a second line:

- the no-binhost-named line of `fetch` above, when the last fetch found none named, or fetched
  from another base, and none is named now;
- ``<base> names a binhost the last fetch did not see; `sudo kdos update fetch --binhost-only`
  takes its signed index``, when `update.conf` or `$KDOS_UPDATE_BINHOST` has named one since, or
  names another than the last fetch's;
- otherwise ``kdos update: `sudo kdos update fetch --binhost-only` fetches the release's signed
  index``. This line is left out when the install's own fetch of the index was just refused, since
  that fetch has said why on the line before and running it again would meet the same refusal.

For an `http://` binhost each of the last two names the `https://` rule of `check`'s `binhost:`
line in place of the fetch. When the keys are why there is no index, as in case 4 of `check`, the
second line is `kdos update: ` and that keys step instead, whether or not the install fetched.

A package the signed index does not cover refuses the whole install, naming `kdos update install
--source <port>`.

*Build-only ports are left out.* Some ports are needed only to build a package, not to run it. The
prebuilt route can leave out the ports a package was only built with:

- When the tree carries `/ports/buildonly`, an edge into a port it lists is followed only where
  that package's whole-package stanza (its entry) in the index names the port on an `N:` line.
- An empty `N:` line drops every such edge, and a stanza with no `N:` line keeps them all.
- The port asked for always stays.

The image's tree and every published tree carry `buildonly`, and the published index an `N:` line
per package. So a prebuilt `wesnoth` takes `boost`, which its line names, and a prebuilt
`kcharselect`, whose line is empty, takes no CMake, Sphinx or pip.

`--source` cuts its order the same way, except that the port and every package the run builds
follow every edge. So a prebuilt `extra-cmake-modules` comes without Sphinx or the Python build
backends. A build first installs, prebuilt, each port of `/ports/buildheaders` (`xorgproto`,
`xcb-proto`, `wayland-protocols`, …) that a package it compiles against names and that is not
installed ([Building here](../03-architecture/packaging.md#building-here)).

*Space is checked before anything is downloaded.* Three measurements are made, and an install that
fails any of them is refused with exit 1. `--dry-run` prints its plan, then the same line without
its tail (`; nothing was downloaded` and the like), and exits 1 too.

1. **The download cache.** The bytes to fetch are compared with the free space where the cache is:
   `kdos update: the packages to download take <size> and <cache> has <size> free; nothing was
   downloaded`.
2. **The root the packages go into** (`--root DIR`, or `/`). What is needed there is the sum of
   three things:
   - the packages' installed sizes, from their index stanzas' `I:` lines
     ([the index](../03-architecture/packaging.md#the-binary-host)), counting the build tools and
     other packages a building run installs prebuilt first;
   - the downloads, when the cache is on the same filesystem;
   - 128 MiB kept free, or the `--keep` MiB given.

   That is compared with what an ordinary user may still write there, the blocks reserved for root
   left out. Development files restored to packages already installed count only as downloads.

   The refusal is `kdos update: the packages take <size> once installed and <root> has <size> free;
   nothing was downloaded`, or `… once installed and their downloads <size> more in <cache>, and
   <root> has <size> free; …` when the cache shares the root.

   A group is measured whole before its first member (its members' run-time closure less what is
   installed; a closure is a package with everything it depends on, directly or through another
   package). One that does not fit is refused once, with the line ending `; nothing in <group> was
   downloaded` (`; <group> does not fit` under `--dry-run`), so members that each fit cannot fill
   the root between them.

   Each package of the closure is found in the index under the build's recorded environment,
   `/etc/kdos/chroot.env` of the root being written. That is what each member's own install
   matches under. With no such file, the caller's environment is used. While that file exists,
   matching under the installer's or a terminal's environment would find no stanza, and every
   group would fit.

   A stanza without `I:` adds nothing, and an index without any is checked for its downloads alone.
3. **The build directory**, for a run that builds. An estimate of the room its builds need in
   `kpkg`'s work directory is compared with the free space there, once before anything is fetched
   and again once every source is.

   The estimate is six times the source archives of the largest build, plus each other distinct
   archive once, plus 512 MiB once a run. An archive not yet on the machine counts at the size
   `kpkg fetch --size` reads where it would be downloaded (see
   [Building here](../03-architecture/packaging.md#building-here)).

   The refusal is `kdos update: building <ports> needs about <size> in /var/cache/kpkg/work and the
   root has <size> free; nothing was downloaded` (`; nothing was built` at the second check).
   `--dry-run` prints the estimate as `build-space <bytes>` after its total.

   An archive no server gave a size for counts nothing, and the dry run names it on standard error:
   `kdos update: the size of <n> source archive(s) (<files>) is not known until they are
   downloaded; the space is checked again after the download`.

*When a build fails.* Every build an install starts runs under `KPKG_CLEAN_FAILED=1`, so a failed
one removes its work directory, and the failure line says why:

| Line | When |
|---|---|
| `kdos update: <port> did not install: the root filled up while building it (<size> left), and its work directory was removed` | The work directory's filesystem had 64 MiB or less, or under 1%, left as the build failed. When a dependency's build did, the line reads `while building <dep>, which it needs (<size> left), and the work directory of <dep> was removed` |
| `kdos update: <port> did not install: its build failed; the log is above` | Any other failed build |
| `kdos update: <port> did not install; the log is above` | The build succeeded and the install after it failed; `: the root is full (<size> left); the log is above` when the root is full |

With `KDOS_UPDATE_LOG` set, as `kdos-ports-builder` sets it to the file it keeps the run's output
in, each `the log is above` reads `the build's log is in <file>`.

The line is about that port only: what the run installed before it stays installed. A build that
is stopped or killed removes nothing, and `/var/cache/kpkg/work/<port>` stays until it is deleted
or the port is built again.

*Downloads.* A connection that stalls fails the install rather than holding it, and Discover's
transaction, for ever:

- Every package download ends when less than 1024 bytes a second arrive for 60 seconds.
- curl retries twice. A package that still stalls part way is kept as a cut download, which the
  next run continues: `kdos update: <file> stalled at <n> of <size> bytes: less than 1024 bytes a
  second arrived for 60 seconds; nothing was installed — run the same command again to continue the
  download` (`pressing Install again continues the download` under Discover).
- On the live medium each package file and its `.sig` are deleted from the cache once the package
  is installed, because the cache is in the same RAM overlay as the root it was unpacked into.

*What is installed, and what is recorded.*

- An install never rebuilds an installed package. A port installed by the other route is
  installed again, alone, by the route asked for.
- A dependency already installed and older than its recipe refuses the install, because the new
  package is built against the newer one and the system update comes first.
- A port already installed is still recorded in the world set, unless it is a package of the
  image as `remove` reads it. An install of a package of the image prints `<port> is already
  installed` and writes no world line, and one installed again by the other route writes none
  either. So the package stays the image's and leaves with the system version.
- A group name installs each of its members in turn as the port it is, and records only the
  members it adds ([below](#install-routes-and-groups)). When its dependencies come prebuilt it
  needs the index in place first, and with none the group is refused once. The first member that
  finds the binhost gone ends the group. `build-tools` ends by restoring the development files a
  compiler needs.

| Option | Does |
|---|---|
| `--prebuilt`, `--source` | Pick the route; `--source` builds the port here ([below](#install-routes-and-groups)) |
| `--build-deps=prebuilt\|source` | For a source install, whether the dependencies the machine lacks are downloaded or built |
| `--keep MiB` | What the root keeps free past the install, in place of 128 MiB, for the root and for each member of a group alike. The installer passes the swap file's size on top, so the groups it installs before the swap file is made cannot take its room. A word that is not a whole number of MiB up to 16 TiB is a usage error, exit 2 |
| `--root DIR` | Install into a root that is not running; prebuilt only |
| `--pending` | Install what the installer recorded and could not install. When dependencies come prebuilt, a refused index fetch, or one that finds no index to take, stops it after the first group and leaves the rest pending ([below](#install-routes-and-groups)) |
| `--dev` | Install installed ports again whole, bringing back the development and documentation files the image's `FACETS=run` left out ([Development files](#development-files)) |
| `--dev --deps` | The same, and for what a build against them compiles against too |
| `--dry-run` | Decide everything, change nothing, print the plan |

**`remove <port>`** undoes an install. It takes a port somebody installed out of the running root,
with the packages it brought. Each goes by `kpkg remove`, which also takes it off the world set and
the origin record so the next update does not install it again. Discover's `kdos-ports-helper
remove` runs it through `pkexec`.

- *What it brought.* A package the port brought is one that meets all of these:
  - it has a line in `/var/lib/kdos/origin` (which an install writes);
  - it is outside the world set and not of the running image;
  - a package being removed depends on it, or one it brought does;
  - only packages being removed depend on it.

  The set is the largest that holds, so packages an install brought that depend on each other in a
  cycle go together when nothing else needs them. Each package is removed before what it depends
  on.
- *What is the image's.* A package of the image is one with no origin line, or one whose database
  entry the root's image record `/var/lib/kdos/image/MANIFEST` names. So a package that keeps an
  install's origin line after a newer image ships it stays. A slot written by packages has no
  image record, and its origin lines decide.
- *Refusals.* Before anything changes, and with exit 1, it refuses three things:
  - a port that is not installed (`kdos update: refused: <port> is not installed`);
  - a package of the image, whether or not it has a line in `/var/lib/kdos/world` (`… is part of
    the system: it came with this version of KDOS or with a package that needs it, and leaves with
    the system version`);
  - a port an installed package depends on (`… is needed by <pkg>, which is installed`).

  "Depends on" is read as for `removable` below.
- *The cache.* After the removals, the package file, `.sig`, cut download and delta of every
  package that is not installed leave the binhost cache `/var/lib/kdos/binhost`: the removed
  packages', and any an interrupted install or an earlier removal left. A file the current index
  names as the base of a delta to an installed package stays. While `update.state` records a slot
  acquired by `apply --acquire` and not yet armed, only the files of the packages this removal took
  go, since that slot's packages are not installed here.

`--dry-run` prints `remove <pkg>` for each package the removal would take, the port first, and
changes nothing. Without it the removal needs root, takes the update lock and decides again under
it. It exits 0 when the port was removed (or would be), 1 when it was refused or failed, and 2 on
bad usage.

**`removable`** shows what you could remove. It prints, one a line, the installed world packages
that are not of the image and that no installed package depends on: what `remove` takes. Then come
two lists, each under its heading line and each printed only when it is not empty:

- `kept, needed by an installed package:` each other installed world package not of the image, as
  `<pkg> (needed by <an installed package that depends on it>)`. A package built here keeps its
  recipe's build dependencies, so after `install --source kcolorchooser` the `cmake` and `ninja` it
  brought are listed as `(needed by kcolorchooser)`.
- `left by removals:` each package with an origin line, outside the world set and not of the
  image, that nothing installed outside that list depends on, such as what an install that stopped
  part way added. `remove` takes each by name, with what it brought.

*How "depends on" is read.* kpkg's database records no dependency edges. So each installed
package's recipe in the tree in place gives them, read as the solver reads them and cut as a
prebuilt install cuts them:

- An edge into a port `ports/buildonly` lists is kept only when the package's stanza in the
  verified binhost index names that port on its `N:` line, carries no `N:` line, or is for another
  version or release than the one installed. So a package that only compiled against a build-only
  port does not hold it.
- A package built here (origin `source`) keeps every edge of its own recipe, since an update builds
  it here again. So the build dependencies it names stay with it and go with its removal.
- With no verified index, or a tree without `ports/buildonly`, every recipe edge holds.

`--json` prints `{"removable":[...],"needed":{"<pkg>":"<an installed package that depends on
it>"},"left":[...]}`. `needed` holds the installed world packages not of the image that are not
removable, and `left` the packages left by removals. Discover's backend reads it at each refresh.
The command exits 0.

**`prune`** frees disk space by emptying the binary-host cache, `/var/lib/kdos/binhost`. Every
`fetch` of a binhost index already removes the files that index does not name, so the cache holds
at most one release's packages. But it keeps every package an install or an apply downloaded,
which is the whole world set after an A/B apply from the binhost. `prune` removes, with each one's
signature and any cut download:

- a package installed on this root at the version the index names, and a delta to such a package;
- an older package that is only the base of a delta to one;
- a file the index does not name.

What stays is what an install or an apply here would still read: a package not installed, or
installed at another version.

The cost is a later download. A delta a next release publishes from a removed package fetches the
whole package instead, and `install --dev` downloads the package again.

- With no index in place it removes nothing and says so.
- Each file is printed as it goes, then the count and the size freed.
- `--dry-run` lists them and removes nothing, and needs no root. Without it the verb needs root
  and takes the update lock.
- It exits 0 when done, 1 when not root or locked, and 2 on bad usage.

**`groups`** lists every group of the tree's `groups` file. For each it says:

- whether all of it is installed;
- how many of its members are not;
- how many packages installing it would add;
- their download size, with the signed binary-host index in place and every one of those packages
  prebuilt.

With no index it first prints `no binhost index here, so no sizes:` and the step `check` names.

`--json` prints an array of `{"id", "title", "ports", "installed", "missing", "packages",
"binhost", "size"}`. `size` is `null` when no size can be given.

`binhost` is `false` when all three of these hold: no index is in place, nothing names a binary
host for the tree (no `binhost =` in `update.conf`, no `$KDOS_UPDATE_BINHOST`, no release-named
`TREE`), and no refresh can name one. No refresh can name one in any of these cases:

- the `binhost` line of `update.state` says `no binhost is named for this tree`;
- its `fetch` line says the published tree is older than this machine's;
- `kdos-bootctl` says this machine has no second slot (a refresh there is `fetch --binhost-only`,
  which takes no tree).

It is `true` otherwise, including a tree a refresh may yet give a name. The command exits 0.

**`notes`** prints the release notes of the slot this boot runs, `/ports/RELEASE`.

- Every image carries the file, copied from `ports/RELEASE` of the checkout it was built from, and
  every published tree (`kdos-ports.tar.xz`) carries the tag's.
- The image build and `ports/publish --release` both refuse a missing one or one over 16 KiB, the
  most `notes` reads.
- The welcome tour's What's New page reads it.

The plain output's first line is `KDOS <version>`, followed by `, updated from <previous>` or `,
went back from <previous>` in the two cases below, and by nothing on a fresh install. After the
notes it lists the `/etc` files that kept this machine's copy, each with the new default beside it
as `.kdos-new`, under `Kept from the system this one was updated from`; nothing when there are
none. `--json` prints `{"version", "previous", "went_back", "live", "notes", "kept"}`:

| Key | Holds |
|---|---|
| `version` | The version running |
| `previous` | The version the other slot holds, when this boot came from it or went back from it; `""` when it is neither: a fresh install (the installer records both slots alike, so the other slot holds this version or tree), the live medium, and an other slot that is `armed`, `incomplete` or `empty` |
| `went_back` | `true` when this slot is the older one: the other slot's last trial ended unconfirmed (`kdos-bootctl status` reports it `failed`, which counts even when its tree is this slot's, as for a release rebuilt from the same commit), or its tree is later than this one's, a newer version left by picking this one by hand |
| `live` | `true` on the live medium, which has no slots |
| `notes` | The notes, as Markdown |
| `kept` | The lines of `/var/lib/kdos/etc-kept`, each an `/etc` path whose new default sits beside it as `.kdos-new`, which `kdos-bootctl settle` writes at boot (see [Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc)); `[]` when there are none |

`notes` exits 1 with no document when the slot carries no notes.

**`theme`** applies the accent in force again, exactly as `kdos theme <accent>` does, so the
copies under `$HOME` are regenerated from artwork an update replaced.

**Where a tree comes from.** `fetch` reads `kdos-ports.tar.xz` and `kdos-ports.tar.xz.sig` from the
first of these that is set:

1. `--from URL|DIR`;
2. `$KDOS_UPDATE_TREE`;
3. `tree =` in `/etc/kdos/update.conf`;
4. the latest KDOS release on GitHub, `https://github.com/kunaldawn/kdos/releases/latest/download`.

A value with no scheme (no `https://` in front) is a directory holding the two files, such as a
USB stick. Only HTTPS or a local path is read, and no redirect to plain HTTP is followed.

A download of either file is cut short when it gets no answer in 30 seconds, or when less than 1024
bytes a second arrive for 60 seconds. It is tried twice more and then fails as `kdos update: <url>
timed out: the server did not answer in 30 seconds, or less than 1024 bytes a second arrived for 60
seconds` (`fetch-failed`). On a machine with no default route it is `no-network`.

The tree is trusted by its signature:

- `ports/publish --release` makes both files and signs the tree with the release key. The image
  trusts that key because the build put its public half in `/etc/kdos/keys/tree`.
- An image built without a release key has none there. On it `fetch` stops before the network
  with ``no trusted tree key in /etc/kdos/keys/tree: this image can verify no published tree;
  `kdos update apply --source` builds from /ports``: the tree the image carries is the only one it
  can use. An image with no key in `/etc/kdos/keys` fetches no release index either, so `fetch`
  there reaches no network at all.
- Nothing is unpacked before the signature verifies.

Which tree is taken:

- A tree whose `TREE` stamp is older than the installed tree's is refused.
- The same commit is reported as current (`the ports tree is current (<commit>)`), unless the
  installed one names no release and the published one does (see the binary host, next).
- The signature is downloaded first. One that matches the installed tree's byte for byte (kept as
  `/var/lib/kdos/update.state.sig`) is reported as current without downloading the tree, again only
  once the installed tree names a release.

The old tree and the new one change places in one rename. On the live medium `/ports` lies in the
overlay's read-only lower layer, which cannot be renamed, so there the old entries are removed and
the new ones moved in one at a time.

**Where the binary host comes from.** The binary-host index and its packages are read from the
first of these that applies:

1. `binhost =` in `/etc/kdos/update.conf`;
2. `$KDOS_UPDATE_BINHOST`;
3. for a tree whose `/ports/TREE` names its release with a `version <tag>` line, the
   [offline media](../03-architecture/packaging.md#the-offline-media) when a `kdos-update.idx`
   there names that same `<tag>`: the boot medium's `/mnt/iso/sources/binhost`, then a mounted
   stick's or disk's `sources/binhost` or application volumes;
4. for such a tree otherwise, `https://github.com/kunaldawn/kdos/releases/download/<tag>`.

An image built from a clean checkout of a tagged commit names its release that way, and so does
every published tree, so either finds its binary host with no configuration. Any other image's
`TREE` names only its commit. There prebuilt installs need `binhost =` or `$KDOS_UPDATE_BINHOST`,
or a `fetch` of a published tree.

When the published tree is the same commit as an installed one that names no release, `fetch`
installs it in place of `/ports` (`<root> now holds tree <commit> (signed by key <id>)`), so the
next run finds the release. A same-commit tree counts as current only once the installed one names
a release.

**The update document.** `check --json` prints, and `check --out` writes, one line of JSON (a
text format that programs read). It is the document `kdos-sysupdated` serves Discover from,
`kdos-notice` watches and the System Versions page reads.

| Keys | Hold |
|---|---|
| `behind`, `orphans`, `packages` | What is older than its recipe, each with `binary`, whether the binary host covers it; installed packages with no recipe |
| `tree`, `version`, `date` | The tree in place, the version it is, and the day (UTC) its commit was made, or the offered image's when the lane is `image`; Discover shows it as the release date |
| `installed` | The version this system says it is |
| `covered`, `uncovered`, `size` | How much of `behind` the binary host covers, and the bytes still to download; a package whose origin is `source` counts as covered, since the update builds it here |
| `builds` | How many of `behind` the update builds here rather than downloads |
| `offer`, `lane` | The version an update would make this system, and from where: `image` or `binhost` |
| `signed_by`, `verified`, `binhost`, `image` | The key that signed what is offered, when it was verified, and where the index in place (its `ORIGIN`) and the image come from |
| `binhost_base` | The binary host named now: `binhost =` in `update.conf`, `$KDOS_UPDATE_BINHOST`, the boot medium's binhost of the tree's release, or the tree's release; `null` when nothing names one. A `binhost-` problem is about this base, and so is an apply problem whose `detail` begins with `binhost/` or names the binhost index; Discover names it in its warning |
| `channel`, `notes`, `checked` | The tree source in effect, the tree's release notes, and the time of this check |
| `dropped` | The packages of the world set the tree has no port for, each a name: nothing updates them and a slot image is written without them. Discover says so when no problem is reported; the human form's `dropped:` line names the same |
| `problem`, `detail` | The worst recorded problem |

It answers in JSON even when it cannot answer: no tree is `"behind":0` with
`"problem":"no-tree"`.

A prebuilt package is offered only when the whole set is prebuilt. `kpkg`'s three equality tests
(architecture, build-configuration hash, recipe hash) decide each package. One that fails them
refuses the binhost lane with `N packages need a source build`, because a slot half from the binary
host and half from a compiler is a slot nobody tested. `check` runs the same tests against the
cached index, so what it offers is exactly what `apply` will take.

**What went wrong is recorded.** `fetch` and `apply` write their outcome to
`/var/lib/kdos/update.state`, so a failure is still there to read after the command has ended.
`check` reports the first problem it finds, in this order, worst first:

1. `no-tree`.
2. The last fetch's `no-key`, `no-network` or `fetch-failed`. These cover the release index too:
   one no key in `/etc/kdos/keys` could verify (`no-key`), one that did not verify, or a file other
   than the one the release index names.
3. The binary host's `binhost-no-key`, `binhost-no-network`, `binhost-fetch-failed` or
   `binhost-unverified`; and `binhost-absent` when the last fetch found no binary host published at
   the base that `update.conf` or `$KDOS_UPDATE_BINHOST` names, or that the tree's release names
   while the index in place came from another base.
4. The slot image's `image-no-key`, `image-no-network`, `image-fetch-failed` or
   `image-unverified`.
5. The last apply's `needs-source`, `no-space`, `unverified`, `no-network`, `fetch-failed`,
   `build-failed` or `slot-check-failed`. An image the slot has no room for is `no-space`. A
   package file that did not download is `fetch-failed`, and one whose hash is not the one the
   signed indexes name is `unverified`. A filled slot that failed its `kpkg check` is `slot-check-failed`, whose sentence names the slot and the packages the check found
   damaged. None of the four is `build-failed`.
6. Last, the fetch's `fetch-failed` that refused the published tree as older than this machine's.
   That refusal is no cut-off: the machine is ahead of the release, so it ranks below every other
   problem and never hides a binary-host one.

Each binary-host result is kept with the base it was fetched from (the `binhost-at` line of
`update.state`). A result for a base other than the one `update.conf`, `$KDOS_UPDATE_BINHOST` or
the tree names is not reported, so no problem line names an address that is not configured. A
machine with a tree and no package database reports `no-database` and exits 2.

The document is kept fresh without anyone asking:

- The nightly timer (`/etc/kdos/timers.d/10-update-check.timer`) runs `kdos update check --out
  /var/lib/kdos/update.json`, which reads only what is already on the machine and fetches nothing.
- `kdos-sysupdated`'s `CheckNew` fetches at most once an hour, and the binhost index again when a
  stick was mounted or taken out.
- `fetch` and `apply` rewrite the document when they finish.

#### Applying

`apply` is the step that puts an update on the disk and sets the machine to start it at the next
boot. It is two halves, because Discover shows progress for the first and not the second.

**The acquire** (`--acquire`) does all the long work:

- It downloads, writes or installs the update into the inactive slot.
- It runs [`kpkg check --all --root`](../03-architecture/packaging.md#checking-an-installed-root)
  over the slot, with this machine's pack store bound over its `/var/lib/kdos/packs`, as the slot's
  own `fstab` binds it at boot.
- It records the slot as acquired.

The check prints its faults and its summary line. Every line, each `config` and `unowned` file
included, is in `/var/log/kdos-update-check.log`. A slot with a missing file, or a changed one
outside `/etc`, is not acquired. Edited configuration under `/etc` is counted and does not stop it.
A slot that fails the check is disarmed and marked incomplete, and the run fails with ``slot <x>
failed `kpkg check` on <packages>``, naming each package with a fault; `update.state` records
`slot-check-failed`.

A slot that is only half written must never be started. So a slot an earlier `try` armed is
disarmed before its first byte is rewritten, and every lane then runs `kdos-bootctl unfill <slot>`.
A slot the acquire stops writing is therefore marked incomplete: `kdos-bootctl` reports it so,
refuses to `try` it and leaves it out of the boot menu until the arm's `deploy` clears the mark. If
the mark cannot be written the run fails with `slot <x> could not be marked as being written` and
nothing is written.

**A slot left incomplete is checked first.** A slot an earlier run stopped writing, or one that
failed its check, may still hold a damaged file in a package that is not behind, and no install of
the next run would replace it. So the binhost and source lanes run the same check on such a slot
before they plan anything. They print `slot <x> was left incomplete; checking it before it is
written again`, then, when the check fails, ``slot <x>: `kpkg check` finds N package(s) damaged
(<packages>); installing it/them again``. Each of those packages joins the run at the version the
slot holds and is installed again by its route, prebuilt from the binary host or built here, after
the packages that are behind. A damaged package the tree has no port for is left, and the check
after the fill fails on it again. `--dry-run` checks nothing; it prints `slot <x> was left
incomplete: without --dry-run it is checked first, and every package the check finds damaged is
installed again`. The image lane writes every file of the slot and runs no such check.

**The arm** (`--arm`) takes only a slot an acquire of this tree or image filled. It does five
things:

- It carries this machine's configuration and state into the slot, so a password or a network
  changed after the download is in the slot that boots.
- It copies `/ports` into the slot unless an image brought its own.
- It records its version in the slot's `/etc/kdos-release`.
- It runs `kdos-bootctl deploy` to put that slot's kernel on the EFI system partition (ESP), the
  partition the machine's firmware starts from, every time.
- It runs `kdos-bootctl try` to make the slot the candidate for the next boot.

**The version a slot records.** The version a slot filled from a tree records has the form the
image build gives its own record, so the two slots read alike in System Versions and on the logout
screen:

- A tree that names its release gives that name without its tag's `v` (`0.3`).
- Any other tree gives the slot's `os-release` `VERSION_ID` (the running root's when the slot has
  none) with `+` and the tree's commit as its `TREE` file records it, twelve characters
  (`0.3+4dc1f7f826a3`: an image's own tree carries the image build's short hash, so both slots name
  the commit alike).
- A slot filled from the running root's own tree (the commit its `/etc/kdos-release` names as
  `TREE`), when that tree names no release, takes the running root's `VERSION` and `BUILD_ID` as
  they stand, `-dirty` included, so the two slots of one tree read alike. A tree that names a
  release keeps that name even at the running root's commit.
- A tree records no dirty state of its own, so a slot of any other tree never carries `-dirty`.
- A slot filled from an image records the version the image's manifest names.

**Running both halves, and mounting the slot.** `apply` with neither `--acquire` nor `--arm` runs
both, which is what a person types.

`--mount` mounts the inactive slot itself at `/run/kdos/slot-<x>` (`kdos-sysupdated` passes it).
Without it the slot must already be mounted, which on a freshly installed A/B machine it is not, so
the command to type there is `sudo kdos update apply --mount`.

A dry run mounts nothing:

- `--dry-run --mount` on an unmounted slot prints `dry run: slot <x> (<uuid>) is not mounted;
  without --dry-run, --mount mounts it at /run/kdos/slot-<x> and installs the candidate there` and
  exits 0.
- An unmounted slot cannot be read, but the boot state's `unfilled` mark can. When it names the
  slot, the line is `dry run: slot <x> (<uuid>) is not mounted, and an update stopped while writing
  it; without --dry-run, --mount mounts it at /run/kdos/slot-<x> and finishes it: what it lacks is
  installed, and a slot that then holds the version running is made complete again without a
  trial`, and the refusal without `--mount` adds `; an update stopped while writing it, and --mount
  finishes it`.

Two situations stop an apply before it writes:

- On a [trial boot](../06-reference/glossary.md#trial-boot), a boot of an updated slot before it
  is confirmed, the inactive slot is the confirmed one, the way back, and nothing is
  written into it.
- On the live medium, which `kdos-bootctl status --json` reports as `"live": true`, `apply` is
  refused with `this is the live medium: what an update installs here is gone at the next restart
  unless a persistence store keeps it. Install KDOS to update it, or pass --in-place to update this
  session anyway`, because its root is an overlay in RAM. `--in-place` updates the session anyway.

**The three lanes.** This table says what `apply` does in each lane:

| Lane | What `apply` does |
|---|---|
| Image | Writes the signed slot image into the slot with [`kdos image unpack`](#kdos-image)'s synchroniser, seeded from the running root, so only what changed is downloaded. A slot image is the base alone, so the world set follows it: every world package and each dependency it lacks goes into the slot from the same release's binary host, or is built there when its origin is `source`. The detail is under the table |
| Binhost | Takes each package by the route its [origin](#install-routes-and-groups) records. A prebuilt one has its file and delta fetched and checked against the signed index and is installed under `KPKG_REQUIRE_SIG`. A `source` one has its sources fetched and is built with `kpkg install`. Every file and source is fetched before the first install, and all of it is installed inside a chroot of the slot, dependencies first. Into a slot, what the running root keeps whole is installed whole there, as in the image lane. Only the prebuilt packages need the index; one it does not cover refuses the lane |
| Source | Fetches every source with [`kpkg fetch`](../03-architecture/packaging.md#fetching-sources-on-a-machine), from the `sources-<N>` archive first, then upstream, before it builds anything. It then builds and installs each package with `kpkg install -f` in a chroot of the slot, so every package compiles against the slot's own libraries. The chroot has `/proc`, `/sys`, `/dev`, the ports tree, the source cache and `/etc/resolv.conf` bound in, each a slave of the running root's mounts, so unmounting them leaves the running system's `/dev/pts`, `/sys/fs/cgroup` and efivarfs in place. Hours on a large set |

A [chroot](../06-reference/glossary.md#chroot) runs a command with a chosen directory as its root
directory. Here that directory is the slot, so the packages are installed and built inside the new
system and not the running one.

*The image lane in detail.* Five further points apply to the image lane:

- **The slot must have room.** Before anything is written, `apply` adds up what the
  image and the packages that follow it need, less what they replace in the slot. It prints `the
  slot will hold N of image; it has M free, counting what the image replaces`. When that does not
  fit with 128 MiB to spare, it is refused as `no-space`, with both sizes and `nothing was
  written`.
- **What the binary host must cover.** Before the slot is written every world package and its
  dependencies are walked, under the release's build configuration (the `B:` of the signed index's
  header, which the slot's own `chroot.env` holds once the image is written). One by the prebuilt
  route that the binary host does not cover refuses the image lane with `N package(s) of what was
  installed on purpose is/are not in release X's binhost (…)`, nothing written.
- **Packages the tree has dropped.** A world package the tree has no port for is printed as `left
  out: … (…); the slot is written without it/them`. The slot is written without it, and the slot
  lists it in `/var/lib/kdos/dropped`. Its world line stays.
- **Interrupted downloads.** A bundle download that is cut off or stalls is continued from the byte
  it reached with a Range request, and three tries in a row that bring nothing end the run.
- **What the running root keeps whole follows too.** Under `FACETS=run`, a package with
  development or documentation files and no [facet record](#development-files), as `install --dev`
  or a build here leaves one, is installed whole in the slot. The world step does it when it
  installs the package, and it is done again whole after the world step when the image brought the
  package stripped. It comes prebuilt or is built here again, by its origin. One by the prebuilt
  route the binary host does not cover refuses the lane before the slot is written, with `N
  package(s) this system keeps whole is/are not in release X's binhost (…)`, and `--dry-run` lists
  each as `<pkg> kept whole: <file>` or `built here again`. A machine with neither a world set nor
  a package kept whole has no such step.

*Builds during an apply.* Every package `apply` builds, in any lane, is built under
`KPKG_CLEAN_FAILED=1`, as an [install](#install-routes-and-groups) builds. A failed build removes
its work directory and prints the `<port> did not install: …` line that says whether the root
filled up.

The binhost and source lanes check the room their builds need as an install does, before anything
is fetched and again once every source is:

- A run that does not fit is refused with `kdos update: building <ports> needs about <size> in
  /var/cache/kpkg/work and the root has <size> free; nothing was downloaded` (`; nothing was built`
  at the second check, `the slot has` when the builds run in the other slot), exit 3, the slot
  untouched.
- After a slot image has been written the same line is a failure, exit 1.
- `--dry-run` prints `build-space <bytes>` after its plan when the lane builds anything, and the
  same refusal without the tail.

| Option | Does |
|---|---|
| `--image`, `--binhost`, `--source` | Pick the lane. With none of them an image on offer is taken where there is a slot (or a `--root`) to write it into; with one root, or `--in-place`, it is passed over with one line and the binhost lane runs, while `--image` there is refused with ``a slot image is written into the inactive A/B slot, and this run has none; `kdos update apply --binhost` installs into the running root`` |
| `--acquire`, `--arm` | Run one half |
| `--mount` | Mount the inactive slot itself |
| `--dry-run` | List what would be fetched and installed; needs no root |
| `--root DIR` | Install into `DIR` instead of choosing a slot. Nothing after the installs runs: no `kpkg check`, no copy of `/ports`, no `deploy` or `try` |
| `--in-place` | Update the running root even on an A/B machine, giving up the rollback, or on the live medium, into the overlay. On a machine with a second slot it prints `--in-place: updating the running root in place, without an A/B rollback`; with one slot, or on the live medium, `no A/B slots — updating the running root in place` |
| `--progress FD` | Write one line per event to that descriptor, for a program |

`--progress` is for a program that runs the update for you. It writes these lines, each as it
happens:

| Line | Means |
|---|---|
| `refused <reason>` | Nothing was written; the reason is the sentence a person is shown |
| `verified <key-id> <version> <items> <bytes>` | The index or manifest verified and covers every item; for `--arm`, `verified - <version> 0 0` |
| `item <done> <total> <name>` | One more step of the long work |
| `error <reason>` | The run failed; the slot stays untried |
| `acquired <slot> <version>` | The slot is filled and checked |
| `armed <slot> <version>` | The slot is the next boot's candidate |

**Stopping an apply.** A signal is a short message the system sends a running program, and
`SIGTERM`, `SIGINT` and `SIGHUP` are three of them. `SIGTERM` stops an apply between packages,
or partway through writing the slot from a slot image; it is what `kdos-sysupdated`'s `Job.Cancel`
sends. A `SIGINT` or `SIGHUP` sent to the apply alone stops it the same way. The message and
`update.state` say where it stopped:

- `stopped between packages`;
- `stopped while writing the slot from the image`;
- `stopped before anything was written`;
- `stopped after the slot was written, before it was armed`, for a stop that comes after the fill.
  That stop is looked for once `kpkg check` returns, before the configuration merge, before and
  after the kernel deploy, and when `kdos-bootctl try` fails during a stop. A stop that arrives
  during the merge or the release write is acted on before the deploy runs; one that arrives during
  the deploy is acted on once the deploy has run, and the run marks the slot `incomplete` again,
  since the deploy cleared that mark.

`kdos-bootctl try` is the point of no return. A stop that comes once the slot is the candidate
cannot be honoured. The run says `the stop came after slot <x> was armed; the update stands`,
exits 0, and `update.state`'s `apply ok` line adds `a stop came after it was armed`.

Ctrl-C, a closed terminal and `timeout -s INT` signal the whole process group, which is the apply
together with every program it started:

- During a package run the install in flight dies with them and the run ends as a failed install.
- While the slot is written from an image, or before anything was written, the run sees the stop
  and ends as `cancelled` with the matching message.
- A group signal that kills the try itself is judged by the boot state: if it names the slot as
  the candidate the run ends that way, and otherwise as `cancelled`.

A stopped run unmounts the slot `--mount` mounted, and leaves the slot `incomplete` once its first
byte was written, so it is never tried. An `--in-place` run stopped by a group signal leaves the
running root with part of the package that was in flight.

**When nothing is behind.** Two cases arm or repair a slot that holds every package of the tree:

- Nothing is behind in the slot while the running root is behind it: `apply` takes that slot as
  the candidate. It prints `slot <x> already holds every package of <version>`, then checks and
  arms it as any filled slot; `--dry-run` prints that line and stops. A slot marked incomplete is
  checked first, and when the check finds a package damaged that package is installed again
  before the slot is armed, as under [A slot left incomplete is checked first](#applying).
- Nothing is behind in the slot or the running root, while the boot state marks the slot
  `unfilled`: `apply` finishes that slot rather than saying `nothing to take`. A package the first
  check finds damaged is installed again first. It prints `slot <x> holds every package of
  <version> but was left incomplete; finishing it`, checks the slot, carries the configuration,
  records the version and runs `kdos-bootctl deploy`, which clears the mark and gives the slot its
  boot menu entry back. It then prints `slot <x> is complete again and
  holds <version>, the version running; nothing is tried`, records `apply ok … slot <x> written
  again` and exits 0 with nothing on trial, `--acquire` included. On a mounted slot `--dry-run`
  prints the first line and stops; on an unmounted one `--dry-run --mount` prints the `stopped while
  writing it` line above.

In both cases `<version>` is the version the slot records, the name System Versions and
`kdos-bootctl status` show (`0.3+<commit>-dirty` for a slot of the running root's own unnamed
tree), while the progress line and `update.state` keep the tree's version.

**A slot that holds an older release is behind.** `apply` compares the tree with the slot it
fills, not with the running root. So on a machine whose running root is current,
`kdos update apply --mount` brings the other slot up to the same release, and the older system
that slot held is gone: `kdos-bootctl try` then has only the current release to go back to. Run
`kdos update check` first, which reads the running root, and leave `apply` alone when it says
nothing is behind and you want to keep the older system.

A fetched slot image the run does not take is named on the way to the binhost lane: `the fetched
image <version> (tree <commit>) is not newer than this machine's tree <commit>, so apply looks for
packages`.

`fetch` and `apply` need root and take one lock, so a tree is never replaced under an install. On
an installed machine without A/B slots `apply` updates the running root, and a package that fails
leaves the ones that installed in place. See
[Updating a machine](../03-architecture/packaging.md#updating-a-machine) and
[A/B slot selection](../03-architecture/boot-and-init.md#ab-slot-selection).

| Exit | Means |
|---|---|
| 0 | Done, or nothing was behind |
| 1 | A download, a verification, an install or build, the slot's check, the carry, the deploy or `try` failed, or the slot could not be marked as being written |
| 2 | Not attempted: no tree, no package database (the source lane), not root (without `--dry-run`), another update holds the lock, or a bad option |
| 3 | Refused before anything was written, with the reason on standard error and in `refused`: a trial boot; the inactive slot not mounted and neither `--mount` nor `--in-place` given; the live medium without `--in-place`; `--acquire` or `--arm` with no A/B slot, or `--arm` of a slot no acquire filled; packages that need a source build; an index or image that did not verify; no slot image on offer for `--image`, or `--image` with no slot to write it into; no package database in the slot (the prebuilt and image lanes); `--mount` could not mount the slot; or a slot that cannot take the update |
| 4 | Stopped by `SIGTERM` (`Job.Cancel`), `SIGINT` or `SIGHUP` sent to the apply, between packages or while writing the slot from an image; the slot is not booted |

#### Install routes and groups

`install` adds software to the running root. There are two ways to get a package, called routes:
download one that is already built, or build it on this machine. A flag picks the route, and
`/etc/kdos/update.conf` names the one `install` takes when no flag does:

| Key | Values | Decides |
|---|---|---|
| `install =` | `prebuilt` (the default), `source` | The route of the port asked for: `--prebuilt` or `--source` |
| `build-deps =` | `prebuilt` (the default), `source` | For a source install, whether each dependency the machine lacks is downloaded or built too: `--build-deps=` |

Any other value is a usage error, exit 2.

**A prebuilt install** takes the port and everything it lacks from the release's binary host.
Every package file is fetched and checked against the signed index before any is installed, and
each goes in through `kpkg binhost` under `KPKG_REQUIRE_SIG`.

**A source install** fetches every source with `kpkg fetch` first, then builds with `kpkg install`
under the build environment of `/etc/kdos/chroot.env`, so what it builds carries the build
configuration the binary host's packages carry.

- Its missing dependencies come prebuilt or are built per `build-deps`.
- Under `build-deps = prebuilt` a dependency the binary host does not cover is built instead.
- A package built here carries no signature.

**Installing into another root.** `--root DIR` installs into a root that is not running (`DIR`
absolute) by the prebuilt route only, because a build compiles against the root it runs in.
`--source` with `--root` exits 2. That root's package database, world set and origin file are the
ones written.

**The origin record.** Each package an install or an update adds records its route in
`/var/lib/kdos/origin`, one `<package> prebuilt|source` line. A package with no line is prebuilt,
which is how everything the image brought arrived.

- The file is carried into a slot at the arm beside the world set.
- An update keeps each route: a package built here is built here again, and one taken from the
  binary host is taken from the next release's.
- The port joins `/var/lib/kdos/world` only after everything installed, so an install stopped half
  way keeps the packages that finished and their origins.

**Removing with `kpkg` and the other slot.** `kpkg remove <pkg>` takes the package out of the
running root's `world` and `origin` as well, so the next update does not bring it back. That
reaches this root only. The other slot is a root of its own:

- Once an update has filled it (`apply --acquire`) the package is installed there too.
- Once the update is armed (`apply --arm`) the slot also holds its own copy of `world` and
  `origin`, so it boots with the package installed and listed.

Run `kpkg remove` again after booting into that slot.

**What an install prints.** Each package file the cache lacks prints `==> downloading <file>
(<size>)` as its download starts, and each package installed prints `==> installing <pkg>
(prebuilt)` or `==> installing <pkg> (built here)`. Every download comes before the first install.

**A download that is cut off** can be continued:

- It keeps the bytes that arrived as `<file>.part` in the cache and exits 1 with `kdos update:
  <cache>/<file> was cut off at <n> of <size> bytes (curl exit <rc>); nothing was installed — run
  the same command again to continue the download` (`— pressing Install again continues the
  download` under `KDOS_UPDATE_FRONT=discover`, which Discover's ports helpers set).
- Run again, the same command asks the server for the rest with a Range request (`curl -C -`) and
  checks the joined file against the signed index's hash. A server that cannot serve a range (curl
  exit 33) has the file downloaded whole.
- Only the cache's package, delta and signature files keep a part, their names carrying their
  version. The binary host's index and the software catalogue start over at each fetch, and their
  cut is reported as `<URL> could not be downloaded`, naming the URL or `file://` path tried.
- `kdos update apply` keeps and continues its parts the same way. Its words name no command to run
  again, since they reach Discover's banner.

**The dry run.** `--dry-run` decides everything and touches nothing, so it needs no root. It prints
one line per package and a total:

```text
<pkg> prebuilt <file> <bytes>
<pkg> source <version>-<release>
total <prebuilt-count> <bytes> <source-count>
method <label>: installs <prebuilt-count> prebuilt,
    builds <source-count> from source
installed <bytes>
build-space <bytes>
```

How to read the lines:

- **`method`**, one line wrapped here, is the plan for a person, in the words Discover labels the
  port with and repeats in its confirmation. `<label>` is `Prebuilt`, or `Built from source` under
  `--source` (or `install = source`), and a count of none is left out. So a prebuilt install of
  three packages reads `method Prebuilt: installs 3 prebuilt` and one with nothing to do `method
  Prebuilt: nothing to install`. A reader of the other lines skips it by its first word.
- **`installed`** is the sum of the prebuilt packages' `I:` sizes, 0 when the index carries none.
- **`build-space`** is printed only when something is built here.
- **A package line's bytes** are its file's size.
- **The total's bytes** are what is still to download: nothing for a file the cache holds, and for
  one cut off only the rest its `<file>.part` lacks. That is what a resumed download asks for. A
  server that cannot serve a range, or a delta that fails and takes the part with it, sends the
  whole file, and a delta that applies sends less. The free-space check before the downloads
  measures the same remainder.

A source install first readies the machine to build, as the next section says. Those packages are
listed before the rest, as `<pkg> prebuilt <file> <bytes>` or `<pkg> dev <file> <bytes>`, and
counted in the total. A group prints a total per member. Discover runs this dry run before it asks
for the password and shows its counts ([Discover](discover.md#host-software)).

A **group** is a named set of ports that one command installs. Groups are in the tree's `groups`
file (`/ports/groups`): a `group <id> <title>` line, then its member ports, any number to a line,
until the next group. A member may be a meta port, such as `kde-gear-games`, which installs what it
names.

`install <group>` installs each member as the port it is, by the same flags, with a `==> <group>:
<port> (N of M)` line before each. What is recorded follows three rules:

- Each member the install adds joins the world set by its own name, so a member a later tree drops
  from the group stays installed.
- A member already installed is left as it is and not recorded, so a program the base image
  brought is not offered for removal.
- A port named by itself is recorded even when it is already installed.

A group install works on an installed machine and on the live medium, where it goes into the RAM
overlay and is gone at the next restart. The groups the tree names are:

| Group | Members |
|---|---|
| `kde-games`, `kde-education`, `kde-pim`, `kde-multimedia`, `kde-graphics`, `kde-utilities`, `kde-devtools` | The KDE Gear meta port of each |
| `kde-network` | KTorrent, KRDC, Krfb, kio-gdrive, the online-account providers, Samba sharing |
| `kde-system` | Filelight, Sweeper, KFind, KSystemLog, KWalletManager, KCharSelect, KHelpCenter; the base image already carries Filelight, KFind, KWalletManager and KCharSelect |
| `kde-artwork` | The KDE wallpaper collection, Oxygen |
| `kde-extras` | Krusader, Kid3, KPhotoAlbum |
| `everyday` | LibreOffice, Thunderbird |
| `office` | LibreOffice, calibre, TeXstudio, Xournal++ |
| `graphics` | GIMP, gimp-help, Krita, Inkscape, darktable, Blender |
| `internet` | Thunderbird, Chromium, LibreWolf, the Nextcloud sync client, Fractal |
| `multimedia` | VLC, mpv, OBS Studio, Audacity, Shotcut, HandBrake, Kodi, Easy Effects, qpwgraph, Mixxx, Subtitle Composer |
| `games` | SuperTux, SuperTuxKart, Neverball, Wesnoth, Xonotic, OpenTTD with its free sound and music, Freeciv, Crawl, Brogue, NetHack, The Powder Toy, Chocolate Doom, Luanti, ScummVM, RetroArch, RetroArch's assets and libretro-database |
| `science` | Octave, QGIS, Stellarium, KStars, FreeCAD, KiCad, OpenSCAD, wxMaxima |
| `development` | Rust, Go, Node.js, Zig, GDB, Valgrind, strace, LLDB, podman-compose, Cutter with Ghidra's decompiler, Godot |
| `windows` | Wine |
| `gaming` | GameMode, the MangoHud overlay, Winetricks, Wine and Moonlight |
| `hardware` | Solaar, for Logitech keyboards and mice |
| `build-tools` | GCC, binutils, make, CMake, Meson, Ninja, pkgconf, autoconf, automake, libtool, bison, flex, fortify-headers |
| `lang-zh`, `lang-ja`, `lang-ko` | fcitx5's Chinese addons, Anthy or Hangul, with fcitx5-gtk and Noto CJK |
| `lang-in` | fcitx5's Indic and other tables and Sinhala Sayura, with fcitx5-gtk; the m17n engine is on the base |

**The `build-tools` group** is a toolchain (the compiler and the tools that go with it), not only
a set of ports:

- Every member it adds goes in whole (`KPKG_FACETS=all`).
- After the last member the install restores, as `--dev` would, the development facet of every
  installed member and of `musl`, `linux` and `gcc` that is left out. The image carries `gcc` under
  `FACETS=run`, which leaves out the `gcc`, `cc` and `g++` drivers with the C library's and the
  kernel's headers.
- It prints `==> build-tools: development files of <n> packages` before the restore's own lines.
  `--dry-run` prints the `<pkg> dev <file> <bytes>` lines and a `total` line inside the group's
  plan, `linux`'s headers among them.
- Afterwards `cc` compiles a program that includes `<stdio.h>` and `<linux/limits.h>`.

`fortify-headers` is a member because `/etc/kdos/chroot.env` compiles every port with
`-D_FORTIFY_SOURCE=2 -isystem /usr/include/fortify`. Without that directory musl's headers ignore
the macro, and a port built here would be less hardened than the binhost's build of it under the
same build-config hash.

**Groups the installer left pending.** `install --pending` installs every id in
`/var/lib/kdos/groups-pending`, the groups and single ports the [installer](kinstall.md) chose and
could not install, each a group id or a port name, by the route the flags or `update.conf` name.
Each one that installs leaves the file at once, and the file goes with the last, so a run stopped
half way picks up where it stopped. With nothing recorded it prints `nothing is pending`.

**A group needs the index before its first member** when its dependencies come prebuilt, whether
the group is named alone or comes from the pending list. Dependencies come prebuilt for a group on
the prebuilt route, or one built from source with `build-deps = prebuilt`
(`--build-deps=prebuilt`). That is the condition under which a single port's install refuses
without an index.

- The group fetches the index as a single port's install does.
- With still none the group is refused once, before any member, with `kdos update: <why>; nothing
  in <group> was installed` (`<why>` such as `no signed binhost index is on this machine`) and the
  same advice line a single port's refusal gives, and exits 1.
- A member whose download finds the binhost gone ends the group there: the network is down, the
  server does not answer, or a `file://` binhost's directory does not exist or lacks
  `kdos-update.idx`, as an unmounted mount point's empty directory does. Every later member, and
  `build-tools`' development files, would download from the same place and fail alike, so after the
  member's own line the group prints `kdos update: the binary host could not be reached; the rest of
  <group> was not tried` and exits 1. A file the binhost lacks or that does not verify fails its
  member alone, and the group goes on.

A run fetches the index at most once. When that fetch fails, or finds no index to take because no
binhost is named or none is published, every later install in the same run is refused at once for
the same reason.

`install --pending`, when dependencies come prebuilt (the prebuilt route, or `--source` with
`build-deps = prebuilt`), stops after the first group refused. It prints one of three lines, naming
that group and every one after it:

- ``kdos update: <ids> stay pending; run `kdos update install --pending` again once the network is up``
  (after a failed fetch);
- ``… again once a binhost is named`` (when none is named);
- ``… again once the binhost publishes an index`` (when the named one publishes none).

It exits 1 with the file as it was. So an offline machine, or one with no binhost, pays one fetch
and one refusal however many groups wait.

#### Development files

Development files are what you need to build software against a package, as opposed to what you
need to run it. The image leaves them out, and this section says how to bring them back.

The image carries the run-time [facet](../03-architecture/packaging.md#facets) of each package.
Its `/etc/kpkg.conf` says `FACETS=run`, so these are left out of every install:

- headers, static libraries, CMake, pkg-config and introspection files;
- man sections 0, 2 and 3;
- the manuals under `/usr/share/doc`, `info` and `gtk-doc`.

Each package's left-out files are listed in `/var/lib/kpkg/db/.facets/<name>`. Nothing is lost:
each is one command away.

**`install --dev <port|group>...`** installs each named port that is installed again whole
(`KPKG_FACETS=all`), prebuilt from the binary host, or built here again when its origin is
`source`. A group restores every member that is installed.

The package then stays whole across updates, and across a [slot image](#applying): an image's base
is stripped, so after writing the slot the image lane installs again whole every package the
running root keeps whole.

What it does with each port:

- A port that is not installed is named with the command that installs it and skipped (with
  `--deps`, below, only a group member is).
- One installed whole prints `every file of <port> is installed`.
- One older than its recipe refuses until the system update.
- A prebuilt restore with no binary-host index on the machine refuses with `the development files
  of <pkg> cannot be restored: there is no binhost index here —` and the step
  [`check`](#kdos-update) names.
- Each prints `==> restoring the development files of <pkg> (prebuilt)`. `--dry-run` prints `<pkg>
  dev <file> <bytes>` (or `<pkg> dev-source <version>-<release>`) and the `total` line.

**`install --dev --deps <port|group>...`** restores more. Besides each named port, it restores
every installed package a build against it compiles against whose development facet is left out:
its declared closure, `musl`, `linux` and `gcc`, the set a source install restores in its step 3
below.

A program built against Qt Widgets needs it. `--dev qt6-qtbase` alone brings back Qt's CMake files,
which then look for the OpenGL headers of `libglvnd` and `mesa`, and `--dev --deps qt6-qtbase`
brings those back too.

- The closure is the recipe's whole transitive one, limited to what is installed with its
  development facet left out, so it can be large: for Qt it reaches `llvm` and `clang` through
  `mesa`. `--dry-run` prints each `dev` line and the `total` first.
- With `--deps` a named port that is not installed is not skipped. Its closure is restored alone,
  which is what a build of it here needs, while a group member that is not installed is still
  skipped.
- A closure already whole prints `the development files of what <port> builds against are
  installed`.
- `--deps` without `--dev` is a usage error, exit 2.

A **source install readies the machine first**, before anything is built and printing each step:

1. **The build tools.** It installs every member of the `build-tools` group that is not
   installed, and everything they lack at run time, prebuilt whatever `--build-deps` says (`==>
   installing <pkg> (prebuilt, for building)`).
   - Each package it installs records `prebuilt` in `/var/lib/kdos/origin`, and each member joins
     the world set.
   - Their dependencies are cut by the index's `N:` lines as in any prebuilt install, so the tools'
     own build-only ports (Sphinx, the Python build backends, Muon, scdoc) stay out.
   - With no binary-host index on the machine it refuses with `<pkg> of the build tools cannot be
     installed prebuilt: no binhost index here —` and the step [`check`](#kdos-update) names.
   - A tree with no `build-tools` group stands for it with `gcc`, `binutils`, `make`, `cmake`,
     `meson`, `ninja`, `pkgconf` and `fortify-headers` (the `/usr/include/fortify` every build's
     flags include).
2. **The header ports.** These are the build-only ports whose headers other packages' headers
   include, as `libX11`'s include `xorgproto`'s
   ([Building here](../03-architecture/packaging.md#building-here)). It installs, prebuilt, each
   port of `/ports/buildheaders` that is not installed and that a package of a built port's
   declared closure names, when that package is installed or the run installs it prebuilt (as a
   build tool, a dependency or what another header port needs).
   - Each header port it installs joins the world set and records `prebuilt` in
     `/var/lib/kdos/origin`.
   - Each package the header port lacks at run time records `prebuilt` too, without joining the
     world set unless that package is a header port too.
   - A header port that a build tool or a dependency brings joins the world set the same way, so
     `removable` lists the header port and `remove` takes it with what only it brought.
   - One the index does not cover refuses the install with `<pkg>, whose headers <m>'s headers
     include, cannot be installed prebuilt: <reason>`, the stanza test that failed, or `<dep>,
     which <pkg> needs (<m>'s headers include <pkg>'s), …` for what the header port needs at run
     time.
3. **The development files.** It restores the development facet of every installed package the
   build compiles against, as `--dev` would: the declared closure of each port it builds, `musl`,
   `linux` and the build tools. A package the binary host does not cover, or one older than its
   recipe, refuses the install before anything is fetched.

Every package such a run installs goes in whole, so what a later build in the run compiles
against is complete. The same three steps run before the source items of `apply`, in the slot.

`kpkg install` run by hand refuses to build against a package without its development files and
names the `sudo kdos update install --dev <pkg>` that restores it.

### kdos image

```sh
kdos image make ROOT OUTDIR --version V [--tree C] [--time T]
                [--key FILE] [--prev DIR [--prev-root DIR]]...
                [--exclude PATH]... [--level N] [--part-mb N]
kdos image verify DIR [--keys DIR]
kdos image unpack DIR|URL TARGET [--seed ROOT] [--keys DIR]
kdos image carry RUNNING SLOT [--root-dev UUID=…]
kdos image settle ROOT
```

`kdos image` makes, checks and writes slot images. A slot image is a whole root slot as one signed
release, with its deltas from earlier ones; a [delta](../06-reference/glossary.md#delta) holds
only what changed between two versions. A release step makes the images, and the image lane of
`kdos update apply` writes one with the same code.

One file of `kdos-tools` holds both halves, the release step that makes an image and the machine
that writes one into its inactive slot, so the format has one reader and one writer. The format
and why a slot is not one patch are in [Slot images](../03-architecture/packaging.md#slot-images).

| Verb | Does |
|---|---|
| `make` | Writes a signed image of `ROOT` into `OUTDIR`. It writes four kinds of file: the manifest (every directory, file, link and hard link with its mode, owner, time, size and SHA-256); the full bundle of objects cut into parts small enough for a release asset; for each `--prev` image a delta bundle holding what that version lacks, whole or as a `zstd --patch-from` difference, plus every object under `etc/` and `var/`; and `kdos-update.idx`, the release index naming each of those files at `image/<name>`, signed with the same key |
| `verify` | Checks the manifest's signature against `/etc/kdos/keys` (or `--keys`) and every object the manifest names, in a local directory; a URL is a usage error |
| `unpack` | Reads the release index at `DIR` or `URL` first and takes the manifest and every bundle where it says. It writes an image into `TARGET`, synchronising rather than formatting: a file the target already holds with the right hash stays, one the seed root (`--seed`, the running root) holds is copied, and only the rest comes from a bundle. Entries the manifest does not name are removed, except `lost+found` and anything on another filesystem. The slot keeps its filesystem and its UUID |
| `carry` | Copies a running root's configuration and state into a slot, which is what `kdos update apply --arm` does before a slot is tried; `--root-dev` names the slot's own root device for its `fstab` |
| `settle` | Puts the `.kdos-new` beside each `/etc` file of `ROOT` in that file's place when the file holds the bytes one of `ROOT`'s release lists gives for its path, and writes the other pairs' paths to `ROOT`'s `/var/lib/kdos/etc-kept`. On a `ROOT` with no account `kdos`, each group list in its `/etc/group` and `/etc/gshadow` naming `kdos` names the account numbered 1000 instead, or nobody, never in `wheel`. The initramfs runs the same step as `kdos-bootctl settle` on every boot from a disk (see [Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc)) |

**Options of `make`.**

- `make` stamps the image with the commit, time and version in `ROOT/ports/TREE` unless `--tree`,
  `--time` or `--version` names them, and refuses a version it cannot use.
- `--level` is the zstd level of the bundles, 1 to 19 (default 12). zstd is the compression
  program the bundles are packed with.
- `--part-mb` is the size a bundle is cut at (default 1900 MiB).
- `--exclude` leaves a path out of the image.

**Nothing in a bundle is trusted.** Every object, whole or patched, is hashed after it is written
and kept only when the hash is the one the signed manifest gives. So a tampered bundle costs a
download and never a file.

**The owners are checked as well as the bytes.** Every file has an owner, an account identified by
a number called its uid, and root is uid 0.

- `make` refuses a root whose `.`, top-level entries and everything under `etc/`, `usr/`, `boot/`
  and `ports/` do not share the root directory's owner.
- Run as root, `make` also refuses one where that owner is not uid 0, because a slot written from
  it would give those files to whatever account has the builder's uid.
- `verify` refuses such a manifest with exit 3, and a slot fill run as root refuses it too.

**What `carry` leaves behind.** A file under `/etc` whose running copy is a default nobody edited
takes the slot's copy. It is unedited when its hash is the one the running root's package database
recorded, or the one a release list in `/usr/share/kdos/etc-pristine/` of the running root or of
the slot gives for its path; the lists cover the files no package owns, the ones KDOS ships from
`fs/` and the ones the image build writes. Any other file keeps the running root's copy, and `carry` keeps the slot's own copy as
`<file>.kdos-new` beside it. Inside a `*.d` directory the copy is `.<file>.kdos-new`, because a
program reading every file of the directory would otherwise take the second copy as configuration.

It also makes every absolute mount point the slot's `/etc/fstab` names that is missing (mode 0755,
without following a symbolic link), so a slot written from an image mounts `/boot/efi` like the
one it replaces.

| Exit | Means |
|---|---|
| 0 | Done |
| 1 | A write, a copy, a carry or a settle failed |
| 2 | Bad usage |
| 3 | The release index or the manifest did not verify, the manifest is not the file or the version the index names, the image is for another architecture, or its owners are mixed |

### kdos firmware

```sh
kdos firmware sync [--root DIR] [--dry-run [--json]] [--all]
```

`kdos firmware sync` finds the vendor firmware this machine's hardware asks for and has not got,
and installs it prebuilt. Firmware is the code a device, such as a Wi-Fi card, needs loaded into
it before it works.

Upstream's `linux-firmware` is split into eight packages by vendor. The installation medium carries
Intel's, AMD's, MediaTek's, Realtek's, Qualcomm's and Broadcom's, the last two for the Wi-Fi and
Bluetooth of most laptops (see
[The base image](../03-architecture/packaging.md#the-base-image)), and `firmware-nvidia-live`, a
part of NVIDIA's. This command is how the rest reach a machine that needs them. `nouveau` lists the
files of every card it drives, so the command names `firmware-nvidia` on any NVIDIA card,
whether or not the medium's part covers it.

**Where it looks.** It looks in two places for the firmware files the hardware wants:

- *The devices.* Every device under `/sys/bus/<bus>/devices/` is taken by its `modalias`, the
  string that identifies it to the kernel. That gives the module (a loadable piece of the kernel,
  here a driver) bound to the device, and every module `modules.alias` (or, for a driver built into
  the kernel, `modules.builtin.modinfo`) says would bind it. Each module's `firmware:` lines are
  read with `modinfo -F firmware`.
- *The kernel log*, `/dev/kmsg`: each `Direct firmware load for <path> failed` and `firmware:
  failed to load <path>` line.

**How a file becomes a port.**

- A file present under `<root>/lib/firmware`, as itself, `.zst` or `.xz`, or under
  `lib/firmware/updates`, is satisfied.
- Any other is looked up in `/usr/share/kdos/firmware-map`, which the `firmware-map` port builds
  from the same tarball and the same rule as the vendor ports, one `<port> <path>` line per file
  and link.
- A mapped file whose port is not installed names that port.
- A driver's list covers every chip it supports, so a driver names its vendor's whole port.
- Module dependencies are not followed. So `btusb` does not name the four vendors whose Bluetooth
  helpers it loads, and the adapter's own failed request in the kernel log names its port instead.
- A path the kernel asked for that no port ships is reported on standard error and never guessed
  at, and so is a path that climbs out of `/lib/firmware`.

| Option | Does |
|---|---|
| `--dry-run` | Prints one `<port> <reason>` line per port, sorted, and installs nothing; needs no root. The reason is the first evidence found, the kernel log first: `the kernel could not load bnx2x/bnx2x-e2-7.13.21.0.fw` or `module nouveau, pci 0000:01:00.0` |
| `--json` | With `--dry-run`: `{"ports":[{"port","reason"}],"unshipped":[paths],"kernel_log":bool,"modules":bool}`, which `kdos-notice` reads; `kernel_log` is false where the log could not be read |
| `--all` | Every vendor port the map names that `DIR` has not got, whatever the hardware |
| `--root DIR` | Checks and installs into the root at `DIR`, which must be absolute: its `/lib/firmware`, its package database, and its firmware map, or this system's when `DIR` has none. The devices and the kernel modules are this machine's. What the installer runs into the new disk |

**What a sync runs.** Without `--dry-run` it runs `kdos update fetch --binhost-only`, and then
`kdos update install --prebuilt [--root DIR] <port>` once per port. Each is run as an argument
vector, a list of separate words with no shell in between. So every port takes the signed prebuilt
route, the origin record and the world set any other install does (see
[Install routes and groups](#install-routes-and-groups)). A failed fetch is reported and the
installs go ahead from the index cached here.

`kernel.dmesg_restrict` keeps the kernel log from a user, so a dry run without root decides from
the devices alone and says so on standard error.

| Exit | Means |
|---|---|
| 0 | Nothing to install, or every install succeeded |
| 1 | A dry run that names a port; an install that failed (the port is named); a sync without root |
| 2 | Bad usage: an unknown option, `--json` without `--dry-run`, a relative `--root` |
| 3 | No firmware map in `DIR` or on this system, so nothing could be decided |

Two variables exist for the self-test's [fixture](../06-reference/glossary.md#fixture):
`$KDOS_FIRMWARE_SYSROOT` moves `/sys`, `/lib/modules` and `/dev/kmsg`, and `$KDOS_FIRMWARE_KVER`
names the kernel release. `modinfo` is found on `$PATH`.

### kdos timezone, hostname, locale, keymap and in-vm

```sh
kdos timezone [Area/City]       # print, or set, the time zone
kdos hostname [name]            # print, or set, the static host name
kdos locale [NAME=value...]     # print, or replace, the locale settings
kdos keymap [map]               # print, or set, the console keymap
kdos in-vm                      # exit 0 inside a virtual machine
kdos in-vm --name               # and print which hypervisor it is
```

These commands read and set the machine's name, clock and language, and `in-vm` says whether the
machine is a virtual one. The settings go through the same services System Settings uses:
`timedate1`, `hostname1` and `locale1`, which [`kdos-settingsd`](daemons.md#kdos-settingsd) serves
and writes to the files KDOS reads.

**Reading and setting.**

- With no argument each prints the value in force.
- Setting one asks polkit, the service that decides whether a user may do an administrator's
  task, with interaction allowed. So a person outside `wheel` is asked for a password by the
  polkit agent rather than refused outright. The time zone needs none in the active session.
- A setting command waits for that dialog for as long as `kdos-settingsd` keeps the question open,
  five minutes, and then prints the daemon's refusal. Every other call these commands make gives
  up after 15 seconds.

**The locale.** `locale` replaces the whole list: every `NAME=value` given, and nothing else.

- Each value must be `C`, `C.UTF-8`, `POSIX` or `ll[_CC][.UTF-8|.utf8][@modifier]` whose language
  `ll` has a musl-locales definition or translations under `/usr/share/locale`.
- Each element of `LANGUAGE` must be the same without a codeset, or `C`.
- The values are checked because SDDM hands the file to every session.
- The territory is not checked. `ja_JP.UTF-8`, which plasma-setup's language page sends, is taken
  although `locale -a` does not list it, and selects Japanese translations and formats in KDE
  programs.
- A person's own formats on System Settings → **Region & Language** are not limited by this rule.

**Virtual machines.** `in-vm` prints nothing and exits 0 inside a virtual machine and 1 otherwise.
It decides by the DMI vendor string (`/sys/class/dmi/id/sys_vendor`), the maker's name the
machine's firmware reports. For a vendor that also makes hardware it reads the product name
(`product_name`) as well: Microsoft is Hyper-V only beside `Virtual Machine`, and Google is Google
Compute Engine only beside `Google Compute Engine`, so a Surface or a Chromebook is hardware. The
answer matters on hardware, because the session gives a virtual machine no idle dimming, blanking,
timed lock or lid suspend
([The session](../03-architecture/session.md#the-environment-the-session-starts-with)).

`in-vm --name` decides by the same table and prints the name of the hypervisor (the program that
runs the virtual machine): `qemu` (QEMU and KVM), `virtualbox`, `vmware`, `hyperv`, `parallels`,
`bochs`, `amazon` or `google`. The guest-tool service scripts start on those words:
`58_spice-vdagentd` on `qemu`, `58_vboxservice` on `virtualbox` and `58_vmtoolsd` on `vmware`.
`$KDOS_IN_VM_SYSROOT` moves `/sys`, for the self-test's fixtures.

**Exit status.** 0 means done, and 2 means bad usage. 1 means the service refused or did not
answer, and its message is printed: `InvalidArgs` means the zone, name or map is not one, or the
locale names a language this system does not know.

### kdos backup

```sh
kdos backup run
```

`kdos backup run` makes one backup of the folders you name in `~/.config/kdos/backup.conf`. The
backup program is restic, and each run makes one snapshot, restic's word for a saved copy of the
folders as they are at that moment. It is what the nightly timer runs, and what a person runs at a
prompt.

Kup, in System Settings, is the backup a person sets up with the mouse. This is the one written in
a file, and both may share one repository (the place the snapshots are kept). Every snapshot made
here is tagged `kdos`, and Kup's own prune forgets only the snapshots tagged `kup`, so neither ever
removes the other's.

The file is parsed, never sourced, which means it is read as data and nothing in it is run as a
command. It holds `key = value` a line, and `#` to the end of a line is a comment.

| Key | Means |
|---|---|
| `repo` | The restic repository; the last one wins |
| `password-file` | Where the repository's password is; default `~/.config/kdos/backup.pass`; the last one wins |
| `include` | A path to back up; up to eight |
| `exclude` | A restic pattern to leave out, passed as written, globs and all; up to eight |

**The password.** The password is a file and never an argument, because other programs on the
machine can see a command's arguments. A file anyone else can read is refused before restic is
started: group or world readable is the same disclosure as an argument, by a slower route.

Each include and exclude is one argument, so a folder with a space in its name is one folder.

**The nightly run.** The timer row is `~/.config/kdos/timers.d/10-backup.timer`. It is shipped
commented out, because a backup nobody asked for is a surprise and the first run over a home can
take hours. Uncomment it once the configuration names a repository and the password file is mode
0600 (readable and writable by you alone). It then runs at 03:40 under your own user services, and
once on waking when the machine slept through it, within eight hours.

**Exit status.** The exit status is restic's (3 an incomplete snapshot, 10 no repository, 11
locked, 12 a wrong password), or 1 for a refusal here, 2 for bad usage, 127 with no restic.

### kdos checklist

```sh
kdos checklist --json        # {"version":1,"items":[…]}
kdos checklist dismiss <id>  # hide one item for good
kdos checklist restore       # bring every hidden one back
```

`kdos checklist` is the list of first-run tasks the tray's Getting Started applet shows (see
[Getting Started](plasma-shell.md#getting-started)). The applet reads it from this command, and you
can use the command to hide an item or bring the hidden ones back. Each item is done when the
machine says so, never when a box was ticked:

| Item | Done when |
|---|---|
| `backup` | `~/.config/kdos/backup.conf` names a repository and something to put in it, or Kup is on with a restic plan that has a destination |
| `phone` | KDE Connect has a paired device |
| `language` | Formats were set, or a second keyboard layout added. A `[Formats]` `LANG` equal to `/etc/locale.conf`'s (a C locale when that names none) is not a choice, since Plasma writes the session's `LANG` there at every account's first login; any other Formats key, or a `LANG` that differs, is |
| `box` | A box exists |
| `firmware` | fwupd has no update waiting |
| `encryption` | The root filesystem sits on LUKS |

An item whose component is absent is left out rather than shown undone. A phone item on a machine
with no KDE Connect is a task nobody can finish, and so is encryption on a root that is not a block
device (a disk or a partition), such as the live medium's overlay.

The tray asks every five seconds while anything is open, so fwupd's answer is remembered for six
hours and the root device's for the boot.

The command exits 0 when it succeeds, 1 on a failure, with one line a person can read, and 2 on
bad usage.

### kdos march

```sh
kdos march [probe]           # the x86-64 levels this processor has
kdos march run <port>...     # build each port twice and measure
kdos march report            # the ledger
kdos march decide <baseline> <optimised> <noise%>
```

`kdos march` asks whether building a port for this processor's instruction-set level
(`-march=x86-64-v2`, `-v3` or `-v4`) makes it faster here. A newer processor understands
instructions an older one does not, and the levels are agreed sets of them. A program built for a
level can use those instructions, and this command measures whether that helps on this machine.

`kdos march run lz4` prints one line per port, then why its verdict is what it is:
`lz4  x86-64-v3  baseline 0.321s  -march=x86-64-v3 0.302s  +5.9% (noise 16.7%) -> reverted`,
then `the win is inside the noise; that is not a win` and `this machine's noise floor is 16.7% —
close things down or raise KDOS_MARCH_RUNS`, each indented under the first.

**`probe`** reads `/proc/cpuinfo` for the flags each level needs.

**`run`** measures. For each port it does this:

1. It takes any source of the port this machine lacks with
   [`kpkg fetch`](../03-architecture/packaging.md#fetching-sources-on-a-machine): from the archive
   the shipped `sources.idx` names, then upstream, each copy checked against the recipe's
   `sha256 =` before it is kept in `/var/cache/kpkg/sources`. A port with no `bench =` line is
   never fetched.
2. It builds the port twice on this machine with `kpkgbuild`, run directly in the port's directory
   with `CFLAGS`, `CXXFLAGS` and `PACKAGE_DIR` in its environment and no shell between. One build
   uses the `CFLAGS` of its own environment (`-O2 -pipe` when `CFLAGS` is unset; `CXXFLAGS` gets
   the same value). The other has `-march=<level>` appended.
3. It unpacks both and runs the port's own benchmark against each.
4. It records the verdict `kept` only when the win is more than 3% plus the noise measured on this
   machine (with 8% noise, a win must exceed 11%).

Nothing is installed. The verdicts go to a ledger, the
[file they are recorded in](../06-reference/glossary.md#march-ledger).

The rules:

- A port with no `bench =` line in its recipe is **unmeasurable**, never a winner. Six ports carry
  one (`bzip2`, `lz4`, `lzip`, `par2cmdline-turbo`, `rdfind` and `zip`), and assuming a win
  without a measurement is what this command exists to avoid.
- Each build is timed several times and the **median** is compared: not one run, which measures
  the scheduler, and not the mean, which the worst outlier owns.
- The **noise floor is measured**: it is the spread of the samples (slowest minus fastest, as a
  share of the median), the wider of the two builds'. A floor above 5% is reported with the advice
  to quieten the machine or raise the run count.
- A recipe's `bench_setup =` command runs once per build, untimed, to prepare fixtures.
- A build that fails with the flag is recorded as `unbuildable`, which is a result rather than an
  error.

Four cases end a `run` early or without a record:

- `run` with no port exits 2 (`name at least one port`) and does no work.
- A processor with no level above baseline x86-64 has nothing to measure and `run` exits 1.
- A source that cannot be had stops that port before anything is built, and `run` exits 1. With
  no network the line is `<port>: its source is not on this machine and no copy could be reached —
  connect to a network, or put it in /var/cache/kpkg/sources`; a copy that does not match its hash,
  or a file neither the archive nor upstream names, gives `<port>: its source could not be had —
  nothing was built`, under `kpkg`'s own line saying which file and why.
- A verdict the ledger cannot take is said on standard error, `<port> not recorded — cannot write
  <path>`, because `report` reads only the ledger.

| Variable | Default | Effect |
|---|---|---|
| `KDOS_MARCH_RUNS` | `5` | Timed runs per build, from 3 to 31, rounded up to an odd number |
| `KDOS_MARCH_LEVEL` | the highest level `probe` finds | The level to measure against |
| `KDOS_MARCH_LEDGER` | `/var/lib/kdos/march.ledger` | Where verdicts are recorded |

**`report`** prints the ledger (kept, reverted, unmeasurable and unbuildable) with a summary line,
and exits 1 when nothing has been measured. The reverts are listed as prominently as the wins,
because they are the evidence the measuring is real.

**`decide`** applies the decision rule to three numbers and exits 0 for `kept`, 1 otherwise. It
exists for testing.

The argument for measuring per machine rather than choosing a tier is in
[Decisions](../01-philosophy/decisions.md#-march-measured-per-machine-not-chosen-for-a-population).

### kdos rebuild

```sh
sudo kdos rebuild [--dry-run] [--iso-only] <work-dir>
```

`kdos rebuild` builds KDOS again from its own source, on a machine started from a KDOS medium, and
the build uses no network. It rests on three properties of the tree:

- the repository builds offline once `make fetch` has placed every source archive and vendor
  bundle in `ports/`;
- the toolchain is one install away from the shipped system;
- packages are reproducible, `linux`, `python3` and `libcamera` excepted
  ([Reproducible packages](../03-architecture/packaging.md#reproducible-packages)), so the result
  can be compared with what it was built from.

**Before you start.** The shipped system carries `kpkg` and gcc's run-time libraries and no
compiler. So the step before `kdos rebuild` is `sudo kdos update install build-tools`, which
installs the compilers and build tools prebuilt from the release's binhost. Without them the
command refuses at its first check.

**Where the sources are found.** The sources are looked for in `$KDOS_SOURCES`, then
`/mnt/iso/sources`, `/kdos` and the current directory. A directory counts when it has
`script/kdosbuild.sh`, `ports/core`, `fs/etc` and `src/devtools/kdosbuild`.

**The checks.** The work directory is the one argument, and before anything is copied the command
refuses when:

- a build tool is missing (`cc`, `make`, `bash`, `tar`, `xz`); a missing `mksquashfs`, `xorriso`
  or `mkfs.fat` is only a note, because packages still build but no ISO comes out;
- the work directory is on tmpfs, ramfs or an overlay. A live medium's root is an overlay in RAM,
  so a rebuild there reports gigabytes free, fills memory and dies hours in. A free-space check
  cannot see that;
- the work directory has less than 25 GB free.

**What it runs.** After the checks it does three things:

1. It copies the tree to `<work-dir>/kdos`. A second run with the same work directory reuses the
   copy.
2. It compiles the build orchestrator `kdosbuild`, the program that runs the build's steps in
   order, from that copy into `<work-dir>/kdosbuild`.
3. It runs it with `--fresh`. That is the same orchestrator `make build` runs, reading the same
   phase scripts.

The job count, the number of compile jobs that run at once, is `KDOS_JOBS` when the caller sets
it. Otherwise the build environment computes it from this machine: one job per thread but no more
than one per 2 GiB of memory, so a laptop with little memory builds slower rather than having its
compilers killed.

`--iso-only` runs only the `70_image` phase. `--dry-run` stops after the checks and prints the
plan. It creates nothing, copies nothing and builds nothing. When the work directory does not exist
yet, the two checks on it measure the nearest directory above it that does, which is where it would
be made.

**Why it needs root.** The build runs as root, for two reasons. It sets owners on the files of the
tree it assembles. And most phases run their steps inside a chroot whose entry script,
`script/chroot/exec.sh`, exits at once for any other user. `kdos rebuild` therefore refuses to run
(exit 1) unless it is root, before it copies anything. `--dry-run` is the exception, and checks and
prints the plan as any user.

`sudo` resets the environment, so `KDOS_JOBS` and `KDOS_SOURCES` reach the build only when they are
passed through it, as in `sudo env KDOS_JOBS=4 kdos rebuild /mnt/disk/work`.

[How KDOS is built](../05-developer/how-kdos-is-built.md) follows the same build from `git clone`
to an ISO, and [The build system](../05-developer/build-system.md) describes the orchestrator.

**Making a developer medium.** A developer medium, one that carries the sources, is made and used
in four steps:

1. On a build machine, in a checkout of the repository, run `make fetch` and then
   `make build KDOS_ISO_SOURCES=1`.
2. Write the ISO it makes, `build/iso-build/kdos-sources.iso`, to a USB stick and boot it. A
   release's [full offline ISO](../03-architecture/packaging.md#the-offline-media) carries packages
   and no sources, so it is not such a medium.
3. Mount a real disk with at least 25 GB free (not tmpfs and not an overlay), for example at
   `/mnt/disk`.
4. Run `sudo kdos rebuild /mnt/disk/work`.

**What `KDOS_ISO_SOURCES=1` puts on the medium.** It makes `script/phases/70_image/110_iso.sh` copy
these onto the medium's ISO 9660 filesystem beside the system image, under `/sources`:

- `ports/`, `src/`, `script/` and `fs/`;
- the top-level `Makefile`, `Dockerfile` and `CLAUDE.md` (the repository's briefing for
  contributors), when the build can see them;
- the binary host at `/sources/binhost`, when the same build wrote one (`KDOS_MAKE_BINHOST=1`).

The sources cost the installed system nothing and are readable at `/mnt/iso/sources` as soon as the
live system is up.

- The option is off by default because a medium that carried `ports/` would roughly double in
  size: `ports/` is about 40 GiB of archives that are already compressed (`du -sh ports/core` with
  every source fetched).
- The fetch cache `ports/.srccache` is left off, because each port directory already holds its own
  copy of the bytes.
- A `SOURCES` stamp records the port count, size and build time, and `kdos rebuild` prints it
  before it starts. The port count is the number of recipes in the medium's own `ports/core`,
  found at `<name>/` or one shelf down.

**How the build finds the tree.** This is detail for someone following the build scripts. A bind
makes one directory appear at a second path.

- Inside the chroot, `/kdos` is a non-recursive bind of the build container's `/workspace`.
  `script/chroot/exec.sh` binds `script/`, `src/`, `fs/`, the `Makefile` and the `Dockerfile` back
  over it and binds `ports/` at `/ports`. The step reads each from there.
- The build container mounts the `Makefile` and the `Dockerfile` beside the directories, and not
  `CLAUDE.md`, so a medium made by `make build` carries the first two and not the third.
- `kdos rebuild` names its copy of the tree in `KDOS_WORKSPACE`, and the host environment
  (`script/env/host.env`) takes `WORKSPACE` from that variable. So the bootstrap phase's
  file-system step copies the overlay from the copy's `fs/` rather than from `/workspace/fs`.

No rebuild from a medium has been run through every phase; see
[Known gaps](../06-reference/known-gaps.md#an-offline-kdos-rebuild-from-the-medium-has-not-been-run-to-the-end).

### kdos persist

```sh
kdos persist [--json]                                # report
sudo kdos persist create [<device>] [--yes]          # -y also works
sudo kdos persist reset [--home | --system] [--yes]  # from a clean one
```

```
$ kdos persist
no persistence store

  This session's writes are in RAM and go when it is
  powered off.
  `kdos persist create` makes a store in the free
  space after the image on the boot medium.

$ sudo kdos persist create
  disk       /dev/sda  (32G)
  partitions 3 now; the store is added after the last
  filesystem ext4, labelled KDOS_PERSIST
```

`kdos persist` lets a live session keep its changes across restarts. On the live medium (KDOS
started from a USB stick or disc without installing it), everything you write goes into the upper
layer of an [overlay](../06-reference/glossary.md#overlay) held in RAM, and is lost at power-off.
`create` gives that upper layer a real filesystem instead, called the persistence store.

**Creating a store.**

- The store is one ext4 partition with no reserved blocks, labelled `KDOS_PERSIST`. It is made in
  the free space after the last partition of the boot medium or of the disk you name.
- A disk with no partition table is given a GPT holding only the store. A partition table is the
  list at the start of a disk that says where each partition is, and GPT is one format of it.
- It asks you to type `yes` unless given `--yes`.
- It must run as root with `sfdisk`, `mkfs.ext4`, `blkid` and `losetup` installed.

**The report with no store.** With no store, the report's last lines depend on what the session
started from:

- From a written stick it offers the free space after the image on that stick, as above.
- From a disc it says the boot medium (`/dev/sr0`) is a disc and cannot hold a store.
- From a Ventoy stick it says that a Ventoy stick cannot take a KDOS store.

The disc and Ventoy reports both name `sudo kdos persist create /dev/sdX` for another USB stick or
disk. Each of these three first says the session's writes are in RAM. An installed system, which
started from no medium, prints only that it did not start from a live medium and that
`sudo kdos persist create /dev/sdX` puts a store on the device named.

**When `create` refuses.** `create` refuses, before it writes anything, in these cases:

- a store already exists;
- no device is named and the system did not boot from a medium;
- the device is a partition rather than a disk (it names the disk);
- the device is read-only (an optical boot's `/dev/sr0`);
- the device is a Ventoy stick: the `/dev/mapper/ventoy` mapping a Ventoy boot runs from, which
  has no partition table of its own, the stick partition node a BIOS boot mounts it through, or
  the physical stick whose partition holds that mapping;
- the device is another device-mapper device, a device being known by the number its node opens
  rather than by the node's name;
- the whole disk is one filesystem with no partition table (it names the type, because there is no
  free space to take).

When `sfdisk` will not add the partition, its own error is printed.

**The report for a program.** `--json` prints the report as one line for a settings page:

| Key | Holds |
|---|---|
| `live` | Whether a boot medium is mounted at `/mnt/iso` |
| `store` | `none`, `present`, `refused` or `in-use` |
| `device` | The store's partition, or `null` |
| `type` | The store's filesystem type, or `null` |
| `medium` | The boot medium's disk, or `null` |
| `kind` | What the boot medium is: `stick`; `disc` for any read-only medium, a write-protected stick among them; `ventoy`; or `mapped` for another device-mapper disk; `null` with no medium |
| `writable` | Whether the boot medium can hold a store; `false` for every kind but `stick` |
| `candidates` | The disks a store could be made on: the medium when it is writable, then each removable or USB disk that is writable, has nothing mounted and is not a Ventoy stick |

The welcome tour's live page reads it, offers the candidates, and runs
`pkexec kdos persist create --yes` for the medium or `pkexec kdos persist create /dev/<name> --yes`
for another disk, which the live medium's polkit rule grants the session without a password.

**How the store is found.** The label is the whole interface. At boot the
[initramfs](../06-reference/glossary.md#initramfs), the small system that runs before the real
one, asks `blkid` for a filesystem with that label and uses whichever answers. So the store can
live on the boot stick, on a second stick or on an internal disk.

- No path is written into any configuration file, because device names depend on enumeration
  order and USB does not keep it.
- When more than one filesystem carries the label, the report lists them all. The boot takes the
  one `blkid` answers first, which can change between boots.

**Which filesystems can be a store.** The store must be a filesystem with extended attributes,
hard links and `d_type`, which is why `create` makes ext4.

- FAT and exFAT labels hold at most 11 characters, so neither can carry the 12-character
  `KDOS_PERSIST` and such a store is never found.
- The initramfs refuses an ntfs, iso9660 or squashfs store by name and says so on the console,
  because overlayfs rejects an unsuitable upper layer with the same `EINVAL` it gives for every bad
  mount. `kdos persist` reports such a store as `refused` with its type, and `--json` gives
  `"store": "refused"`.
- A store that is refused or will not mount costs nothing but itself: the session comes up in RAM
  as it would with no store.

The boot side is in
[Boot and init](../03-architecture/boot-and-init.md#the-live-medium-and-persistence).

Three behaviours of the store are easy to miss:

- A store is used from the next boot, not the one that created it. `kdos persist` then
  reports `present, NOT in use by this session` rather than claiming your work is being saved.
  Once it is in use, the report names the device mounted at `/mnt/persist` and shows the free
  space.
- The store's filesystem type comes from the mount while the store is in use. When it is not
  mounted (the boot that created it, or a clean session) `blkid` reads it from the superblock,
  which only root may open, so from an ordinary account the report takes the type udev recorded
  for the device in `/run/udev/data`. It says `unknown type`, and `--json` gives `"type": null`,
  only when neither has one.
- A change that stops the desktop coming up is still there at the next boot. Choose **KDOS
  Live (clean session)** in the boot menu: it passes `nopersist` on the kernel command line, which
  ignores the store for one boot without deleting it.
- From that clean session, `reset` deletes what the store holds: everything in its `upper/`
  directory, only `upper/home` with `--home`, or everything but `upper/home` with `--system`. The
  overlay's scratch directory, `work/`, is emptied each time. A deleted entry in `upper/` is a
  change undone, and a deleted [whiteout](../06-reference/glossary.md#whiteout), the marker that
  records a deletion, brings back the image's file it hid. `reset` refuses while the store is in
  use, because the upper layer of a mounted overlay must not change beneath it. It asks for `yes`
  unless given `--yes`.

**How `create` writes to a disk that is in use.** This is the mechanism, for readers who want it.

- `create` appends a partition with `sfdisk --append` and never rewrites the partition table,
  because the existing entries describe the image the machine is running from. `--wipe never` keeps
  `sfdisk` off the ISO 9660 signature at the start of the disk.
- The medium is mounted as the whole disk, because ISO 9660 starts at its first sector. A mounted
  disk is held exclusively: the kernel refuses to re-read its table and refuses to open any
  partition on it for `mkfs` or `mount`.
- So `create` passes `--no-reread`, registers the new partition with `partx -a`, and makes the
  filesystem through a loop device over the disk at the partition's offset and length, which opens
  the disk without that claim. A loop device presents part of a disk or a file as a disk of its
  own.
- `reset` mounts a store on the boot disk the same way, and so does the initramfs. A store on any
  other disk is opened directly.

### kdos clone

```sh
kdos clone                          # list what may be written to
sudo kdos clone /dev/sdb
```

```
$ kdos clone
source  /dev/sda  9.5G

  DEVICE            SIZE  MODEL
  /dev/sdb          32G   Ultra Fit
  /dev/sdc         8.0G   DataTraveler   (too small)
```

`kdos clone` copies the medium this system booted from onto another device and verifies the copy.
Use it to make a second KDOS stick from the one you are running. It is a raw copy of the image, so
the copy boots exactly what the original boots. What the target device held is destroyed.

- The source is the device mounted at `/mnt/iso`. An installed system has none, so give one with
  `--source`.
- The listing offers only removable or USB disks that pass the refusals below, marking any that is
  too small.

| Flag | Does |
|---|---|
| `-y`, `--yes` | Skip the confirmation, which is otherwise typing the device name; with no terminal and no `-y`, the clone is refused |
| `--no-probe` | Skip the counterfeit-device probe, saying what was given up |
| `--no-verify` | Skip the read-back, saying what was given up |
| `--extent` | Print the image's exact byte count and stop |
| `--source <path>` | An image file or device to clone instead |

**How much is copied.** A small image written to a large stick leaves the device reporting the
large size, so copying the whole device would copy whatever was on it before. `clone` copies only
the image. The length comes from two records inside the image, and the larger wins:

| Record | Covers a partition appended after the ISO 9660 volume? |
|---|---|
| The ISO 9660 primary volume descriptor's volume size | **No** |
| The GPT header's `alternate_lba`, the position of the backup header | Yes |

ISO 9660 is the filesystem format of optical discs, which the KDOS image uses. The KDOS image
needs only the first record:

- Its ISO 9660 volume spans the whole file. The EFI system partition is an El Torito boot image
  inside the volume, which the MBR also names as partition 2, and the image carries no GPT.
- The second record is for a hybrid image made with an appended EFI system partition. There the
  volume descriptor stops short by the size of that partition, and those bytes are what make the
  copy boot.
- An image with neither record is refused as not a KDOS medium.

**What a clone will not write to.** Four refusals stand before a byte is written. A clone never
writes to:

- the medium this system booted from;
- a disk with a filesystem mounted anywhere;
- a disk named by device path in `/etc/fstab`;
- anything smaller than the image.

Each is checked against the whole disk, because the target is a whole disk while everything
identifying the running system names a partition. These rules are wider than a mounter needs: a
mounter chooses something to mount, and this chooses something to destroy.

**The counterfeit probe.** A counterfeit stick reports a capacity it does not have and silently
wraps writes around. The copy then appears to succeed and the verify fails in the middle, which
looks like a broken image.

- When `f3probe` is installed it runs first in destructive mode (the device is about to be
  overwritten anyway), and a counterfeit or damaged verdict refuses the clone.
- The probe writes and reads back across the whole device and takes minutes. Its output is shown
  as it arrives, with an elapsed-time line between its lines on a terminal.
- `--no-probe` skips it.

**The read-back.** After the copy the device is read back and compared. Before the read-back, the
block device's cache is dropped (`BLKFLSBUF`). Otherwise the read would return the bytes this
process just wrote rather than the bytes the flash stored, which is exactly what a counterfeit
stick would get away with. The written and read-back SHA-256 hashes are compared, and a failed
verify prints both.

### kdos speech

```sh
kdos speech transcribe [--notify] [--] FILE...  # a .txt beside each
kdos speech say [--voice NAME] [--] [TEXT...]   # TEXT, or stdin, aloud
kdos speech sync              # Klipper's Read Aloud action
kdos speech list              # the transcription models, which are here
kdos speech get [NAME]        # fetch one; base.en when no name is given
kdos speech where             # the directories searched, their models
kdos speech remove NAME
kdos speech voice list        # the Piper voices, and which are here
kdos speech voice get [NAME]  # fetch one; en_US-lessac-medium unnamed
kdos speech voice remove NAME
```

`kdos speech` turns a recording into text and reads text aloud, both on this machine. whisper.cpp
hears and Piper speaks, each from a model file on the disk, and nothing is sent anywhere. Dolphin's
**Transcribe** action runs `transcribe` (see [Transcribe](plasma-shell.md#transcribe)), and
Klipper's **Read Aloud** action runs `say`.

None of the programs or models is on the image. Each is a port, installed with `kdos update
install`:

```sh
sudo kdos update install whisper.cpp     # whisper-cli: get, transcribe
sudo kdos update install whisper-model-base-en
                       # base.en in /usr/share/whisper.cpp/models
sudo kdos update install piper           # for voice get and say
```

**When a program is missing.** `get` and `transcribe` need `whisper-cli`, and `voice get` and `say`
need `piper`. A verb whose program is missing prints `kdos speech: <port> is not installed — sudo
kdos update install <port>` and exits 1, before anything is downloaded. `get` reports an unknown
model name first. A `transcribe --notify` with no whisper.cpp raises `Transcription failed` /
`whisper.cpp is not installed` too.

**`transcribe`** writes the words spoken in a recording as text:

- It decodes each file with `ffmpeg` to the 16 kHz mono audio whisper reads, into a private file
  in the runtime directory removed on every path out.
- It writes the text beside the file as `FILE.txt`, or `FILE.2.txt` and onward, never over a text
  you already have.
- The model is `$KDOS_WHISPER_MODEL`, else the largest catalogue model in your directory, else the
  largest in the image's.
- `--notify` says when each is done.

**`say`** speaks with a Piper voice, `<name>.onnx` with its `<name>.onnx.json` beside it, from
`~/.local/share/piper/voices` and then `/usr/share/piper/voices`. `--voice` names one.

**`sync`** keeps Klipper's **Read Aloud** action in step:

- The action is there exactly while `piper` and a voice are both installed.
- It is removed, exactly that action, when either goes, saying which (`piper is not installed` or
  `no voice is installed`).
- The change is made through `kwriteconfig6` on `klipperrc`.
- The autostart entry `kdos-speech-sync.desktop` runs `sync` at every login, and `voice get` and
  `voice remove` run it when they finish.

**Voices.** A voice is one language and one speaker, so it is fetched like a transcription model.

- `voice get` fetches the `.onnx` and its `.onnx.json` from Piper's voice repository at its
  `v1.0.0` tag into `~/.local/share/piper/voices`, checks each against a SHA-256 recorded in the
  source, and renames both into place only when both match.
- `say` and Read Aloud find a voice only while its `.onnx.json` is beside it, so a half-fetched
  voice is never used.
- `voice list` marks a voice in your directory `installed`.

| Voice | Size |
|---|---|
| `en_US-lessac-medium` (the default) | 63 MB |
| `en_GB-alan-medium` | 63 MB |
| `de_DE-thorsten-medium` | 63 MB |
| `es_ES-davefx-medium` | 63 MB |
| `fr_FR-siwis-medium` | 63 MB |

**Transcription models.** The `whisper-model-base-en` port puts one model, `base.en`, in
`/usr/share/whisper.cpp/models`. The others range from 32 MB to 3.1 GB, and language and size are
a personal choice, so they are fetched rather than packaged.

- `list` marks a model in your own directory `installed` and one in `/usr/share` `packaged`, and
  `voice list` marks voices the same way.
- `where` prints your directory, then `/usr/share/whisper.cpp/models`, each followed by the models
  in it.
- With no model anywhere, `transcribe` names both `kdos speech get base.en` and `sudo kdos update
  install whisper-model-base-en`.

| Model | Size |
|---|---|
| `tiny.en-q5_1` | 32 MB |
| `base.en-q5_1` | 60 MB |
| `tiny.en`, `tiny` | 78 MB |
| `base.en` (the default), `base` | 148 MB |
| `small.en-q5_1` | 190 MB |
| `small.en`, `small` | 488 MB |
| `medium.en` | 1.5 GB |
| `large-v3-turbo` | 1.6 GB |
| `large-v3` | 3.1 GB |

A `.en` model is English-only and better at English than the multilingual model of the same size.
The `q5_1` models are about 40% of the size of the full model for a difference most people cannot
hear.

**How a model is fetched.** Models go into `$XDG_DATA_HOME/whisper.cpp/models` as
`ggml-<name>.bin`, which needs no privilege, so `get` runs without `sudo`.

- Each download is fetched with `curl` from the upstream model repository. It is checked against a
  SHA-256 recorded in the source and against the ggml magic number, and refused if either fails.
- A model already present is not fetched again.
- Upstream serves the files over TLS and signs nothing. So the checksum guarantees the bytes are
  the ones this release was written against; it does not make the upstream trustworthy (see
  [the security model](../03-architecture/security-model.md)).
- A name is looked up in the table and never pasted into a URL, so a name cannot point the download
  at another host.

An unknown verb exits 2, as every usage error does. A failed download, a checksum that does not
match or a name not in the table exits 1.

---

## The other names on this binary

`kdos` is one of twelve names of a single program. This section covers the other eleven: what each
is for, where it is installed and how it behaves.

The program is built by the `kdos-tools` package from `src/system/kdos-tools/`. It is installed as
`/usr/sbin/ksvc`, with symbolic links for the rest (a symbolic link is a small file that points at
another file). The program chooses what to do from the name it was started under. `kdos-appbox`
uses the same technique for its application shims: one binary and no shell wrapper anywhere in the
chain.

Started under a name it does not know, the program takes its first argument as the tool to run.
`kdos-tools`, the file the build produces, is such a name, so `kdos-tools service list` works
before the links exist.

The twelve names are:

| Name | Installed at | Is |
|---|---|---|
| `ksvc` | `/usr/sbin` | The service supervisor |
| `service` | `/usr/sbin` | The same, under the conventional name |
| `kdos-getty` | `/usr/local/sbin` | Loads the console font and palette, then runs a getty |
| `kdos-bootctl` | `/usr/bin` | The A/B slot tool |
| `kdos` | `/usr/local/bin` | This chapter |
| `kdos-shot` | `/usr/local/bin` | Screenshots through Spectacle |
| `kdos-banner` | `/usr/local/bin` | The login banner |
| `kdos-fetch-app` | `/usr/local/bin` | Install an application into a distrobox with its package manager and export it to the host |
| `kdos-fetch-static` | `/usr/local/bin` | Fetch a single verified static binary |
| `kdos-sfx` | `/usr/local/bin` | The machine's sounds |
| `kdos-mpctl` | `/usr/local/bin` | Music control, and the bridge that puts mpd on MPRIS |
| `kdos-share` | `/usr/local/bin` | [`kdos share`](#kdos-share), under the name KRunner's routes and `mc` run |

The package also installs:

- the **KDOS Help** menu entry, `/usr/share/applications/kdos-help.desktop`;
- the reasons corpus under `/usr/share/kdos/reasons`, which
  [`kdos why` and `kdos explain`](#kdos-why-and-kdos-explain) read;
- the vulnerability database at `/usr/share/kdos/secdb.txt`, with `bundled.txt` beside it, which
  [`kdos cve`](#kdos-cve) reads;
- the two shortcuts under `/usr/share/kglobalaccel`, `Meta+Shift+T` for tiling and
  `Meta+Ctrl+Shift+N` for Night Light ([Keyboard shortcuts](#keyboard-shortcuts));
- Dolphin's **Send with a Code Word** and **Verify** actions, `kdos-share.desktop` and
  `kdos-verify.desktop` under `/usr/share/kio/servicemenus`;
- the notification settings `/usr/share/knotifications6/kdos.notifyrc` ([kdos notify](#kdos-notify));
- two autostart entries under `/etc/xdg/autostart`, `kdos-mpris.desktop` and
  `kdos-speech-sync.desktop`, which every login runs.

`kdos-doc` is its own port, `src/system/kdos-doc`.

### ksvc and service

`ksvc` is the service supervisor. It starts the machine's daemons (programs that run in the
background), watches them, and starts one again when it exits. `service` is the same tool under
the conventional name, and is the one you type to list the services and to start, stop, enable or
disable one. The glossary has a short entry for [ksvc](../06-reference/glossary.md#ksvc).

```sh
service [--user] list
service [--user] status|start|stop|restart <name>
service [--user] enable|disable <name>
```

A service is an executable script, `/etc/init.d/NN_<name>.sh`. The service's name is the
script's name without the number and the `.sh`. A name you give matches a script exactly first,
then as a substring, so `service start ssh` finds `70_sshd.sh`.

`list` prints one line per service: its name, whether it starts at boot, and the first line the
script's `status` printed.

- A script that printed more lines gets ` (+N more)` after it, and `service status <name>` prints
  them all.
- A script that printed nothing gets `—`.
- On a terminal, a line too long for the width is cut so that each service is one row. The cut
  falls at the line's last space that keeps at least half of it, or at a character when there is
  none, and the line ends in `…`. The ` (+N more)` tail is dropped when it would take more than
  half the room.
- `lvm`'s line reads `lvm: <A> of <N> logical volumes active`, and `tlp`'s reads `tlp: <state>,
  profile <profile>, power source <source>`. Run as an ordinary user they say `lvm: needs root to
  list volumes` and `tlp: Error: missing root privilege.`

`restart` runs the script's `stop`, waits a second and runs its `start`.

**Starting a service at boot, or not.** `disable` creates the marker file
`/etc/service.disabled/<name>` and `enable` removes it. The boot scripts skip a service with that
marker (see [Configuration](../06-reference/configuration.md#etcservicedisabledname)).

The marker is named after the argument exactly as you typed it, while the boot scripts look for
the script's own name. So give `enable` and `disable` the full name that `service list` prints.
Tab completion offers it: `service <Tab>` offers the verbs, and `service start <Tab>` (or any verb
that takes a name) those full names, from [its completion file](#tab-completion).

A name that is not a plain name is refused. A plain name is made of letters, digits, `_`, `-` and
`.`, and is at most 64 characters long. Anything else is refused because a name placed into a
file pattern could match anything.

**Help and errors.** `help`, `--help` and `-h` print the usage on standard output and exit 0. A
usage error prints one line on standard error and exits 2. The usage errors are:

- no verb (which prints the usage instead);
- an unknown verb (`service: unknown command 'x' — try: service help`), which is judged before any
  name is asked for;
- a verb without its name;
- a name that is not a plain name;
- `ksvc stop-supervised` or `ksvc check` without a name.

A name that no script matches prints `service: no service '<name>' — try: service list` on
standard error and exits 1. Every message names the program as it was started, `ksvc` or
`service`.

**Your own services.** `--user` works on a second table, the
[user services](../06-reference/glossary.md#user-service) that run for your login. They are the
scripts in `/etc/kdos/user-services`: the session bus, ssh-agent, PipeWire, WirePlumber,
pipewire-pulse, mpd, your timers and your boxes. turnstile, the daemon that looks after each
user's services, starts them through its `ksvc` backend at your first login and stops them at your
last. Their pid, state and log files are in `$XDG_RUNTIME_DIR/ksvc` instead of `/run`
(`$XDG_RUNTIME_DIR` is your login's own runtime directory, `/run/user/<uid>`). With `--user`,
`enable` and `disable` decide whether one starts.

Who works on which table:

- Root always gets the system table, and `--user` is refused for root. A path that a root tool
  took from its caller's environment would let that caller name the pid file the next `stop`
  kills.
- Anyone else can read the system table (`service list`, `service status`, `ksvc check sshd`) and
  gets the same states root sees. The check reads the pid file, the state file and `/proc`, and
  needs no permission to signal a root supervisor.
- Anyone else supervises only into their own table, whose run directory must be theirs and
  writable by nobody else.

**How a daemon is supervised.** The init scripts start their daemons through `ksvc supervise`:

```sh
ksvc supervise [--final-exit CODE]... [--facility NAME]
               [--stop-grace SECS] [--restart-with NAME]
               <name> <command> [args...]
```

It forks a supervisor, a second process that watches the daemon. It writes the supervisor's
process id (its pid, the number the kernel gives each running process) to
`/run/kdos-svc.<name>.pid`, and runs the daemon under it.

The `kdos-svc.` prefix is what keeps the file the supervisor's. `/run/<name>.pid` is where most
daemons write their own pid. A daemon that overwrote the supervisor's id would make `status` say
`[DOWN]`, `stop` drop the file as stale and stop nothing, and `start` run a second copy.

**Starting a service that is already running.** When `/run/kdos-svc.<name>.pid` already names a
live supervisor of that name, `supervise` starts nothing, prints `[SKIP] <name>: already
supervised (pid N)` and exits 0. So `service start` on a running service changes nothing. Two
things would go wrong otherwise:

- A second supervisor would overwrite the pid file, and the first, with its daemon, could then
  never be stopped.
- A second system bus would also take the socket from the clients already connected to the first.
  (The system bus is the D-Bus message bus that the machine's daemons and their clients talk
  over.)

A daemon whose supervisor is gone counts as running too. That is the case after the supervisor
was ended by `SIGKILL`, the signal that ends a process at once and that the process cannot
handle. `supervise` waits for the daemon to exit for at most the stop grace, then prints
`[FAIL] <name>: daemon pid N of a supervisor that is gone is still running` and exits 1.
`ksvc stop-supervised <name>` ends such a daemon.

A live pid alone does not make a service running. The supervisor must also run as the table's
owner, because another account's supervisor of a service with the same name is not this one
(every user has a `pipewire`).

**Where the output goes.** The daemon's output and the supervisor's own start and exit lines go
to two places:

- the system log, under the service's name, one `info` message per line;
- `/run/kdos-svc.<name>.log`, which holds at most 64 KiB with one previous generation beside it
  as `.old`. The file is what is left before the system logger is up and while it restarts.

In the system log, a facility is the label that says what kind of program a message came from,
and the logger's configuration sorts messages into log files by it. The messages go under the
`daemon` facility, so to `/var/log/messages`, unless `--facility` names another: `auth`,
`authpriv`, `daemon`, `user` or `local0` to `local7`. A user service's messages go under `user`
when no `--facility` is given. `41_polkitd.sh` passes `--facility authpriv`, so that what polkitd
prints lands in `/var/log/auth.log` with what it sends to syslog itself.

**Restarting after an exit.** The supervisor restarts the daemon five seconds after any exit. The
exception is an exit status named by `--final-exit` (up to eight can be named). It is for a status
that restarting cannot change, such as thermald on an Intel model it does not know, smartd with no
disk to watch, or a bus daemon whose name another process owns. The supervisor then says so once,
removes its pid file and exits, instead of restarting the daemon every five seconds for as long as
the machine is up. A death by signal is always restarted.

**Restarting with another service.** `--restart-with NAME` ties the daemon to the daemon of
another supervised service. The supervisor looks at that service's state file four times a
second. When that service's daemon differs from the one that was running when this daemon started
(it exited, was restarted, or the service was stopped), the supervisor does three things:

1. It prints `[KDOS] (<name>) NAME restarted or stopped: restarting <name>`.
2. It sends this daemon `SIGTERM`, the signal that asks a process to exit (`SIGKILL` after the
   stop grace).
3. It starts the daemon again. When the other service has no supervisor, that happens at once.
   Otherwise it happens when the other service's daemon is back, and one second later, the time a
   bus that has just started needs to open its socket.

Before every start, a supervisor of NAME that is between two runs of its daemon is waited for.
Such a restart is not a failure and does not wait the five seconds.

That holds only for a daemon the supervisor itself ended. A daemon that exits by itself when the
other service goes is seen as an ordinary exit: its status is recorded, and it is started again
five seconds later. What the option adds for such a daemon is the wait before the start.

Two groups of scripts pass the option:

- `--restart-with dbus` is passed by the scripts of the daemons that own a name on the system bus:
  elogind, NetworkManager, `kdos-settingsd`, accounts-daemon, `kdos-sysupdated`, iio-sensor-proxy
  and tlp-pd. elogind, NetworkManager and accounts-daemon do not exit when the bus goes. Without
  the option, a restarted bus leaves such a daemon running with no name on the new bus while
  `check` reports `[ OK ]`. The other four exit when the bus goes and are started again
  five seconds later, and the option holds that start until the bus's daemon is back.
- `45_mdns.sh` passes `--restart-with avahi-daemon` the same way, so `kdos-mdnsd` is restarted
  with Avahi and held while Avahi is between two runs.

**Stopping.** The supervisor runs in its own session and process group. A process group is a set
of processes that one signal can be sent to together. So `ksvc stop-supervised` (what a script's
`stop` calls) signals the supervisor, the daemon and the log forwarder together. A supervisor
that did not lead its own group would be killed alone, orphaning the daemon while reporting
success.

`stop-supervised` works in these steps:

1. It creates `/run/kdos-svc.<name>.stopping` for as long as it runs.
2. It sends `SIGTERM`.
3. It waits for every process in the group to exit, checking every 50 ms, for at most the stop
   grace: five seconds, or what `--stop-grace` (1 to 600) named.
4. Whatever is still running then gets `SIGKILL`, after the line
   `[KDOS] (<name>) Still running after Ns, killing`.

A daemon that exits at once is stopped at once. One whose clean shutdown takes longer names a
longer grace: `76_postgresql` passes 30, `83_samba` 15 and `65_turnstiled` 60, every user's
services within it. A daemon that moved itself into a process group of its own is signalled by
its pid as well.

A `SIGTERM` sent to the supervisor alone is passed on to the group, and to a daemon that left the
group by its pid, before the supervisor exits, so the daemon goes with it. A supervisor that
finds the file from step 1 passes nothing on, so during a `stop-supervised` the daemon gets one
`SIGTERM`, not two: llama-server, for one, takes a second as "exit at once".

The forwarder ignores the group's `SIGTERM` and leaves when the daemon closes its output, so a
stopping daemon's last lines still reach the log.

**The state file and `ksvc check`.** The pid file names the supervisor, which outlives every exit
of its daemon. So the supervisor also keeps `/run/kdos-svc.<name>.state`, which records:

- whether the daemon is running or waiting to be restarted;
- its pid, and since when;
- how many failing exits it has had in a row;
- the last exit status;
- the stop grace.

Whether an exit counts as a failure depends on its status and on how long the daemon ran:

- A non-zero exit is a failure, and starts the count again at one after a run of 60 seconds or
  more.
- An exit with status 0 is a failure only after a run shorter than five seconds, a daemon giving
  up at once (ModemManager exits 0 when its bus name is taken).
- After a longer run, an exit with status 0 is a clean exit and clears the count, because a
  periodic job's `snooze` exits 0 after every job it runs.

`ksvc check <name>` prints one of these lines, and exits 0 for `[ OK ]` and 1 for the rest:

| Line | When |
|---|---|
| `[ OK ] <name>  (pid N)` | The supervisor is alive, and its daemon is running, exited 0, or is being restarted with the service `--restart-with` names |
| `[FAIL] <name>  (exited with code N; restarting)` | The supervisor is waiting five seconds to start the daemon again after a non-zero exit, or after its second failing exit in a row of any status; `M failed starts in a row` is added once there are two or more |
| `[FAIL] <name>  (crash loop: M failed starts in a row, last exit code N; pid P)` | The daemon is running again after two or more failing exits in a row, and has not yet run 60 seconds |
| `[FAIL] <name>  (supervisor gone; daemon pid N still running)` | The supervisor named by the pid file is gone, and the daemon it last started still runs in its process group |
| `[DOWN] <name>` | No pid file, or its supervisor and its daemon are gone |

Stopping the service, and a final exit, remove the state file with the pid file.

### kdos-bootctl

`kdos-bootctl` manages the A/B root slots and each slot's kernel on the EFI system partition. A
[root slot](../06-reference/glossary.md#root-slot) is one of the two root filesystems, A and B, on
an installed disk: one is live, and an update is written into the other. The EFI system
partition, the [ESP](../06-reference/glossary.md#esp), is the partition the firmware loads its
boot program from. `kdos update` and `kdos-sysupdated` run this tool for you, and the initramfs
runs it at boot. `kdos-bootctl status` shows which slot is active.

Its state is the file `/boot/efi/EFI/kdos/bootstate`, and it rewrites the `/KDOS` entries of
`limine.conf`, the boot menu's configuration file, to match.

The state file lives on FAT, which has no journal. A journal is the record some filesystems keep
so that a write cut off half-way can be finished or undone. Without one, every write is done in
steps: a temporary file, its `fsync`, a rename, then an `fsync` of the renamed file and a `syncfs`
of the ESP. (`fsync` asks the kernel to put one file onto the disk before going on, and `syncfs`
does the same for a whole filesystem.) Every other file it writes or removes there settles the
same way.

On Linux's vfat a directory `fsync` does not carry a rename onto the disk. The reused directory
entry is written through the renamed file's inode, so the file's own `fsync` writes it, and the
`syncfs` writes the FAT and everything else
([why](../03-architecture/boot-and-init.md#counting-and-confirming)). A file that cannot be parsed
is treated as absent, never as partial.

Each job is a verb:

| Verb | Does |
|---|---|
| `status [--json]` | The active slot, the candidate, attempts and the `BootNext` trial state, and which version each slot holds (the default verb). A slot marked by `unfill` adds the line ``unfilled <x>: an update stopped while writing this slot. The next update writes it again; to write it at once, run kdos update apply --mount as root``, and a trial set aside by picking the confirmed slot at the boot menu adds `abandoned <x>: set aside at the boot menu` |
| `list [--json[=short\|pretty\|off]]` | The boot entries, one per slot, in the shape `bootctl list --json` prints |
| `select [<a\|b>]` | Run at boot by the initramfs: decide which slot's root to use, given the boot-menu entry that was picked, and roll back a candidate whose trial boot was spent (recorded in `failed`). Picking the confirmed slot's entry sets the candidate aside, recorded in `abandoned`, which no notice reports as a failure: during a menu-led trial, and from a BootNext trial menu, whose confirmed-slot entries carry `kdos_menu=trial`. A BootNext boot that reaches the confirmed slot without that word is a firmware fallback and is recorded in `failed` |
| `try <a\|b> [n]` | Mark a slot as the candidate for the next boot. With UEFI variables it arms a one-shot `BootNext` trial; otherwise the menu leads with the candidate for `n` boots (default 3). Refused for the active slot, a slot with no root, a slot with no kernel on the ESP, or an unfilled slot (`bootctl: slot <x> is incomplete — an update stopped while writing it; `kdos update apply` writes it again`), each with exit 1 |
| `cancel` | Forget a trial that has not booted: the firmware's one-shot first, then the state, so a power cut between the two comes up on the confirmed slot. `no trial is armed` when there is none |
| `mark-good` | Confirm the running slot after a successful boot, clearing the trial. `kdos-sysupdated` runs it once both bless marks exist; a trial armed earlier in the same boot is left as it is. When the kernel command line names a `bootstate=` and the state cannot be read it exits 1 with `bootctl: the command line names a boot state and <path> cannot be read — is the ESP mounted?`; with no `bootstate=` it exits 0 |
| `unfill <a\|b>` | Record that an update is writing that slot (`unfilled = <x>` in the state) and rewrite `limine.conf` without the slot's `/KDOS <version> (slot <X>)` entry. `kdos update apply` runs it before its first write into the slot. Refused with exit 1 for the active slot (`bootctl: slot <x> is active; it is not written`) and an armed one (`bootctl: slot <x> is armed — cancel the trial first; it is not written`); exit 1 with `bootctl: cannot rewrite the boot menu` when the menu cannot be written, and 2 on bad usage |
| `set-slot <a\|b> <uuid> [<luks-uuid>]` | Record a slot's root filesystem and, when encrypted, its LUKS container; without one the slot is recorded as unencrypted |
| `crypt <fs-uuid>` | Print the LUKS container recorded for the slot whose root filesystem has that UUID; asked by the initramfs after `select`, silent with exit 1 when there is none |
| `deploy <root> [<a\|b>]` | Copy the kernel and initramfs from a slot's root into that slot's directory on the ESP, with the root's identity as `EFI/kdos/<slot>/release`. A file already there byte for byte is not written again, and when neither is the line says the slot `already boots` its kernel. Deploying into the unfilled slot clears the mark and rewrites the menu, so its entry comes back. The installer writes each slot's first `release` record itself, `a` and, on an A/B install, `b`, so both slots carry a version from the first boot |
| `theme [--print] [<accent>]` | Write the accent's console palette to `/etc/vtrgb` and rewrite the theme lines of `limine.conf`, leaving a menu that already carries the accent unwritten (the default accent when none is named); a machine with no `limine.conf` (the live medium) still gets the console palette, then exits 1 with `bootctl: no bootloader configuration at <path> — boot menu unchanged` on standard error, which `kdos-powerd` reports as `ok <accent> (boot menu unchanged)`; exit 2 for an accent it does not know. `--print` prints the `limine.conf` lines and writes nothing |
| `splash phosphor\|snow\|modern` | The boot splash's motion, as `kdos.splash=` on every KDOS entry |
| `palette [<accent>]` | Print the console palette (the `/etc/vtrgb` format) for an accent, the default one when none is named |

**The JSON output.** `status --json` prints one line. Its keys are in two groups:

- `configured`, `live`, `active`, `trying`, `slot_a`, `slot_b`, `crypt_a`, `crypt_b` and `running`
  are read by `kdos update` with exact string matches, each spelled `"key": value` with the space,
  so their spelling is an interface.
- The others are for readers that parse JSON: the System Versions page, the logout screen, the
  notices and `kdos-sysupdated`. They are `attempts`, `bootnext`, `next`, `failed` (a trial that
  ended unconfirmed, or `null`), `abandoned` (a trial set aside at the boot menu, or `null`),
  `unfilled` (the unfilled slot, or `null`), `entry` and `slots` (each slot's state, title,
  version, build, date, tree and kernel).

When more than one state applies to a slot in `slots`, one wins:

- The unfilled slot's state is `incomplete`, which takes precedence over `failed`, and `failed`
  over `abandoned`.
- A running slot that is neither the confirmed one nor on trial, picked at the boot menu, is
  `visiting`, ahead of all three.

For a visiting slot the text reads `slot <x>   <title>, visiting (this boot only)` and ends
`trying   nothing — this boot was picked from the menu; the next boot starts <active>`. A boot of
the confirmed slot ends `trying   nothing — this slot is confirmed good`.

**A machine with one root.** An install with one root has a boot state naming slot A alone:
`status --json` prints `"configured": true` with `"slot_b": ""`, and the text's `other` line reads
`other    none: this machine has one root and no rollback`.

**A machine with no boot state.** With no boot state at all, `status` and `list` exit 1. What
they say depends on where they run:

- On the live medium, where `/` is an overlay in `/proc/mounts`, they say `this is the live medium
  — it has no boot state and no slots; install KDOS for A/B updates and rollback`, and
  `status --json` prints `{"configured": false, "live": true}`.
- Where the directory that holds `EFI/kdos/bootstate` is no mount point (it is on its parent's
  filesystem, as `/boot/efi` is in the emergency shell), `status` says `the ESP is not mounted at
  /boot/efi, so the boot state cannot be read; mount /boot/efi`.
- Elsewhere they say
  `no boot state at /boot/efi/EFI/kdos/bootstate — this machine has one root and no rollback`, and
  `status --json` prints `{"configured": false}`.

**Reading the state without root.** The ESP is root's alone. So every run as root against this
machine's own state also writes world-readable copies that a session can read:

- `/run/kdos/bootstate.json` (`status --json`);
- `/run/kdos/bootstate.txt` (`status`'s text);
- `/run/kdos/boot-entries.json` (`list --json=short`);
- `/run/kdos/slot.json`.

A `status` or `--json` read that cannot open the state file prints those copies instead. That is
how the logout screen, the welcome tour, About this System and a user at a shell answer without
root. A user's `status` with no copy published says ``the boot state at
<path> is readable by root alone; `kdos-bootctl status --json` prints the copy published in
/run/kdos`` and exits 1.

`kdos-sysupdated` refreshes the copies at start, every half minute and after each change it
makes. `try`, `cancel`, `mark-good`, `set-slot` and `deploy` write them as they change the state.

`kdos-bootctl` is also copied into the
[initramfs](../06-reference/glossary.md#initramfs), the small archive the kernel unpacks into
memory and runs first. The full boot flow is in
[A/B slot selection](../03-architecture/boot-and-init.md#ab-slot-selection).

### kdos-shot

`kdos-shot` takes a screenshot, or reads a QR code that is on the screen.

```sh
kdos-shot [region|screen|full|window|qr]
kdos-shot --help
```

Spectacle, KDE's screenshot program, takes the picture, in its background mode without its own
notification (`spectacle -b -n -o <file>`). It is the one program KWin hands a screen to, through
its ScreenShot2 interface. What `kdos-shot` adds is the naming, the clipboard, one notification
and `qr`.

When you drag out a rectangle, it stays in Spectacle's overlay after the drag, where you can
still move or resize it. Nothing is captured or decoded until you accept it.

The modes are:

| Mode | Takes |
|---|---|
| `region` (the default) | A rectangle you drag out (`spectacle -r`) and accept with `Return` or the overlay's **Accept**; `Escape` cancels and saves nothing |
| `screen` | The screen under the pointer (`-m`) |
| `full` | Every screen (`-f`) |
| `window` | The active window (`-a`) |
| `qr` | A rectangle you drag out and accept with `Return` or the overlay's **Accept**, read as a QR code by `zbarimg`, with the decoded text copied to the clipboard |

Four things happen to a screenshot:

- It is saved as `~/Pictures/Screenshots/kdos-<date>-<time>.png` (`kdos-%Y%m%d-%H%M%S.png`), or
  under `$XDG_PICTURES_DIR/Screenshots` when that variable is set.
- It is copied to the clipboard with `wl-copy`.
- It is announced in a notification.
- Its path is printed.

A second shot in the same second is `kdos-<date>-<time>-2.png`, then `-3` and on. The name is
reserved before Spectacle runs, so no shot replaces another. A notification the server refuses
(Plasma limits a burst) is not reported.

`qr` is handled differently, because a QR code is a secret more often than not: a Wi-Fi password
or a pairing token.

- It writes its picture only to the runtime directory and deletes it on every path out, so
  nothing appears under `~/Pictures`.
- The decoded text goes to the clipboard and nowhere else, without the trailing newline.
- The notification says only that a code was copied, never what it says.

Every argument is read before anything is done:

- `-h` and `--help` print the usage to standard output and exit 0.
- `--geom` is refused with an error and exit 1, before the screenshot directory is made, because
  selection on this desktop is done with the pointer.
- Any other option, a second mode or an unknown mode prints the usage to standard error and exits
  1, so a mistyped argument never leaves the command waiting for a drag.
- Without Spectacle it says so and exits 1.

The `Print` keys run Spectacle itself; `kdos-shot` is what KRunner's `capture.*` routes run.

### kdos-banner and kdos-getty

These two look after the text console. `kdos-banner` draws the login banner, and `kdos-getty`
prepares each console before its login prompt.

`kdos-banner` draws the KDOS logo beside the output of `fastfetch --logo none` (fastfetch is a
program that prints a summary of the system), revealed line by line like a CRT beam. While it
animates, any key skips the rest.

On a short terminal (one whose height is known) it shrinks to fit, keeping the `user@host`,
**SYSTEM** and OS lines at the top of the fetch on screen:

1. When the logo, the fetch and a prompt row do not fit, the logo is left out and the fetch is
   printed alone.
2. When the fetch and a prompt row still do not fit, whole sections (the blocks between blank
   lines) are dropped from the fetch's end until the rest fits.
3. When no section break fits, the fetch is cut one row short of the screen.

`--plain` prints the banner with no animation, so its output is the same every time and can be
compared. The same plain banner is printed when standard output is not a terminal, when
`KDOS_NO_ANIM` is set, when `TERM` is unset or `dumb`, or when the terminal is too short for the
banner.

fastfetch takes its parent process for the shell, and that parent is `kdos-banner`. So the banner
runs it with `FFTS_IGNORE_PARENT=1`: the **Shell** row then names the login shell, and the
**Terminal** row the terminal fastfetch detects past it (`konsole` in Konsole).

The fetch's **Alien apps** row is the number on [`kdos status`](#kdos-status)'s `Alien apps`
line: the entries of the baked table `/usr/share/kdos/alien-apps`. The exported launchers in
`~/.local/share/applications` are `kdos status`'s `Exported apps` and are not in the banner.

`kdos-getty <ttyN> <getty...>` wraps each console getty in `/etc/inittab`. A getty is the program
that puts the login prompt on a console. Before it runs the getty, `kdos-getty` does three things
in order:

1. It puts the console back into text mode. The splash leaves tty1 in graphics mode for the
   display manager, and a getty on a console in graphics mode would wait at a prompt nobody can
   see.
2. It waits for the kernel's framebuffer console to take over the terminal. Loading the font
   earlier would be undone, because the take-over resets every console to the kernel's built-in
   font.
3. It loads the `ter-kdos32n` font and the accent's sixteen colours from `/etc/vtrgb`.

Limits, control groups and the session itself are not its job. Every login below it is a PAM
login (PAM, Pluggable Authentication Modules, is the library a login program calls to check a
user and set up the session), and `pam_limits` and `pam_elogind` do all three.

### kdos-fetch-app and kdos-fetch-static

These two bring in software from outside KDOS. `kdos-fetch-app` installs an application from
another distribution's archive into a container, and `kdos-fetch-static` downloads one static
binary and checks it before installing it.

```sh
kdos-fetch-app [--box <name>] [--image <image>] <app>
kdos-fetch-app --remove [--box <name>] <app>
sudo kdos-fetch-static <name> <url> <sha256>
```

`kdos-fetch-app` installs an application into a distrobox container with the box's own package
manager (`apt-get`, `dnf` or `pacman`), and exports to the host what the package installed. A
distrobox container runs another Linux distribution inside this one. It is the route for a program
that exists in another distribution's archive and nowhere else.

Its steps print as `==>` lines as they happen, piped or not, and `-h` or `--help` prints the usage
and exits 0. For example, these install Firefox ESR into the default box, install neovim into an
Arch box, and remove Firefox ESR again:

```sh
kdos-fetch-app firefox-esr
kdos-fetch-app --box arch --image archlinux:latest neovim
kdos-fetch-app --remove firefox-esr
```

`--box` names the box and defaults to `kdos-debian`. `--image` names the image a new box is made
from. It defaults to `debian:stable` and is used only when the box does not exist yet.

A box the command creates is made with `distrobox create --no-entry`, so the menu gets a launcher
for the application only, not for the box itself. distrobox's closing `successfully created` and
`To enter, run:` lines are not printed.

**What is exported.** Exporting makes a program inside the box usable from the host, as a menu
launcher or as a command. The package's own file list (`dpkg-query -L`, `rpm -ql` or
`pacman -Qlq`) decides what is exported:

- Each desktop file directly under `/usr/share/applications` becomes a launcher. It is handed to
  `distrobox-export` by its full path, so exactly that file is exported, and its `StartupWMClass`
  is set to the file's name without `.desktop` when the file names none. Arch's `neovim` is
  exported as `nvim`.
- Each command directly under `/usr/bin` becomes a wrapper in `~/.local/bin`.

The launcher needs one more step. distrobox names an export `<box>-<file>.desktop`, but KWin and
the Task Manager find a window's icon by the desktop file named after its app id
([`kdos appid`](#kdos-appid)). So when no `<file>.desktop` exists in `XDG_DATA_HOME` or
`XDG_DATA_DIRS`:

- the export is copied to `~/.local/share/applications/<file>.desktop` with
  `X-KDOS-Fetch-Box=<box>` and the same `Exec` and `Icon`;
- the export itself gets `NoDisplay=true`.

The copy is then the one entry the menu lists, a pin names and the Task Manager resolves the
window to, so a pinned launcher and its running window are one task. When the host already has an
entry of that name, it is left to the host's application, and the export stays the visible one.

**A GTK 4 application in the default box crashes as it opens.** A distrobox reaches KWin
untagged, and the GTK 4.18 that `debian:stable` ships dies on the Wayland interface KWin offers an
untagged client. The cause and the `GDK_BACKEND=x11` workaround are in
[known gaps](../06-reference/known-gaps.md#a-gtk-418-program-outside-a-box-crashes-as-it-opens-its-display).
The catalogue's GTK 4 applications (`kdos app install`) are not affected.

**The first run needs the network**, even when the image is already in the image store. On a
box's first start distrobox installs `sudo` and the rest of its dependencies into it.

What you see while it runs:

- distrobox's setup steps reach the terminal as distrobox writes them. The exception is its
  closing `Container Setup Complete!`, which distrobox prints even when that install failed and
  which is therefore dropped. The command's own lines report the outcome.
- Before the package manager runs, the command prints `==> Running <manager> inside the box (a
  few minutes the first time)`. The manager's own output is not shown, on an install as on a
  `--remove`.

A box without `sudo` is taken for one whose first setup did not finish. What happens next depends
on the box:

| The box | What happens |
|---|---|
| Created by this run | Removed with `distrobox rm --force`; exit 1 with `kdos-fetch-app: the box <box> did not finish its first setup — the network is needed the first time; run again when online` |
| `kdos-debian`, from before | Removed and created again once over the `--image` image before the install. If the new box has no `sudo` either, it is removed and the command exits 1 with the same sentence; if the old box cannot be removed, the command exits 1 naming `distrobox rm kdos-debian` as the repair |
| Another name given with `--box` | Left alone; exit 1 naming `distrobox rm <box>` as the repair |

An image with none of the three managers is refused with `kdos-fetch-app: <image> has none of
apt-get, dnf or pacman` and exit 1. A box the same run created for it is removed again with
`distrobox rm --force`; a box that existed before is left alone.

**`--remove`** deletes the exports the package's file list names, and each copy that box's export
made, then uninstalls the package. A package that is not installed in the box is refused with
`kdos-fetch-app: '<app>' is not installed inside '<box>'` and exit 1.

Two details of a removal protect files and pins that are not the box's:

- `distrobox-export --delete` removes `~/.local/share/applications/<file>.desktop` along with the
  export. So before the delete, the command reads whether that file is the box's copy. Any other
  file of that name (your own entry, another box's copy) is written back afterwards with its bytes
  and mode, or as the same symbolic link. One that cannot be read first is named in a warning,
  since the delete takes it.
- The Task Manager keeps a pin whose desktop file is gone and draws it as a blank document. So
  each deleted launcher is taken out of the `General/launchers` list of every Task Manager in the
  session, through `plasmashell`'s `evaluateScript`. A deleted launcher is
  `applications:<box>-<file>.desktop`, and `applications:<file>.desktop` for a copy it deleted, or
  the `file://` URL of either. A pin kept to some activities is matched on the URL after its
  `[<activities>]` prefix. With no `plasmashell` answering there is nothing to unpin and the step
  is skipped.

**A name cannot run a command.** The application name reaches the box's package manager as a
separate argument and is never pasted into a command string. So a name containing a quote or
other shell characters is looked up as a name and cannot run anything as the box's root.

**`kdos-fetch-static`** downloads `<url>`, checks it against `<sha256>`, and installs the binary
(or, from a tarball, the file called `<name>`) as `/usr/local/bin/<name>`. The `<sha256>` is a
checksum: a fingerprint of the file's contents, so a download that differs from the one you named
does not match. The command must run as root, because it writes there, which is why the synopsis
runs it with `sudo`. A `.tar`, `.tar.gz`, `.tgz`, `.tar.xz`, `.tar.bz2` or `.tar.zst` URL is
treated as a tarball; anything else as a plain binary.

### kdos-sfx

`kdos-sfx` plays the machine's sounds, and writes them out as sound files for the build.

```sh
kdos-sfx [--voice kdos|winter] login | notify | error | degauss
kdos-sfx [--voice kdos|winter] logout | warning | complete
kdos-sfx [--voice kdos|winter] added | removed
kdos-sfx --route
kdos-sfx render <dir> [--format oga|wav] [--voice kdos|winter]
```

The machine's sounds are synthesised from square and triangle waves in the program itself, so
there are no sample files.

**Rendering.** `render` writes the sounds out once, at build time, as the KDOS sound theme's files
(the `kdos-sounds` port runs it). The files carry the freedesktop names Plasma plays:
`desktop-login`, `desktop-logout`, `message-new-instant`, `dialog-error`, `dialog-warning`,
`complete`, `device-added` and `device-removed`. So the session and this command make the same
noise from the same numbers.

**Playing.** Played by name, a sound goes through `pw-cat` when PipeWire is running and through
`aplay` otherwise (the console case). The command returns at once while a child process plays.
`--route` prints which it would use.

With no audio device, no player or no session it exits 0 without a word, because a decoration that
prints an error at every login is one people remove. `$KDOS_NO_SFX` set to anything mutes it.

**Voices.** There are two voices. `kdos`, the default, has every sound. `winter` has three, made
of bells:

- the opening phrase of "Jingle Bells" (James Lord Pierpont, 1857, in the public domain) for the
  login;
- a falling three-bell figure for the log-out;
- one high bell for a notification.

Played, a sound the winter voice lacks is the kdos voice's. Rendered with `--voice winter`, only
those three files are written, into the `kdos-winter` theme (`/usr/share/sounds/kdos-winter/`).
That theme inherits `kdos` for the rest and is what [`kdos season`](#kdos-season) selects; it is
also listed on the System Sounds page.

### kdos-mpctl

`kdos-mpctl` controls music playback from a script or a KRunner line, and connects mpd, the Music
Player Daemon, to Plasma's media controls.

```sh
kdos-mpctl toggle | stop | next | prev
kdos-mpctl mpris
```

**The bridge.** mpd speaks its own protocol and no MPRIS, the D-Bus interface that desktop media
controls use to talk to a player. Plasma reaches a player only through MPRIS: the media keys, the
Media Player applet, the lock screen's controls and KDE Connect all ask the session bus, the
D-Bus message bus of your login.

`mpris` is the bridge. It is a small service, started at login by the autostart entry
`kdos-mpris.desktop` (only where mpd is installed).

- While mpd is running, it owns `org.mpris.MediaPlayer2.mpd` and answers for it.
- It follows mpd's own `idle`, so the applet's title and play state change when mpd's do, without
  polling.
- A client works out the position itself from the last one it read. When a wake finds mpd more
  than a second off that course, after a seek or a repeat back to the start of the same song, the
  bridge sends MPRIS's `Seeked` signal with the new position, so the seek bar jumps with it.
- With no mpd it holds no name and looks again every five seconds, so mpd started, stopped and
  restarted under it keeps its media keys.
- It ends with `SIGTERM` or with the session bus.

**The transport verbs.** `toggle`, `stop`, `next` and `prev` are what a script or a KRunner line
runs. Each first picks one player. mpd (over its socket at `$XDG_RUNTIME_DIR/mpd/socket`, never
TCP) and every MPRIS player on the session bus are ranked on one scale: playing 3, paused 2,
anything else 1. The highest takes the key, and mpd wins a tie:

- a playing mpd always takes it;
- a paused mpd beats a paused MPRIS player;
- a stopped mpd yields to any MPRIS player that is playing or paused, but keeps the key over a
  stopped one, because its queue is the music this login set up;
- among MPRIS players, the first at the best rank wins.

One player answers each key, never two, or a toggle would start one while it paused the other.
`toggle` sends a stopped mpd `play`, because mpd's bare `pause` does nothing while stopped. A
player that does not answer within two seconds costs that key press and nothing else. With no mpd
and no player on the bus it prints `no player on this login` and exits 1.

**Setting up mpd.** The image ships no `mpd.conf`. Writing one is what starts mpd at the next
login (or at once, with `service --user start mpd`). The user service makes
`$XDG_RUNTIME_DIR/mpd` before it starts mpd, and `/etc/profile.d/45-mpd.sh` sets `MPD_HOST` to the
socket in it, so `rmpc`, the mpd client KDOS ports, and any other client that reads `MPD_HOST`
find the same daemon.

This configuration serves that socket and plays through PipeWire. Save it as
`~/.config/mpd/mpd.conf`:

```text
music_directory    "~/Music"
playlist_directory "~/.local/share/mpd/playlists"
db_file            "~/.local/share/mpd/database"
state_file         "~/.local/share/mpd/state"
bind_to_address    "$XDG_RUNTIME_DIR/mpd/socket"
audio_output {
    type "pipewire"
    name "PipeWire"
}
```

mpd expands `~` and `$XDG_RUNTIME_DIR` itself. The directories under `~/.local/share/mpd` must
exist before the first start.

`libbasu`, the D-Bus library, is loaded at run time rather than linked. The reason is that this
binary is also `ksvc`, `kdos-getty` and the `kdos-bootctl` the initramfs copies with a hand-kept
library list.

## See also

- [Administration](../02-user-guide/administration.md): these commands in the jobs they belong to
- [Command index](../06-reference/command-index.md): every command on the system
- [KWin](kwin.md): the compositor `hey` asks for its windows, Phosphor mode and the shortcuts
- [Plasma's shell](plasma-shell.md): the desks, KRunner and the tray applets these commands feed
- [KDOS's settings pages](kdos-settings.md): the pages that read `phosphor`, `desk` and the boot state
- [Discover](discover.md): the graphical side of `kdos update` and `kdos app`
- [The daemons](daemons.md): what `doctor` checks and `ksvc` supervises
- [Theming](../02-user-guide/theming.md): `kdos theme` and `kdos phosphor` from the user's side
- [Applications](../02-user-guide/applications.md): `kdos app` and `kdos search` from the user's
  side
- [kdos-appbox](kdos-appbox.md): the program `kdos app` drives
- [Boot and init](../03-architecture/boot-and-init.md): A/B slots, persistence and service scripts
- [Packaging](../03-architecture/packaging.md#updating-a-machine): what an update is, in full
- [How KDOS is built](../05-developer/how-kdos-is-built.md): the build that `kdos rebuild` reruns
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#updates): how `kdos update` and
  `kdos rebuild` compare with the way other distributions update and self-host
- [The ports catalogue](../06-reference/ports-catalogue.md): every port `kdos update` and `kdos cve`
  compare against

<!-- book-nav -->
---

*Part IV — Programs, chapter 28.* Previous: [27. kinstall](kinstall.md) · [Contents](../README.md) · Next: [29. kdos-bb](kdos-bb.md)
