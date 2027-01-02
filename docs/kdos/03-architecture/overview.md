# Architecture overview

This chapter is a map of a running KDOS machine: what the software is, what starts what, and where
things are kept. The rest of Part III covers each region in detail.
[How KDOS is built](../05-developer/how-kdos-is-built.md) covers the build.

## The three rings

Every piece of software belongs to one of three [rings](../06-reference/glossary.md#ring). The ring
tells you where its source comes from and who maintains it.

| Ring | Lives in | Holds | Built by |
|---|---|---|---|
| Core | `ports/core/` | musl, the GNU tools, sysvinit, elogind, the kernel, Limine, podman, the toolkits, Plasma, KDE Gear and the other native applications | The release build, from upstream source |
| Desktop | `src/` | KDOS's own code: the package manager, the `kdos` command, the root daemons, the installer, and what it adds to Plasma | The release build, from this repository |
| Outer | `src/system/kdos-appbox/catalogue` | Applications KDOS does not port | podman, on the machine that asks, from Debian packages |

The first two rings are made of [ports](../06-reference/glossary.md#port), which `kpkg` builds and
installs. [The ports catalogue](../06-reference/ports-catalogue.md) lists every one.

KDE's programs are in the core ring, built as upstream releases them with a few patches. What makes
them a KDOS desktop is in the desktop ring: colour schemes and themes, settings pages, widgets, KWin
effects, and a Discover backend.

### Where kpkg looks for recipes

`kpkg` searches the directories in `PORT_REPO`, an environment variable that overrides the key of
that name in `/etc/kpkg.conf`. On an installed machine these are `/ports/core` and the four areas
under `/ports/src`.

During a build, each phase sets its own:

| Phases | `PORT_REPO` |
|---|---|
| `20_selfhost`, `30_foundation`, `31_compilers` | Not set; only `/ports/core` exists |
| `40_lang` to `44_apps`, `60_kernel` | `/ports/core /kdos/src/system /kdos/src/art` |
| `50_desktop` | The same, with `/kdos/src/desktop /kdos/src/daemons` |

`src/libs/` and `src/devtools/` hold no recipes.
[Repositories and shelves](packaging.md#repositories-and-shelves) has the details.

## From power-on to a drawn window

Each program starts the next. When a machine stops on the way, this chart tells you which one was in
charge.

```
firmware
   │  loads Limine from the ESP (UEFI) or the boot sector (BIOS)
   ▼
Limine ─────────── one configuration and one menu for both firmwares
   │  loads the kernel and the initramfs
   ▼
kernel ─────────── applies CPU microcode, then runs the initramfs' init
   │
   ▼
initramfs init ─── splash, A/B slot selection, LUKS unlock, LVM, find and check the root
   │  switch_root
   ▼
init (sysvinit, PID 1), reading /etc/inittab
   ├─ /etc/init.d/rcS ── fsck and mount, then the numbered service scripts
   ├─ kdos-dm tty1 → sddm ─────────────── the login screen
   │     └─ after a login, through PAM (elogind, turnstile, the wallet):
   │        kdos-session-wrapper → startplasma-wayland
   │           ├─ kwin_wayland_wrapper → kwin_wayland ── the compositor
   │           └─ plasma_session → ksmserver, kded6, plasmashell, …
   ├─ kdos-getty tty2 → agetty ── the recovery console
   └─ serial-getty ttyS0 ──────── the serial line
```

- **The splash** stops drawing before `rcS` returns, and its last frame stays until the login
  screen's first. It never competes with the login screen for the display.
- **An A/B slot** on trial is kept only when `rcS` has finished and the desktop, or the login
  screen, has then run for a minute. See [Counting and confirming](boot-and-init.md#counting-and-confirming).

[Boot and init](boot-and-init.md) explains every step, and
[When a boot stops](boot-and-init.md#when-a-boot-stops) says what to do at each.

### The login

SDDM shows the login screen on a KWin of its own, with no X server. The password is checked through
PAM. There, elogind records the session, turnstile starts your services, and the wallet takes the
password that unlocks it.

- The live medium logs the `kdos` account in with no password.
- An installed machine shows the login screen. Automatic login is offered only on a machine with one
  account and an encrypted root, and the session then starts behind the lock screen.

Two ways in remain when the graphical login fails:

- `tty1` shows a password prompt when SDDM cannot start, or exits three times within a minute.
- `tty2` always has a text login. Use it when the login screen keeps restarting.

The serial port `ttyS0` asks for a login on an installed system. On the live medium it gives root a
shell with no password.

### The session

`kdos-session-wrapper` reads your login profile, checks that your session bus answers, and runs
`startplasma-wayland`. If the bus does not answer, the session does not start.

Plasma starts without systemd. KWin runs under a wrapper that restarts it after a crash, and
applications that support it reconnect.

Your own services are started by turnstile, before the session: the session bus, `ssh-agent`,
PipeWire, WirePlumber, `pipewire-pulse`, `mpd` if you configured it, and your timers. They stop at
your last logout, unless you have turned lingering on. See [The session](session.md).

## The host and a box

An application from the outer ring runs in a [box](../06-reference/glossary.md#box), a container
that runs as you, without root. Its root filesystem is either an image podman built from the
catalogue or a stack of mounted [packs](../06-reference/glossary.md#pack). The ISO carries no boxed
applications.

Installing one writes a menu entry, a command in `~/.local/bin` and a row in your `alien-apps`
table. The command is a link to `kdos-appbox`, which looks up its own name in the table and starts
the application in the right box.

### What a box shares with the host

A box shares much of your machine. A profile, `~/.config/kdos/boxes/<box>.conf`, can take parts
away:

| Shared by default | Profile key that takes it away |
|---|---|
| Your home directory, at the same path | `home = private` |
| The Wayland and audio sockets, and a filtered session bus | `wayland`, `audio`, `x11` |
| `/tmp` | None |
| `/dev/shm` | `ipc = private` |
| `/dev` and `/sys` | `devices = private`; `gpu = yes` then gives back `/dev/dri` |
| The network | `network = private` or `none` |
| The host's process list, in a development box only | `processes = private` |
| The print service's socket | None |
| Removable media under `/run/media` | `home = private` |

Most of these take effect when the box is created, so changing one means creating it again. A
development box, made with `kdos-box create` from another image, shares more.
[kdos-appbox](../04-programs/kdos-appbox.md#box-profiles) lists every key.

The host's root filesystem is not shared. The box's `/usr` is Debian's.

Three things stand between a box and your desktop:

- **The session bus** is filtered. A box reaches the portals, notifications and its own names, and
  nothing else of the desktop.
- **Portals** open files and links and capture the screen for it, and Plasma asks you in its own
  dialogs.
- **KWin knows which box a window is from.** `kdos-boxsock` gives each box its own Wayland socket.
  KWin refuses a boxed application the window list, fake input, screen capture, clipboard managers
  and other privileged parts, unless the profile's `grant` key names them. The title bar shows a
  glyph in the box's colour.

See [Sandboxed clients](security-model.md#sandboxed-clients).

## A running system

This is the process tree of a working desktop. Use it to find what started a process.

```
init (PID 1, sysvinit)
 │
 ├─ /etc/init.d/rcS ──────────── the numbered service scripts, in order; among them
 │   ├─ 01 udev   25 nftables   35 chrony   40 dbus   40 elogind   41 polkitd
 │   ├─ 42 networkmanager   45 avahi   60 bluetooth   65 turnstiled   80 cups   85 crond
 │   └─ the KDOS daemons, all root but kdos-mdnsd:
 │        43 kdos-settingsd    hostname1, timedate1, locale1 on the system bus
 │        45 kdos-mdnsd        .local names, as nobody
 │        46 kdos-sysupdated   sysupdate1 and io.kdos.Slots1
 │        55 kdos-powerd       /run/kdos-powerd.sock and io.kdos.Power1
 │        56 kdos-energyd      /run/kdos-energyd.sock
 │        57 kdos-oomd         /run/kdos-oomd.sock
 │        59 kdos-packd        /run/kdos-packd.sock
 │
 ├─ turnstiled ─── per user, from the first login to the last logout:
 │   └─ dbus-daemon --session, ssh-agent, pipewire, wireplumber, pipewire-pulse, timers
 │
 ├─ kdos-boxsock <box>        one per box launcher used this session
 │
 ├─ kdos-dm → sddm             on tty1
 │   └─ sddm-helper → kdos-session-wrapper → startplasma-wayland     ← the session
 │       ├─ kwin_wayland_wrapper → kwin_wayland
 │       │   ├─ Xwayland          started when the first X11 client connects
 │       │   └─ fcitx5            the input method, when one is installed
 │       └─ plasma_session
 │           ├─ ksmserver, kded6, kaccess
 │           ├─ plasmashell       the panels, the desktop, notifications
 │           ├─ polkit-kde-authentication-agent-1, org_kde_powerdevil, …
 │           └─ your applications, host and boxed
 │
 ├─ kdos-getty tty2 → agetty
 └─ serial-getty ttyS0
```

`rcS` runs the scripts in `/etc/init.d/` in the order of their numbers. A script that runs a daemon
starts it under `ksvc`, which restarts it when it exits. At shutdown `rcK` stops them in reverse.

To turn a service off, create a file with its name in `/etc/service.disabled/`. `sshd` ships turned
off. Servers such as `samba` and `postgresql` skip themselves until you configure them, and some
scripts skip themselves when the hardware is missing. See [The service scripts](boot-and-init.md#the-service-scripts).

### How the screen is drawn

KWin draws every window onto the screen with OpenGL. With no graphics card it uses Mesa's software
renderer and turns off the costly effects. `plasmashell` draws the panels and the desktop.

[Phosphor mode](design-language.md#phosphor-mode), off by default, puts a CRT effect over the whole
screen and needs a graphics card. [The design language](design-language.md) covers the look, and
[The window model](window-model.md) where windows go.

## The root daemons

Six KDOS daemons run as root. `wheel` is the administrators' group.

| Daemon | Does | Who may ask |
|---|---|---|
| `kdos-powerd` | Opens firewall services; sets the accent of the boot menu, the consoles and the login screen | Root and `wheel`; anyone else as polkit decides |
| `kdos-settingsd` | Name, clock, time zone, language, keyboards | As polkit decides |
| `kdos-sysupdated` | System updates and the A/B slots | As polkit decides |
| `kdos-energyd` | Energy use per application | Root and `wheel` |
| `kdos-oomd` | Kills the largest process outside the desktop when memory runs out and the machine stalls | Root, `wheel` and the person at the machine |
| `kdos-packd` | Installs, verifies and mounts packs | Root and `wheel` |

The kernel or the bus tells a daemon who is asking. No request names a path, so a program that
reaches a daemon cannot aim it at a file of its choice. See [The daemons](../04-programs/daemons.md)
and [Root daemons](security-model.md#root-daemons).

Suspend, power-off and the lid belong to elogind.

Most administration goes through the [`kdos` command](../04-programs/kdos-command.md), or through
its pages in [System Settings](../04-programs/kdos-settings.md) and
[Discover](../04-programs/discover.md).

## The two packaging systems

Host packages are what the system is made of. Applications in boxes sit beside it and change nothing
in it.

| | Host packages | Boxed applications |
|---|---|---|
| Unit | A port | A container image, or a pack |
| Built by | `kpkg` | podman, on this machine |
| Installed by | `kpkg`, as root | `kdos-appbox`, as you; `kdos-packd` for an imported pack |
| Verified by | The release key's signature | Nothing of KDOS's when built here. An imported pack's hash always, and its signature when it has one |
| Updated with | `kdos update` or Discover, into the other root slot | A rebuild from the catalogue |

[Flatpak](../02-user-guide/applications.md) is a third, outside both. KDOS configures no source for
it. What you install is in `~/.local/share/flatpak`, and is verified by the source you added.

### The three keyrings

A keyring is a directory of public keys the machine trusts. They are separate, so a key in one does
not count in another:

| Directory | Vouches for |
|---|---|
| `/etc/kdos/keys` | The release index, the binhost's packages and slot images |
| `/etc/kdos/keys/tree` | The recipe tree that `kdos update` fetches |
| `/etc/kdos/keys/packs` | Imported packs |

A key for packs says who exported a set of applications. In `/etc/kdos/keys` the same key would be
trusted to replace the whole system.

See [Signing and trust](security-model.md#signing-and-trust).

## Where state lives

| Path | Holds | Written by |
|---|---|---|
| `/etc/kdos/` | The machine's configuration and its trusted keys | You, the installer and the daemons |
| `/etc/xdg/` | KDE settings for every account | You and the installer |
| `/usr/share/kdos/xdg/` | KDOS's defaults for KDE settings, read after `/etc/xdg` | The build |
| `/etc/sddm.conf.d/` | The login screen and automatic login | The installer and System Settings |
| `/var/lib/kpkg/db` | What is installed | `kpkg` |
| `/ports` | The recipes the system was built from | The build; replaced by `kdos update fetch` |
| `/var/lib/kdos/update.json`, `update.state` | What an update offers, and how the last one went | `kdos update` |
| `/var/lib/kdos/binhost`, `/var/lib/kdos/image` | What an update has downloaded | `kdos update` |
| `/var/lib/kdos/packs` | Imported packs. On an A/B machine it is `/home/.kdos/packs`, used by both slots | `kdos-packd` |
| `/home/.kdos/data` | `/opt`, `/srv` and the servers' data, [used by both slots](boot-and-init.md#data-both-slots-share) | The services |
| `/var/lib/kdos/apps-pending` | Applications chosen at install time and not yet built | `kinstall` |
| `/var/lib/kdos/march.ledger` | What `kdos march` measured | `kdos march` |
| `~/.config/` | Your KDE settings | Plasma |
| `~/.config/kdos/` | Your accent, box profiles (`boxes/`), pre-started boxes (`favorites`) and timers | You and `kdos` |
| `~/.local/share/kdos/` | Your `alien-apps` table, and the boxes' private homes | `kdos-appbox` |
| `$XDG_RUNTIME_DIR/` | The session bus, the Wayland socket, the state of your services | Each login |

`~/.config/kdos/accent` holds one word, the name of the accent. With no such file, the colour scheme
in use decides.

[Filesystem and IPC](../06-reference/filesystem-and-ipc.md) lists every path and socket.

## See also

- [Boot and init](boot-and-init.md): how the machine gets to the login screen
- [The session](session.md): from the login to the logout
- [Packaging](packaging.md): how the system is built, installed and updated
- [Packs and boxes](packs-and-boxes.md): how applications are packaged and run
- [The security model](security-model.md): who may do what

<!-- book-nav -->
---

*Part III — Architecture, chapter 12.* Previous: [11. Accessibility](../02-user-guide/accessibility.md) · [Contents](../README.md) · Next: [13. Boot and init](boot-and-init.md)
