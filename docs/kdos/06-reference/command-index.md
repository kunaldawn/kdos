# Command index

Look up a command here when you meet its name at a prompt, in a log or in a list of processes. Each
row says what the command does and links to the section that documents it.

The index holds the commands KDOS writes itself. Everything else on the machine comes from a
[port](glossary.md#port) and has its upstream's own manual; [The ports catalogue](ports-catalogue.md)
lists those. Two tables are exceptions and name upstream commands this book uses: those of
[the desktop](#upstream-commands-the-desktop-and-the-book-name) and of
[the boot path](#upstream-commands-the-boot-path-and-the-book-name).

`man <command>` works for every `kdos-*` command here, and for `kdos`, `kpkg` and its other names,
`ksvc`, `service`, `kinstall` and `xdg-terminal-exec`. The manual pages are made from these rows and
the sections they link to.

The [host-only tools](#host-only-tools) at the end are for building KDOS, and are not on the machine.

## Where the commands live

| Directory | What is there |
|---|---|
| `/usr/bin` | `kdos-boxsock`, `kdos-pack`, `kdos-splash`, `kdos-theme`, `kdos-bb`, `kdos-doc`, `kdos-about`, `kdos-boxes`, `kdos-appimage`, `kdos-notice`, `kdos-installer-gui`, `kdos-migrate`, `kdos-webapps`, `kdos-windows-program`, `kdos-discover-catalog`, `kinstall`, `kpkg` and its four other names, `kdos-bootctl`, the daemon clients `kdos-power` and `kdos-energy`, and the wrapper scripts ports write |
| `/usr/sbin` | The seven daemons, and `ksvc` with its second name `service` |
| `/usr/local/bin` | `kdos` and the other session-side names of the `ksvc` binary, `kdos-appbox` with `kdos-box`, `xdg-open` and one shim per boxed application, and the session scripts from `fs/` |
| `/usr/local/sbin` | `kdos-dm`, which `/etc/inittab` runs on `tty1` and which runs SDDM, and `kdos-getty`, which `/etc/inittab` runs on `tty2` |
| `/usr/libexec/kdos` | `kdos-boxinit`, which runs inside a box; `kdos-runner`, started by D-Bus for KRunner; `kdos-fwask` and `kdos-library-place`, started by the session's autostart; and the `about-*` scripts the Health page and About this System run |
| `/usr/libexec/kdos-discover` | `kdos-ports-helper` and `kdos-ports-builder`, which Discover runs through polkit to install a port prebuilt, build it here, or remove one installed on request |
| `/usr/lib/turnstile` | `ksvc`, a shell script from `fs/` and not the `ksvc` binary: the backend `turnstiled` runs at a user's first login, which starts that user's services under `/usr/sbin/ksvc` |

`/usr/local/bin` comes before `/usr/bin` on the `PATH` that `/etc/profile` sets.

## Binaries with several names

Some of these commands are one program under several names. The program looks at the name you call it
by and does that job.

| Binary | Installed as | Names it answers to | Where the name table lives |
|---|---|---|---|
| `ksvc` (the `kdos-tools` port) | `/usr/sbin/ksvc` | 12 | `src/system/kdos-tools/main.c` |
| `kpkg` | `/usr/bin/kpkg` | 5 | `src/system/kdos-kpkg/main.c` |
| `kdos-appbox` | `/usr/local/bin/kdos-appbox` | 3 fixed, plus one per application | `src/system/kdos-appbox/main.c` |
| `kdos-powerd` | `/usr/sbin/kdos-powerd` | 2: `kdos-powerd` and its client `kdos-power` | `src/daemons/kdos-powerd/build.sh` (the symlink) |
| `kdos-energyd` | `/usr/sbin/kdos-energyd` | 2: `kdos-energyd` and its client `kdos-energy` | `src/daemons/kdos-energyd/build.sh` (the symlink) |

- **`ksvc`**: `kdos`, `ksvc`, `service`, `kdos-getty`, `kdos-bootctl`, `kdos-shot`, `kdos-banner`,
  `kdos-fetch-app`, `kdos-fetch-static`, `kdos-sfx`, `kdos-mpctl` and `kdos-share`.
- **`kpkg`**: `kpkg`, `kpkgadd`, `kpkgdel`, `kpkgbuild` and `kpkgdepends`.
- **`kdos-appbox`**: `kdos-appbox`, `kdos-box` and `xdg-open`. Any other name is a *shim*, a link
  named after a boxed application, so that typing `scribus` starts it. The shim of an application you
  install is in `~/.local/bin`, and that of one on the medium is in `/usr/local/bin`.

## The `kdos` command

`kdos` is the command for looking after the machine. `kdos help` prints the everyday ones, and
[Finding a subcommand](../04-programs/kdos-command.md#finding-a-subcommand) lists every subcommand
with a link to its section.

## The desktop

The desktop is KDE Plasma. These are the commands KDOS adds to it. The settings pages, widgets and
other plugins it adds are in [The programs](../04-programs/README.md).

| Command | Installed in | What it does | Documented in |
|---|---|---|---|
| `kdos-dm` | `/usr/local/sbin` | Run SDDM on `tty1` from `/etc/inittab`, and give a password prompt on that console when SDDM is missing or exits three times in a minute | [Boot and init](../03-architecture/boot-and-init.md#the-display-manager) |
| `kdos-session-wrapper` | `/usr/local/bin` | SDDM's session command: start Plasma from a login shell, on the one session bus at `$XDG_RUNTIME_DIR/bus`, with the desktop's environment set | [The session](../03-architecture/session.md#starting-a-session) |
| `kdos-about` | `/usr/bin` | About KDOS, the window with the version, the licences and the credits: `--page overview\|licences\|credits` | [KDOS's settings pages](../04-programs/kdos-settings.md#about-kdos) |
| `kdos-notice` | `/usr/bin` | System notices in Plasma: restarts after an update, CVEs, the trial slot, a rollback, memory kills; `--scan` looks once, `--bless` confirms the boot | [The Plasma shell](../04-programs/plasma-shell.md#kdos-notice) |
| `kdos-installer-gui` | `/usr/bin` | Install KDOS: the graphical installer, which runs `kinstall` through `pkexec` | [kinstall](../04-programs/kinstall.md#running-the-graphical-installer) |
| `kdos-migrate` | `/usr/bin` | Move from Windows: files, bookmarks and a Firefox profile from a Windows volume opened read-only | [The Plasma shell](../04-programs/plasma-shell.md#move-from-windows) |
| `kdos-webapps` | `/usr/bin` | Web Apps, the window over `kdos webapp`; `--add SITE` adds one at once | [The Plasma shell](../04-programs/plasma-shell.md#web-apps) |
| `kdos-windows-program` | `/usr/bin` | What a double-clicked Windows program opens while Wine is not installed: what does its job here | [The Plasma shell](../04-programs/plasma-shell.md#a-double-clicked-windows-program) |
| `kdos-discover-catalog` | `/usr/bin` | Write Discover's AppStream catalogue of installed ports or a binary host's: `--root DIR`, `--out FILE`, `--origin NAME`, `--package NAME` | [Discover](../04-programs/discover.md#kdos-discover-catalog) |
| `kdos-shot` | `/usr/local/bin` | Take a screenshot to the clipboard and `~/Pictures/Screenshots`: `region` (the default), `screen`, `full` for every screen, `window`, or `qr` to read a code | [The kdos command](../04-programs/kdos-command.md#kdos-shot) |
| `kdos-updatedb` | `/usr/local/bin` | Rebuild this user's own `plocate` index, scoped to `$HOME` | [Configuration](configuration.md#etckdostimersd-and-configkdostimersd) |
| `kdos-runner` | `/usr/libexec/kdos` | The KDOS rows of KRunner and the offline library, on the session bus as `io.kdos.Runner`; `--query TEXT` and `--library TEXT` answer once on standard output | [The Plasma shell](../04-programs/plasma-shell.md#krunner-and-the-kdos-runner) |
| `kdos-fwask` | `/usr/libexec/kdos` | Ask once, per network, whether to let in a service a session program serves when the firewall turns its connections away | [KDOS's settings pages](../04-programs/kdos-settings.md#allow-on-this-network) |
| `kdos-library-place` | `/usr/libexec/kdos` | Add the `library:/` entry to Dolphin's Places once per account | [The Plasma shell](../04-programs/plasma-shell.md#the-library-as-a-folder) |

### Upstream commands the desktop and the book name

| Command | Installed in | Port | What it does | Documented in |
|---|---|---|---|---|
| `sddm` | `/usr/bin` | `sddm` | The display manager: the login screen, autologin and the start of each session | [Boot and init](../03-architecture/boot-and-init.md#the-display-manager) |
| `loginctl` | `/usr/bin` | `elogind` | Sessions, seats, users and the power actions, through `login1` | [The session](../03-architecture/session.md#starting-a-session) |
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

KDOS has seven daemons of its own. They are in `/usr/sbin`, scripts in `/etc/init.d` start them at
boot, and [`ksvc`](../04-programs/kdos-command.md#ksvc-and-service) keeps them running. Six run as
root. `kdos-mdnsd` opens its port as root and then runs as `nobody`. The two clients, `kdos-power` and
`kdos-energy`, are in `/usr/bin`.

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

These commands run applications and the [boxes](glossary.md#box) they live in.

| Command | Installed in | What it does | Documented in |
|---|---|---|---|
| `kdos-appbox` | `/usr/local/bin` | Launch, install and export boxed applications; open a file in a throwaway box; generate launchers | [kdos-appbox](../04-programs/kdos-appbox.md#synopsis) |
| `kdos-boxes` | `/usr/bin` | Boxes, the window that makes boxes and looks after them: `kdos-boxes [--new] [BOX]` | [KDOS's settings pages](../04-programs/kdos-settings.md#the-boxes-application) |
| `kdos-appimage` | `/usr/bin` | AppImage, the window a double-clicked AppImage opens, which installs it in a box or runs it once: `kdos-appimage FILE` | [kdos-appbox](../04-programs/kdos-appbox.md#appimages) |
| `kdos-box` | `/usr/local/bin` | Manage boxes: create, enter, freeze, export, snapshot, profile | [kdos-appbox](../04-programs/kdos-appbox.md#the-kdos-box-commands) |
| `xdg-open` | `/usr/local/bin` | Open a file or a link with its handler | [kdos-appbox](../04-programs/kdos-appbox.md#the-open-path) |
| `xdg-terminal-exec` | `/usr/local/bin` | Run a command in a Konsole window, for `Terminal=true` handlers launched through GLib | [kdos-appbox](../04-programs/kdos-appbox.md#terminal-entries) |
| `kdos-boxsock` | `/usr/bin` | Open a launcher's tagged Wayland socket in a box, so KWin knows a window's box: `kdos-boxsock [-s confined\|tagged] BOX [LAUNCHER-ID]` | [The daemons](../04-programs/daemons.md#kdos-boxsock) |
| `kdos-boxinit` | `/usr/libexec/kdos` | Process 1 inside a pack box | [Packs and boxes](../03-architecture/packs-and-boxes.md#the-box) |
| `kdos-openarchive` | `/usr/local/bin` | Extract, with 7-Zip's `7zz`, an archive into a new directory beside it; the default handler for comic books packed as 7z or rar | [Applications](../02-user-guide/applications.md#default-applications) |
| `kdos-pack` | `/usr/bin` | Build, sign, re-stamp, index and diff packs | [Packs and boxes](../03-architecture/packs-and-boxes.md#building-a-pack) |
| `kdos-podman-api` | `/usr/bin` | Run a container client against this account's Podman API socket, starting `podman system service` when nothing answers on it | [Configuration](configuration.md#containers) |
| `kdos-ports-helper` | `/usr/libexec/kdos-discover` | Install a port from the signed binary host, or remove one installed on request, as root for Discover: `kdos-ports-helper install\|remove PORT` | [Discover](../04-programs/discover.md#host-software) |
| `kdos-ports-builder` | `/usr/libexec/kdos-discover` | Build and install a port here, as root through polkit, for Discover: `kdos-ports-builder install [--build-deps=prebuilt\|source] PORT` | [Discover](../04-programs/discover.md#host-software) |

Three of them have subcommands:

- `kdos-appbox` takes `run`, `open`, `throwaway`, `catalogue`, `install`, `update`, `uninstall`, `appimage`,
  `import`, `export`, `warmup`, `status`, `session save`, `session restore`, `list`, `apps`, `keeper` and
  `genlaunchers`. Its global options are `-b`/`--box NAME`, `-l`/`--launcher ID` and `-v`/`--verbose`.
- `kdos-box` takes `list`, `create`, `bases`, `enter`, `run`, `apps`, `install`, `export`, `unexport`,
  `freeze`, `import`, `clone`, `snapshot`, `snapshots`, `rollback`, `snapshot-remove`, `start`, `stop`,
  `restart`, `remove`, `profile` and `gc`.
- `kdos-pack` takes `build`, `assemble`, `info`, `imagehash`, `uuid`, `image`, `extract-meta`,
  `verify`, `sign`, `restamp`, `index`, `delta`, `apply` and `keygen`.

## Packaging

`kpkg` is the package manager. Its five names are one program in `/usr/bin`. To update the system or
install a port, use [`kdos update`](../04-programs/kdos-command.md#kdos-update); `kpkg` has no
`update`.

| Command | What it does | Documented in |
|---|---|---|
| `kpkg` | The package manager | [Packaging](../03-architecture/packaging.md#kpkg) |
| `kpkgadd` | Install a package file | [Packaging](../03-architecture/packaging.md#kpkg) |
| `kpkgdel` | Remove a package | [Packaging](../03-architecture/packaging.md#kpkg) |
| `kpkgbuild` | Build the port in the current directory into a package, without installing it | [Packaging](../03-architecture/packaging.md#kpkg) |
| `kpkgdepends` | Print the resolved install order | [Packaging](../03-architecture/packaging.md#kpkg) |

### The `kpkg` subcommands

`kpkg help` describes each of these:

| Subcommand | Does |
|---|---|
| `install`, `i` | Builds and installs ports. `--build-only` builds into the package cache and installs nothing; `--commit` installs what that built ([Building apart from installing](../03-architecture/packaging.md#building-apart-from-installing)) |
| `remove`, `r` | Removes packages |
| `list`, `l` | Lists the installed packages. `--json` prints them for a program, and `--json --long` adds each one's licence, home page and description |
| `info` | One package, also with `--json` |
| `check` | Checks installed files against their record, by name or with `--all`. `--brief` prints only the faults, and `--log FILE` keeps every line |
| `facets` | `--strip [PACKAGE…]` removes the development and documentation files of installed packages, and `--list PACKAGE` names what one was installed without ([Facets](../03-architecture/packaging.md#facets)) |
| `needs` | What a package needs at run time. `--resolve PACKAGE` names the provider of each need, and exits 1 when one has none; `--scan PACKAGE` measures it from the files ([Run-time needs](../03-architecture/packaging.md#run-time-needs)) |
| `fetch` | Downloads the sources a port lacks, from the archive and then upstream; `--size` prints how large they are instead |
| `recipe-hash` | Prints each recipe's hash |
| `binhost` | Installs a prebuilt package, if its architecture, build configuration and recipe hash match this machine |
| `store gc DIR MAX-SIZE` | Empties a [package store](../03-architecture/packaging.md#the-package-store), least recently used first, until it fits the size: bytes, or `K`, `M`, `G`, `T` |
| `meta` | Prints a recipe's metadata as shell assignments |
| `verify` | Builds a port with `kpkgbuild` and with `kpkgbuild.new` and compares the packages. `verify --repro` builds one recipe twice, and the packages must be identical |
| `verify-index`, `verify-pkg` | Check a binhost index, or a package file, against the trusted keys |
| `index` | Writes a binhost's index; `--sign KEY` signs it, `--buildonly FILE` marks build-only ports |
| `keygen`, `sign FILE KEY` | Make a key, and sign a file with one |
| `delta`, `apply-delta` | Make and apply [deltas](../03-architecture/packaging.md#deltas). `--expect SHA256` deletes the result unless it matches |

The options are `--root PATH`, `--keep-cache` and `-f`/`--force`.

### The other four names

- `kpkgadd [-f|--force] [--root PATH] FILE` installs one package file.
- `kpkgdel [--root PATH] PACKAGE…` removes packages, and takes them off the list `kdos update` carries
  along, so the next update does not bring them back.
- `kpkgdepends [--root PATH] PORT…` prints the install order on one line.
- `kpkgbuild` takes no arguments and builds the port in the current directory.

### What `kpkg` prints and how it exits

| You type | `kpkg` does |
|---|---|
| A word it does not know, `update` among them | Prints `kpkg: unknown command '<word>' — try: kpkg help` on standard error, exit 2 |
| `kpkg` alone | Prints the usage on standard error, exit 2 |
| `kpkg help`, `--help`, `-h` | Prints the usage, exit 0 |
| `kpkg --version`, `-V` | Prints `kpkg 1.0-kdos`, exit 0 |

`--root PATH` makes it work on the system under `PATH`. It may come before or after the command word,
and a command that reads no root refuses it with exit 2. A path that is not a directory is `no such
directory: <path>`, exit 1.

## Boot, console and services

| Command | Installed in | What it does | Documented in |
|---|---|---|---|
| `kdos-splash` | `/usr/bin` | The boot splash, a fade or Phosphor mode's CRT power-on; `skip` closes a skipped stage, `handoff` leaves SDDM the last frame, `preview` draws one | [Boot and init](../03-architecture/boot-and-init.md#the-splash) |
| `kdos-bootctl` | `/usr/bin` | A/B root slot selection, trial and confirmation, the slots' kernels on the ESP, the boot entries, the splash's motion, boot menu and console colours | [Boot and init](../03-architecture/boot-and-init.md#kdos-bootctl) |
| `kdos-getty` | `/usr/local/sbin` | Load the console font, palette and keymap onto a VT, then run a getty: `kdos-getty TTY GETTY [ARGS…]` | [Boot and init](../03-architecture/boot-and-init.md#the-console) |
| `kdos-banner` | `/usr/local/bin` | The login banner | [Boot and init](../03-architecture/boot-and-init.md#the-login-banner) |
| `ksvc` | `/usr/sbin` | The service supervisor, for the system's services and, with `--user`, each user's own | [ksvc and service](../04-programs/kdos-command.md#ksvc-and-service) |
| `service` | `/usr/sbin` | The service supervisor `ksvc` under the conventional name: start, stop, restart and status of a system service | [ksvc and service](../04-programs/kdos-command.md#ksvc-and-service) |
| `kinstall` | `/usr/bin` | The installer: the terminal wizard, and the backend the graphical installer drives through `--events` | [kinstall](../04-programs/kinstall.md#synopsis) |

`/etc/inittab` runs `kdos-dm` on the first console. On the second, the recovery console, it runs
`kdos-getty tty2 /sbin/agetty --noclear --issue-file /etc/issue tty2 38400 linux`.

`ksvc` and `service` take `list`, `status NAME`, `start NAME`, `stop NAME`, `restart NAME`,
`enable NAME`, `disable NAME` and `help`. `--user` before the command means your own services. The
service scripts also call `supervise`, `stop-supervised NAME` and `check NAME`, through
`/etc/init.d/service_helper`.

`kdos-bootctl` takes the forms below. An update, the installer and the start of the machine run most
of them for you; [`kdos-bootctl`](../03-architecture/boot-and-init.md#kdos-bootctl) says what each
does.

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
kdos-bootctl carry-data [--rescue]
kdos-bootctl hibernate [status]
kdos-bootctl splash phosphor|snow|modern
kdos-bootctl loaders [--print] [LIMINE.CONF]
kdos-bootctl palette [ACCENT]
kdos-bootctl theme [--print] [ACCENT]
```

### Upstream commands the boot path and the book name

`/sbin` is a link to `/usr/sbin`, so a command in `/sbin` is the same file under `/usr/sbin`.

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
| `kdos` | `/usr/local/bin` | The front door to the machine from a prompt: what it is, what is wrong with it, its look, its applications, its updates and its session | [The kdos command](../04-programs/kdos-command.md#synopsis) |
| `kdos-bb` | `/usr/bin` | The ASCII-art demo | [kdos-bb](../04-programs/kdos-bb.md#synopsis) |
| `kdos-doc` | `/usr/bin` | Open the KDOS book at a page, in the Help Center, the browser, or `lynx` on a console: `kdos-doc [CHAPTER/PAGE[#ANCHOR]]` | [The kdos command](../04-programs/kdos-command.md#manual-pages-and-the-book) |
| `kdos-theme` | `/usr/bin` | Generate an accent's files at build time: `kde-colors`, `konsole`, `wallpaper`, `greeter-globals`, `lock-picture`, `contrast` and four more | [Theming](../02-user-guide/theming.md#how-the-theme-is-generated) |
| `kdos-share` | `/usr/local/bin` | Send files to another machine over `croc`; `--clipboard` sends the clipboard | [The kdos command](../04-programs/kdos-command.md#kdos-share) |
| `kdos-sfx` | `/usr/local/bin` | Play a system sound (`login`, `notify`, `error` and six more) in the `kdos` or `winter` voice; `render DIR` writes a theme | [The kdos command](../04-programs/kdos-command.md#kdos-sfx) |
| `kdos-mpctl` | `/usr/local/bin` | Music control: `toggle`, `stop`, `next`, `prev` to mpd or an MPRIS player; `mpris` serves mpd on the session bus as `org.mpris.MediaPlayer2.mpd` | [The kdos command](../04-programs/kdos-command.md#kdos-mpctl) |
| `kdos-fetch-app` | `/usr/local/bin` | Install an application of another distribution into a box; `--box`, `--image`, `--remove` | [The kdos command](../04-programs/kdos-command.md#kdos-fetch-app-and-kdos-fetch-static) |
| `kdos-fetch-static` | `/usr/local/bin` | Fetch one static binary and verify it: `kdos-fetch-static NAME URL SHA256` | [The kdos command](../04-programs/kdos-command.md#kdos-fetch-app-and-kdos-fetch-static) |
| `kdos-syncthing` | `/usr/bin` | Syncthing, given a LAN-only configuration the first time it runs | [Administration](../02-user-guide/administration.md#syncing-and-serving-on-the-network) |
| `update-ca-certificates` | `/usr/bin` | Rewrite `/etc/ssl/cert.pem` from the Mozilla bundle and the local roots in `/etc/ca-certificates/trust-source/anchors/`; `--root DIR` | [Security model](../03-architecture/security-model.md#tls-trust-anchors) |
| `sfeed-read` | `/usr/bin` | Open `sfeed_curses` on every feed under `~/.sfeed/feeds`, or say how to fetch some when there are none | [The `sfeed` port's notes](../../../ports/core/mail/sfeed/kfs.md) |
| `rnodeconf-local` | `/usr/bin` | Run `rnodeconf` against the RNode firmware images the `rnode-firmware` package carries, so flashing and updating a LoRa radio reach no network | [The `rnode-firmware` port's notes](../../../ports/core/hamradio/rnode-firmware/kfs.md) |
| `ldconfig` | `/usr/sbin` | Exits 0 and changes nothing: musl's loader keeps no cache, so there is nothing to rebuild; it answers makefiles and install scripts that run it | [Configuration](configuration.md#other-machine-files) |

Six commands on this page are shell scripts that a port installs: `kdos-syncthing` from `syncthing`,
`update-ca-certificates` from `ca-certificates`, `sfeed-read` from `sfeed`, `rnodeconf-local` from
`rnode-firmware`, `ldconfig` from `musl`, and `kdos-podman-api` from `podman`.

## Host-only tools

These build and check KDOS. Run them from the top of the repository, on the machine you build on.
[How KDOS is built](../05-developer/how-kdos-is-built.md) follows them in the order a build uses them.

### Make targets

Words in capitals, such as `BUILD_ARGS`, are variables you set on the same command line.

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
| `make check`, `preflight`, `selftest`, `selftest-asan`, `docscheck`, `anchorcheck`, `booknav`, `booknav-write`, `kfscheck`, `sitecheck`, `phaseclosure`, `clicheck`, `defaultscheck`, `xdgcheck`, `lnfcheck`, `aboutcheck`, `atspi-selftest`, `updatecompat` | The checks that stand in for a build. `check` runs every one listed but `selftest-asan` and `booknav-write`, which rewrites the footers `booknav` checks. `sitecheck` fails while `README.md` differs from what `site/home.md` makes, and `updatecompat` tries the published v0.4 update client against the release candidate in `build/rc` | [Developing](../05-developer/developing.md#make-targets) |
| `make plasmatest` | The Qt suite: QtTest, plugins, packages and `qmllint` over KDOS's Qt components, in the development image only | [Testing](../05-developer/testing.md) |
| `make depdrift`, `make debuginfo`, `make unowned`, `make linkcheck`, `make entrycheck` | Audit `build/fs` for undeclared same-phase link dependencies, shipped DWARF, unowned files, run-time references that do not resolve, or dangling links and dead entries | [Developing](../05-developer/developing.md#make-targets) |
| `make netnames` | Run `testing/netnames.sh` over `build/fs`: the names its udev gives network interfaces under this checkout's `fs/etc/udev` | [Developing](../05-developer/developing.md#make-targets) |
| `make book`, `make book-data`, `make book-stamp` | Render *KDOS from Scratch* into `build/kfs`; rewrite its data snapshot `docs/kfs/data` from a built tree; rewrite its recipe stamp alone. `BUILDFS` names the tree, `KFS_PANDOC` and `KFS_TYPST` the renderers, `KFSGEN_ARGS` and `KFSRENDER_ARGS` extra options | [Developing](../05-developer/developing.md#make-targets) |
| `make session-probe`, `make shots`, `make atspi` | Boot the ISO in the rig: time to the panel and idle memory, then the Plasma session probe; photograph the desktop, Kickoff, KRunner and the Overview into `build/shots`; check every KDOS surface's AT-SPI tree against its golden | [Testing](../05-developer/testing.md) |
| `make quick`, `make rig-image`, `make devdeps-image` | Rebuild the ports `QUICK` names and patch them into a booted ISO (`QUICK_ARGS` reaches the rig); build the rig's container, `kdos-qemu-py`; build the development image, `kdos-devdeps`, and run the self-test in it | [Testing](../05-developer/testing.md#the-fast-loop) |

Two variables set up the virtual machine of the run targets. `KDOS_RES` is its screen size,
`1920x1080` by default. `KDOS_DISK` is the size of `build/kdos.qcow2`, `192G` by default; the file
takes up space only as it fills.

### Scripts and programs

| Command | What it does | Documented in |
|---|---|---|
| `ports/fetch [--check] [--tree DIR] [PORT…]` | What `make fetch` runs: each source from the port directory, the cache, the sources archive or upstream. A port is named by its bare name | [Developing](../05-developer/developing.md#where-sources-come-from) |
| `ports/publish [--dry-run \| --check] [--history] [--all \| PORT…]` | Upload the sources the archive lacks and write their lines into `ports/sources.idx`. Other modes: `--plan` gives a new shelf a volume, `--describe` rewrites the releases' titles, `--rehome [PORT…]` moves files to their shelf's volume, `--retire` deletes empty legacy releases, `--orphans` lists index lines no recipe names and with `--prune=yes-delete` deletes the unprotected ones, `--freeze TAG` attaches a release's hash list | [Writing ports](../05-developer/writing-ports.md#portspublish) |
| `ports/publish --release TAG [--iso PATH] [--key PATH \| --unsigned] [--binhost DIR \| --no-binhost] [--image DIR \| --no-image] [--sdk PATH] [--full-iso PATH] [--volumes DIR] [--publish] [--dry-run]` | Put the system release `TAG` on `kunaldawn/kdos`: the ISO, the recipe tree, the signed checksums, the binhost, the slot image and the signed `kdos-update.idx`. It stays a draft until `--publish` | [Developing](../05-developer/developing.md#cutting-a-release) |
| `ports/publish --audit TAG` | What `make audit-release` runs: fail unless the published release `TAG` is Latest, sits at its tag and answers downloads with no token; changes nothing | [Developing](../05-developer/developing.md#auditing-a-published-release) |
| `script/app-volumes.sh BINHOST OUTPUT [PORTS/CORE]` | Write a signed binhost as archives of at most `KDOS_VOLUME_MAX` bytes (2,040 MiB) that a FAT stick holds and `kdos update` installs from | [Developing](../05-developer/developing.md#the-offline-media) |
| `ports/publish --withdraw TAG [--dry-run]` | Delete the release `TAG`, its lanes, a detached draft titled for it and their tags from `kunaldawn/kdos`, once `TAG` is typed back | [Developing](../05-developer/developing.md#withdrawing-a-release) |
| `sh kdos-get-full.sh [-d DIR] [-k KEYID] [--remove-parts] TAG` | Published in a release that has a full offline ISO: check `SHA256SUMS` against the release key, download each part from GitHub, resuming, check it, join them and check the image | [Developing](../05-developer/developing.md#the-offline-media) |
| `script/release-check.sh TAG` | What `make release-check` runs | [Developing](../05-developer/developing.md#cutting-a-release) |
| `script/hooks/pre-push` | Refuse a push that breaks the ports layout, adds or changes a patch with no `Subject:` line, fails `docscheck.sh` or `kfscheck.py`, names a source the archive lacks, or pins in `ports/sdk.idx` an SDK its release does not hold; enabled with `git config core.hooksPath script/hooks` | [Writing ports](../05-developer/writing-ports.md#the-pre-push-hook) |
| `kdosbuild [--build-dir DIR] [--script-dir DIR] [--fresh] [--restore PHASE] [--continue-from PHASE] [--phases LIST] [--steps LIST] [--rebuild LIST] [--plan] [--snapshot] [--full-snapshots] [--port-jobs N] [--plain] [--json] [--list] [--delete PHASE]` | The build orchestrator, compiled from `src/devtools/kdosbuild/` by `script/kdosbuild.sh`, which `make build` runs with `BUILD_ARGS`. `--port-jobs N` builds up to `N` ports at once (1 to 8; 1 by default) | [The build system](../05-developer/build-system.md#flags) |
| `script/chroot/enter.sh` | A root shell, or one command, inside a built tree, for inspection by hand | [The build system](../05-developer/build-system.md#the-chroot) |
| `ports/update` | Check ports for newer upstream releases; compiles and runs `kdos-portup` | [Writing ports](../05-developer/writing-ports.md#checking-for-new-versions) |
| `ports/update --revdeps [--root <path>]` | Each offered bump's installed consumers, from a package database's needs records | [Writing ports](../05-developer/writing-ports.md#installed-consumers-of-a-bump) |
| `ports/update --revert <port>… --reason <text> [--from <ref>]` | Put ports back to a released recipe through git and hold them in `ports/holds-v0.3` | [Writing ports](../05-developer/writing-ports.md#reverting-a-bump) |
| `kdos-portup` | The version checker `ports/update` runs, from `src/devtools/kdos-portup/`, compiled to `ports/.portup` | [Writing ports](../05-developer/writing-ports.md#checking-for-new-versions) |
| `ports/hackage-vendor` | The Hackage downloader `ports/fetch` runs to make a Haskell port's vendor bundle | [Writing ports](../05-developer/writing-ports.md#the-haskell-bundle) |
| `testing/preflight.sh` | The checks over the wiring of the tree, each headed by a `==>` line; it builds nothing | [Testing](../05-developer/testing.md#preflightsh) |
| `testing/depdrift.py [--root ROOT] [--repo REPO] [--strict]` | Name every package of a built root that links against, or whose `.pc` file requires, a package outside its `depends` | [Testing](../05-developer/testing.md#undeclared-link-dependencies) |
| `testing/pyimports.py [--root ROOT] [--pkg NAME]… [--all] [--strict]` | Name every Python import that a prebuilt install may not meet | [Testing](../05-developer/testing.md#python-imports-a-prebuilt-install-leaves-unmet) |
| `testing/debuginfo.py [--root ROOT] [--threshold BYTES] [--files]` | Sum the debug sections of a built root by package, and fail above the threshold (1 MiB) | [Testing](../05-developer/testing.md#debug-information-in-the-built-tree) |
| `testing/unowned.py [--root ROOT] [--fs DIR] [--all] [--fail-under DIR]…` | List the files of a built root no package and no `fs/` path provides; `--fail-under` fails only on a finding under that directory | [Testing](../05-developer/testing.md#files-nothing-owns) |
| `testing/linkcheck.py [--root ROOT] [--all]` | Fail on a `DT_NEEDED` owned outside the consumer's `depends`, an interpreter that does not resolve, or OpenSSL 3 and 4 in one process; warn on a bare `python` shebang | [Testing](../05-developer/testing.md#run-time-references) |
| `testing/entrycheck.py [--root ROOT]` | Fail on a dangling symlink, a desktop or D-Bus `Exec=` that does not resolve, a visible `Icon=` with no icon, or a udev program that does not exist | [Testing](../05-developer/testing.md#links-launchers-and-rules) |
| `testing/netnames.sh [ROOT]` | Fail when a built tree's udev gives a network interface a name other than the one KDOS states | [Testing](../05-developer/testing.md#network-interface-names) |
| `testing/firmwarecheck.py [--root ROOT] [--allow FILE] [--list] [--self-test]` | Fail on a firmware file a network, Bluetooth or WWAN module of a root requests, a `firmware-*` port ships and the root does not hold, unless `testing/firmware.allow` excuses it; `--self-test` plants each fault | [Testing](../05-developer/testing.md#firmwarecheckpy) |
| `testing/accountcheck.py [--root ROOT] [--tree DIR] [--self-test]` | Fail on an account or group of a built root that nothing records, or a system account somebody could log in to | [Testing](../05-developer/testing.md#accountcheckpy) |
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
| `testing/updatecompat.sh [--ref DIR] [--work DIR] [--root-time T] [--trust DIR] [CANDIDATE]` | Run the update client of the published v0.4, compiled from its tag, on a sysroot from its ISO, against a release candidate, and fail on anything a v0.4 machine would refuse or break on | [Testing](../05-developer/testing.md#updatecompatsh) |
| `testing/docscheck.sh [--book docs/kdos\|docs/kfs]… [PAGE…]` | Both books: dead links, historical phrasing, each page's contract, the port counts and the word limits | [Testing](../05-developer/testing.md#docschecksh) |
| `testing/bookbudget.py [PAGE…]`, `bookbudget.py --lower\|--todo` | Hold each page of both books to its word limit in `testing/bookbudget.tsv`; `--lower` brings the limits down to what is written, `--todo` lists the pages above their goal | [Testing](../05-developer/testing.md#bookbudgetpy) |
| `testing/factdiff.py [--base REF\|--old PATH] [--section ID] [--corpus DIR]… PAGE`, `factdiff.py --sections PAGE` | List the commands, options, paths, numbers, links and warnings an edited page lost, and the pages that still have them; an aid, not a check | [Testing](../05-developer/testing.md#factdiffpy) |
| `testing/anchorcheck.py [--book DIR]… [PAGE…]` | Every `#fragment` link in both books, every port's `kfs.md` and `README.md` lands on a heading, by GitHub's id rule | [Testing](../05-developer/testing.md#anchorcheckpy) |
| `testing/booknav.py [--book DIR]… [--write]` | Check, or with `--write` rewrite, every chapter footer of both books and the contents of *KDOS from Scratch* | [Testing](../05-developer/testing.md#booknavpy) |
| `testing/kfscheck.py [--base REF] [--strict] [--only CHECK,…]`, `kfscheck.py --repin` | *KDOS from Scratch* against the tree: the ports' notes, patch headers, the snapshot and recipe stamp, pinned includes, the kernel option tables and a full render; `--repin` moves include ranges whose lines moved | [Testing](../05-developer/testing.md#kfscheckpy) |
| `script/book/kfsgen.py`, `kfsrender.py`, `make_data.py` | *KDOS from Scratch*'s renderer: generate its Markdown, render it to HTML and PDF, and write its data snapshot; the `make book` targets run them | [Developing](../05-developer/developing.md#make-targets) |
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
| `testing/flatpak-check.sh [--app ID] [--user NAME] [--keep] [-- RIG-ARGS…]` | Boot the ISO with the network, install one Flathub application as the ordinary account, open a file in it and remove it all | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/kconfigdiff.py [--config FILE] OLD-TREE NEW-TREE` | Resolve `kdos.config` in two kernel source trees and list the options that differ; `--self-test` | [Testing](../05-developer/testing.md#which-one-to-run) |
| `testing/netcheck.sh` | Run the real NetworkManager and `dnsmasq` on virtual links, in the development image | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/wifi-hwsim.sh` | Join WPA2, WPA3 and WPA2-Enterprise networks on simulated radios, in a booted guest | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/siteshots.sh [--convert] [RUN…]` | Take the pictures of the gallery on kdos.dev from the ISO | [Testing](../05-developer/testing.md#the-sites-screenshots) |
| `testing/hostcheck.sh` | Check that the binary a caller resolves by name is the one that can do the job | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/oomd-fire.sh` | Put a booted machine under real memory pressure and read `kdos-oomd`'s kill count | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/test_runner.py` | Build single ports, each in a fresh container of the KDOS SDK; `report_gen.py` summarises the results | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/bootcheck/` | Scripted boots with no display: start QEMU, run a command on the serial console, type | [Testing](../05-developer/testing.md#the-other-harnesses) |
| `testing/qemu-hw/` | The containerised QEMU with accelerated graphics behind `make run-hw` | [Testing](../05-developer/testing.md#the-other-harnesses) |

## See also

- [The programs](../04-programs/README.md): the same commands grouped by what they are for
- [The kdos command](../04-programs/kdos-command.md): every subcommand, and the other names of `ksvc`
- [The ports catalogue](ports-catalogue.md): the upstream software on the machine
- [Configuration](configuration.md): every setting these commands read
- [Filesystem and IPC](filesystem-and-ipc.md): the paths, sockets and bus names they use
- [Glossary](glossary.md): the words used here

<!-- book-nav -->
---

*Part VI — Reference, chapter 39.* Previous: [38. The ports catalogue](ports-catalogue.md) · [Contents](../README.md) · Next: [40. Configuration](configuration.md)
