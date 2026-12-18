# Session and environment

A [session]{.idx} is your running desktop, from the moment you log in until you log out
([glossary](../../kdos/06-reference/glossary.md#session)). The desktop is KDE Plasma. Read this
page when you want to know what starts when you log in, to set a variable that every desktop
program sees, to restart one part of the desktop without logging out, or to find out why a login
drops you back at the login screen.

The page covers:

- how SDDM, the program that shows the login screen, starts a Plasma session through the KDOS
  session wrapper, a script that prepares the login before Plasma starts;
- the environment every desktop program inherits. The environment is the set of named values,
  called variables, that a program is handed when it starts;
- where the KDOS defaults for KDE programs live;
- how to add a variable of your own;
- the per-user services that outlive a session;
- how to end and restart a session;
- how to reach a running session from `tty2`, the second text console, or over [SSH]{.idx}, a
  login from another computer.

The login screen itself, and whether a machine logs in by itself, is on
[Login and autologin](login-and-autologin.md). What each part of the session does and why it is
started in that order is explained in [The session](../../kdos/03-architecture/session.md). This
page gives the procedures.

## Installation

There is nothing to install or switch on. The session is not a service and has no script in
`/etc/init.d`. SDDM starts it after a login, and everything in it runs as the logged-in user.

These are its pieces:

- [sddm](#port-sddm) is the display manager: the program that shows the login screen and starts
  your desktop. `/usr/local/sbin/kdos-dm` starts it on `tty1`, the first console, from
  `/etc/inittab` (see [Login and autologin](login-and-autologin.md)).
- [elogind](#port-elogind) registers each login as a session and tracks which one is active on
  the seat, meaning the screen, keyboard and mouse a person sits at. It hands the display and
  input devices to KWin, the compositor described below.
- [turnstile](#port-turnstile) looks after the things that belong to a user and not to one
  session. It plugs into PAM, the library that login programs use to check a password and open a
  login, as a module. At a user's first login that module makes the runtime directory
  `/run/user/<uid>`, where the user's programs keep their sockets while they run. It also starts
  that user's own services under `ksvc --user`: the session bus, PipeWire, WirePlumber,
  pipewire-pulse, the user's timers and the boxes' cleanup. (`ksvc` is the KDOS program that
  starts services and watches over them.) They stop at the user's last logout.
- [plasma-workspace](#port-plasma-workspace) installs `startplasma-wayland`, `plasma_session`,
  `ksmserver`, `plasmashell` and the session file `/usr/share/wayland-sessions/plasma.desktop`.
- [kwin](#port-kwin) is the compositor, the program that draws every window on the screen.
- The rest of the Plasma set is named by the [kde-plasma](#port-kde-plasma) meta port, a port
  that exists to depend on other ports.
- The base filesystem (`fs/` in the tree) supplies the KDOS files. No package owns them:
  - the session wrapper `/usr/local/bin/kdos-session-wrapper`;
  - the functions it shares, `/usr/local/lib/kdos/session-common.sh`;
  - the login profile `/etc/profile.d/10-wayland.sh`;
  - the user services in `/etc/kdos/user-services/`;
  - the KDOS defaults for KDE programs in `/usr/share/kdos/xdg/`.

The live medium and an installed system run the same session. On the live medium the home
directory is on the boot overlay, the writable layer the live system puts over its read-only
image. Everything a session writes there is gone at power-off unless the medium has a
persistence store; see [Live persistence](live-persistence.md).

## Configuration

### How SDDM starts the session

This section follows a login from the moment SDDM accepts your password to the moment Plasma
starts. You need it when a login fails, or when you want to know which file sets a value your
programs see.

SDDM reads `/etc/sddm.conf.d/00-kdos.conf`. Two terms first. The greeter is SDDM's login screen.
Wayland and X11 are the two display systems a Linux desktop can run on, and a KDOS session runs
on Wayland. The file's `[Wayland]` group names the greeter's compositor and the command a session
is started with. Its `[X11]` group offers no X session at all:

<!-- kfs:include fs/etc/sddm.conf.d/00-kdos.conf lines=57-75 pin=4e0a28063e89 -->

SDDM runs `kdos-session-wrapper` as the user, after PAM has opened the session. It passes the
wrapper one argument: the `Exec=` line of `plasma.desktop`, which is the command that starts
Plasma. The wrapper then does these things:

- It re-runs itself as a login shell that reads no startup file, then reads that shell's login
  files itself. This way `/etc/profile`, `/etc/profile.d` and `~/.bash_profile` reach Plasma, and
  a profile script that exits is logged with its status.
- It logs each stage of the login to syslog, the system log, under `kdos-session`.
- It waits out a previous logout's `ksvc stop` if one is still running.
- It checks that the session bus at `$XDG_RUNTIME_DIR/bus` answers and points
  `DBUS_SESSION_BUS_ADDRESS` at it. The session bus is the D-Bus message channel that one user's
  programs use to talk to each other. When the bus does not answer, the wrapper refuses to start
  the session, so the greeter comes back.
- It settles the environment before anything reads it: it sets `XDG_CURRENT_DESKTOP=KDE` and
  `XDG_CONFIG_DIRS`, and clears the variables listed after the excerpt below.
- It refuses an `Exec=` line whose first word names no program.

The end of the wrapper, from `fs/usr/local/bin/kdos-session-wrapper`:

<!-- kfs:include fs/usr/local/bin/kdos-session-wrapper lines=273-291 pin=2bcd5ab2b77c -->

What those lines do:

- `kdos_session_xdg_dirs` puts the KDOS defaults into `XDG_CONFIG_DIRS`. The next section explains
  that variable.
- `kdos_session_live_data` runs on the live medium alone. It puts `/usr/share/kdos/data-live` in
  front of `XDG_DATA_DIRS`. The Welcome Center entry in that directory starts the tour with
  `--live-environment`, so a tour reopened from the launcher keeps its live pages.
- `kdos_session_open` sets `BROWSER` to `xdg-open` when nothing has set it, so a program started
  over D-Bus has something to open a link with.
- The `QT_IM_MODULE` and `GTK_IM_MODULE` variables are cleared so Qt and GTK reach the input
  method through KWin. `QT_IM_MODULES` is cleared with them. An input method is the program that
  lets you type languages a keyboard has no keys for.
- `TERM`, `LINES` and `COLUMNS` are cleared because the session has no terminal.
- `kdos_session_fcitx5_profile` looks for `~/.config/fcitx5/profile`. A home with no such file is
  given one that names the system keyboard layout, before KWin starts fcitx5 (see
  [Input methods](input-methods.md#configfcitx5profile)).
- `kdos_session_boxes` starts, in the background, the boxes named in `~/.config/kdos/favorites`
  (see [The pinned applications](panel-and-launcher.md#the-pinned-applications)), so their first
  launch is not a cold start. A [box](../../kdos/06-reference/glossary.md#box) is a container
  that an application runs in.

Then `startplasma-wayland` runs. Plasma can bring a session up through a systemd user instance,
which is the systemd service manager run for one user. KDOS has no systemd user instance, so the
session is always Plasma's classic one. In the classic session `plasma_session` starts `kded6`,
`ksmserver`, `plasmashell` and the autostart entries itself. The KDOS default that says so, from
`fs/usr/share/kdos/xdg/startkderc`:

<!-- kfs:include fs/usr/share/kdos/xdg/startkderc lines=8-18 pin=df42059fddd3 -->

### Where the KDOS defaults live

Read this section when you want to change a KDE setting for every user of a machine, or to find
out where a setting you did not choose came from.

Every KDOS default for a KDE program is a file in [`/usr/share/kdos/xdg/`]{.idx term="/usr/share/kdos/xdg"}:
`kwinrc`, `kglobalshortcutsrc`, `kscreenlockerrc`, `powerdevilrc`, `plasmarc`, `breezerc`,
`startkderc` and the rest.

KDE programs look for their settings in a list of directories, which the variable
`XDG_CONFIG_DIRS` holds. `/usr/share/kdos/xdg/` is the last entry of `XDG_CONFIG_DIRS`, after
`/etc/xdg`. KDE's configuration cascade reads each key from the first directory in this order
that has it:

| Order | Directory | Whose |
|---|---|---|
| 1 | `~/.config` | The person's own: everything System Settings saves |
| 2 | `~/.config/kdedefaults` | What the global theme last applied |
| 3 | `/usr/share/kdos/xdg-vm`, `/usr/share/kdos/xdg-live` | Overlays, each only where it applies: in a virtual machine, no idle dimming, timed lock or idle and lid suspend; on the live medium, no file index, no timed lock, no wallet and no update notice |
| 4 | `/etc/xdg` | The machine's administrator |
| 5 | `/usr/share/kdos/xdg` | KDOS |

So a file the administrator puts in `/etc/xdg` overrides the KDOS default key by key, and a
person's own setting overrides both. `/etc/xdg/kdeglobals` carries one key, the global theme. The
installer writes it from the accent chosen at installation.

The order is set in two places, so that a session started by SDDM and a shell started any other
way agree:

- `kdos_session_xdg_dirs` in `/usr/local/lib/kdos/session-common.sh`, which also adds the two
  overlays, and takes out `~/.config/kdedefaults`, which `startplasma` then puts first;
- every login shell's profile, from `fs/etc/profile.d/10-wayland.sh`, which puts
  `~/.config/kdedefaults` first itself, so a console reads the colour scheme, icons and fonts the
  account's global theme applied, as the desktop does:

<!-- kfs:include fs/etc/profile.d/10-wayland.sh lines=64-81 pin=d13cc430b73d -->

### The environment every program inherits

Two scripts set the variables that desktop programs start with. One runs for every login shell,
the other is read by Plasma.

`/etc/profile.d/10-wayland.sh` runs for every login shell, the session wrapper's included. It does
three things:

- It fills in `XDG_RUNTIME_DIR` and `DBUS_SESSION_BUS_ADDRESS` for a shell no PAM session started
  (an `su` without `-l`).
- It names the desktop and its Plasma release (`KDE_SESSION_VERSION=6`, which xdg-utils compares
  as a number) for a shell outside the session, so files opened from a console open in the
  desktop's applications.
- It chooses the toolkits' back ends. A toolkit is the library a program draws its windows with,
  such as Qt or GTK. Its back end is the display system it draws through:

<!-- kfs:include fs/etc/profile.d/10-wayland.sh lines=96-124 pin=8c3778ce8934 -->

`/usr/share/kdos/xdg/plasma-workspace/env/kdos.sh` is the environment script Plasma itself
reads. `startplasma` sources every `plasma-workspace/env/*.sh` along `XDG_CONFIG_DIRS`. To source
a script is to run it inside the current shell, so the variables it sets stay set. The person's own
`~/.config/plasma-workspace/env/` comes last. `startplasma` takes every variable the scripts leave
set into the session:

<!-- kfs:include fs/usr/share/kdos/xdg/plasma-workspace/env/kdos.sh lines=34-59 pin=8763d484354f -->

`kdos-shortcuts.sh` beside it copies the KDOS global shortcuts into a person's
`~/.config/kglobalshortcutsrc` once each; see
[Shortcuts and window rules](shortcuts-and-window-rules.md).

### The per-user services

Some programs belong to you and not to one desktop session: the session bus and the sound
servers, for example. These are your
[user services](../../kdos/06-reference/glossary.md#user-service).

turnstile starts a user's services at the first PAM login, the greeter's or a console's, and
stops them at the last logout. An SSH login opens no PAM session, because OpenSSH is built
without PAM, so it starts nothing and holds nothing open. turnstile's configuration, from
`fs/etc/turnstile/turnstiled.conf`:

<!-- kfs:include fs/etc/turnstile/turnstiled.conf -->

`backend = ksvc` runs the scripts in [`/etc/kdos/user-services/`]{.idx term="/etc/kdos/user-services"}
under the user's own `ksvc`, each in name order:

- `10_dbus.sh` (the session bus at `$XDG_RUNTIME_DIR/bus`)
- `15_ssh-agent.sh` (the account's `ssh-agent`)
- `20_pipewire.sh`
- `21_wireplumber.sh`
- `22_pipewire-pulse.sh`
- `25_mpd.sh`
- `30_timers.sh` (the timers in `/etc/kdos/user-services/timers.d/` and the user's own)
- `40_boxes.sh` (which stops the user's containers and podman's pause process)

A user service's log is `$XDG_RUNTIME_DIR/ksvc/kdos-svc.<name>.log`.

Which accounts get which services:

- Every account from uid 1000 gets them all, and so does `plasma-setup`, the system account the
  first-boot wizard runs as.
- The greeter's `sddm` account gets `10_dbus.sh` alone. That is the bus its on-screen keyboard
  and layout buttons reach its KWin over.
- Any other system account gets none.

### The keyboard layout

The keyboard layout decides which character each key types. There is a layout for the machine and,
if you set one, a layout of your own.

The layout the login screen and every new session start with is the machine's. It is in
[`/etc/kdos/xkb.conf`]{.idx}, which [kdos-settingsd](#port-kdos-settingsd) serves as
`org.freedesktop.locale1`, the D-Bus name under which programs ask for the system's locale and
keyboard layout. The greeter's KWin reads it before anybody types, and `startplasma` copies it
into each session.

Inside a session KWin and the lock screen read [`/etc/xdg/kxkbrc`]{.idx} before that copy. The
installer writes this file. kdos-settingsd rewrites it with the same layout on every locale1
layout change (plasma-setup's on an OEM machine included) and removes it for an empty one.

A person's layout on the Keyboard page of System Settings, saved in `~/.config/kxkbrc`, comes
after both and wins. From `fs/etc/kdos/xkb.conf`:

<!-- kfs:include fs/etc/kdos/xkb.conf -->

## Usage

### Starting a session

Log in at the SDDM greeter, which offers one session, **Plasma (Wayland)**. A machine set to log
in by itself starts the session with no greeter at all; see
[Login and autologin](login-and-autologin.md).

You can also start a second session by hand from a console login on `tty2`. It runs with the
environment of that login shell and is registered with elogind as the `tty2` session. This command
starts it:

```bash
startplasma-wayland
```

### Ending the session

**Log Out**, **Restart** and **Shut Down** are in the Application Launcher's Leave buttons. They
are also on `Ctrl+Alt+Del`, which opens the logout screen.

At the end of every session Plasma runs the scripts in `plasma-workspace/shutdown/` along
`XDG_CONFIG_DIRS`. The KDOS ones run in name order:

1. `kdos-boxes.sh` records the running boxes for the next login.
2. `kdos-speech.sh` ends the speech server a screen reader started, unless another login of the
   user (a console or a second graphical login) is open.
3. `kdos.sh` stops every box that has run past its profile's `autostop`.

The user's services keep running until the user's last login ends.

To log out from a terminal inside the session, ask Plasma over the session bus:

```bash
qdbus6 org.kde.Shutdown /Shutdown logout
```

### Restarting part of a running session

You can restart one part of the desktop without logging out. Each line below restarts or lists
what its comment names:

```bash
kquitapp6 plasmashell; kstart plasmashell   # the panel and the desktop
kquitapp6 kded6; kstart kded6               # the background modules
qdbus6 org.kde.KWin /KWin replace           # the compositor; every window reconnects
service --user restart pipewire             # one of your own services
service --user list                         # all of your services
```

`kstart` detaches the program from the terminal, so it outlives the Konsole it was typed in. A
`plasmashell &` is killed when that Konsole closes.

The session also recovers by itself:

- A KWin that dies is started again by `kwin_wayland_wrapper`, and the windows reconnect.
- plasmashell exits with KWin. The KDOS kded module starts it again a few seconds later, at most
  five times a minute (see
  [How plasmashell is kept running](../../kdos/04-programs/plasma-shell.md#how-plasmashell-is-kept-running)).
- When KWin crashes more than ten times in a row, `kwin_wayland_wrapper` stops restarting it, the
  session ends, and SDDM shows the greeter again.

### Setting a variable for every desktop program

Use this when a program reads a setting from its environment and you want every program started
from the desktop to see it.

1. Make the directory: `mkdir -p ~/.config/plasma-workspace/env`.
2. Write a script ending in `.sh` that exports the variable, for example
   `~/.config/plasma-workspace/env/editor.sh` containing `export EDITOR=micro`.
3. Log out and back in. `startplasma` sources the script after the KDOS ones, so its value wins.

A variable meant for login shells as well, consoles and SSH included, belongs in
`~/.bash_profile` instead. The session wrapper reads that file too.

### Reaching a running session from tty2 or SSH

A console login of the same user shares the user's services, so it reaches the session bus and
everything on it.

An SSH login has no runtime directory of its own. The login profile points it at the one that a
still-open login of the same user keeps. So an SSH login reaches the bus only while that other
login lasts, and `loginctl` shows no session for it.

These commands show the bus address, ask KWin for its support information, and list the
sessions:

```bash
echo "$DBUS_SESSION_BUS_ADDRESS"     # unix:path=/run/user/<uid>/bus
qdbus6 org.kde.KWin /KWin supportInformation | head
loginctl list-sessions               # every session elogind knows, and which is active
```

A graphical program started from there needs to be told the session's display:
`WAYLAND_DISPLAY=wayland-1 kate` (KWin's socket is the first free `wayland-N` from 1).

### Reopening applications at login

Plasma saves the open applications when a session ends and restarts the ones that support session
management at the next login. System Settings → **Session** → **Desktop Session** sets whether it
does, and which applications it leaves out.

### Changing the keyboard layout for the session

1. System Settings → **Keyboard** → **Layouts**: add a layout and turn on **Configure layouts**.
   The change applies at once and is yours alone.
2. For the machine's own layout, the one the login screen uses, see
   [Locale and console](locale-and-console.md).

## Tips

- `kdos doctor` checks that the session bus, KWin, plasmashell and elogind answer, and says which
  does not.
- `~/.bash_profile` runs before Plasma. A command there that waits holds the session behind the
  login screen, and one that prints writes into the session log.
- The session log is `~/.local/share/sddm/wayland-session.log`. SDDM's own log is
  `/var/log/sddm.log`, with the previous boot's in `/var/log/sddm.log.old`.

## Troubleshooting

**The greeter comes back right after a login.** The session wrapper refused, or Plasma failed.

1. Log in on `tty2` (`Ctrl+Alt+F2`).
2. Show the last lines of the session log with
   `tail -30 ~/.local/share/sddm/wayland-session.log`. A line from `kdos-session-wrapper` names
   what it refused, for example that the session bus does not answer.
3. Run `service --user status dbus` for the bus, and `sudo grep kdos-session /var/log/messages`
   for the refusal in syslog.

**The desktop draws in Breeze's colours, with upstream's defaults.** Breeze is KDE's own default
theme. The session has no `/usr/share/kdos/xdg` in `XDG_CONFIG_DIRS`. Check it from Konsole:
`echo "$XDG_CONFIG_DIRS"`. A session started some way other than through SDDM or a login shell
skips both places that add it.

**Notifications, single-instance applications or a box's portals do nothing.** The program is
on a private session bus and not on the user's. `echo "$DBUS_SESSION_BUS_ADDRESS"` in it must
read `unix:path=/run/user/<uid>/bus`.

**A variable set in `~/.config/plasma-workspace/env` is missing.** The script must end in `.sh`
and export the variable. An `unset` in it does not reach the session. Log out fully, because the
scripts are read only at the start of a session.

## Known gaps

- [Known gaps](../../kdos/06-reference/known-gaps.md): the desktop's open items, among them the
  live image's automatic login and default password

## See also

- [The session](../../kdos/03-architecture/session.md): every step from the login to the desktop, and how it ends
- [Shell environment](../../kdos/06-reference/configuration.md#shell-environment): every file in `/etc/profile.d`
- [Login and autologin](login-and-autologin.md): the greeter, autologin and the console logins
- [Desktop troubleshooting](desktop-troubleshooting.md): a desktop that does not come up
- [Services](services.md): `service --user`, and the system's own services

<!-- book-nav -->
---

*Part XVI. System administration, chapter 439.* Previous: [438. Virtual machines](virtual-machines.md) · [Contents](../README.md) · Next: [440. Shortcuts and window rules](shortcuts-and-window-rules.md)
