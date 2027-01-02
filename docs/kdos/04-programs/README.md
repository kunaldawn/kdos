# The programs

This chapter lists every program KDOS writes itself and where it is documented. Plasma, KWin and the
other KDE programs are KDE's own, and are in
[the ports catalogue](../06-reference/ports-catalogue.md).

To look up one command, use the [command index](../06-reference/command-index.md) or its manual
page. Every `kdos-*` command has one, and so do `kpkg`, `ksvc` and `kinstall`.

## Where the programs come from

Each program is a port in the repository's `src/` tree, with its code beside the recipe.

| Directory | Holds | Built in phase |
|---|---|---|
| `src/desktop/` | Additions to Plasma, in Qt 6 and KDE Frameworks. `kdos-runner` and `kdos-notice` are C with no Qt | `50_desktop` |
| `src/daemons/` | The six root daemons, and `kdos-mdnsd`, which resolves `.local` names as `nobody` | `50_desktop` |
| `src/system/` | The package manager, the `kdos` command, the pack and box tools, the installer, the two books. C, no toolkit | `41_system`, except `kdos-tools` and `kdos-boxsock` in `42_graphics` and `kdos-appbox` in `43_toolkits` |
| `src/art/` | Themes, icons, wallpapers, sounds, the boot splash, the login theme, the demo | `41_system`, except `kdos-sounds` in `43_toolkits` and `kdos-sddm-theme` and `kdos-addons` in `50_desktop` |
| `src/devtools/` | `kdosbuild` and `kdos-portup`, which run on the build host and are never installed | none |

`src/libs/` holds [the C libraries](../05-developer/c-libraries.md) they share. `kpkg` and
`kinstall` are also compiled in `10_bootstrap`, because the build needs `kpkg` before it can install
a package.

## The desktop

