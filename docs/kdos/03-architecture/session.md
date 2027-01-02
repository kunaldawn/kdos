# The session

This chapter follows a login from the password to the desktop, and then explains what runs beside
the desktop: your own services, sound, the portals, input methods and the environment a boxed
application gets. [Boot and init](boot-and-init.md) covers everything before the login screen.

A *session* here is one graphical login. None of it runs as root. The desktop is KDE Plasma, and
KDOS adds four things to the way it starts:

- the session wrapper, `/usr/local/bin/kdos-session-wrapper`;
- your services, in `/etc/kdos/user-services/`;
- the scripts in `/usr/share/kdos/xdg/plasma-workspace/env/`;
- a few autostart entries in `/etc/xdg/autostart/`.

## Starting a session

```
SDDM (root, tty1)                     /var/log/sddm.log
  └─ sddm-helper: PAM session `sddm` or `sddm-autologin`
       │   (turnstiled starts your services on the first login;
       │    elogind registers the session on seat0)
       └─ kdos-session-wrapper
            │                 ~/.local/share/sddm/wayland-session.log
            └─ plasma-dbus-run-session-if-needed
                 └─ startplasma-wayland
                      ├─ plasma-workspace/env/*.sh, sourced
                      └─ kwin_wayland_wrapper → kwin_wayland
                           └─ plasma_session
                                ├─ kded6, ksmserver
                                ├─ plasmashell
                                └─ XDG autostart, in three phases
```

