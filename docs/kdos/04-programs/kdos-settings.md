# KDOS settings pages

System Settings is where you configure a KDOS machine, and almost every page in it is KDE's own. KDOS adds six
pages for things only KDOS has, and gives KDE's Backups page a backend of its own. It also adds two windows,
[Boxes](#the-boxes-application) and [About KDOS](#about-kdos). This chapter says what each of them shows, what
it changes and what it refuses. Everyday administration is in
[Administration](../02-user-guide/administration.md).

| Page | Where in System Settings | Changes things through |
|---|---|---|
| [Boxes](#boxes) | Security & Privacy → Application Permissions | `kdos-box` and `kdos-appbox`, as you |
| [Firewall](#firewall) | Networking | `kdos-powerd` (`io.kdos.Power1`) |
| [Encrypted DNS](#encrypted-dns) | Networking | `kdos-settingsd` (`io.kdos.Dns1`) |
| [Health](#health) | System, and Info Center | Nothing |
| [KDOS Look](#kdos-look) | Appearance & Style → Colors & Themes | `kdos theme` and `kdos phosphor`, as you |
| [System Versions](#system-versions) | System | `kdos-sysupdated` (`io.kdos.Slots1`) |
| [Backups](#backups) | System | Kup's daemon, as you |

A KDOS page never writes the setting it shows. It asks the program that owns the setting, so the
page and the command line agree. A page runs with your rights. To change a system-wide setting it
asks a root daemon, the daemon asks polkit, and Plasma shows the password prompt.

## Boxes

The Boxes page lists every [box](../06-reference/glossary.md#box) you have and lets you decide what each may
reach. To make one, or to look after what is in it, use [the Boxes application](#the-boxes-application), which
**New Box…** opens. A box is listed under the shown name you gave it, or else under its application's name or
its own. The line below names the programs it put in the menu.

To open the page on one box:

```sh
systemsettings kcm_kdos_boxes --args <box>
```

| Group | What it holds |
|---|---|
| Lifecycle | The state and the disk space used; Start, Stop, Restart, Open Terminal, Recreate, Remove, and Export as Archive (a `.ktar` set) |
| Colour | The title-bar colour of the box's windows: one of the KDOS colour schemes, or Neutral, the default |
| Network | Shared with this computer, its own network with internet access, or no network |
| Files | The home folder, and what the box writes |
| Devices and Graphics | This computer's devices, the graphics card and sound, and whether the box draws on the graphics card or the processor |
| Resources | Memory, processor and process limits, and how long the box may sit idle before it stops |
| Display and Desktop | Whether its windows show, when it may use X11, and which desktop-wide Wayland and bus [grants](kwin.md#what-a-box-may-bind) it holds |
| Isolation | Its own shared memory and message queues, its own process list, an init process |

Type a limit with its unit: `512m`, `1.5g`, `2 cores`, `90m`. The page takes it when you press
Return or leave the field. A memory limit under 6 MiB is raised to 6 MiB, podman's own minimum.

**Apply** saves your changes with `kdos-box profile <box> key=value`, into
`~/.config/kdos/boxes/<box>.conf`. Beside each control the page shows what enforces that setting,
and a warning where the box cannot be given the value. **Defaults** puts back `kdos-box`'s defaults
for that kind of box. Every key is in [kdos-appbox](kdos-appbox.md).

### What takes effect when

The colour applies at once. Sound, windows, X11, drawing and the grants apply to the next program you start
in the box. The other settings, except the idle time, are fixed when the container is made. After you apply
such a change, a banner lists the settings that wait. Press **Recreate** to put them in force.

Recreate and Remove ask first and say what goes and what stays:

- **Goes:** the container, every package installed in it (except in a pack box), and the launchers
  exported from it.
- **Stays:** the files in your home folder, the settings, and a pack box's writable layer, snapshots
  and home.

Only a pack box keeps its writes outside its container. Any other box loses what it wrote inside
itself.

### Lifecycle and the states of a box with no container

A box can have settings and no container. Its state is then **Removed — settings kept**, after
`kdos-box remove`, or **Not created**. **Create** makes it with the saved settings, and **Delete Settings**
removes them for good. While its application is installed from the catalogue, from Debian or from an AppImage,
there is no Delete Settings, because the application needs them. Uninstall the application instead.

A box whose application is uninstalled offers only Delete Settings. Its image comes with the
application, so install the application again from Discover, or open its
[AppImage](kdos-appbox.md#appimages) file again, and the box is made with the kept settings. Settings
are kept only if the box had a container when the application was removed.

Delete Settings leaves snapshots and a home folder of the box's own on the disk. To delete
those too, use **Delete** in [the Boxes application](#the-boxes-application) instead.

An application's box that you remove is made again the next time the application starts.

### Confinement

While a box runs, a banner says how firmly its windows are held apart from your session. The verdict
is the one `kdos-appbox` recorded at the box's last launch, in
`$XDG_RUNTIME_DIR/kdos/boxes/<box>.state`:

| State | Means |
|---|---|
| Confined | KWin's restrictions apply to its Wayland socket, its session bus is filtered, and no X11 display, session socket or unfiltered bus is within its reach |
| Tagged | KWin's restrictions apply, but the box can reach past them, through a shared runtime folder, an unfiltered bus or an X11 display. The banner says which |
| Not confined | Nothing marks its windows as a box's |
| Not confined, a distrobox | A distrobox with no KDOS profile, such as one you made with `distrobox create`. It shares your home and the session's runtime directory, display and bus |

A running box with no record reads as unknown, never as confined. Starting a program from the menu, by its
command or with `kdos-box run` writes the record; `kdos-box start` and `kdos-box enter` do not. The same state draws
the [sandbox badge](kwin.md#the-sandbox-badge) in the title bars.

KDE's **Application Permissions** page sits beside Boxes. It changes the sandbox of a Flatpak, from its next
start, and the answers you gave an application about screenshots, the camera or remote control.

## The Boxes application

Boxes makes [boxes](../06-reference/glossary.md#box) and looks after them. Open it from the menu, or:

```sh
kdos-boxes                 # every box
kdos-boxes --new           # make one
kdos-boxes <box>           # open one
```

A word that cannot be a box's name prints one line and exits 2. There is one window, and a second start
shows it.

The application does the work of [`kdos-box`](kdos-appbox.md#kdos-box), as you. What a box may reach is
changed on the settings page alone, which **Permissions…** opens.

### New Box

**New Box…** has four steps:

1. **What it starts from**: a distribution, another box's software, a full copy of a pack box, a `.kpack`
   file, or any image by its full reference.
2. **Name and colour.** The name cannot be changed later. The shown name can.
3. **What it may reach**: your home folder or one of its own, the network, devices, the graphics card,
   sound, and limits.
4. **Summary**, with the size of the download and the free space. It says when KDOS has not signed the
   software.

**Create** waits while the computer is offline and something has to be downloaded. The window shows the stage
and
[no percentage](../06-reference/known-gaps.md#creating-a-box-shows-no-percentage-and-a-cancelled-one-keeps-its-download).
**Cancel** takes away what was made. If you close the window, you can let it go on, and a notification says
how it ended.

If a removed box left settings under the name, **Make That Box Again** uses them. For a different box, choose
another name.

### Looking after a box

Your own boxes and those of applications are listed apart. Each has four pages:

| Page | What you do there |
|---|---|
| Overview | Start, stop, open a terminal, change the shown name, delete |
| Applications | Put a program of the box in the menu, or take it out. A stopped box has to start first |
| Packages | Install by name with the box's own package manager |
| Snapshots | Take one, go back to one, delete one. Only a box made from a pack has them |

**Delete** removes a box of your own with its settings. A tick also deletes its snapshots and its own home
folder; without it, a new box of the same name takes them over. An installed application's box keeps its
settings and is made again at the next start. To uninstall the application, use Discover. For one
already uninstalled, **Delete** removes the settings that were left, and the tick its home folder.

Packages you install in an application's box are lost when the application is updated.

A box made outside KDOS, with `distrobox create`, is "Not managed by KDOS" and has no permissions to change.

## Firewall

The Firewall page decides which of this computer's services can be reached from the network. Each
named service (`ssh`, `http`, `smb`, `kiwix` and so on) has a switch, and a closed one shows how many
connection attempts were turned away. You cannot open a port by number here.

**Apply** sends the changes one at a time and stops at the first refusal. `kdos-powerd` then rewrites
`/etc/nftables.d/50-kdos-services.nft` whole. Put rules of your own in another file in that folder;
it never reads or changes those. If your account may not change the firewall, the page is read-only.

Above the list the page states the policy:

> Nothing arriving from the network gets in unless its service is open below. Always let in:
> replies to connections this computer made, ping and the error messages networking depends on,
> discovery on the local network (mDNS, and NetBIOS and WS-Discovery replies), file transfers sent
> with kdos share from the local network (UDP 9999 and TCP 9009 to 9013), DHCPv6 replies,
> addresses and name lookups for devices joined to this computer's Wi-Fi hotspot, and name lookups
> from containers run as root.

The rules behind it are in [The security model](../03-architecture/security-model.md#the-firewall),
and the commands in [The daemons](daemons.md#firewall).

### Allow on this network?

When the firewall turns away another machine that is trying to reach KDE Connect, krdp, krfb or
kiwix-serve, and you are running that program, a notification offers **Allow** and **Not on This
Network**. It asks about no other service, because a knock on a service nothing serves is a scan.

Allow opens the service on **every** network: there is one firewall for the whole machine. Only the
question is remembered per network, in `$XDG_STATE_HOME/kdos/fwask`, so a refusal at a café does not
stop it asking at home.

To turn the notification off for everyone, put a `kdos-fwask.desktop` holding `Hidden=true` in
`/etc/xdg/autostart`.

## Encrypted DNS

This page decides who answers the computer's name lookups: the network you are on, or a service asked
over an encrypted connection. Pick Off, Automatic or one service, and press Apply. What each choice
means, and what to do on a network with a sign-in page, is in
[Administration](../02-user-guide/administration.md#encrypted-dns).

After Apply the page shows the state the daemon reports, so a service that did not start is not
shown as chosen. Where `dnscrypt-proxy` is not installed or NetworkManager is off, the page says so
and offers no choice, unless encrypted DNS is already on. The daemon's half is in
[The daemons](daemons.md#encrypted-dns).

## Health

The Health page shows whether anything on this machine needs attention. It runs
[`kdos doctor`](kdos-command.md#kdos-doctor) and [`kdos hardware`](kdos-command.md#kdos-hardware) and
gives each check and each device a row: passed, not checked on this machine, a note, or needs
attention. A note is for a device that works in part or is switched off. It is not a fault.

- **Check Again** (F5) runs both again.
- **Copy to Clipboard** copies the results as text.
- **Save Bug Report** runs [`kdos report`](kdos-command.md#kdos-report), which writes one redacted
  file into your home to attach to an issue.

The page runs as you, and you cannot read the kernel log. `sudo kdos hardware` reads it too.

### About this System

KDE's About this System page gains six KDOS rows:

| Row | Shows |
|---|---|
| System slot | The running slot with its version and state, and the previous slot; `One root` on a one-slot install; `Live medium` on the live system |
| Update key | The key that verified the last update offered, and when |
| Ports tree | The commit and date of the recipe tree |
| Accent | Your accent, and the login screen's when it differs |
| C library | musl's version |
| Boxes | How many box profiles you have |

The rows are named in `/usr/share/kdos/xdg/kcm-about-distrorc` and are the scripts
`/usr/libexec/kdos/about-*`. If you change one, it must always print two lines, a label and a value:
System Settings ends when a script prints fewer.

## About KDOS

About KDOS is about the release, where About this System is about the machine. Open it from the
application menu, from *Licences and Credits* in System Settings or Info Center, or from a terminal:

```sh
kdos-about [--page overview|licences|credits]
```

- **Overview** shows the release, its build, the system slots, the kernel, musl, Plasma, the processor
  and the memory. **Copy Details** puts the same facts on the clipboard, in English, for a bug report.
- **Licences** lists every installed package with its licence and the licence's text. Search it by
  name or by licence. The texts are the files under `/usr/share/licenses/<package>`.
- **Credits** names the projects KDOS is made from, out of `/usr/share/kdos/credits.tsv`.

An unknown page name prints one line and exits 2.

## KDOS Look

This page does two things KDE's appearance pages cannot: it carries an
[accent](../06-reference/glossary.md#accent) past Plasma to the rest of the machine, and it switches
[Phosphor mode](../06-reference/glossary.md#phosphor-mode).

**The accent.** Click a swatch to run [`kdos theme <accent>`](kdos-command.md#kdos-theme). There is no
Apply button, and a second click while one runs is refused. From the keyboard, the arrow keys move
between swatches and Space or Enter applies one.

| What | Changes |
|---|---|
| Plasma, open terminals, the lock screen | At once |
| The login screen | The next time it is shown |
| The text console | At that console's next login prompt |
| The splash, and the boot menu where `/boot/efi` exists | At the next boot |

A line under the swatches names the accent each part wears. Under the light accent `paper`, the login
screen wears the dark `bone`. If you choose a colour scheme on one of KDE's pages and the rest of the
machine does not follow, press **Repaint Everything**.

**Phosphor mode.** Each control runs a `kdos phosphor` command:

| Control | Runs |
|---|---|
| Phosphor mode | `kdos phosphor on` or `off` |
| Preset: Subtle (a soft glow and vignette) or Retro (scanlines and a curved screen, which lowers contrast) | `kdos phosphor preset subtle` or `retro` |
| Draw over fullscreen windows | `kdos phosphor fullscreen on` or `off` |
| Terminus in Konsole and for fixed-width text | `kdos phosphor terminus on` or `off` |

**Fine-tune…** opens the effect's own settings, and the page then shows the preset as Custom. Picking
a preset replaces your tuning. Turning the mode on under the Bone or Paper accent switches to the
Phosphor accent, and turning it off puts yours back. Without a graphics card that KWin can draw with,
the mode cannot be turned on, and the page says so. See [KWin](kwin.md#phosphor-mode).

## System Versions

A computer installed with two [slots](../06-reference/glossary.md#root-slot), A and B, keeps two
whole systems. An update goes into the one not in use, and you can go back to the other. This page
shows both:

| The page says | What it means |
|---|---|
| Running now · Confirmed: the version this computer starts | The version in use, and the one every restart starts |
| On trial: kept once this session is confirmed | A new version on its first start. It is kept once a session has run for a minute, or the login screen has, on a computer that logs nobody in automatically |
| Starts once at the next restart | The next restart tries it once |
| Running for this boot only: the computer starts slot A next time | You picked this version at the boot menu |
| Set aside: you started the other version from the boot menu | A version waiting to be tried was skipped. Nothing went wrong with it |
| Did not start: the computer went back to the other version | A version on trial did not start properly |
| Incomplete | An update stopped while writing this slot. The next update writes it again; `kdos update apply --mount` as root writes it at once |
| Installed, not in use / Empty | A version nobody is running, or nothing |

**Going back.** Press **Start This Version Next Time** on the other version. It is started once, at the
next restart, and kept if it starts properly; if it does not, the computer goes back by itself.
Programs installed and settings changed in one version are not in the other. Everything under `/home`
is the same in both. A banner then offers **Restart Now**, or **Keep** to call it off.

**Updates.** The page says where updates come from, whether one is ready, and why the last one
stopped. Discover installs them. A source is the KDOS releases, a folder or removable medium, or
another address, which must start with `https://` or `file://` and hold no space. It is the `tree =`
line of `/etc/kdos/update.conf`; packages and system images keep their own `binhost =` and `image =`
lines there.

**Installing software.** Two choices decide how a program arrives:

| Choice | Options | Line in `/etc/kdos/update.conf` |
|---|---|---|
| Install programs: | Download them prebuilt (the default); Build them on this computer | `install = prebuilt\|source` |
| When building, what a program needs: | Download it prebuilt (the default); Build it too | `build-deps = prebuilt\|source` |

They are the defaults of Discover and of
[`kdos update install`](kdos-command.md#install-routes-and-groups). A program already installed keeps
the route it came by at every update.

Every change on this page asks for an administrator's password, which is kept for a while. polkit's
actions are `io.kdos.slots.try`, `io.kdos.slots.channel` and `io.kdos.slots.install-route`.

**On a computer with one version**, the page says there is no previous version to go back to, and
Discover installs no system update. Update from a terminal. This writes over the running system, and
takes effect after a restart:

```sh
sudo kdos update fetch     # first: apply alone installs nothing newer than /ports
sudo kdos update apply
```

**On the live medium** the page offers only **Install KDOS**. A live session keeps no versions and is
not updated.

How a slot is chosen at boot is in
[Boot and init](../03-architecture/boot-and-init.md#ab-slot-selection), and how an update fills one in
[Discover](discover.md#system-updates).

## Backups

The Backups page is Kup's, from Plasma. KDOS adds a type of plan beside Kup's rsync and bup:
**Encrypted Versioned Backup**, made with restic. For such a plan:

- **The password** is kept in the session's wallet. A plan can name a password file instead, which
  only its owner may be able to read. restic is never given the password as an argument or in its
  environment.
- **The destination** of a new plan is `~/.restic` until you choose another. An empty destination is
  initialised for you.
- **Remove Old Backups Automatically** keeps every snapshot of the last two days, then one a day for a
  month, one a week for six months, one a month for two years and one a year after that. It removes
  only the snapshots Kup made, so those of `kdos backup` in the same repository stay.
- **Verify integrity of backups** checks the repository before each backup, and offers Repair when
  the check fails. It does not read the stored data, so it can miss damage inside a file. Run
  `restic check --read-data` on the repository to read every byte.

Save, prune and look through backups from the Backup Status applet in the system tray. Dolphin opens
a restic repository too, one folder per snapshot, even on a read-only disk or while a backup runs.
[`kdos backup`](kdos-command.md#kdos-backup) is the same engine from the command line.

## kdos-settingsd

KDE's pages for the clock, time zone, language and keyboard save through D-Bus interfaces that
systemd defined. KDOS has no systemd, so its root daemon `kdos-settingsd` serves
`org.freedesktop.hostname1`, `org.freedesktop.timedate1` and `org.freedesktop.locale1`. It writes each
setting to the file the rest of the machine reads:

| Setting | File |
|---|---|
| Hostname | `/etc/hostname` and `/etc/hosts` |
| Time zone | `/etc/localtime` and `/etc/profile.d/20-timezone.sh`, and the Wi-Fi country in `/etc/modprobe.d/kdos-regdom.conf` |
| Network time | the `/etc/service.disabled/chrony` marker |
| Locale | `/etc/locale.conf` |
| Console keymap | `/etc/keymap` |
| Graphical keyboard layout | `/etc/kdos/xkb.conf` and `/etc/xdg/kxkbrc` |

A session takes the system's keyboard layout when the account's own `~/.config/kxkbrc` names none.
Input methods have their own rule; see
[Input methods](../03-architecture/session.md#input-methods).

The person at the machine may change the time zone and network time without a password. The clock,
the hostname, the locale and the keyboard need an administrator's. KDE's Date & Time page asks for
that password at every Apply, even for the zone alone; `kdos timezone` changes the zone with none. A
bad value is refused before anyone is asked.

More is in [The daemons](daemons.md#kdos-settingsd).

## Help

Each KDOS page's Help button opens its section of this chapter, in the Help Center when it is
installed and otherwise in your web browser. The same pages open from a terminal:

```sh
kdos-doc 04-programs/kdos-settings
khelpcenter help:/kdos/04-programs/kdos-settings.html
```

The Help Center is not on the installation medium. `sudo kdos update install khelpcenter` adds it.
The book is at `/usr/share/doc/kdos`, and `/usr/share/doc/HTML/en/kdos` links to it. Help for KDE's own
pages opens docs.kde.org when the Help Center is not installed.

## See also

- [Administration](../02-user-guide/administration.md): users, networks, updates and backups, from
  the user's side
- [kdos-appbox](kdos-appbox.md): box profiles and every key in them
- [KWin](kwin.md): box grants, the box colour and Phosphor mode
- [Discover](discover.md): system updates
- [The daemons](daemons.md): `kdos-powerd`, `kdos-settingsd` and `kdos-sysupdated`
- [The security model](../03-architecture/security-model.md): polkit, the firewall and boxes

<!-- book-nav -->
---

*Part IV — Programs, chapter 23.* Previous: [22. The Plasma shell](plasma-shell.md) · [Contents](../README.md) · Next: [24. Discover](discover.md)