| Port | What it adds |
|---|---|
| [`kdos-kwin-motion`](kwin.md#window-motion) | Phosphor mode's window, login and logout motion |
| [`kwin-effect-kdos-keys`](kwin.md#the-key-card) | The key card on Meta+F1 and Meta+/: every shortcut, searchable |
| [`kwin-script-kdos-runraise`](kwin.md#run-or-raise) | One key per terminal program: raise its window or open one |
| [`kwin-script-kdos-window-memory`](kwin.md#window-memory) | A window opens where its program's last one closed |
| [`kdos-plasma-look`](plasma-shell.md#the-desks) | The colour schemes, global themes, Plasma style, desks and splash |
| [`plasmoid-kdos-privacy`](plasma-shell.md#privacy-lamps) | The microphone, camera and screen lamps in the tray |
| [`plasmoid-kdos-checklist`](plasma-shell.md#getting-started) | The Getting Started checklist |
| [`kdos-runner`](plasma-shell.md#krunner-and-the-kdos-runner) | The command palette and the offline library in KRunner |
| [`kdos-notice`](plasma-shell.md#kdos-notice) | Notices of restarts, vulnerabilities, trials, rollbacks and memory kills |
| [`kded-kdos`](plasma-shell.md#kded-kdos) | Keeps the accent in step with Plasma, offers the sets on a stick, starts Samba for a shared folder |
| [`kdos-welcome`](plasma-shell.md#the-welcome-tour) | The KDOS pages of the Welcome Center |
| [`ksystemstats-kdos`](plasma-shell.md#system-monitor) | Sensors for boxes, energy and the slots |
| [`kio-library`](plasma-shell.md#the-library-as-a-folder) | `library:/`, the offline library as a folder |
| [`kdos-transcribe`](plasma-shell.md#transcribe) | Transcribe in the file manager's menu |
| [`kdos-migrate`](plasma-shell.md#move-from-windows) | Move from Windows |
| [`kdos-webapps`](plasma-shell.md#web-apps) | A web site as an application |
| [`kcm-kdos-boxes`](kdos-settings.md#the-boxes-application) | The Boxes application, and the [Boxes page](kdos-settings.md#boxes) |
| [`kdos-appimage`](kdos-appbox.md#appimages) | The window an AppImage opens in |
| [`kcm-kdos-firewall`](kdos-settings.md#firewall) | The Firewall and [Encrypted DNS](kdos-settings.md#encrypted-dns) pages, and the prompt for a blocked program |
| [`kcm-kdos-health`](kdos-settings.md#health) | The Health page, and the KDOS rows of About this System |
| [`kcm-kdos-look`](kdos-settings.md#kdos-look) | The KDOS Look page |
| [`kcm-kdos-system`](kdos-settings.md#system-versions) | The System Versions page: the two root slots |
| [`kdos-about`](kdos-settings.md#about-kdos) | About KDOS: the release, the licence of every package, the credits |
| [`kdos-discover`](discover.md#the-kdos-backend) | Discover's backend for packs, boxes and ports, and the update notifier |
| [`kdos-installer-gui`](kinstall.md) | The graphical installer |

`kdos-notice` is in `/usr/bin` and `kdos-runner` in `/usr/libexec/kdos`. KDOS also patches some KDE
programs; each patch is explained in the `kfs.md` beside its port's recipe.

## Root daemons

A script in `/etc/init.d/` starts each of the six, and `ksvc` restarts one that exits. Each is
installed in `/usr/sbin` and documented in [The daemons](daemons.md).

| Daemon | Does | Reached on |
|---|---|---|
| `kdos-settingsd` | Name, clock, time zone, language, keyboards and encrypted DNS | The system bus: `org.freedesktop.hostname1`, `timedate1`, `locale1`, `io.kdos.Dns1` |
| `kdos-sysupdated` | System updates, the slots, confirming a boot | The system bus: `org.freedesktop.sysupdate1`, `io.kdos.Slots1` |
| `kdos-powerd` | Firewall services, the look before a login, starting Samba | `/run/kdos-powerd.sock`, `io.kdos.Power1` |
| `kdos-energyd` | Energy use per application and box | `/run/kdos-energyd.sock` |
| `kdos-oomd` | Kills a process before low memory freezes the desktop | `/run/kdos-oomd.sock` |
| `kdos-packd` | Verifies, installs and mounts application [packs](../06-reference/glossary.md#pack) | `/run/kdos-packd.sock` |

`kdos-power` and `kdos-energy`, in `/usr/bin`, are the command-line clients of `kdos-powerd` and
`kdos-energyd`.

## Programs that run as root on request

KDOS installs no setuid program of its own. Three programs run as root through `pkexec`, and each
accepts only a fixed set of arguments:

| Program | Run by | Does |
|---|---|---|
| `/usr/libexec/kdos-discover/kdos-ports-helper` | Discover and the welcome tour | Installs a prebuilt port, or removes one installed on request |
| `/usr/libexec/kdos-discover/kdos-ports-builder` | Discover | Builds a port on this computer. Asks for an administrator's password every time |
| `/usr/bin/kinstall` | The graphical installer | The install |

On the live [medium](../06-reference/glossary.md#medium) the person at the machine needs no password
for the installer, Partition Manager or `kdos persist create`. See
[The security model](../03-architecture/security-model.md#who-asks-polkit).

## Packaging and boxes

| Command | Does |
|---|---|
| [`kpkg`](../03-architecture/packaging.md#kpkg) | Builds, installs and removes packages |
| [`kdos-pack`](../03-architecture/packs-and-boxes.md#building-a-pack) | Builds, signs, verifies and indexes packs |
| [`kdos-appbox`](kdos-appbox.md) | Starts boxed applications and writes their launchers |
| [`kdos-box`](kdos-appbox.md#kdos-box) | Creates, changes and removes [boxes](../06-reference/glossary.md#box) |
| [`kdos-boxsock`](daemons.md#kdos-boxsock) | Gives each box its own Wayland socket, so KWin knows which box a window is from |
| [`kdos-boxinit`](../03-architecture/packs-and-boxes.md#the-box) | Process 1 inside a pack box, in `/usr/libexec/kdos` |

## System tools

| Command | Does |
|---|---|
| [`kinstall`](kinstall.md) | The text installer, and the backend of the graphical one |
| [`kdos-dm`](../03-architecture/boot-and-init.md) | Starts the login screen on tty1, or a password prompt when it cannot |
| [`kdos-session-wrapper`](../03-architecture/session.md) | Starts Plasma after a login, and logs each stage to syslog as `kdos-session` |
| [`kdos-splash`](../03-architecture/boot-and-init.md#the-splash) | The boot splash |
| [`kdos-doc`](kdos-command.md#manual-pages-and-the-book) | Opens this book at a page |
| [`kdos-theme`](../02-user-guide/theming.md#how-the-theme-is-generated) | Generates the themes at build time. To change the look, use `kdos theme` |
| [`kdos-stubld`](../01-philosophy/how-kdos-differs.md#the-c-library) | Explains why a 64-bit program built for glibc cannot start here |
| [`kdos-bb`](kdos-bb.md) | The ASCII-art demo |
| [`kdos-openarchive`](../02-user-guide/applications.md) | Extracts an archive with `7zz` into a new directory beside it |
| [`kdos-updatedb`](../02-user-guide/administration.md#finding-a-file-by-name) | Rebuilds the `plocate` index of your home directory |
| [`xdg-terminal-exec`](kdos-appbox.md#terminal-entries) | Opens Konsole for a `Terminal=true` launcher |

`kdos-dm`, `kdos-session-wrapper`, `kdos-openarchive`, `kdos-updatedb` and `xdg-terminal-exec` are
shell scripts, installed from `fs/usr/local/`.

## Build and development tools

These run on the build host and are not installed.

| Command | Does |
|---|---|
| [`kdosbuild`](../05-developer/build-system.md) | Runs the build |
| [`ports/update`](../05-developer/writing-ports.md#checking-for-new-versions) | Checks ports for newer upstream releases, with `kdos-portup` |
| [`ports/fetch`](../05-developer/developing.md#where-sources-come-from) | Fetches every source. `make fetch` runs it |
| [`ports/publish`](../05-developer/writing-ports.md#publishing-sources) | Uploads sources to the archive, and releases to GitHub |
| [`script/hooks/pre-push`](../05-developer/developing.md#the-pre-push-check) | Refuses a push that fails the layout, patch, book or source checks |
| [`testing/*`](../05-developer/testing.md) | The checks and harnesses |

## Binaries that answer to several names

Each of these three does the job of the name it was started as.

### `ksvc` — 12 names

The binary is `/usr/sbin/ksvc`. Every name but the two supervisors is documented in
[The kdos command](kdos-command.md#the-other-names-on-this-binary).

| Name | Installed in | Does |
|---|---|---|
| `ksvc`, `service` | `/usr/sbin` | The [service supervisor](../02-user-guide/administration.md#services) |
| `kdos` | `/usr/local/bin` | The [`kdos` command](kdos-command.md) |
| `kdos-getty` | `/usr/local/sbin` | Sets the console font and colours, then runs a getty |
| `kdos-bootctl` | `/usr/bin` | Chooses and confirms the [A/B slot](../03-architecture/boot-and-init.md#kdos-bootctl) that boots |
| `kdos-banner` | `/usr/local/bin` | The login banner |
| `kdos-shot` | `/usr/local/bin` | Screenshots, through Spectacle |
| `kdos-sfx` | `/usr/local/bin` | Plays the system sounds |
| `kdos-mpctl` | `/usr/local/bin` | Controls the music player |
| `kdos-share` | `/usr/local/bin` | Sends a file to another machine over `croc` |
| `kdos-fetch-app` | `/usr/local/bin` | Installs another distribution's package into a box and exports it |
| `kdos-fetch-static` | `/usr/local/bin` | Installs one upstream binary in `/usr/local/bin`, checked against the SHA-256 you give |

### `kpkg` — 5 names

All are in `/usr/bin`. `kpkg` is the front end. `kpkgbuild` builds a port without installing it,
`kpkgadd` installs a package file, `kpkgdel` removes a package, and `kpkgdepends` prints a port's
install order.

### `kdos-appbox` — 3 names, plus a shim per application

The three are `kdos-appbox`, `kdos-box` and `xdg-open`, in `/usr/local/bin`. That directory comes
before `/usr/bin` on `PATH`, so this `xdg-open` runs instead of xdg-utils' script, which it falls
back to.

Under any other name the binary starts the boxed application of that name: a
[shim](../06-reference/glossary.md#shim). Installing `app.scribus` puts a `scribus` shim in
`~/.local/bin`, and `kdos-box export` puts an `<app>@<box>` one there. See
[kdos-appbox](kdos-appbox.md#launcher-generation).

## See also

- [Command index](../06-reference/command-index.md): every command, alphabetically
- [Architecture overview](../03-architecture/overview.md): how these programs fit together
- [Writing desktop software](../05-developer/writing-desktop-software.md): adding your own

<!-- book-nav -->
---

*Part IV — Programs, chapter 20.* Previous: [19. The window model](../03-architecture/window-model.md) · [Contents](../README.md) · Next: [21. KWin](kwin.md)
