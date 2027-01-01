# Command index

This chapter is a lookup table for the commands KDOS writes itself. Use it when you meet a
`kdos-*` name at a prompt, in a log or in a process list and want to know what it is, which
directory it is installed in and which chapter explains it.

Each row gives the command, a one-line description and a link to the full description. The
chapter does not explain the commands. For the words it uses, see
[The programs](../04-programs/README.md) or the [glossary](glossary.md). The chapter ends with
the scripts and `make` targets a contributor runs on the machine that builds KDOS.

Most of what is on a KDOS machine is built from `ports/core/` (bash, Konsole, Plasma, podman, mpv
and the rest). Each piece of software there is a [port](glossary.md#port): a directory that
describes how to build it. That software belongs to its upstream project, the people who write
it, and upstream's manual pages and handbooks describe it.
[The ports catalogue](ports-catalogue.md) lists every port by [shelf](glossary.md#shelf) (the
subject directory it is filed under), with its [phase](glossary.md#phase) (the stage of the build
it belongs to).

This index lists only what the KDOS repository writes itself:

- the programs under `src/`;
- the scripts under `fs/`;
- the few commands a port [recipe](glossary.md#recipe) adds to its package under a name of its
  own.

A recipe that installs a wrapper under the upstream program's own name, such as `chromium`, is
left out, because upstream's documentation still describes that command.

Two sections are the exception and list upstream commands:
[the upstream commands the desktop and the book name](#upstream-commands-the-desktop-and-the-book-name)
and [the upstream commands the boot path and the book name](#upstream-commands-the-boot-path-and-the-book-name).
They are here because init (the first program the system starts), the service scripts and this
book's procedures run them by name.

Many of these commands also have a manual page. On an installed system, `man <command>` works
for:

- every `kdos-*` row in the tables before [Host-only tools](#host-only-tools);
- `kdos`, `kpkg` and its other names, `ksvc`, `service`, `kinstall` and `xdg-terminal-exec`.

The `kdos-doc` port builds each of those manual pages from this table. The row's description
becomes the page's one-line summary, and the book section the row links to becomes its body. See
[Manual pages and the book](../04-programs/kdos-command.md#manual-pages-and-the-book).

## Where the commands live

When you want to find a command's file, or to know why one copy of a name is found before
another, this section says where each kind of command goes. KDOS installs its own commands into
seven directories:

- Compiled programs from `src/` go in `/usr/bin`. The daemons (programs that run in the
  background, with no window) go in `/usr/sbin`.
- The session scripts from `fs/`, `kdos` and the other session-side names of the `ksvc` binary,
  and the `kdos-appbox` names go in `/usr/local/bin`. That directory comes before `/usr/bin` on
  the `PATH` that `/etc/profile` sets. `PATH` is the list of directories the shell searches for
  a command, in order.
- `kdos-bootctl` is a name of the same `ksvc` binary, but it is in `/usr/bin`. The build of the
  [initramfs](glossary.md#initramfs) (the small archive the kernel unpacks into memory and runs
  first) copies it from that path.
- Helpers that only another program starts go under `/usr/libexec`.

| Directory | What is there |
|---|---|
| `/usr/bin` | `kdos-boxsock`, `kdos-pack`, `kdos-splash`, `kdos-theme`, `kdos-bb`, `kdos-doc`, `kdos-notice`, `kdos-installer-gui`, `kdos-migrate`, `kdos-webapps`, `kdos-windows-program`, `kdos-discover-catalog`, `kinstall`, `kpkg` and its four other names, `kdos-bootctl`, the daemon clients `kdos-power` and `kdos-energy`, and the wrapper scripts ports write |
| `/usr/sbin` | The seven daemons, and `ksvc` with its second name `service` |
| `/usr/local/bin` | `kdos` and the other session-side names of the `ksvc` binary, `kdos-appbox` with `kdos-box`, `xdg-open` and one shim per boxed application, and the session scripts from `fs/` |
| `/usr/local/sbin` | `kdos-dm`, which `/etc/inittab` runs on `tty1` and which runs SDDM, and `kdos-getty`, which `/etc/inittab` runs on `tty2` |
| `/usr/libexec/kdos` | `kdos-boxinit`, which runs inside a box; `kdos-runner`, started by D-Bus for KRunner; `kdos-fwask` and `kdos-library-place`, started by the session's autostart; and the `about-*` scripts the Health page and About this System run |
| `/usr/libexec/kdos-discover` | `kdos-ports-helper` and `kdos-ports-builder`, which Discover runs through polkit to install a port prebuilt, build it here, or remove one installed on request |
| `/usr/lib/turnstile` | `ksvc`, a shell script from `fs/` and not the `ksvc` binary: the backend `turnstiled` runs at a user's first login, which starts that user's services under `/usr/sbin/ksvc` |

## Binaries with several names

This section explains why different commands in the tables below turn out to be the same file.
Many of the commands below are one binary (a compiled program file) installed under several
names. Every name but the binary's own is a symbolic link (a symlink): a small file that points
at the binary. The binary reads the name it was started by (the basename of `argv[0]`) and
behaves as that command, so no shell wrapper sits between the name you type and the program.

`ksvc` and `kpkg` can also take the command name as their first argument. They do this when they
are started under a name their table does not hold, such as the name the build gives its output:
`kdos-tools service list` behaves as `service list`. Under a listed name, `kpkg` included, the
first argument is an ordinary argument.

| Binary | Installed as | Names it answers to | Where the name table lives |
|---|---|---|---|
| `ksvc` (the `kdos-tools` port) | `/usr/sbin/ksvc` | 12 | `src/system/kdos-tools/main.c` |
| `kpkg` | `/usr/bin/kpkg` | 5 | `src/system/kdos-kpkg/main.c` |
| `kdos-appbox` | `/usr/local/bin/kdos-appbox` | 3 fixed, plus one per application | `src/system/kdos-appbox/main.c` |
| `kdos-powerd` | `/usr/sbin/kdos-powerd` | 2: `kdos-powerd` and its client `kdos-power` | `src/daemons/kdos-powerd/build.sh` (the symlink) |
| `kdos-energyd` | `/usr/sbin/kdos-energyd` | 2: `kdos-energyd` and its client `kdos-energy` | `src/daemons/kdos-energyd/build.sh` (the symlink) |

The names each binary answers to are:

- **`ksvc`**, twelve names: `kdos`, `ksvc`, `service`, `kdos-getty`, `kdos-bootctl`, `kdos-shot`,
  `kdos-banner`, `kdos-fetch-app`, `kdos-fetch-static`, `kdos-sfx`, `kdos-mpctl` and
  `kdos-share`.
- **`kpkg`**, five names: `kpkg`, `kpkgadd`, `kpkgdel`, `kpkgbuild` and `kpkgdepends`. The
  package is `kdos-kpkg`; `script/phases/10_bootstrap/120_kpkg.sh` compiles the same source first,
  for the trees before any package.
- **`kdos-appbox`**, three fixed names: `kdos-appbox`, `kdos-box` and `xdg-open`.

Any other name the `kdos-appbox` binary is started under is taken as an application **shim**. A
shim is a symlink named after a boxed application and pointing at `kdos-appbox`. It is what lets
you type `scribus` at a prompt as if it were an ordinary command. Where a shim is written depends
on where the application came from:

- The image build writes one shim in `/usr/local/bin` for each application in a
  [pack](glossary.md#pack) (a single signed file that holds an application) that the
  [medium](glossary.md#medium) (the USB stick or disc image KDOS boots from) carries. It does
  this in `script/phases/70_image/030_launchers.sh`, through `kdos-appbox genlaunchers`. The
  default medium carries no packs, so it ships no shims.
- An application you install yourself gets its shim in `~/.local/bin`.

See [the program map](../04-programs/README.md).

## The `kdos` command

`kdos` is the single entry point to the system's own tools. You type it at a prompt to ask what
the machine is and what is wrong with it, and to manage its look, its applications, its updates
and its session. It has 46 subcommands, plus `help`, which prints a cheat sheet of where software
lives, the everyday commands and the default keys.

It is installed as `/usr/local/bin/kdos`, a name of the `ksvc` binary. Each subcommand below
links to its section of [The kdos command](../04-programs/kdos-command.md).

| Subcommand | Does |
|---|---|
| [`kdos help`](../04-programs/kdos-command.md#kdos-help) | The cheat sheet: where software lives, the everyday commands and the default keys; `--keys` prints the keys alone, `--pager` pages it; also `-h` and `--help` |
| [`kdos version`](../04-programs/kdos-command.md#kdos-version) | The release and its build, kernel, C library, userland, session and accent; also `--version` and `-V` |
| [`kdos status`](../04-programs/kdos-command.md#kdos-status) | Packages, boxes, exported applications and the session |
| [`kdos doctor`](../04-programs/kdos-command.md#kdos-doctor) | Check for the faults known to occur on KDOS, each reported as `ok`, `warn` or `skip`; `--json`, `--cve` |
| [`kdos theme [NAME]`](../04-programs/kdos-command.md#kdos-theme) | Set the accent everywhere at once (`next`, `prev` and `list` too); `style FILE` applies a style file, `--audit` checks the generated colours |
| [`kdos phosphor on\|off`](../04-programs/kdos-command.md#kdos-phosphor) | Phosphor mode: the CRT pass, the motion and the retro accent; also `status`, `preset`, `terminus`, `fullscreen`, `collapse`, `unfold`, `degauss` |
| [`kdos season on\|off`](../04-programs/kdos-command.md#kdos-season) | The holiday look: the winter wallpaper and sounds, with `--snow` and `--splash`; also `status` |
| [`kdos desk kdos\|dock\|tiling`](../04-programs/kdos-command.md#kdos-desk) | Lay the panels out as one of the three desks; `undo` puts the previous layout back |
| [`kdos tiling on\|off`](../04-programs/kdos-command.md#kdos-tiling) | Auto-tiling, through the bundled Krohnkite script; also `toggle` and `--only DESK` |
| [`kdos settings [PAGE]`](../04-programs/kdos-command.md#kdos-settings) | System Settings, at a page |
| [`kdos menu summon ROUTE`](../04-programs/kdos-command.md#kdos-menu) | Open KRunner on the KDOS runner's named place; `toggle [ROUTE]` opens or closes KRunner |
| [`kdos panel toggle`](../04-programs/kdos-command.md#kdos-panel) | Switch the first panel between always shown and auto-hide |
| [`kdos toggle [NAME]`](../04-programs/kdos-command.md#kdos-toggle) | `stay-awake`, `night-light`, `dnd`, `reduced-motion`: list, flip or set |
| [`kdos notify TEXT [BODY]`](../04-programs/kdos-command.md#kdos-notify) | Raise a desktop notification: `make && kdos notify done` |
| [`kdos remind TIME TEXT`](../04-programs/kdos-command.md#kdos-remind) | A notification later, delivered once (`in 20m`, `at 15:30`, `tomorrow 9`); also `ls` and `clear` |
| [`kdos privacy`](../04-programs/kdos-command.md#kdos-privacy) | Which programs, and which boxes, hold the microphone, the camera and the screen; `--json`, `--watch` |
| [`kdos checklist`](../04-programs/kdos-command.md#kdos-checklist) | The first-run checklist: `--json` prints its items and which are done, `dismiss ID` and `restore` hide and show items |
| [`kdos backup`](../04-programs/kdos-command.md#kdos-backup) | `run` takes one restic snapshot of what `~/.config/kdos/backup.conf` names |
| [`kdos timezone [AREA/CITY]`](../04-programs/kdos-command.md#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print, or set, the time zone, through `timedate1` |
| [`kdos hostname [NAME]`](../04-programs/kdos-command.md#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print, or set, the machine's static host name, through `hostname1` |
| [`kdos locale [NAME=VALUE…]`](../04-programs/kdos-command.md#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print, or replace, the system locale settings, through `locale1` |
| [`kdos keymap [MAP]`](../04-programs/kdos-command.md#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print, or set, the console keymap, through `locale1` |
| [`kdos in-vm [--name]`](../04-programs/kdos-command.md#kdos-timezone-hostname-locale-keymap-and-in-vm) | Exit 0 inside a virtual machine, 1 otherwise; `--name` also prints which hypervisor (`qemu`, `virtualbox`, `vmware`, `hyperv`, …) |
| [`kdos search WORD…`](../04-programs/kdos-command.md#kdos-search) | The ports, groups of ports, boxed applications and their groups whose name or description holds every word, from what is on the machine; `--ports`, `--groups`, `--apps` |
| [`kdos app`](../04-programs/kdos-command.md#kdos-app) | Applications: `list`, `search`, `info`, `groups`, `install`, `launch`, `remove`, `update`, `export`, `import`, and `tui add`/`rm`/`ls` for terminal programs |
| [`kdos webapp`](../04-programs/kdos-command.md#kdos-webapp) | Web sites as applications: `list`, `known` (both with `--json`), `add URL\|NAME` with `--name`, `--icon`, `--category`, `--no-fetch`, and `remove ID` |
| [`kdos trash FILE…`](../04-programs/kdos-command.md#kdos-trash) | The freedesktop trash from a prompt; `--list`, `--restore NAME`, `--rm NAME`, `--empty [-y]` |
| [`kdos places [add DIR [NAME]]`](../04-programs/kdos-command.md#kdos-places) | Dolphin's Places |
| [`kdos thumb FILE…`](../04-programs/kdos-command.md#kdos-thumb) | A thumbnail in the shared freedesktop cache; `--path FILE` |
| [`kdos verify FILE…`](../04-programs/kdos-command.md#kdos-verify) | A file against its `.sha256`, `.sha512`, `SHA256SUMS` or `SHA512SUMS` and its KDOS signature; `--notify` posts the verdict |
| [`kdos speech`](../04-programs/kdos-command.md#kdos-speech) | Speech: `transcribe FILE…` writes a `.txt` beside each file, `say` reads text aloud, `sync` adds Klipper's Read Aloud action; `list`, `get NAME`, `where` and `remove NAME` manage the transcription models, and `voice list`, `voice get` and `voice remove` the voices |
| [`kdos share [FILE…]`](../04-programs/kdos-command.md#kdos-share) | Send files to another machine over `croc`; `--clipboard` sends the clipboard |
| [`kdos hey`](../04-programs/kdos-command.md#kdos-hey) | Ask KWin from a prompt: `list` the windows, also `boxes`, `outputs` and `run` |
| [`kdos why PATH\|PORT`](../04-programs/kdos-command.md#kdos-why-and-kdos-explain) | What provides this, and the recorded reason it is the way it is |
| [`kdos explain [TOPIC]`](../04-programs/kdos-command.md#kdos-why-and-kdos-explain) | The recorded reasons, browsable |
| [`kdos oracle`](../04-programs/kdos-command.md#kdos-oracle) | One recorded lesson, picked for today |
| [`kdos sandbox [PROFILE] -- CMD`](../04-programs/kdos-command.md#kdos-sandbox) | Run a native program under Landlock; `--read`, `--write`, `--no-network`, `--tcp`, `--explain` |
| [`kdos appid`](../04-programs/kdos-command.md#kdos-appid) | Whether launcher identifiers match the identifiers windows present |
| [`kdos restarts`](../04-programs/kdos-command.md#kdos-restarts) | Which running processes still use code an upgrade replaced or removed |
| [`kdos march`](../04-programs/kdos-command.md#kdos-march) | Measure per-machine optimisation (`probe`, `run PORT…`) and read the recorded verdicts (`report`) |
| [`kdos cve`](../04-programs/kdos-command.md#kdos-cve) | Which pinned versions carry known vulnerabilities, from an offline database |
| [`kdos hardware`](../04-programs/kdos-command.md#kdos-hardware) | Each device with its driver and whether it works, by a state that was measured; `--json` for a page, `--all` for bridges and sensors too; `sudo` adds the kernel log |
| [`kdos report`](../04-programs/kdos-command.md#kdos-report) | One redacted file for a bug report: the release, doctor, the slots, the hardware, the install, update and app records and the logs' tails, under 20 MiB; `sudo` adds root's logs, `--out FILE` names the file, which must not exist yet |
| [`kdos update`](../04-programs/kdos-command.md#kdos-update) | Keep the system up to date: `check` what is behind the signed ports tree, the binhost and the newest slot image (`--json`); `fetch` the newest signed ports tree and release index (`--binhost-only` the binhost index alone); `install PORT\|GROUP` with what it lacks, prebuilt or built here (`--prebuilt`, `--source`, `--build-deps=prebuilt\|source`, `--keep MiB`, `--root DIR`; `--pending` what the installer could not finish, `--dev` the development files the image left out); `remove PORT` and the packages only it needed, and prunes the binhost cache (`--dry-run`); `removable` lists what `remove` can take; `prune` empties the binhost cache of the packages installed here (`--dry-run`); `groups` lists every group and its download size; `apply` writes the update into the inactive A/B slot (`--source` builds it here); `notes` prints the release notes; `theme` re-applies the accent to your home directory |
| [`kdos firmware sync`](../04-programs/kdos-command.md#kdos-firmware) | Install the vendor firmware ports this machine's devices and kernel log ask for, prebuilt; `--dry-run` (`--json`) names each and why, `--all` every vendor port, `--root DIR` into another root |
| [`kdos image`](../04-programs/kdos-command.md#kdos-image) | Signed whole-slot images: `make`, `verify`, `unpack` into a root, `carry` what a slot keeps from the running one, and `settle` a root's kept `/etc` defaults |
| [`kdos rebuild WORKDIR`](../04-programs/kdos-command.md#kdos-rebuild) | Rebuild the image from the sources on the medium; `--dry-run`, `--iso-only` |
| [`kdos clone [DEV]`](../04-programs/kdos-command.md#kdos-clone) | Copy this medium to another device, verified by read-back; with no device, list the devices it may write to |
| [`kdos persist`](../04-programs/kdos-command.md#kdos-persist) | Report the live session's persistence store; `create [DEV]` makes one, `reset` deletes the changes it holds (`--home` or `--system` for part of them) |

## The desktop

The desktop is KDE Plasma. This table lists the commands KDOS writes for it.

KDOS also adds parts to Plasma that are plugins rather than commands: System Settings pages,
widgets, KWin effects and scripts, the Discover backend, the KRunner runner and the KIO worker.
Those are listed in [The programs](../04-programs/README.md).

| Command | Installed in | What it does | Documented in |
|---|---|---|---|
| `kdos-dm` | `/usr/local/sbin` | Run SDDM on `tty1` from `/etc/inittab`, and give a password prompt on that console when SDDM is missing or exits three times in a minute | [Boot and init](../03-architecture/boot-and-init.md) |
| `kdos-session-wrapper` | `/usr/local/bin` | SDDM's session command: start Plasma from a login shell, on the one session bus at `$XDG_RUNTIME_DIR/bus`, with the desktop's environment set | [The session](../03-architecture/session.md#starting-a-session) |
| `kdos-notice` | `/usr/bin` | System notices in Plasma: restarts after an update, CVEs, the trial slot, a rollback, memory kills; `--scan` looks once, `--bless` confirms the boot | [The Plasma shell](../04-programs/plasma-shell.md#kdos-notice) |
| `kdos-installer-gui` | `/usr/bin` | Install KDOS: the graphical installer, which runs `kinstall` through `pkexec` | [kinstall](../04-programs/kinstall.md) |
| `kdos-migrate` | `/usr/bin` | Move from Windows: files, bookmarks and a Firefox profile from a Windows volume opened read-only | [The Plasma shell](../04-programs/plasma-shell.md#move-from-windows) |
| `kdos-webapps` | `/usr/bin` | Web Apps, the window over `kdos webapp`; `--add SITE` adds one at once | [The Plasma shell](../04-programs/plasma-shell.md#web-apps) |
| `kdos-windows-program` | `/usr/bin` | What a double-clicked Windows program opens while Wine is not installed: what does its job here | [The Plasma shell](../04-programs/plasma-shell.md#a-double-clicked-windows-program) |
| `kdos-discover-catalog` | `/usr/bin` | Write Discover's AppStream catalogue of installed ports or a binary host's: `--root DIR`, `--out FILE`, `--origin NAME`, `--package NAME` | [Discover](../04-programs/discover.md) |
| `kdos-shot` | `/usr/local/bin` | Screenshots through Spectacle, to the clipboard and `~/Pictures/Screenshots`: `region` (the default), `screen` (also `full`), `window`, `qr` | [The kdos command](../04-programs/kdos-command.md#kdos-shot) |
| `kdos-updatedb` | `/usr/local/bin` | Rebuild this user's own `plocate` index, scoped to `$HOME` | [Configuration](configuration.md#etckdostimersd-and-configkdostimersd) |
| `kdos-runner` | `/usr/libexec/kdos` | The KDOS rows of KRunner and the offline library, on the session bus as `io.kdos.Runner`; `--query TEXT` and `--library TEXT` answer once on standard output | [The Plasma shell](../04-programs/plasma-shell.md#krunner-and-the-kdos-runner) |
| `kdos-fwask` | `/usr/libexec/kdos` | Ask once, per network, whether to let in a service a session program serves when the firewall turns its connections away | [KDOS's settings pages](../04-programs/kdos-settings.md#allow-on-this-network) |
| `kdos-library-place` | `/usr/libexec/kdos` | Add the `library:/` entry to Dolphin's Places once per account | [The Plasma shell](../04-programs/plasma-shell.md#the-library-as-a-folder) |

Two notes on `kdos-shot`:

- `kdos-shot` saves to `~/Pictures/Screenshots` (`$XDG_PICTURES_DIR/Screenshots` when that
  variable is set).
- `kdos-shot qr` works differently. It captures to the runtime directory, decodes a QR code in
  the picture onto the clipboard and deletes the picture, so a pairing token never reaches the
  disk.

### Upstream commands the desktop and the book name

These commands come from ports, and upstream's manual pages and handbooks describe them. They are
listed here because the session, the `kdos` command and this book's procedures call them by name.

| Command | Installed in | Port | What it does | Documented in |
|---|---|---|---|---|
| `sddm` | `/usr/bin` | `sddm` | The display manager: the login screen, autologin and the start of each session | [Boot and init](../03-architecture/boot-and-init.md) |
| `loginctl` | `/usr/bin` | `elogind` | Sessions, seats, users and the power actions, through `login1` | [The session](../03-architecture/session.md) |
| `startplasma-wayland` | `/usr/bin` | `plasma-workspace` | Start a Plasma session: KWin, the session manager and `plasmashell` | [The session](../03-architecture/session.md#starting-a-session) |
| `kwin_wayland` | `/usr/bin` | `kwin` | The compositor and window manager | [KWin](../04-programs/kwin.md) |
| `plasmashell` | `/usr/bin` | `plasma-workspace` | The panels, the desktop and the widgets | [The Plasma shell](../04-programs/plasma-shell.md) |
| `krunner` | `/usr/bin` | `plasma-workspace` | The search and command line on `Alt+Space` | [The Plasma shell](../04-programs/plasma-shell.md) |
| `systemsettings` | `/usr/bin` | `systemsettings` | System Settings, every page of it, KDOS's own included | [KDOS's settings pages](../04-programs/kdos-settings.md) |
| `plasma-discover` | `/usr/bin` | `discover` | Software and system updates | [Discover](../04-programs/discover.md) |
| `konsole` | `/usr/bin` | `konsole` | The terminal; the program `Terminal=true` entries open in | [Applications](../02-user-guide/applications.md) |
| `spectacle` | `/usr/bin` | `spectacle` | Screenshots and screen recordings | [The desktop](../02-user-guide/desktop.md) |
| `kwriteconfig6`, `kreadconfig6` | `/usr/bin` | `kconfig` | Write or read one key of a KDE configuration file | [Configuration](configuration.md) |
| `kbuildsycoca6` | `/usr/bin` | `kservice` | Rebuild the cache of desktop entries and plugins that Kickoff and KRunner read | [Packs and boxes](../03-architecture/packs-and-boxes.md) |

## Daemons

A daemon is a program that runs in the background and does work for other programs. KDOS has
seven of its own:

- They are installed in `/usr/sbin`.
- Scripts in `/etc/init.d` start them at boot, and `ksvc`, the service supervisor, keeps them
  running.
- Six run as root, the administrator account. `kdos-mdnsd` binds its port as root and then runs
  as `nobody`.

Two of them have a client, the command you run to talk to the daemon. The client is the daemon's
own binary under a second name, a symlink in `/usr/bin`, so a daemon and its client are always
the same version.

| Command | What it does | Documented in |
|---|---|---|
| `kdos-powerd` | The firewall's named services and the look before a login, for a desktop that is not root: a socket for `kdos`, and `io.kdos.Power1` on the system bus | [The daemons](../04-programs/daemons.md#kdos-powerd) |
| `kdos-power` | `kdos-powerd`'s client; `suspend`, `poweroff` and `reboot` go to `loginctl` and never reach the daemon | [The daemons](../04-programs/daemons.md#the-client) |
| `kdos-energyd` | Per-application energy attribution: which application is using the processor's power | [The daemons](../04-programs/daemons.md#kdos-energyd) |
| `kdos-energy` | The per-application energy report; `--json`, `ping` | [The daemons](../04-programs/daemons.md#kdos-energyd) |
| `kdos-oomd` | The memory-pressure daemon, which spares the desktop | [The daemons](../04-programs/daemons.md#kdos-oomd) |
| `kdos-packd` | The pack daemon, the only program that mounts a pack | [The daemons](../04-programs/daemons.md#kdos-packd) |
| `kdos-mdnsd` | Answer DNS questions about `.local` host names from Avahi, behind NetworkManager's dnsmasq, as `nobody` | [The daemons](../04-programs/daemons.md#kdos-mdnsd) |
| `kdos-settingsd` | `org.freedesktop.hostname1`, `timedate1` and `locale1` on the system bus, over the files KDOS keeps | [KDOS's settings pages](../04-programs/kdos-settings.md#kdos-settingsd) |
| `kdos-sysupdated` | `org.freedesktop.sysupdate1` and `io.kdos.Slots1` on the system bus: system updates into the inactive A/B slot, for Discover and System Settings | [Discover](../04-programs/discover.md#kdos-sysupdated) |

`kdos-power` takes these forms:

```sh
kdos-power suspend|poweroff|reboot
kdos-power ping
kdos-power firewall list|knocks|SERVICE on|off
kdos-power accent SCHEME
kdos-power splash phosphor|snow|modern
```

## Applications and boxes

These are the commands behind applications and the boxes they run in. A **box** is the
container an application runs in; see the [glossary](glossary.md).

| Command | Installed in | What it does | Documented in |
|---|---|---|---|
| `kdos-appbox` | `/usr/local/bin` | Launch, install and export boxed applications; open a file in a throwaway box; generate launchers | [kdos-appbox](../04-programs/kdos-appbox.md) |
| `kdos-box` | `/usr/local/bin` | Manage boxes: create, enter, freeze, export, snapshot, profile | [kdos-appbox](../04-programs/kdos-appbox.md#kdos-box) |
| `xdg-open` | `/usr/local/bin` | Open a file or a link with its handler | [kdos-appbox](../04-programs/kdos-appbox.md#the-open-path) |
| `xdg-terminal-exec` | `/usr/local/bin` | Run a command in a Konsole window, for `Terminal=true` handlers launched through GLib | [kdos-appbox](../04-programs/kdos-appbox.md#terminal-entries) |
| `kdos-boxsock` | `/usr/bin` | Open a launcher's tagged Wayland socket in a box, so KWin knows a window's box: `kdos-boxsock [-s confined\|tagged] BOX [LAUNCHER-ID]` | [The daemons](../04-programs/daemons.md#kdos-boxsock) |
| `kdos-boxinit` | `/usr/libexec/kdos` | Process 1 inside a pack box | [Packs and boxes](../03-architecture/packs-and-boxes.md#the-box) |
| `kdos-openarchive` | `/usr/local/bin` | Extract, with 7-Zip's `7zz`, an archive into a new directory beside it; the default handler for comic books packed as 7z or rar | [Applications](../02-user-guide/applications.md#default-applications) |
| `kdos-pack` | `/usr/bin` | Build, sign, re-stamp, index and diff packs | [Packs and boxes](../03-architecture/packs-and-boxes.md#building-a-pack) |
| `kdos-podman-api` | `/usr/bin` | Run a container client against this account's Podman API socket, starting `podman system service` when nothing answers on it | [Configuration](configuration.md#containers) |
| `kdos-ports-helper` | `/usr/libexec/kdos-discover` | Install a port from the signed binary host, or remove one installed on request, as root for Discover: `kdos-ports-helper install\|remove PORT` | [Discover](../04-programs/discover.md#host-software) |
| `kdos-ports-builder` | `/usr/libexec/kdos-discover` | Build and install a port here, as root through polkit, for Discover: `kdos-ports-builder install [--build-deps=prebuilt\|source] PORT` | [Discover](../04-programs/discover.md#host-software) |

Three of these commands have a long list of subcommands:

- `kdos-appbox` takes `run`, `open`, `throwaway`, `catalogue`, `install`, `uninstall`, `store`,
  `import`, `export`, `warmup`, `status`, `session save` and `session restore`, `list`, `apps`,
  `keeper` and `genlaunchers`. Its global options are `-b`/`--box NAME`, `-l`/`--launcher ID` and
  `-v`/`--verbose`.
- `kdos-box` takes `list`, `create`, `enter`, `run`, `apps`, `export`, `unexport`, `freeze`,
  `import`, `clone`, `snapshot`, `snapshots`, `rollback`, `start`, `stop`, `restart`, `remove`,
  `profile` and `gc`.
- `kdos-pack` takes `build`, `assemble`, `info`, `imagehash`, `uuid`, `image`, `extract-meta`,
  `verify`, `sign`, `restamp`, `index`, `delta`, `apply` and `keygen`.

## Packaging

These are the commands of `kpkg`, the package manager: the program that builds, installs and
removes the software of the system itself. All five names are one binary in `/usr/bin`.

| Command | What it does | Documented in |
|---|---|---|
| `kpkg` | The package manager | [Packaging](../03-architecture/packaging.md#kpkg) |
| `kpkgadd` | Install a package file | [Packaging](../03-architecture/packaging.md#kpkg) |
| `kpkgdel` | Remove a package | [Packaging](../03-architecture/packaging.md#kpkg) |
| `kpkgbuild` | Build the port in the current directory into a package, without installing it | [Packaging](../03-architecture/packaging.md#kpkg) |
| `kpkgdepends` | Print the resolved install order | [Packaging](../03-architecture/packaging.md#kpkg) |

### The `kpkg` subcommands

`kpkg` takes a subcommand, and `kpkg help` describes each. The subcommands are:

- `install` (also `i`). It also takes two options that split building from installing:
  `--build-only` builds exactly the named ports into the package cache and installs nothing, and
  `--commit` installs what `--build-only` built. See
  [Building apart from installing](../03-architecture/packaging.md#building-apart-from-installing).
- `remove` (also `r`).
- `list` (also `l`, with `--json`).
- `info` (with `--json`).
- `check`, for packages by name, or `--all`. `--brief` prints only the faults and the summary,
  and `--log FILE` keeps every line.
- `facets`. `--strip [PACKAGE…]` removes installed packages' development and documentation files
  as `FACETS=run` leaves them out, and `--list PACKAGE` prints what one was installed without.
  See [Facets](../03-architecture/packaging.md#facets).
- `needs`. `PACKAGE` prints what the package needs at run time as its install recorded it.
  `--resolve PACKAGE` names the installed package providing each edge and exits 1 when nothing
  provides one. `--scan PACKAGE` measures it from the installed files without writing. See
  [Run-time needs](../03-architecture/packaging.md#run-time-needs).
- `meta`.
- `recipe-hash`, which prints each recipe's hash, the `E:` a binhost stanza carries.
- `fetch`, which gets the sources a port lacks, from the archive and then upstream.
- `verify` (and `verify --repro`).
- `keygen`.
- `sign FILE KEY`.
- `index` (with `--sign KEY`, and `--buildonly FILE` to write each stanza's `N:` line).
- `verify-index`.
- `verify-pkg`.
- `delta`.
- `apply-delta`, with `--expect SHA256`, which deletes the reconstructed package unless its
  checksum matches. See [Deltas](../03-architecture/packaging.md#deltas).
- `binhost`.
- `store gc DIR MAX-SIZE`. `store gc` deletes
  [package store](../03-architecture/packaging.md#the-package-store) entries, least recently used
  first, until the store fits `MAX-SIZE` (bytes, or a `K`, `M`, `G` or `T` suffix).
- `help`.

The options are `--root PATH`, `--keep-cache` and `-f`/`--force`.

### The other four names

The other four names take few options:

- `kpkgadd [-f|--force] [--root PATH] FILE` installs one package file.
- `kpkgdel [--root PATH] PACKAGE…` removes packages. It also drops each one's lines from the
  world set and origin record of that root, `/var/lib/kdos/world` and `/var/lib/kdos/origin`, so
  the next `kdos update` does not install it again. The root is `/` by default.
- `kpkgdepends [--root PATH] PORT…` prints the install order on one line.
- `kpkgbuild` takes no arguments: it builds the port in the current directory.

### What `kpkg` prints and how it exits

`kpkg` has no `update` subcommand. `kdos update` is the command that updates the system; see
[Updating a machine](../03-architecture/packaging.md#updating-a-machine).

A command reports success or failure through its exit status, a number it hands back when it
ends, where 0 means success. Standard output and standard error are the two streams a program
writes to: the first for its results, the second for its error messages. `kpkg` answers these
command lines as follows:

- A word `kpkg` does not know, `update` among them, prints
  `kpkg: unknown command '<word>' — try: kpkg help` on standard error and exits 2.
- A bare `kpkg` prints the usage on standard error and exits 2.
- `kpkg help`, `--help` and `-h` print the usage on standard output and exit 0.
- `kpkg --version` (or `-V`) before the command word prints `kpkg 1.0-kdos` and exits 0.

`--root <path>` names the root directory `kpkg` works on in place of `/`, and has rules of its
own:

- It may come before the command word (`kpkg --root <path> <command> …`) for every command that
  reads a root.
- Before a command that reads none, it prints
  `kpkg: option '--root' is not for '<command>' — try: kpkg help` and exits 2.
- An unknown option in that position prints `kpkg: unknown option '<word>' — try: kpkg help` and
  exits 2.
- A `--root` that does not exist or is not a directory, a regular file included, is
  `no such directory: <path>`, exit 1, for `list` and for every command that writes.

## Boot, console and services

| Command | Installed in | What it does | Documented in |
|---|---|---|---|
| `kdos-splash` | `/usr/bin` | The boot splash, a fade or Phosphor mode's CRT power-on; `skip` closes a skipped stage, `handoff` leaves SDDM the last frame, `preview` draws one | [Boot and init](../03-architecture/boot-and-init.md#the-splash) |
| `kdos-bootctl` | `/usr/bin` | A/B root slot selection, trial and confirmation, the slots' kernels on the ESP, the boot entries, the splash's motion, boot menu and console colours | [Boot and init](../03-architecture/boot-and-init.md#ab-slot-selection) |
| `kdos-getty` | `/usr/local/sbin` | Load the console font, palette and keymap onto a VT, then run a getty: `kdos-getty TTY GETTY [ARGS…]` | [Boot and init](../03-architecture/boot-and-init.md#the-console) |
| `kdos-banner` | `/usr/local/bin` | The login banner | [Boot and init](../03-architecture/boot-and-init.md#the-login-banner) |
| `ksvc` | `/usr/sbin` | The service supervisor, for the system's services and, with `--user`, each user's own | [ksvc and service](../04-programs/kdos-command.md#ksvc-and-service) |
| `service` | `/usr/sbin` | The service supervisor `ksvc` under the conventional name: start, stop, restart and status of a system service | [ksvc and service](../04-programs/kdos-command.md#ksvc-and-service) |
| `kinstall` | `/usr/bin` | The installer: the terminal wizard, and the backend the graphical installer drives through `--events` | [kinstall](../04-programs/kinstall.md) |

`/etc/inittab` is the file init reads to learn what to run on each console. It runs:

- `kdos-dm` on the first console;
- `kdos-getty tty2 /sbin/agetty --noclear --issue-file /etc/issue tty2 38400 linux` on the
  second, the recovery console.

`ksvc` (and `service`) starts, stops and reports on services. It takes two sets of commands:

- The commands a person types are `list`, `status NAME`, `start NAME`, `stop NAME`,
  `restart NAME`, `enable NAME`, `disable NAME` and `help`. With `--user` before the command,
  they work on the user services in `/etc/kdos/user-services` instead, which start at a user's
  first login and stop at the last.
- The init scripts also call `supervise`, `stop-supervised NAME` and `check NAME`, through
  `/etc/init.d/service_helper`.

See [ksvc and service](../04-programs/kdos-command.md#ksvc-and-service).

`kdos-bootctl` takes the forms below. Most of them are run by the initramfs, `kdos-sysupdated`
and the installer rather than by hand. The
[`kdos-bootctl`](../03-architecture/boot-and-init.md#kdos-bootctl) table in Boot and init says
what each one does.

```sh
kdos-bootctl status [--json]
kdos-bootctl list [--json[=short|pretty|off]]
kdos-bootctl select [a|b]
kdos-bootctl mark-good
kdos-bootctl crypt FS-UUID
kdos-bootctl set-slot a|b UUID [LUKS-UUID]
kdos-bootctl try a|b [N]
kdos-bootctl cancel
kdos-bootctl unfill a|b
kdos-bootctl deploy ROOT [a|b]
kdos-bootctl settle ROOT
kdos-bootctl carry-services
kdos-bootctl hibernate [status]
kdos-bootctl splash phosphor|snow|modern
kdos-bootctl loaders [--print] [LIMINE.CONF]
kdos-bootctl palette [ACCENT]
kdos-bootctl theme [--print] ACCENT
```

### Upstream commands the boot path and the book name

These commands come from ports, not from this repository, and upstream's manual pages describe
them. They are listed here because `/etc/inittab`, the service scripts, the initramfs build and
this book's procedures call them by name.

`/sbin` is a link to `/usr/sbin`, so a command the table places in `/sbin` is the same file under
`/usr/sbin`.

| Command | Installed in | Port | What it does | Documented in |
|---|---|---|---|---|
| `init` | `/sbin` | `sysvinit` | PID 1: reads `/etc/inittab`, runs `rcS`, keeps the consoles and changes runlevel | [Boot and init](../03-architecture/boot-and-init.md#rcs-and-the-service-scripts) |
| `telinit` | `/sbin` | `sysvinit` | Ask init for another runlevel: `0` powers off, `6` reboots, `S` is single-user | [Boot and init](../03-architecture/boot-and-init.md#shutdown) |
| `runlevel` | `/sbin` | `sysvinit` | Print the previous and the current runlevel | [Boot and init](../03-architecture/boot-and-init.md#login-records) |
| `shutdown` | `/sbin` | `sysvinit` | Power off or reboot, now or at a time, through init | [Boot and init](../03-architecture/boot-and-init.md#shutdown) |
| `halt`, `poweroff`, `reboot` | `/sbin` | `sysvinit` | Change to runlevel 0 or 6, or with `-f` stop the machine at once | [Boot and init](../03-architecture/boot-and-init.md#shutdown) |
| `killall5` | `/sbin` | `sysvinit` | Signal every process outside the caller's session | [Boot and init](../03-architecture/boot-and-init.md#shutdown) |
| `sulogin` | `/sbin` | `util-linux` | Ask for root's password on the console and give a shell, for single-user mode | [Boot and init](../03-architecture/boot-and-init.md#single-user-and-emergency-mode) |
| `getent` | `/usr/bin` | `musl-utils` | Look an entry up in `passwd`, `group`, `hosts` and the other name databases | [Packaging](../03-architecture/packaging.md#the-base-userland) |
| `getconf` | `/usr/bin` | `musl-utils` | Print a system configuration value, such as `_NPROCESSORS_ONLN` | [Packaging](../03-architecture/packaging.md#the-base-userland) |
| `iconv` | `/usr/bin` | `musl-utils` | Convert text between character encodings | [Packaging](../03-architecture/packaging.md#the-base-userland) |
| `cpio` | `/usr/bin` | `cpio` | Write and read cpio archives; the initramfs is one | [Boot and init](../03-architecture/boot-and-init.md#the-initramfs) |
| `which` | `/usr/bin` | `which` | Print the full path of a command | [Packaging](../03-architecture/packaging.md#the-base-userland) |
| `xxd` | `/usr/bin` | `tinyxxd` | Hex dump a file, or turn a dump back into bytes with `-r` | [The ports catalogue](ports-catalogue.md#devtools) |
| `ping` | `/usr/bin` | `iputils` | Send ICMP echo requests, as any user and with no setuid bit, through the ICMP sockets `net.ipv4.ping_group_range` opens | [The security model](../03-architecture/security-model.md#setuid-binaries) |
| `arping` | `/usr/bin` | `iputils` | Send ARP requests on a link; needs root | [The security model](../03-architecture/security-model.md#setuid-binaries) |
| `mkpasswd` | `/usr/bin` | `whois` | Hash a password for `/etc/shadow` or `useradd -p`; name the method, `-m sha512crypt`, because with musl's `crypt` the default is DES | [Packaging](../03-architecture/packaging.md#the-base-userland) |
| `tracepath` | `/usr/bin` | `iputils` | Trace the path to a host and the MTU along it, with no privilege | [Packaging](../03-architecture/packaging.md#the-base-userland) |

## Tools and helpers

| Command | Installed in | What it does | Documented in |
|---|---|---|---|
| `kdos` | `/usr/local/bin` | The front door to the machine from a prompt: what it is, what is wrong with it, its look, its applications, its updates and its session | [The kdos command](../04-programs/kdos-command.md) |
| `kdos-bb` | `/usr/bin` | The ASCII-art demo | [kdos-bb](../04-programs/kdos-bb.md) |
| `kdos-doc` | `/usr/bin` | Open the KDOS book at a page, in the Help Center, the browser, or `lynx` on a console: `kdos-doc [CHAPTER/PAGE[#ANCHOR]]` | [The kdos command](../04-programs/kdos-command.md#manual-pages-and-the-book) |
| `kdos-theme` | `/usr/bin` | Generate the identity kit for an accent at build time: `kde-colors`, `konsole`, `wallpaper`, `greeter-globals`, `greeter-picture`, `contrast` and three more | [Theming](../02-user-guide/theming.md#how-the-theme-is-generated) |
| `kdos-share` | `/usr/local/bin` | Send files to another machine over `croc`; `--clipboard` sends the clipboard | [The kdos command](../04-programs/kdos-command.md#kdos-share) |
| `kdos-sfx` | `/usr/local/bin` | Play a system sound (`login`, `notify`, `error` and six more) in the `kdos` or `winter` voice; `render DIR` writes a theme | [The kdos command](../04-programs/kdos-command.md#kdos-sfx) |
| `kdos-mpctl` | `/usr/local/bin` | Music control: `toggle`, `stop`, `next`, `prev` to mpd or an MPRIS player; `mpris` serves mpd on the session bus as `org.mpris.MediaPlayer2.mpd` | [The kdos command](../04-programs/kdos-command.md#kdos-mpctl) |
| `kdos-fetch-app` | `/usr/local/bin` | Install an application from another distribution into a distrobox; `--box`, `--image`, `--remove` | [The kdos command](../04-programs/kdos-command.md#kdos-fetch-app-and-kdos-fetch-static) |
| `kdos-fetch-static` | `/usr/local/bin` | Fetch one static binary and verify it: `kdos-fetch-static NAME URL SHA256` | [The kdos command](../04-programs/kdos-command.md#kdos-fetch-app-and-kdos-fetch-static) |
| `kdos-syncthing` | `/usr/bin` | Syncthing, given a LAN-only configuration the first time it runs | [Administration](../02-user-guide/administration.md#syncing-and-serving-on-the-network) |
| `update-ca-certificates` | `/usr/bin` | Rewrite `/etc/ssl/cert.pem` from the Mozilla bundle and the local roots in `/etc/ca-certificates/trust-source/anchors/`; `--root DIR` | [Security model](../03-architecture/security-model.md#tls-trust-anchors) |
| `sfeed-read` | `/usr/bin` | Open `sfeed_curses` on every feed under `~/.sfeed/feeds`, or say how to fetch some when there are none | [The `sfeed` port's notes](../../../ports/core/mail/sfeed/kfs.md) |
| `rnodeconf-local` | `/usr/bin` | Run `rnodeconf` against the RNode firmware images the `rnode-firmware` package carries, so flashing and updating a LoRa radio reach no network | [The `rnode-firmware` port's notes](../../../ports/core/hamradio/rnode-firmware/kfs.md) |
| `ldconfig` | `/usr/sbin` | Exits 0 and changes nothing: musl's loader keeps no cache, so there is nothing to rebuild; it answers makefiles and install scripts that run it | [Configuration](configuration.md#other-machine-files) |

Six of these commands are shell scripts that a port puts in its package, not programs under
`src/`:

- `kdos-syncthing`, from the `syncthing` port;
- `update-ca-certificates`, from the `ca-certificates` port;
- `sfeed-read`, from the `sfeed` port;
- `rnodeconf-local`, from the `rnode-firmware` port;
- `ldconfig`, from the `musl` port;
- `kdos-podman-api`, from the `podman` port.

Each recipe writes its script from `build.sh`, except `musl`'s, which installs the `ldconfig`
file kept beside the recipe.

`kdos-mpctl mpris` connects the desktop's music controls to mpd, the music player daemon.
`/etc/xdg/autostart/kdos-mpris.desktop` starts it at login. It owns `org.mpris.MediaPlayer2.mpd`
while mpd is running and follows mpd's `idle`, so the media keys, the Media Player widget and the
lock screen's controls reach mpd.

## Host-only tools

These tools are for someone building KDOS, not for someone using it. They run on the machine
KDOS is built on, from the top of the repository, and never ship on the target, the system being
built. [How KDOS is built](../05-developer/how-kdos-is-built.md) follows them in the order a
build uses them, from `make fetch` to a bootable ISO (the disc image you boot or install from).

### Make targets

A `make` target is a named job in the repository's `Makefile`. You run one by typing `make` and
its name. Words in capitals after it, such as `BUILD_ARGS`, are variables you set on the same
command line.

| Target | What it does | Documented in |
|---|---|---|
| `make fetch` | Download and verify every recipe's sources; after it, `make build` needs no network. It works on eight ports at once; `FETCH_JOBS=N` sets the number | [Developing](../05-developer/developing.md#where-sources-come-from) |
| `make fetch-check` | Check offline that every source is present and matches its hash | [Developing](../05-developer/developing.md#where-sources-come-from) |
| `make build` | The whole build, in the builder image (`KDOS_BUILDER`, `KDOS_ENGINE`, `KDOS_SDK`); `BUILD_ARGS` reaches the orchestrator | [Developing](../05-developer/developing.md#make-targets) |
| `make sdk-pull`, `make sdk-load`, `make sdk-shell` | Download the KDOS SDK image `ports/sdk.idx` pins, check it against the pin and load it; load a local SDK archive, `SDK_FILE`; open a root shell in the builder image | [Developing](../05-developer/developing.md#container-engines-and-the-builder-image) |
| `make snapshots` | List the phase snapshots | [Developing](../05-developer/developing.md#make-targets) |
| `make updates` | Run `ports/update` over every port; `PORTUP_ARGS` narrows it | [Developing](../05-developer/developing.md#make-targets) |
| `make run`, `make rundisk` | Boot the ISO, or `build/kdos.qcow2`, in a virtual machine with plain graphics | [Developing](../05-developer/developing.md#running-the-result) |
| `make run-hw`, `make rundisk-hw` | The same with hardware-accelerated graphics, through `testing/qemu-hw/` | [Developing](../05-developer/developing.md#running-the-result) |
| `make debug-boot` | Boot the built kernel and initramfs directly, with the serial console on the terminal | [Developing](../05-developer/developing.md#running-the-result) |
| `make cleandisk`, `make cleanbuild`, `make clean` | Replace the test disk; empty `build/` except `snapshots`, `ccache`, `pkgstore`, `keys` and `binhost-key`; empty it except `keys` and `binhost-key` | [Developing](../05-developer/developing.md#make-targets) |
| `make help` | List every target with a one-line description | [Developing](../05-developer/developing.md#make-targets) |
| `make site` | Write `README.md` and the kdos.dev pages from `site/`, into `SITE_OUT` (default `build/site`) | [Developing](../05-developer/developing.md#rebuilding-one-thing) |
| `make publish`, `publish-dry`, `publish-check`, `publish-plan`, `publish-describe`, `publish-rehome`, `publish-retire`, `publish-orphans` | `ports/publish` and its modes over the source archive's `sources-<N>` volumes; `PORTS` and `PUBLISH_ARGS` narrow them | [Developing](../05-developer/developing.md#make-targets) |
| `make release-image`, `make release-check` | The slot image of `TAG` into `build/release/TAG/image`, in the builder container; whether the tree and `build/` are release `TAG`, each item that is not named | [Developing](../05-developer/developing.md#cutting-a-release) |
| `make freeze`, `make release`, `make release-publish` | The system release for `TAG`: `sources.sha256`, a draft with the ISO, the binhost and slot image lanes and signed `SHA256SUMS`, then public and Latest | [Developing](../05-developer/developing.md#make-targets) |
| `make check`, `preflight`, `selftest`, `selftest-asan`, `docscheck`, `anchorcheck`, `booknav`, `booknav-write`, `kfscheck`, `sitecheck`, `phaseclosure`, `clicheck`, `defaultscheck`, `xdgcheck`, `lnfcheck`, `aboutcheck`, `atspi-selftest`, `updatecompat` | The checks that stand in for a build; `check` runs every one listed but `selftest-asan` and `booknav-write`, which rewrites the footers `booknav` checks. `updatecompat` checks every hold in `ports/holds-v0.3` against its recipe's version and every port at v0.3's version and release with another recipe against `ports/kept-v0.4`, runs the published v0.3 update client against the release candidate in `build/rc`, and passes, saying so, when there is none and those hold. `sitecheck` fails while `README.md` differs from what `site/home.md` makes. `clicheck` holds KDOS's command lines to one help and usage convention and each bash and zsh completion to the verbs and options its program accepts. `defaultscheck` reads every KDOS default for a KDE program back, `xdgcheck` keeps KDOS's defaults out of `/etc/xdg`, `lnfcheck` holds the global themes and desks to what Plasma reads, `aboutcheck` proves the About-page check's verdicts can fail, and `atspi-selftest` checks the AT-SPI dump format on fixtures and loads every surface file | [Developing](../05-developer/developing.md#make-targets) |
| `make plasmatest` | The Qt suite: QtTest, plugins, packages and `qmllint` over KDOS's Qt components, in the development image only | [Testing](../05-developer/testing.md) |
| `make depdrift`, `make debuginfo`, `make unowned`, `make linkcheck`, `make entrycheck` | Audit `build/fs` for undeclared same-phase link dependencies, shipped DWARF, unowned files, run-time references that do not resolve, or dangling links and dead entries | [Developing](../05-developer/developing.md#make-targets) |
| `make netnames` | Run `testing/netnames.sh` over `build/fs`: the names its udev gives network interfaces under this checkout's `fs/etc/udev` | [Developing](../05-developer/developing.md#make-targets) |
| `make book`, `make book-data`, `make book-stamp` | Render *KDOS from Scratch* into `build/kfs` (HTML, `kfs.pdf`, `kfs-html.tar.zst`); rewrite its committed snapshot `docs/kfs/data` from a built tree; rewrite its recipe stamp alone, from the checkout. `BUILDFS` names the tree, `KFS_PANDOC` and `KFS_TYPST` the renderers, `KFSGEN_ARGS` extra `kfsgen.py` options such as `--kdos-book`, `KFSRENDER_ARGS` extra `kfsrender.py` options such as `--home` | [Developing](../05-developer/developing.md#make-targets) |
| `make session-probe`, `make shots`, `make atspi` | Boot the ISO in the rig: time to the panel and idle memory, then the Plasma session probe; photograph the desktop, Kickoff, KRunner and the Overview into `build/shots`; check every KDOS surface's AT-SPI tree against its golden | [Testing](../05-developer/testing.md) |
| `make quick`, `make rig-image`, `make devdeps-image` | Rebuild the ports `QUICK` names and patch them into a booted ISO (`QUICK_ARGS` reaches the rig); build the rig's container, `kdos-qemu-py`; build the development image, `kdos-devdeps`, and run the self-test in it | [Testing](../05-developer/testing.md#the-fast-loop) |

Two variables set up the virtual machine the run targets use:

- `KDOS_RES` (default `1920x1080`) sets the virtual screen for `make run`, `rundisk`, `run-hw`
  and `rundisk-hw`.
- `KDOS_DISK` (default `192G`) is the size of the sparse `build/kdos.qcow2`. `make run` creates
  that file when it is missing, and `make cleandisk` creates it afresh. A sparse file takes up
  disk space only for the parts that have been written.

### Scripts and programs

This table lists the scripts and programs themselves. Some rows say which `make` target above
runs them. Square brackets in a command mark an optional part, and `|` separates alternatives.

| Command | What it does | Documented in |
|---|---|---|
| `ports/fetch [--check] [--tree DIR] [PORT…]` | What `make fetch` runs: each source from the port directory, the cache, the sources archive or upstream, generating a vendor bundle where one must be made. A port is named by its bare name on any shelf, and a name that is no port fails the run | [Developing](../05-developer/developing.md#where-sources-come-from) |
| `ports/publish [--dry-run \| --check] [--history] [--all \| PORT…]` | Upload sources the archive lacks (with no port named, those new against the upstream branch or unindexed; `--all`, every recipe's) into the volume `sources-<N>` that `ports/shelves` gives the shelf that owns them, as `<shelf>--<file>` (in parts past 1,900 MiB), spilling into another volume when that one is full, and write their lines into `ports/sources.idx`. `--plan` gives every shelf without a volume one; `--describe` rewrites the releases' titles and notes; `--rehome [PORT…]` moves files into the volume and name of the shelf their port sits on and, once the index is pushed, deletes the old copies; `--retire` deletes every legacy `src-<name>` release that holds no asset, and its tag; `--orphans` lists index lines no recipe names, and `--orphans --prune=yes-delete` deletes the unprotected ones; `--freeze TAG` attaches a release's hash list. Ports are named as for `ports/fetch` | [Writing ports](../05-developer/writing-ports.md#portspublish) |
| `ports/publish --release TAG [--iso PATH] [--key PATH \| --unsigned] [--binhost DIR \| --no-binhost] [--image DIR \| --no-image] [--sdk PATH] [--full-iso PATH] [--volumes DIR] [--publish] [--dry-run]` | Put the system release `TAG` on `kunaldawn/kdos`: the ISO (in parts from 2 GiB), the SDK image with `--sdk`, the application volumes with `--volumes`, the full offline ISO in parts with `kdos-get-full.sh` with `--full-iso`, `sources.sha256`, the recipe tree `kdos-ports.tar.xz` with its signature, a signed `SHA256SUMS` and the public key, as a draft until `--publish` makes it public and Latest; and its updates, the binhost in pre-releases `binhost-TAG-NN` of at most 1,000 assets and the slot image in `image-TAG`, with the signed `kdos-update.idx` that says where each file is. A missing lane, or a binhost that is not the tag's, is refused | [Developing](../05-developer/developing.md#cutting-a-release) |
| `ports/publish --audit TAG` | What `make audit-release` runs: fail unless the published release `TAG` is Latest, sits at its tag and answers downloads with no token; changes nothing | [Developing](../05-developer/developing.md#auditing-a-published-release) |
| `script/app-volumes.sh BINHOST OUTPUT [PORTS/CORE]` | Write a signed binhost as archives of at most `KDOS_VOLUME_MAX` bytes (2,040 MiB) that a FAT stick holds and `kdos update` installs from | [Developing](../05-developer/developing.md#the-offline-media) |
| `ports/publish --withdraw TAG [--dry-run]` | Delete the release `TAG`, its lanes, a detached draft titled for it and their tags from `kunaldawn/kdos`, once `TAG` is typed back | [Developing](../05-developer/developing.md#withdrawing-a-release) |
| `sh kdos-get-full.sh [-d DIR] [-k KEYID] [--remove-parts] TAG` | Published in a release that has a full offline ISO: check `SHA256SUMS` against the release key, download each part from GitHub, resuming, check it, join them and check the image | [Developing](../05-developer/developing.md#the-offline-media) |
| `script/release-check.sh TAG` | What `make release-check` runs | [Developing](../05-developer/developing.md#cutting-a-release) |
| `script/hooks/pre-push` | Refuse a push that breaks the ports layout, adds or changes a patch with no `Subject:` line, fails `docscheck.sh` or `kfscheck.py`, names a source the archive lacks, or pins in `ports/sdk.idx` an SDK its release does not hold; enabled with `git config core.hooksPath script/hooks` | [Writing ports](../05-developer/writing-ports.md#the-pre-push-hook) |
| `kdosbuild [--build-dir DIR] [--script-dir DIR] [--fresh] [--restore PHASE] [--continue-from PHASE] [--phases LIST] [--steps LIST] [--rebuild LIST] [--plan] [--snapshot] [--full-snapshots] [--port-jobs N] [--plain] [--json] [--list] [--delete PHASE]` | The build orchestrator, compiled from `src/devtools/kdosbuild/` by `script/kdosbuild.sh`, which `make build` runs with `BUILD_ARGS`. `--port-jobs N` builds up to `N` ports of a package phase at once, by dependency level (1 to 8; the default, 1, builds one at a time) | [The build system](../05-developer/build-system.md#flags) |
| `script/chroot/enter.sh` | A root shell, or one command, inside a built tree, for inspection by hand | [The build system](../05-developer/build-system.md#the-chroot) |
| `ports/update` | Check ports for newer upstream releases; compiles and runs `kdos-portup` | [Writing ports](../05-developer/writing-ports.md#checking-for-new-versions) |
| `ports/update --revdeps [--root <path>]` | Each offered bump's installed consumers, from a package database's needs records | [Writing ports](../05-developer/writing-ports.md#installed-consumers-of-a-bump) |
| `ports/update --revert <port>… --reason <text> [--from <ref>]` | Put ports back to a released recipe through git and hold them in `ports/holds-v0.3` | [Writing ports](../05-developer/writing-ports.md#reverting-a-bump) |
| `kdos-portup` | The version checker `ports/update` runs, from `src/devtools/kdos-portup/`, compiled to `ports/.portup` | [Writing ports](../05-developer/writing-ports.md#checking-for-new-versions) |
| `ports/hackage-vendor` | The Hackage downloader `ports/fetch` runs to make a Haskell port's vendor bundle | [Writing ports](../05-developer/writing-ports.md#the-haskell-bundle) |
| `testing/preflight.sh` | The checks over the wiring of the tree, each headed by a `==>` line; it builds nothing | [Testing](../05-developer/testing.md#preflightsh) |
| `testing/depdrift.py [--root ROOT] [--repo REPO] [--strict]` | Name every package of a built root that links against, or whose `.pc` file requires, a package outside its `depends`; a `DRIFT` line is an owner from the package's own phase, which a build with `--port-jobs` may not have installed yet | [Testing](../05-developer/testing.md#undeclared-link-dependencies) |
| `testing/pyimports.py [--root ROOT] [--pkg NAME]… [--all] [--strict]` | Name every Python import of a built root's packages that a prebuilt install may not meet: an owner reached only through a build-only port no `runtime =` names (`CUT`), an owner outside `depends` (`UNDECLARED`), or nothing (`MISSING`) | [Testing](../05-developer/testing.md#python-imports-a-prebuilt-install-leaves-unmet) |
| `testing/debuginfo.py [--root ROOT] [--threshold BYTES] [--files]` | Sum the `.debug_*` and `.zdebug*` sections of every ELF file under a built root's `usr/` by owning package, and fail above the threshold (1 MiB) outside the ghc `-debug` runtimes | [Testing](../05-developer/testing.md#debug-information-in-the-built-tree) |
| `testing/unowned.py [--root ROOT] [--fs DIR] [--all] [--fail-under DIR]…` | List the files of a built root no package and no `fs/` path provides; `--fail-under` fails only on a finding under that directory | [Testing](../05-developer/testing.md#files-nothing-owns) |
| `testing/linkcheck.py [--root ROOT] [--all]` | Fail on a `DT_NEEDED` owned outside the consumer's `depends`, an interpreter that does not resolve, or OpenSSL 3 and 4 in one process; warn on a bare `python` shebang | [Testing](../05-developer/testing.md#run-time-references) |
| `testing/entrycheck.py [--root ROOT]` | Fail on a dangling symlink, a desktop or D-Bus `Exec=` that does not resolve, a visible `Icon=` with no icon, or a udev program that does not exist | [Testing](../05-developer/testing.md#links-launchers-and-rules) |
| `testing/netnames.sh [ROOT]` | Fail when a built tree's `udevadm test`, against a fake sysfs and under this checkout's `fs/etc/udev`, gives a network interface a name other than the one KDOS states; `KDOS_NETNAMES_ROOT` names the tree and `KDOS_NETNAMES_EUDEV` a test build of the eudev port to use in its place. Runs in a container of the builder image, and exits 0, saying so, without a tree or an engine | [Testing](../05-developer/testing.md#network-interface-names) |
| `testing/firmwarecheck.py [--root ROOT] [--allow FILE] [--list] [--self-test]` | Fail on a firmware file a network, Bluetooth or WWAN module of a root requests, a `firmware-*` port ships and the root does not hold, unless `testing/firmware.allow` excuses it; `--self-test` plants each fault | [Testing](../05-developer/testing.md#firmwarecheckpy) |
| `testing/accountcheck.py [--root ROOT] [--tree DIR] [--self-test]` | Fail on an account or group of a built root that no `fs/` account file and no `useradd` or `groupadd` of a package hook or boot script records, a system account with a login shell or an unlocked hash, or a package hook's `useradd` with no `-s /sbin/nologin`; `--self-test` plants each fault | [Testing](../05-developer/testing.md#accountcheckpy) |
| `testing/mimecheck.py` | Fail when a default application in `/usr/share/kdos/xdg/kde-mimeapps.list` names a desktop entry the image does not install | [Testing](../05-developer/testing.md) |
| `testing/plasmatest.sh [--selftest] [--keep] [PORT…]` | The Qt half of the regression net: build KDOS's Qt ports with their QtTest suites, load their plugins, install their packages and lint their QML; `make plasmatest` runs it in the development image | [Testing](../05-developer/testing.md) |
| `testing/defaultscheck.py`, `testing/xdgcheck.sh` | Read every KDOS default for a KDE program back against `testing/fixtures/defaultscheck`; keep KDOS's defaults in `/usr/share/kdos/xdg` and out of `/etc/xdg` | [Testing](../05-developer/testing.md) |
| `testing/lnfcheck.py`, `testing/chordcheck.py`, `testing/monofont.py` | The KDOS global themes and desks hold only what Plasma reads, and pin what the favourites name; no chord KDOS ships is bound twice; what the KDOS monospace face covers and the cell it makes | [Testing](../05-developer/testing.md) |
| `testing/plasma-probe.sh`, `testing/session-cost.sh`, `testing/aboutcheck.sh` | On a booted image: whether the Plasma session is whole; time to the panel and memory at idle; whether every About-page row program prints its two lines | [Testing](../05-developer/testing.md) |
| `testing/atspi/` | Dump each KDOS surface's accessibility tree through AT-SPI and compare it with a committed golden; `make atspi` boots the ISO for it, `make atspi-selftest` checks the format on fixtures | [Testing](../05-developer/testing.md) |
| `testing/bookcounts.py [--write]` | Recompute the port counts on the three pages that state them and check every ports-catalogue row against its recipe; `docscheck.sh` runs it. `--write` first rewrites the catalogue's version column from the recipes | [Testing](../05-developer/testing.md#docschecksh) |
| `testing/recipemeta.py`, `testing/optdeps.py` | Check every recipe's `description`, `homepage`, `license` and first source, and its catalogue row; list every build switch that turns off a feature whose library is a port. Preflight runs both | [Testing](../05-developer/testing.md#recipe-metadata-and-switched-off-features) |
| `testing/clicheck.py [--only convention\|options\|completion] [--self-test]` | Hold KDOS's command lines to one help and usage convention, each command's bash and zsh completion to its verbs and options, and the `kdos` subcommands to their table in the book; `--self-test` proves every check fails on a planted drift | [Testing](../05-developer/testing.md#clicheckpy) |
| `testing/phaseclosure.py` | Check that every package phase installs exactly the ports its list names, and that each port of `41_system` to `44_apps` is in the phase the phase table gives its closure; preflight runs it | [Writing ports](../05-developer/writing-ports.md#which-phase-lists-a-port) |
| `testing/passplan.sh [-v] [--make VAR=VALUE]… [--last VAR=VALUE]… <base-ref>` | Print the `make` commands that carry every change since `<base-ref>` onto a tree built from it: the `10_bootstrap` steps, the phase to continue from and the ports to force, each with `KDOS_MAKE_BINHOST=1` | [Developing](../05-developer/developing.md#everything-since-a-build) |
| `testing/selftest.sh` | The library and consumer suite | [Testing](../05-developer/testing.md#selftestsh) |
| `testing/rclanes.sh [--no-image] [--key FILE] [--binhost-key FILE] OUT` | Write a built tree's three update lanes, the signed recipe tree, the binhost with its index and the slot image, as an untagged release candidate in `OUT`; the image lane needs root | [Developing](../05-developer/developing.md#cutting-a-release) |
| `testing/updatecompat.sh [--ref DIR] [--work DIR] [--root-time T] [--trust DIR] [CANDIDATE]` | Run the update client of the published v0.3, compiled from its tag, on a sysroot from its ISO, against a release candidate, and fail on anything a v0.3 machine would refuse or break on | [Testing](../05-developer/testing.md#updatecompatsh) |
| `testing/docscheck.sh [--book docs/kdos\|docs/kfs]… [PAGE…]` | Both books: dead links, historical phrasing, each book's page contract and *KDOS from Scratch*'s wiki skeleton, and through `testing/bookcounts.py` the port counts | [Testing](../05-developer/testing.md#docschecksh) |
| `testing/anchorcheck.py [--book DIR]… [PAGE…]` | Every `#fragment` link in both books, every port's `kfs.md` and `README.md` lands on a heading, by GitHub's id rule | [Testing](../05-developer/testing.md#anchorcheckpy) |
| `testing/booknav.py [--book DIR]… [--write]` | Check, or with `--write` rewrite, every chapter footer of both books and the contents of *KDOS from Scratch* | [Testing](../05-developer/testing.md#booknavpy) |
| `testing/kfscheck.py [--base REF] [--strict] [--only CHECK,…]`, `kfscheck.py --repin` | *KDOS from Scratch* against the tree: sidecar drift, notes and patch headers on new or changed ports, the snapshot and recipe stamp, pinned includes, the kernel option tables against the `linux` port's `kdos.config`, and a full render; `--repin` moves include ranges whose lines moved and pins unpinned ones | [Testing](../05-developer/testing.md#kfscheckpy) |
| `script/book/kfsgen.py`, `kfsrender.py`, `make_data.py` | *KDOS from Scratch*'s renderer: generate the book's Markdown from the tree into `build/kfs/src`; render it to HTML, PDF and a tarball with pandoc and typst; write the `docs/kfs/data` snapshot, or its recipe stamp alone with `--stamp-only`. `make book`, `make book-data` and `make book-stamp` run them | [Developing](../05-developer/developing.md#make-targets) |
| `script/lib/engine.sh [rootless\|cpu\|user\|kvm]`, `script/lib/sdk.sh ref\|pin\|pull\|ensure\|builder\|load FILE` | Name the container engine and how it runs; read the SDK pin, pull and load the SDK, name the builder image | [Developing](../05-developer/developing.md#container-engines-and-the-builder-image) |
| `testing/devdeps-image.sh` | Build the `kdos-devdeps` image and run the self-test in it, with nothing skipped | [Testing](../05-developer/testing.md#the-machine-where-nothing-is-skipped) |
| `testing/rig-image.sh` | Build the `kdos-qemu-py` rig image | [Testing](../05-developer/testing.md#the-host-may-not-have-an-emulator) |
| `testing/vnc-shot.py` | Boot, drive and photograph a real session | [Testing](../05-developer/testing.md#the-qemu-rig) |
| `testing/quick.sh`, `testing/quickpatch.sh` | Rebuild ports and patch them into a booted ISO's in-memory overlay | [Testing](../05-developer/testing.md#the-fast-loop) |
| `testing/qemu-audio.sh` | Pick a working QEMU audio backend for the run targets and the rig | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/usability.sh` | Drive the desktop with the pointer and chords, as a person would, and leave a numbered contact sheet to check against `testing/usability.md` | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/bios-boot.sh` | Boot the ISO with no UEFI firmware | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/packlane.sh` | The [pack lane](glossary.md#lane) (installing signed packs into a box) end to end on a booted machine | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/install-to-disk.sh` | Run the installer into a disk image | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/install-fail.sh arm [PROGRAM] \| disarm \| --self-test` | Make the next install on the live medium fail at the step that runs PROGRAM (`mkfs.vfat`), for a shot of the installer's failure | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/appsweep.sh [--dry-run] <outdev> <runtime\|all\|store[:…]> [max]` | Launch every catalogue application, off the medium's packs or (`store`) built from the catalogue, and probe each | [Testing](../05-developer/testing.md#the-store-lane) |
| `testing/catcheck.py [--rows ID,…] [--no-vendor] [--offline] [--self-test]` | Check every catalogue row against the pinned snapshot, its vendor sources and the runtime its toolkit needs | [Testing](../05-developer/testing.md#catcheckpy) |
| `testing/catsizes.py [--engine podman\|docker] [--write] [--rows ID,…]` | Measure what each catalogue application and data row adds over its parent, from apt's `Installed-Size` at the catalogue's snapshot, and rewrite the `meta` bytes | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/appreport.sh` | Report on what the sweep found | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/hostcheck.sh` | Check that the binary a caller resolves by name is the one that can do the job | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/oomd-fire.sh` | Put a booted machine under real memory pressure and read `kdos-oomd`'s kill count | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/test_runner.py` | Build single ports, each in a fresh container of the KDOS SDK; `report_gen.py` summarises the results | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/bootcheck/` | Scripted boots with no display: start QEMU, run a command on the serial console, type | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/qemu-hw/` | The containerised QEMU with accelerated graphics behind `make run-hw` | [Testing](../05-developer/testing.md#the-other-harnesses) |

## See also

- [The programs](../04-programs/README.md): the same commands grouped by what they are, with the
  multi-name mapping and the Plasma plugins KDOS adds
- [The kdos command](../04-programs/kdos-command.md): every subcommand and every other name of the
  `ksvc` binary in full
- [The ports catalogue](ports-catalogue.md): the upstream software this index leaves out, by
  shelf, with the phase that builds each port
- [How KDOS is built](../05-developer/how-kdos-is-built.md): the host-only tools in the order a
  build runs them
- [Configuration](configuration.md): every setting these commands read
- [Filesystem and IPC](filesystem-and-ipc.md): the paths, sockets and bus names they use
- [Glossary](glossary.md): the vocabulary used here

<!-- book-nav -->
---

*Part VI — Reference, chapter 39.* Previous: [38. The ports catalogue](ports-catalogue.md) · [Contents](../README.md) · Next: [40. Configuration](configuration.md)