1. **SDDM** accepts a password, or logs the account in by itself, and opens a PAM session.
2. **The PAM stack** sets the login up. `pam_limits` applies `/etc/security/limits.d`.
   `pam_turnstile` has `/run/user/<uid>` made and, on your first login, starts
   [your services](#the-users-services). `pam_elogind` registers the session, so that the desktop is
   given the screen, keyboard and pointer. The stacks are in
   [The security model](security-model.md#the-login-stacks).
3. **`kdos-session-wrapper`** checks the login and prepares its environment.
4. **`startplasma-wayland`** runs the environment scripts and starts
   [KWin](../04-programs/kwin.md#how-kwin-runs). A wrapper starts KWin again after a crash, up to ten
   times in a session.
5. **`plasma_session`** starts the rest of the desktop.

A login on tty2 or the serial line gives a shell, and starts your services too. A login over ssh gives
a shell alone, because OpenSSH is built without PAM.

**Priority for sound.** PipeWire's `/etc/security/limits.d/25-pw-rlimits.conf` lets the `audio` group
run programs at real-time priority 95, and every person's account is in that group. Without it, sound
has gaps under load. KDOS's `30-kdos.conf` gives every login real-time priority 1, which KWin asks for,
and a hard limit of 524288 open files.

### What `kdos-session-wrapper` does

The wrapper is a short shell script, run once per graphical login. In order, it:

1. Becomes your login shell and reads its login files, as a console login does: `/etc/profile`, then
   your `~/.bash_profile`, `~/.profile` or zsh's files. What you set there reaches the whole desktop.
2. Waits, for up to 60 seconds, for your last logout to finish stopping your services.
3. Checks that `XDG_RUNTIME_DIR` is a directory of yours, and that the session bus answers at
   `$XDG_RUNTIME_DIR/bus`. When either check fails it refuses the login, and the login screen comes
   back.
4. Sets the desktop's environment. It sets `XDG_CURRENT_DESKTOP=KDE` and `XDG_CONFIG_DIRS`, and
   clears `QT_IM_MODULE`, `QT_IM_MODULES`, `GTK_IM_MODULE`, `TERM`, `LINES` and `COLUMNS`.
5. Starts `kdos-appbox warmup` in the background, for the boxes of your pinned favourites.
6. Starts Plasma.

It writes a line to syslog under `kdos-session` at each stage.
[A login that comes straight back](boot-and-init.md#a-login-that-comes-straight-back) shows how to
read them.

### The environment the session starts with

To set a variable for the whole desktop, put a script in `~/.config/plasma-workspace/env/`:

```sh
mkdir -p ~/.config/plasma-workspace/env
echo 'export EDITOR=micro' > ~/.config/plasma-workspace/env/editor.sh
```

It is read last, so it wins over everything below, and takes effect at the next login.

`/etc/profile.d/10-wayland.sh` runs in every login shell. It sets these outright:

| Variable | Value |
|---|---|
| `QT_QPA_PLATFORM` | `wayland;xcb`: Wayland, or Xwayland for a Qt program built without it |
| `QT_QPA_PLATFORMTHEME` | `kde` |
| `GTK_USE_PORTAL` | `1`: GTK 3 programs use KDE's file and print dialogs |
| `MOZ_ENABLE_WAYLAND`, `SDL_VIDEODRIVER`, `CLUTTER_BACKEND` | Wayland |

`GDK_BACKEND` is left unset on purpose. GTK tries Wayland first, and a value here would override the
`x11` that an X11-only program sets for itself.

These are filled in only where the login has no value yet, which is what makes an ssh shell reach your
running desktop:

| Variable | Value |
|---|---|
| `XDG_RUNTIME_DIR`, `DBUS_SESSION_BUS_ADDRESS` | `/run/user/<uid>` and the bus in it, when they exist |
| `XDG_CURRENT_DESKTOP`, `XDG_MENU_PREFIX`, `KDE_SESSION_VERSION` | `KDE`, `plasma-` and `6`, so a file opened from a console opens in the same program |
| `XDG_DATA_HOME`, `XDG_CONFIG_HOME`, `XDG_CACHE_HOME`, `XDG_DATA_DIRS` | The usual defaults |
| `PATH` | `~/.local/bin` in front, `/usr/games` at the end |

Flatpak's `/etc/profile.d/flatpak.sh` puts `~/.local/share/flatpak/exports/share` in front of
`XDG_DATA_DIRS`, so the menu lists the Flatpaks you install. A Flatpak with the same desktop id as a
native program hides that program's entry.

**`XDG_CONFIG_DIRS`** decides where KDE programs find their defaults. From the strongest to the
weakest, after your own `~/.config`:

| Directory | What it holds |
|---|---|
| `~/.config/kdedefaults` | What your global theme applied |
| `/usr/share/kdos/xdg-live` | The live medium only: no file index, no timed lock, no wallet |
| `/usr/share/kdos/xdg-vm` | A virtual machine only: no dimming, blanking, timed lock or suspend, and video decoded on the processor |
| `/etc/kdos/autologin-xdg` | An automatic login only: it [starts behind the lock screen](security-model.md#the-login-stacks) |
| `/etc/xdg` | Your machine's own settings, and every package's autostart entries |
| `/usr/share/kdos/xdg` | Every KDOS default |

To change a default for every account, write the key into a file of the same name in `/etc/xdg`. It
wins key by key, and an update does not touch it. Do not edit `/usr/share/kdos/xdg`; the next update
replaces it. If you set `XDG_CONFIG_DIRS` yourself, keep both of the last two. Without `/etc/xdg` the
session loses every autostart entry, the password dialog among them.

Two more things are set for the desktop alone. `SSH_ASKPASS` is `ksshaskpass`, so a passphrase asked
for outside a terminal comes up in a dialog. And `kdos-shortcuts.sh` copies KDOS's keyboard shortcuts
into your account, each one once; see
[the window model](window-model.md#how-the-shipped-shortcuts-reach-your-account).

### How Plasma comes up

`plasma_session` starts `kded6`, `ksmserver` and `plasmashell`, then the autostart entries. Anything
else in the session is started by the session bus when it is first called.

KDOS has no systemd user instance, so `/usr/share/kdos/xdg/startkderc` sets `systemdBoot=false`. Two
things follow. Nothing of Plasma's restarts a `plasmashell` that exits, so KDOS's kded module does,
at most five times a minute; see
[How plasmashell is kept running](../04-programs/plasma-shell.md#how-plasmashell-is-kept-running).
And a program's autostart is always its `.desktop` file, never a unit.

KDOS ships these entries:

| Entry | What it is for |
|---|---|
| `kdos-session-good.desktop` | Tells the system, after a minute, that this boot reached a working desktop; see [Counting and confirming](boot-and-init.md#counting-and-confirming) |
| `kdos-notice.desktop` | The notices of KDOS: a restart is needed, known vulnerabilities, an update on trial or rolled back, a program closed to free memory, software still to install |
| `kdos-boxes-restore.desktop` | Starts the [boxes](#ending-a-session) of the last session |
| `kdos-fwask.desktop` | The firewall's "Allow on this network?" question |
| `kdos-mpris.desktop` | Media controls for mpd, when it is installed |
| `kdos-speech-sync.desktop` | Read Aloud for the clipboard |
| `kdos-library-place.desktop` | The Library in Dolphin's Places |

To turn one off, use System Settings' Autostart page, or copy it to `~/.config/autostart/` and add
`Hidden=true`.

`kdos toggle stay-awake` keeps the machine from sleeping and locking while it is on.

### Applications chosen during installation

Software you ticked in the installer can still be waiting at the first login. `kdos-notice` says so,
with the command:

- **Native programs** that could not be fetched, for want of a network for example. Run
  `sudo kdos update install --pending`, or `su -c 'kdos update install --pending'` from an account
  outside `wheel`. The list is `/var/lib/kdos/groups-pending`.
- **Boxed applications.** The installer never builds these, because that can take twenty minutes or
  more. Discover lists them under "Selected during install". The list is
  `/var/lib/kdos/apps-pending`.

## The user's services

Your services are the programs all of your logins share: the session bus, sound, your timers. They
start at your first login of any kind and stop at the last logout. Logging out of Plasma and in again
on a machine where you are also logged in on tty2 therefore keeps the same bus and the same sound
server.

```sh
service --user list
service --user status dbus
service --user restart pipewire
service --user disable mpd     # a marker in ~/.config/kdos/user-services.disabled
```

`turnstiled`, a root daemon, counts the logins and runs the scripts in `/etc/kdos/user-services/`
under [`ksvc`](../06-reference/glossary.md#ksvc), in this order:

| Service | What it is |
|---|---|
| `dbus` | The [session bus](#the-session-message-bus) |
| `ssh-agent` | One SSH agent for every login, at `$XDG_RUNTIME_DIR/ssh-agent.socket` |
| `pipewire`, `wireplumber`, `pipewire-pulse` | [Sound](#audio) |
| `mpd` | The music daemon. It starts only when you have an `mpd.conf`; the image ships none |
| `timers` | Your periodic jobs, from `/etc/kdos/user-services/timers.d` and `~/.config/kdos/timers.d` |
| `boxes` | Starts nothing. At the last logout it stops your running boxes, before anything else |

The login waits until they answer, up to fifteen seconds. A login that hangs that long and then has no
bus is a service that never came up. The logs are `kdos-user-services.log` and `kdos-svc.<name>.log`
in `$XDG_RUNTIME_DIR/ksvc`. They are gone after the last logout; syslog keeps the services' own lines.

- **Who gets them.** Every account from uid 1000. The login screen's `sddm` account gets `dbus`
  alone, and root gets none.
- **Keeping them without a login.** `loginctl enable-linger <user>` starts a person's services at boot
  and keeps them, and that person's boxes, after a logout.
- **The runtime directory.** `turnstiled` empties `/run/user/<uid>` after the last logout. Do not keep
  anything there.

Its configuration is `/etc/turnstile/turnstiled.conf`.

### The session message bus

There is one session bus per person, always at `unix:path=$XDG_RUNTIME_DIR/bus`. The desktop, your
services, your console logins and the proxy of every box use it. Do not start a second one: programs
on it would see no notifications, no portals and none of your other programs.

What the bus and the programs it starts print goes to `$XDG_RUNTIME_DIR/ksvc/kdos-svc.dbus.log` and
to syslog under `dbus`.

Your services, and the programs the bus starts, are in an elogind session of their own. polkit is
patched to judge them by your graphical session, so that Shut Down, and a program started from KRunner,
get the same answer as one started from the menu.

## Audio

PipeWire mixes the sound of every program and sends it to the card. WirePlumber chooses where each
stream goes, and `pipewire-pulse` serves programs that speak PulseAudio, Plasma's volume control
among them. They run once per person. If one of them misbehaves, restart PipeWire, and the other two
follow:

```sh
service --user restart pipewire
pw-top                          # every stream, and ERR, the gaps it has had
```

**Bluetooth** headsets can use aptX, LDAC, AAC, LC3, Opus, G.722 and SBC. For LE Audio,
`/etc/init.d/60_bluetooth.sh` starts `bluetoothd` with `-E` and `--kernel=`, which turn on two
experimental features. Without them an LE Audio headset falls back to classic Bluetooth, or does not
connect.

### Reaching the graph from inside a box

A box whose profile has `audio = yes`, the default, gets the session's `pipewire-0` and
`pulse/native` sockets in its own runtime directory. They are linked again when PipeWire restarts.
With `audio = no` the box has no sound server at all.

In a pack box a plain ALSA program works too, because the box's first process writes an
`/etc/asound.conf` that sends ALSA to PulseAudio. It does so only when the box has ALSA's PulseAudio
plugin, which the Debian base does and Alpine does not. A box that `distrobox` made has no such file:
an ALSA program there can take the sound card for itself, and the rest of the machine is then silent
until the box stops.

### Reaching the graph from a plain ALSA program on the host

`/etc/alsa/conf.d/99-kdos-pipewire.conf` sends ALSA's default device to PipeWire. It defines two
devices:

| Name | Shown as |
|---|---|
| `kdos_pipewire` | "Default Audio Device (PipeWire)" |
| `kdos_card` | "Sound Card (no sound server)" |

`KDOS_ALSA_DEFAULT` picks the one that `default` means, and `kdos_pipewire` is used when it is unset.
Over ssh to a machine where you are not logged in, and as root, there is no PipeWire, so play straight
to the card:

```sh
KDOS_ALSA_DEFAULT=kdos_card kdos-bb
```

Only one of the two can hold the card at a time. `Host is down` means that PipeWire is not running, and
`Unknown PCM` that the name is wrong. `alsamixer` always sets the card's own levels.

If you edit the file, keep the `!` on every redefinition such as `pcm.!default`. Without it ALSA
rejects its whole configuration. Do not make `kdos_card` a `plug`: every program that opens `default`
would then abort. Check an edit with both of these:

```sh
aplay -L
KDOS_ALSA_DEFAULT=kdos_card aplay <file>.wav
```

Put a file of your own in `/etc/alsa/conf.d`. ALSA does not read `/usr/share/alsa/alsa.conf.d`, where
PipeWire installs its examples.

### JACK programs on the host

There is no JACK server. PipeWire provides `libjack.so.0` in `/usr/lib`, so Ardour, Hydrogen, LMMS and
other JACK programs start as they are, without `pw-jack`, and show up in the same graph as every other
stream.

If you write a port that can use JACK, turn it on or off by name. Left to detect it, the build depends
on whether PipeWire was built first. A port with JACK on has `pipewire` in its `depends`, and so comes
after it. ffmpeg cannot have it, because PipeWire itself depends on ffmpeg.

### The quantum, and why a virtual machine gets a bigger one

The *quantum* is how many frames of sound PipeWire handles at a time. A larger one means more delay and
fewer gaps. The sound card of a virtual machine moves in bursts, so KDOS raises the quantum there, in
`/etc/pipewire/pipewire.conf.d/99-kdos-vm.conf`:

| Setting | In a virtual machine |
|---|---|
| `default.clock.quantum` | 4096, which is 85 ms at 48 kHz |
| `default.clock.min-quantum` | 4096 |
| `default.clock.max-quantum` | 8192 |

Real hardware keeps PipeWire's default of 1024, about 21 ms. See what is in force, and ask for more
when sound still breaks up:

```sh
pw-metadata -n settings
pw-metadata -n settings 0 clock.force-quantum 8192     # until PipeWire restarts; 0 undoes it
```

A program that follows the position of a song sees it move in steps of one quantum.

## Portals

A portal lets an application ask for something it may not do itself: pick a file, share the screen,
open a link. The application asks `xdg-desktop-portal` on the session bus, and a *backend* shows you
the question. KDE's backend answers nearly everything, and KWallet answers requests for secrets. The
choice is in `/usr/share/xdg-desktop-portal/kde-portals.conf`:

```ini
[preferred]
default=kde
org.freedesktop.impl.portal.Settings=kde;gtk;
org.freedesktop.impl.portal.Secret=kwallet
org.freedesktop.impl.portal.Notification=plasmanotify
```

**Settings has two backends.** `xdg-desktop-portal-gtk` answers the `org.gnome.*` keys that KDE's does
not: the GTK theme, icons, cursor, fonts and window buttons. GTK 4 reads these only from the portal.
Without that backend it would fall back to its own defaults, such as the button layout `menu:close`,
and to no input method.

**A box reaches the portals and little else** on the session bus; see
[Sandboxed clients](security-model.md#sandboxed-clients). Every box has `GTK_USE_PORTAL=1`. Without
it a GTK program would draw its own file dialog, over a home the box may not share.

**Icons and sounds** that an application hands to a portal are decoded in a sandbox with no network, no
home directory and a read-only `/usr`.

**Links and files** opened in a box open in the host's default program. `xdg-open` inside a pack box
is a script that asks the portal.

**The dialogs cannot name most programs.** The portal reads a program's name from its scope, a group of
processes that systemd makes for each application and KDOS does not. KDE's dialogs therefore say "an
unidentifiable application" for every host program and for a box of your own. They can name a Flatpak, and an
application's box started in a login of yours. See
[Known gaps](../06-reference/known-gaps.md#host-applications-and-boxes-reach-the-portals-unidentified).

### Access, and what it unlocks

Before a program gets the camera, a screenshot or your location, a portal asks you, and remembers the
answer in `~/.local/share/flatpak/db/`. Answers are kept per application id. The programs the dialogs
cannot name have none, so **one remembered answer covers all of them**.

System Settings' Application Permissions page shows and changes the answers stored under an
application's id. It does not list that shared answer. To be asked again there, delete the file for that
permission in `~/.local/share/flatpak/db/`.

Location comes from the GeoClue service. It uses Wi-Fi and cell towers, through the public beaconDB
database, a modem, a phone's GPS on the network, or the IP address. GeoClue itself asks nobody
(`/etc/geoclue/conf.d/90-kdos.conf`), so any program on the host can have your location from it. A box
cannot reach it, and has to ask the portal.

## Screen capture and the clipboard

KWin owns the screen. Spectacle takes its screenshots and recordings from KWin directly, and a browser
or a video call shares a screen through the ScreenCast portal, which asks you which one. Klipper, in
the Plasma shell, keeps the clipboard history.

A boxed application can do neither by itself. KWin knows which windows are a box's, and refuses a box
the protocols for capturing, reading the clipboard in the background and typing into other windows.
The box's bus hides KWin as well. A Flatpak is refused the same protocols. So a boxed recorder such as
OBS records through the portal, and you are asked.

A screenshot taken in Phosphor mode shows the plain picture, without the effect.

### Granting a box more than the allowlist

When a boxed application needs one of these protocols to do its job, name it in the box's profile,
`~/.config/kdos/boxes/<name>.conf`, or on System Settings' Boxes page:

```ini
grant = screencast, data-control
```

It takes effect for the next program the box starts. Every name, and the risk in each, is in
[The security model](security-model.md#granting-a-box-past-the-allowlist). Read it first: a box with
`screencast` can record any screen without asking.

## Input methods

An input method turns keystrokes into text a keyboard has no key for, such as Chinese or Hindi. The
engine is fcitx5, and KWin carries its text to every application, in a box or out of one:

```
fcitx5  ──input-method──▶  KWin  ──text-input──▶  the application
                                                  (host or boxed)
```

KWin starts fcitx5 itself. Choose the methods on System Settings' Input Method page, and press
Ctrl+Space to turn the input method on. The Virtual Keyboard page chooses between fcitx5 and an
on-screen keyboard.

The Indic scripts and some sixty other languages (`fcitx5-m17n`) are on the base image. Chinese,
Japanese, Korean, Vietnamese and Sinhala engines come with a language group or by name; see
[Administration](../02-user-guide/administration.md#input-methods).

**Do not set `GTK_IM_MODULE` or `QT_IM_MODULE`.** Each toolkit picks KWin's route by itself when they
are unset, and a value can stop a GTK program from taking input at all. The session clears both. To
set one anyway, use `~/.config/plasma-workspace/env/`.

**X11 programs.** Xwayland passes no input method on. A GTK 3 or GTK 4 program under Xwayland still
works on the host, through fcitx5's own GTK module. Every other X11 program, and every X11 program in a
box, has no input method.

**The keyboard layout** is KWin's, and the lock screen checks your password on the same list. KWin reads
`~/.config/kxkbrc`, then `/etc/xdg/kxkbrc`, which the installer writes and `kdos-settingsd` keeps in
step with the system's layout. Set yours on System Settings' Keyboard page. fcitx5 would overwrite it
with its own, so `/etc/xdg/fcitx5/conf/wayland.conf` turns that off; leave it off, or the lock screen
may check a password on a layout you did not choose.

**Your first profile**, `~/.config/fcitx5/profile`, is written at the first login that finds none. It
holds the system's layout, then `pinyin`, `anthy` and `hangul`. On a machine set up for India, with an
`in` layout or the time zone `Asia/Kolkata`, it also holds Hindi and Tamil methods. On any other machine
add an m17n method on the Input Method page. An existing profile is never rewritten.

If a GTK program takes no input, ask what it was told:

```sh
gtk-query-settings | grep im-module      # GTK 3: wayland
gtk4-query-settings | grep im-module     # GTK 4: empty
```

## The environment a box receives

A command started in a container inherits nothing, so `kdos-appbox` sets every variable itself. When a
boxed program behaves differently from the same program on the host, compare these:

| Variable | Value |
|---|---|
| `PATH` | `/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:/usr/games:/usr/local/games` |
| `HOME`, `USER`, `LOGNAME` | Yours |
| `LANG` | `C.UTF-8`, whatever the host's is |
| `TZ` | The host's time zone, read at every launch |
| `XDG_RUNTIME_DIR` | `/run/user/<uid>`, which is the box's own directory and not the session's |
| `WAYLAND_DISPLAY` | The box's own socket, by which KWin knows it. Empty with `wayland = no` |
| `DBUS_SESSION_BUS_ADDRESS` | The box's filtered bus |
| `XDG_SESSION_TYPE`, `XDG_CURRENT_DESKTOP` | `wayland`, `KDE` |
| `XDG_CONFIG_DIRS` | `/etc/xdg:/usr/share/kdos/xdg`, so KDOS's defaults apply in the box |
| `GTK_USE_PORTAL`, `GSETTINGS_BACKEND` | `1`, `keyfile` |
| `GTK_THEME` | The session's GTK theme. A running program keeps the one it started with |
| `QT_QPA_PLATFORMTHEME` | `kde` when the box has KDE's platform theme, else `gtk3` |
| `QT_IM_MODULE` | `wayland` |
| `QT_QPA_PLATFORM`, `SDL_VIDEODRIVER` | Wayland first, then X11 |
| `DISPLAY`, `XAUTHORITY` | The X11 display. Empty with `x11 = no` |
| `CUPS_SERVER` | `/run/cups/cups.sock`, when the host has it |
| `NO_AT_BRIDGE=1`, `GTK_A11Y=none` | Set unless a screen reader is in use |
| `LIBGL_ALWAYS_SOFTWARE` | `1` only when the profile's `render` comes to software |

A pack can add or change variables with `env =` lines in its own metadata.

**Accessibility.** A client on the accessibility bus can read the text of every application, so a box
gets that bus only while assistive technology is in use: the screen reader is on in System Settings, an
assistive tool is running, or `~/.config/kdos/a11y` exists. Set `KDOS_A11Y=1` or `0` to decide for one
launch.

## What is shared into a box

| Host path | Inside a pack box or a store box |
|---|---|
| `$HOME` | Read and write, at the same path. With `home = private` the box has a home of its own |
| `~/.config/kdos/boxes` | Read-only, so a box cannot change its own profile |
| `/tmp` | Shared. A throwaway box has its own |
| `/dev`, `/sys` | Shared. With `devices = private`, only `/dev/dri`, and only with `gpu = yes` |
| `/dev/shm` | Shared, unless `ipc = private` |
| `/run/media` | USB sticks and second disks, with a shared home. Not in a throwaway box |
| `/run/cups` | When CUPS was running as the box was created |
| `/usr/share/kdos/xdg`, `/var/lib/kdos/packs/mnt` | Read-only |

The session's own runtime directory, with its Wayland socket and its bus, is never shared. A box that
`distrobox` made from another image is different: it has that whole directory, and none of the
protection that follows from leaving it out.

**Sharing is fixed when the box is created.** After you change a profile key such as `home`, `devices`,
`network`, `ipc` or `gpu`, or to give an old box the print service, create it again:

```sh
kdos-box remove <box>      # keeps the profile, its data and your home
kdos-box create <box>      # or just start the application
```

On a live session what a pack box writes to its own system is lost at the logout. What another box
writes is lost at power-off, unless a [persistence store](boot-and-init.md#the-live-medium-and-persistence)
is in use. Everything else about making a box is in
[kdos-appbox](../04-programs/kdos-appbox.md#what-a-pack-box-is-created-with).

## Ending a session

Log Out, Restart and Shut Down are Plasma's. Every window is asked to close, and a program with unsaved
work asks you to save it. After ten seconds a notification names the programs still open, and offers
**Cancel Logout** and **Log Out Anyway**.

**After two minutes KWin logs out without an answer, and unsaved work is lost.** The Cancel button in
the program's own dialog does not stop that. Cancel Logout does, and so does closing the notification.

Plasma then runs every file in `plasma-workspace/shutdown/` along `XDG_CONFIG_DIRS`. KDOS ships three:
one records your open boxes, one ends the speech server, and one stops the boxes that have run past
their profile's `autostop`. Your own scripts go in `~/.config/plasma-workspace/shutdown/`. What they
print is in `$XDG_RUNTIME_DIR/ksvc/kdos-svc.dbus.log`.

**What comes back.** By default the next login starts the programs that were open. Each one comes back
with its own start-up state: one window, and no documents, tabs or window positions beyond what the
program itself restores; see
[Known gaps](../06-reference/known-gaps.md#session-restore-reopens-applications-not-their-documents).
Boxes that were running are started again too. Change it on System Settings' Session page, under Desktop
Session. To keep one program from coming back, add its desktop file's exact name, such as
`org.kde.plasma-welcome.desktop`, to the list on that page. A list you set there replaces KDOS's.

**Your services outlast the session.** They stop at your last logout of any kind, boxes first, unless
you [linger](#the-users-services). If you log in again while they are stopping, the login waits for
them and gets a fresh set.

Restart and Shut Down go on through elogind to init; see
[Shutdown](boot-and-init.md#shutdown).

## See also

- [Boot and init](boot-and-init.md): everything up to the login screen
- [KWin](../04-programs/kwin.md): the compositor and its settings
- [kdos-appbox](../04-programs/kdos-appbox.md): launching boxes, and box profiles
- [Packs and boxes](packs-and-boxes.md): how a box is built and started
- [The security model](security-model.md): the login stacks, the sandbox and what it denies
- [The daemons](../04-programs/daemons.md): the root daemons a session talks to
- [The desktop](../02-user-guide/desktop.md): using what this chapter starts

<!-- book-nav -->
---

*Part III — Architecture, chapter 14.* Previous: [13. Boot and init](boot-and-init.md) · [Contents](../README.md) · Next: [15. Packaging](packaging.md)
