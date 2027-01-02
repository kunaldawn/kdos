# Session and environment

A [session]{.idx} is your running desktop, from login to logout. This page shows where its settings come
from, how to set a variable for every program, how to restart one part of the desktop, and what to do
when a login drops you back at the login screen. Why each part starts when it does is in
[The session](../../kdos/03-architecture/session.md).

## Installation

Nothing has to be installed or enabled.

| Port | Part |
|:--|:--|
| [sddm](#port-sddm) | The login screen, which starts the session. `/usr/local/sbin/kdos-dm` starts it on `tty1` |
| [elogind](#port-elogind) | Records each login, and gives the screen and input devices to the active one |
| [turnstile](#port-turnstile) | Starts your own services at your first login, and stops them at the last logout |
| [kwin](#port-kwin), [plasma-workspace](#port-plasma-workspace) | The compositor and Plasma. [kde-plasma](#port-kde-plasma) names the whole set |

The files that are KDOS's own are `/usr/local/bin/kdos-session-wrapper`, `/etc/profile.d/10-wayland.sh`,
`/etc/kdos/user-services/` and `/usr/share/kdos/xdg/`.

## Configuration

### How SDDM starts the session

SDDM runs `kdos-session-wrapper`, as you, in place of Plasma. `/etc/sddm.conf.d/00-kdos.conf` says so.
The wrapper:

1. reads your login shell's files, `/etc/profile` and `~/.bash_profile` among them;
2. checks that the session bus answers, and goes back to the login screen when it does not;
3. sets `XDG_CURRENT_DESKTOP` and `XDG_CONFIG_DIRS`, and clears `QT_IM_MODULE`, `QT_IM_MODULES` and
   `GTK_IM_MODULE`, so that [input methods](input-methods.md) work;
4. starts the boxes named in
   [`~/.config/kdos/favorites`](panel-and-launcher.md#the-pinned-applications), in the background;
5. starts `startplasma-wayland`.

It writes each step to syslog under the name `kdos-session`.

### Where the KDOS defaults live

Every KDOS default for a KDE program is a file in
[`/usr/share/kdos/xdg/`]{.idx term="/usr/share/kdos/xdg"}. A KDE program reads each key from the first
of these directories that has it:

| Order | Directory | Whose |
|---|---|---|
| 1 | `~/.config` | Yours: everything System Settings saves |
| 2 | `~/.config/kdedefaults` | What the global theme last applied |
| 3 | `/usr/share/kdos/xdg-vm`, `/usr/share/kdos/xdg-live` | KDOS. In a virtual machine: no dimming, timed lock, or idle or lid suspend. On the live medium: no timed lock, file index, wallet or update notice |
| 4 | `/etc/xdg` | The machine's administrator |
| 5 | `/usr/share/kdos/xdg` | KDOS |

To change a setting for every user, put a file with that one key in `/etc/xdg`. An update replaces the
files in `/usr/share/kdos/xdg`, so do not edit them.

### The environment every program inherits

`/etc/profile.d/10-wayland.sh` runs for every login shell, and for the session. It chooses Wayland for
the toolkits:

<!-- kfs:include fs/etc/profile.d/10-wayland.sh lines=96-124 pin=8c3778ce8934 -->

Plasma then reads every `plasma-workspace/env/*.sh` in the directories of the table above, KDOS's
`kdos.sh` among them, and yours last.

`/etc/profile.d/flatpak.sh` puts the menu entries of your
[Flatpaks](../../kdos/02-user-guide/applications.md#flatpaks) in front of the system's.

### The per-user services

Your services start at your first login, on the desktop or on a console, and stop at your last logout.
An ssh login does not start them. They are the scripts in
[`/etc/kdos/user-services/`]{.idx term="/etc/kdos/user-services"}, in the order of their names:

| Script | Runs |
|:--|:--|
| `10_dbus.sh` | The session bus, at `$XDG_RUNTIME_DIR/bus` |
| `15_ssh-agent.sh` | `ssh-agent` |
| `20_pipewire.sh`, `21_wireplumber.sh`, `22_pipewire-pulse.sh` | [Sound](audio.md) |
| `25_mpd.sh` | The music player daemon |
| `30_timers.sh` | Your [timers](timers.md) |
| `40_boxes.sh` | Nothing at login; it stops your containers at the last logout |

Each one's log is `$XDG_RUNTIME_DIR/ksvc/kdos-svc.<name>.log`. Accounts from uid 1000 get them all.
System accounts get none, except `sddm`, which has the bus alone, and `plasma-setup`, which runs the
first-boot wizard.

### The keyboard layout

The machine's layout, in [`/etc/kdos/xkb.conf`]{.idx}, is the one the login screen and a new session
start with. [kdos-settingsd](#port-kdos-settingsd) keeps [`/etc/xdg/kxkbrc`]{.idx} the same. Your own
choice on the Keyboard page is in `~/.config/kxkbrc` and wins.

## Usage

### Starting and ending a session

Log in at the login screen. A second session can be started by hand from `tty2`:

```bash
startplasma-wayland
```

**Log Out**, **Restart** and **Shut Down** are in the Application Launcher and on `Ctrl+Alt+Del`. From a
terminal in the session:

```bash
qdbus6 org.kde.Shutdown /Shutdown logout
```

Plasma then runs the scripts in `plasma-workspace/shutdown/`, and opens your applications again at the
next login where they support it. System Settings → **Session** → **Desktop Session** changes that.

### Restarting part of a running session

```bash
kquitapp6 plasmashell; kstart plasmashell   # the panel and the desktop
kquitapp6 kded6; kstart kded6               # the background modules
qdbus6 org.kde.KWin /KWin replace           # the compositor; every window reconnects
service --user restart pipewire             # one of your own services
service --user list                         # all of your services
```

Use `kstart`, because a program started with `&` ends when its Konsole closes. A plasmashell or a KWin
that stops is also started again by itself. After more than ten crashes of KWin in a row, the session
ends.

### Setting a variable for every desktop program

1. Write a script whose name ends in `.sh`:

   ```bash
   mkdir -p ~/.config/plasma-workspace/env
   echo 'export EDITOR=micro' > ~/.config/plasma-workspace/env/editor.sh
   ```

2. Log out and in.

For consoles and ssh as well, put the line in `~/.bash_profile` instead.

### Reaching a running session from tty2 or SSH

Log in as the same user. A console login always reaches your session bus. An ssh login reaches it only
while you are also logged in some other way.

```bash
echo "$DBUS_SESSION_BUS_ADDRESS"     # unix:path=/run/user/<uid>/bus
loginctl list-sessions
WAYLAND_DISPLAY=wayland-1 kate       # open a program on the desktop
```

KWin's display is the first free `wayland-N`, counted from 1.

### Changing the keyboard layout for the session

Add a layout on System Settings → **Keyboard** → **Layouts** and turn on **Configure layouts**. It
applies at once, to you alone. For the machine's layout, see
[Locale and console](locale-and-console.md).

## Tips

- A command in `~/.bash_profile` that waits holds up the desktop too, behind the login screen.
- `kdos doctor` says whether the session bus, KWin, plasmashell and elogind answer.

## Troubleshooting

**The greeter comes back right after a login.** Log in on `tty2` (`Ctrl+Alt+F2`) and read why:

```bash
tail -30 ~/.local/share/sddm/wayland-session.log
service --user status dbus
sudo grep kdos-session /var/log/messages
```

A line from `kdos-session-wrapper` names what it refused. The login screen's own log is
`/var/log/sddm.log`, and `/var/log/sddm.log.old` for the last boot.

**The desktop has Breeze's colours and upstream's defaults.** `echo "$XDG_CONFIG_DIRS"` in Konsole must
contain `/usr/share/kdos/xdg`. A session started other than by SDDM or a login shell lacks it.

**Notifications or a box's portals do nothing.** The program is on another bus.
`echo "$DBUS_SESSION_BUS_ADDRESS"` must be `unix:path=/run/user/<uid>/bus`.

**A variable from `~/.config/plasma-workspace/env` is missing.** The script must end in `.sh` and use
`export`. It is read only at login, and an `unset` in it has no effect.

## Known gaps

- [A login that typed no password leaves the wallet locked](../../kdos/06-reference/known-gaps.md#a-login-that-typed-no-password-leaves-the-wallet-locked)
- [Session restore reopens applications, not their documents](../../kdos/06-reference/known-gaps.md#session-restore-reopens-applications-not-their-documents)

## See also

- [Shell environment](../../kdos/06-reference/configuration.md#shell-environment): every file in
  `/etc/profile.d`
- [Login and autologin](login-and-autologin.md), [Desktop troubleshooting](desktop-troubleshooting.md),
  [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 443.* Previous: [442. Virtual machines](virtual-machines.md) · [Contents](../README.md) · Next: [444. Shortcuts and window rules](shortcuts-and-window-rules.md)
