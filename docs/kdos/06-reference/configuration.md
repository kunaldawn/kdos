# Configuration

This chapter lists every configuration file on a KDOS system that you may edit: its keys, their defaults,
and when a change takes effect. Look up the file in the contents, or search for the key. What to do with
the files is in [Administration](../02-user-guide/administration.md) and
[Theming](../02-user-guide/theming.md). The paths, sockets and bus names they mention are in
[Filesystem and IPC](filesystem-and-ipc.md).

There is no settings database. The file is the setting. Plasma and the KDE applications keep theirs in
plain INI files under `~/.config`, called [KConfig](glossary.md#kconfig) files. System Settings writes those
same files, and so does the command `kwriteconfig6`.

## Where configuration lives

| Whose | Where | Your edit |
|---|---|---|
| The machine's | `/etc/`, `/etc/kdos/`, `/etc/xdg/` | Stays |
| KDOS's defaults | `/usr/share/kdos/xdg/`, `xdg-vm/` and `xdg-live/` beside it | Is replaced by an update. Write the same key in `/etc/xdg` or `~/.config` instead |
| Yours | `~/.config/kdos/`, `~/.config/kdosrc`, and the KDE programs' files such as `~/.config/kwinrc` | Stays |
| Yours, generated | The files in [Generated files you should not edit](#generated-files-you-should-not-edit) | Is overwritten by `kdos theme` |
| State, not configuration | `~/.local/state/kdos/`, `~/.cache/kdos/`, `/var/lib/kdos/` | Leave alone |

A new account's home is copied from `/etc/skel`. Edit a file there to change what accounts made later start
with.

**A KDE setting is looked up in several directories**, key by key, and the first one that has the key wins:

1. `~/.config`
2. `/usr/share/kdos/xdg-live`, on the live medium only
3. `/usr/share/kdos/xdg-vm`, in a virtual machine only
4. `/etc/xdg`
5. `/usr/share/kdos/xdg`

Plasma puts `~/.config/kdedefaults` in front of the system directories; it writes that directory when you
apply a global theme. A key marked `[$i]` in a system file is locked, and nothing can override it.

`~/.config` below means `$XDG_CONFIG_HOME` where a program honours it. Box profiles and `kdos/a11y` are
always read from `$HOME/.config`.

## When a change takes effect

The *Applies* column of a table uses these words:

| Word | Meaning |
|---|---|
| immediate | At once |
| next start | When that program next starts |
| next login | Once per session |
| create time | When a box is created. An existing box keeps what it has |
| boot | Once, as the machine starts |
| next launch | The next time an application in that box starts |
| next collection | The next `kdos-box gc` pass |
| — | Never: the key is only recorded |

A change made in System Settings or by `kdos` reaches running programs as it is made. After editing a
Plasma file by hand, log out and in. For KWin, this is enough:

```sh
qdbus6 org.kde.KWin /KWin reconfigure
```

## File format

Most KDOS files hold one `key = value` per line. They are parsed, never run, so there are no variables and
no shell.

- A line that starts with `#` is a comment. A `#` after a value is part of the value, except in
  `backup.conf`, where it starts a comment anywhere, so a path there cannot contain one.
- `yes`, `true`, `on` and `1` mean yes. `no`, `false`, `off` and `0` mean no. Write them in lower case.

`kdosrc`, `kdos/phosphor` and everything under `/usr/share/kdos/xdg` are KConfig files: `[Group]` headers,
then `Key=value` with no spaces.

## The desktop

### `~/.config/kdos/accent`

One word, the accent in force: `phosphor`, `amber`, `ice`, `bone`, `norton`, `borland`, `perfect` or
`paper`. With no file it is `bone`.

Do not edit it. Use `kdos theme <accent>`, which also changes Plasma, the boot menu and the terminal
programs; `kdos theme` alone prints the accent. Choosing a KDOS global theme in System Settings updates the
file too. The installer puts the accent you chose in `/etc/skel`, so later accounts start with it. See
[Theming](../02-user-guide/theming.md).

### `~/.config/kdos/phosphor`

[Phosphor mode](glossary.md#phosphor-mode)'s record, written by `kdos phosphor`. Do not edit it while the
mode is on: `kdos phosphor off` writes the recorded values back to your files.

| Group | Holds |
|---|---|
| `[Settings]` | Options that outlast the mode, such as `Terminus` |
| `[State]` | `On=true`, and the accent the mode replaced |
| `[Saved]` | The value each changed key had in your file |
| `[Unset]` | The keys your file did not have |

The mode changes the accent and KWin's effects in `kwinrc`, and with its Terminus option the fixed-width
font and the Konsole profile. `kdos season` keeps a record of the same kind in `~/.config/kdos/season`. See
[`kdos phosphor`](../04-programs/kdos-command.md#kdos-phosphor).

### `~/.config/kdosrc`

| Group | Key | Means |
|---|---|---|
| `[Desk]` | `Layout` | The panel layout in force: `kdos`, `dock` or `tiling` |
| `[Desk]` | `LaidOut`, `LaidOutPanels` | When it was laid out, and a fingerprint of the panels then. `kdos desk status` uses it to tell whether you have rearranged them |

Change the desk with [`kdos desk <name>`](../04-programs/kdos-command.md#kdos-desk), not here. It first
copies your panels to `~/.config/kdos/desk-undo/`, which `kdos desk undo` restores, and to a dated directory
under `~/.local/share/kdos/desk-backup/`, which nothing removes. To give every account a default desk, set
`Layout` in `/etc/xdg/kdosrc`.

### `~/.config/kdos/favorites`

The boxes to start at login, so that their applications open at once, and two-letter codes for KRunner. Each
line is an application's desktop-entry id, without `.desktop`, or a box's name. The file ships as:

```
org.kde.konsole code=TE
org.kde.dolphin code=FM
firefox-esr code=FF
org.kde.kate
```

- **Boxes.** At each login the boxes behind these lines are started, eight at most. A host application has
  no box and is skipped. An idle box still stops after its profile's `autostop`.
- **Codes.** Type `TE` alone in KRunner and Konsole is offered first. The first 64 lines are read, and a line
  whose application is not installed is skipped. With no file of your own, the first `kdos/favorites` in the
  system directories is used.

The panel's pinned applications are not read from here. Right-click a task and choose *Pin to Task Manager*.

### `/etc/kdos/menu.conf`, merged under `~/.config/kdos/menu.conf`

A route is a stable name for a place in the system, for a script, a document or KRunner:

```sh
kdos menu summon setup.network
```

Each line is `route = command`:

```
setup.network      = systemsettings kcm_networkmanagement
```

The command is split on spaces and run without a shell, and there is no quoting. Your file is read after the
system's. A route in both takes your command, and a route only in yours is added. You cannot delete one. The
system file ships 36:

| Route | Runs |
|---|---|
| `setup.network` | `systemsettings kcm_networkmanagement` |
| `setup.bluetooth` | `systemsettings kcm_bluetooth` |
| `setup.sound` | `systemsettings kcm_pulseaudio` |
| `setup.displays` | `systemsettings kcm_kscreen` |
| `setup.devices` | `kinfocenter` |
| `setup.printers` | `systemsettings kcm_printer_manager` |
| `setup.users` | `systemsettings kcm_users` |
| `setup.time` | `systemsettings kcm_clock` |
| `setup.tui` | `konsole --hold -e kdos app tui ls` |
| `setup.applications` | `plasma-discover` |
| `style.theme` | `systemsettings kcm_kdos_look` |
| `style.font` | `systemsettings kcm_fonts` |
| `style.background` | `systemsettings kcm_wallpaper` |
| `style.desktop` | `systemsettings kcm_lookandfeel` |
| `system.settings` | `systemsettings` |
| `system.monitor` | `plasma-systemmonitor` |
| `system.power` | `konsole --hold -e kdos-energy` |
| `system.disks` | `partitionmanager` |
| `system.burn` | `isoimagewriter` |
| `system.connect` | `kdeconnect-app` |
| `system.boxes` | `systemsettings kcm_kdos_boxes` |
| `system.slots` | `systemsettings kcm_kdos_system` |
| `system.notifications` | `systemsettings kcm_notifications` |
| `learn.keys` | `systemsettings kcm_keys` |
| `learn.docs` | `kdos-doc` |
| `capture.region` | `kdos-shot region` |
| `capture.screen` | `kdos-shot screen` |
| `capture.record` | `spectacle` |
| `capture.qr` | `kdos-shot qr` |
| `share.file` | `kdos-share` |
| `share.clipboard` | `kdos-share --clipboard` |
| `toggle.night` | `kdos toggle night-light` |
| `toggle.quiet` | `kdos toggle dnd` |
| `toggle.awake` | `kdos toggle stay-awake` |
| `about.system` | `kinfocenter` |
| `about.kdos` | `kdos-about` |

### The switches `kdos toggle` sets

[`kdos toggle`](../04-programs/kdos-command.md#kdos-toggle) changes Plasma's own settings, so its applets and
the command always agree:

| Switch | Where its state is |
|---|---|
| `stay-awake` | Held by a running process. Its pid is in `$XDG_RUNTIME_DIR/kdos/stay-awake.pid` |
| `night-light` | `~/.config/kwinrc`, `[NightColor]` `Active`, with `Mode=Constant` when you turn it on |
| `dnd` | `~/.config/plasmanotifyrc`, `[DoNotDisturb]` `Until` |
| `reduced-motion` | `~/.config/kdeglobals`, `[KDE]` `AnimationDurationFactor=0`. Turning it off deletes the key |

### `~/.config/kdos/backup.conf`

What `kdos backup run` copies with [restic](https://restic.net), and where to. Every line ships commented
out.

| Key | Default | Means |
|---|---|---|
| `repo` | — | The restic repository |
| `password-file` | `~/.config/kdos/backup.pass` | The file that holds its password |
| `include` | — | A directory to back up. Repeat it, eight times at most |
| `exclude` | — | A restic pattern to leave out, such as `*.iso`. Repeat it, eight times at most |

To set it up:

1. Create the repository with `restic -r <repo> init`, which asks for a password twice.
2. Put the password alone in `~/.config/kdos/backup.pass`, then `chmod 600 ~/.config/kdos/backup.pass`. The
   backup refuses to run if anyone else can read the file.
3. Uncomment `repo` and the `include` and `exclude` lines you want.
4. Run `kdos backup run`. For a backup every night, uncomment the line in
   `~/.config/kdos/timers.d/10-backup.timer`.

The Backups page of System Settings is a program called Kup, with its own plans in `~/.config/kuprc`. It may
use the same repository: each forgets only the snapshots it made, tagged `kdos` or `kup`.

### `/etc/kdos/timers.d/` and `~/.config/kdos/timers.d/`

Jobs that run at set times. Each line of a `*.timer` file is one:

```
NAME  TIMESPEC...  --  COMMAND...
```

The timespec is the options of [`snooze`](https://github.com/leahneukirchen/snooze): `-H 9 -M 0` is nine in
the morning, `-d /2` every second day. See `man snooze`, and try one with `snooze -n`, which prints the next
times.

The command is a plain list of words. There is no pipe, no redirection, no `&&` and no quoting, so an
argument cannot contain a space.

Which directory to use depends on when the job must run:

| Directory | Runs as | When |
|---|---|---|
| `/etc/kdos/timers.d/` | root | Always, logged in or not |
| `/etc/kdos/user-services/timers.d/` | Every user | From that user's first login to the last logout |
| `~/.config/kdos/timers.d/` | You | The same. `kdos remind` writes here |

After editing one of the last two, run `service --user restart timers`. A job there outlives your logout only
if you run `loginctl enable-linger`. A system job becomes the service `kdos-timer-NAME` at the next boot. A
line whose command is not installed, or whose timespec `snooze` rejects, is reported and not started.

`-s 8h` lets a job run up to eight hours late, so a laptop that was asleep runs it when it wakes. A machine
that was switched off misses the slot. Add `-t FILE` to count from when that file last changed, and the
slack covers that too. Give the file's full path, and have the job write it at every run: if nothing does, the
job runs again and again until the slack is over.

A job's ordinary output is thrown away. Its errors go to the system log, and for a user's job to a log under
`$XDG_RUNTIME_DIR/ksvc`.

These ship:

| File | When | Runs |
|---|---|---|
| `/etc/kdos/timers.d/10-update-check.timer` | 04:17, slack 8 h | `kdos update check --out /var/lib/kdos/update.json`, which uses no network |
| `/etc/kdos/timers.d/20-fstrim.timer` | 12:47, slack 20 h | `fstrim -a` |
| `/etc/kdos/user-services/timers.d/40-box-gc.timer` | Every ten minutes | `kdos-box gc` |
| `~/.config/kdos/timers.d/20-updatedb.timer` | 03:05, slack 8 h | `kdos-updatedb`, the index for `locate` |
| `~/.config/kdos/timers.d/10-backup.timer` | 03:40, slack 8 h. Commented out | `kdos backup run` |

### `~/.config/kdos/a11y`

If this file exists, even empty, boxed applications always get the accessibility bus. It does not ship.
Without it, a box gets the bus only while a screen reader or another assistive tool is running. A box takes
the setting when it starts, so restart one that was open before you turned the screen reader on.

The bus is not filtered: a program on it can read the text of every other application on it. `KDOS_A11Y=1`
or `0` decides a single launch. See [Accessibility](../02-user-guide/accessibility.md#boxed-applications).

### `~/.config/kdos/checklist`

The items of the first-run checklist you dismissed. `kdos checklist dismiss` adds one and
`kdos checklist restore` clears them.

### Window memory

KDOS reopens a program's window where its last one closed, at the same size. Two keys in `kwinrc`, under
`[Script-kdos_window_memory]`, change that:

| Key | Default | Means |
|---|---|---|
| `Exclude` | A built-in list: Plasma's shell, KRunner, Spectacle, Yakuake, the password prompts, the Welcome Center and the Xwayland video bridge | Application ids to leave alone, separated by commas. Your value replaces the list |
| `RememberDesktop` | `false` | Whether the window also returns to its virtual desktop |

```sh
kwriteconfig6 --file kwinrc --group Script-kdos_window_memory --key RememberDesktop true
```

Then switch the script off and on again on the KWin Scripts page of System Settings, or log out and in. The
places are kept in `~/.local/state/kdos/window-memory`.

## Plasma's files KDOS ships

These are KDOS's defaults for the KDE programs, in `/usr/share/kdos/xdg`. Each file sets only the keys KDOS
decides, and upstream's default holds for the rest. To change one, write the same key in your own file or in
`/etc/xdg`.

| File | Sets |
|---|---|
| `kdeglobals` | The global theme, `org.kdos.bone.desktop` for dark and `org.kdos.paper.desktop` for light, never switched automatically. Noto Sans 10 and JetBrains Mono 10. Konsole as the terminal. The `KDOS` icons and `kdos` sounds. Animations at half length (`AnimationDurationFactor=0.5`). Double-click to open. `ghns=false`, locked, so no *Get New…* button downloads anything |
| `kwinrc` | Four virtual desktops in a row: `main`, `www`, `hack` and `misc`. One entry per application in the window switcher. The zoom follows the text cursor. Automatic tiling off. fcitx5 as the input method |
| `kglobalshortcutsrc` | The KDOS shortcuts, which are on the key card: press `Meta+F1` |
| `kconf_updaterc` | Marks two of KDE's upgrade steps as done, because they would undo a new account's shortcuts and panels |
| `kscreenlockerrc` | Lock after 10 minutes idle, with 5 seconds' grace, and on resume. The clock and media controls on the lock screen, and the accent's picture, `/usr/share/kdos/greeter/<accent>/lock.png` |
| `powerdevilrc` | On mains power, dim after 5 minutes and turn the screen off after 15. The power button shuts down, at a locked screen too. Hold it for a second for the logout screen |
| `plasmarc` | The Plasma style `kdos` |
| `krunnerrc` | The KDOS results first |
| `breezerc` | Square corners on windows and widgets (`SquareCorners`), an outline in the accent, no title-bar gradient, the title on the left. A program reads it as it starts |
| `klaunchrc` | The panel and the pointer show an application as starting for up to 30 seconds, because a boxed one starts its box first. Change it on System Settings' Launch Feedback page |
| `ksmserverrc` | The Welcome Center is not reopened at the next login. Other programs are |
| `startkderc` | `systemdBoot=false` |
| `kaccessrc` | `[ScreenReader] SystemdManaged=false`, locked, so Orca starts without systemd |
| `kcm-about-distrorc` | The logo, address and KDOS rows of About this System |
| `baloofilerc` | File names and metadata are indexed, contents never. Caches, containers and KDOS's own data are left out |
| `discoverrc` | The KDOS source first, no ratings fetched, no updates installed at a reboot, lists sorted by name, and Flatpak remotes added for your own account (`PreferUserInstallation=true`) |
| `PlasmaDiscoverUpdates` | No unattended updates, and at most one notice a day |
| `freespacenotifierrc` | Warn when a disk has 10% free, or about 100 GB on a disk of more than a terabyte |
| `systemmonitorrc` | The pages Overview, KDOS, Applications, History and Processes |
| `spectaclerc` | A full-screen shot when started from the menu |
| `knightsrc` | Stockfish as both chess engines |
| `qmlkonsolerc` | The colours `KDOS-Bone`. `kdos theme` keeps your copy in the accent |
| `ksystemlogrc` | The System tab reads `/var/log/messages`, which needs an administrator, and the Cron tab `/var/log/cron` |
| `KDE/Sonnet.conf` | `en_US` as the spelling language |
| `plasma_workspace.notifyrc` | The sounds for login and logout |
| `kde-mimeapps.list` | See [Default handlers](#default-handlers) |
| `qt5ct/qt5ct.conf` | The look of Qt 5 programs, copied to `~/.config/qt5ct` by the first one you start |
| `plasma-workspace/env/`, `plasma-workspace/shutdown/` | Scripts KDOS runs at the start and the end of a session |
| `plasmasetuprc` | The groups of the first account: `wheel`, `users`, `audio`, `video`, `render`, `input`, `kvm`, `cdrom`, `dialout`, `lpadmin` and `tty` |
| `autostart/` | The KDOS notices, and the firewall's question |

Two more directories come before `/etc/xdg` where they apply. Your own files still win over them.

| Directory | Applies | Sets |
|---|---|---|
| `/usr/share/kdos/xdg-vm` | In a virtual machine | No dimming, no blanking, no timed lock and no suspend when idle or at the lid. Software video decoding in Haruna |
| `/usr/share/kdos/xdg-live` | On the live medium | No file index, no timed lock, no wallet, so a program that stores a secret gets an error, no update notices, and the Welcome Center on its live page |

`/etc/xdg` ships these:

| Path | Sets |
|---|---|
| `/etc/xdg/kdeglobals` | The global theme, for programs run outside the session, such as under `sudo`. The installer writes your accent |
| `/etc/xdg/konsolerc` | Konsole's profile: `KDOS Bone` in the dark, `KDOS Paper` in the light |
| `/etc/xdg/mimeapps.list` | See [Default handlers](#default-handlers) |
| `/etc/xdg/fcitx5/config` | `Super+Alt+Space` and `Super+Alt+Shift+Space` move between input-method groups |
| `/etc/xdg/fcitx5/conf/wayland.conf` | `Allow Overriding System XKB Settings=False`, so fcitx5 leaves your keyboard layouts alone |
| `/etc/xdg/fcitx5/conf/classicui.conf` | The candidate window follows the light or dark scheme and the accent. A copy in `~/.config/fcitx5/conf/` replaces the whole file |
| `/etc/xdg/autostart/kdos-boxes-restore.desktop` | Starts the boxes that ran when the last session ended |
| `/etc/xdg/autostart/kdos-session-good.desktop` | Confirms the booted system version once Plasma has stayed up |
| `/etc/xdg/autostart/kdos-mpris.desktop` | Media keys for `mpd` |
| `/etc/xdg/autostart/kdos-speech-sync.desktop` | Klipper's *Read Aloud* action, while a voice is installed |
| `/etc/xdg/menus/applications-merged/kdos-boxes.menu` | The *Boxes* submenu of the launcher |

To turn an autostart entry off for yourself, put a file of the same name holding `Hidden=true` in
`~/.config/autostart`. Do not turn off `kdos-session-good`: after an update, a version that nothing confirms
is given up for the one before.

The installer also writes `/etc/xdg/kdosrc` and `/etc/xdg/kxkbrc`, with the desk and the keyboard you chose.

## Programs

### `~/.config/kdos/boxes/<name>.conf`

What one box may reach. Change it with the command, or on the Boxes page of System Settings:

```sh
kdos-box profile <name> key=value
kdos-box profile <name>            # what each key does to this box
```

A box with no file takes every default. An unknown value is refused, and in a file you edit by hand the line
is ignored and named by the second command.

Three kinds of box honour the keys differently:

| Kind | `base` | Comes from |
|---|---|---|
| Pack box | `pack:<id>` | An imported application |
| Store box | `image:kdos/<id>` | An application built from the catalogue |
| Development box | Any other `image:<ref>` | Somebody else's image, run by distrobox. It is never confined as tightly |

For `ipc`, `processes`, `devices` and `home`, write `private` or `shared`. `yes` also means private, and `no`
shared.

| Key | Default | Applies | Means |
|---|---|---|---|
| `title` | — | immediate | The name people see, one line of at most 80 bytes |
| `base` | — | create time | `pack:<id>`, `image:<ref>`, or `box:<name>` to start from another box's software. Needed to create a box. `image:` downloads from a registry |
| `image` | — | create time | Written from `base`. Set `base` |
| `persistence` | `persistent` | create time | Pack box: `ephemeral` removes the box and its changes when it stops, and `frozen` discards only the changes. Store box: `ephemeral` works, `frozen` is not enforced. Development box: neither is |
| `network` | `host` | create time | `host`, `private` or `none`. `no`, `off`, `0` and `false` are refused |
| `ipc` | shared | create time | Shared memory and message queues |
| `processes` | private; shared for a development box | create time | Whether it has its own process list |
| `devices` | shared | create time | The host's `/dev` and `/sys` |
| `home` | shared | create time | `private` gives it a home under `~/.local/share/kdos/boxes/<name>`, and takes `/run/media` away except from a development box |
| `init` | `no` | create time | Development box only: run the image's own init |
| `wayland` | `yes` | next launch | `no`: it can open no window. Not enforced on a development box |
| `audio` | `yes` | next launch | `no`: no sound server. Not enforced on a development box |
| `x11` | `yes` | next launch | `no`: no X11 display, and a program that only speaks X11 exits. Not enforced on a development box |
| `gpu` | `yes` | create time | The graphics card, when `devices = private` |
| `render` | `auto` | next launch | Who draws: `auto`, `gpu` or `software` |
| `memory` | — | create time | `512m`, `4G` or `unlimited`. At least 6 MiB |
| `cpus` | — | create time | `2`, `1.5` or `all` |
| `pids` | — | create time | The most processes. `0` is no limit |
| `autostop` | `0` | next collection | Stop the box this long after it started, if it has no window open: `90s`, `30m`, `2h` or seconds. `0` is never |
| `accent` | `session` | immediate | The colour of its title bars: an accent, or `session` for the shared box colour |
| `grant` | — | next launch | See below. A program already running keeps what it had |
| `export` | `manual` | — | Recorded only |
| `display` | `window` | — | Recorded only |

- **A create-time key needs the box made again.** The command tells you so.
- **`x11 = no` is what confines a pack or store box fully.** An X11 program can read the keys and windows of
  every other X11 program.
- **With `devices = shared`, `gpu` and `audio` take nothing away.** The box sees the devices themselves.
- **A box with `memory`, `cpus` or `pids` does not start from root's login**, and the limit holds only in a
  login you own.

`grant` gives a box things KWin otherwise refuses it, separated by commas: `window-list`, `fake-input`,
`screencast`, `data-control`, `layer-shell`, `output-management`, `dpms`, `plasma-shell` and `input-method`.
`secrets` opens the password store. What each one risks is in the
[security model](../03-architecture/security-model.md#granting-a-box-past-the-allowlist).

### `~/.config/kdos/sandbox/<profile>.conf`

Limits for a native program started with `kdos sandbox <profile> -- <cmd>`:

| Key | Repeatable | Means |
|---|---|---|
| `read` | yes | A path it may read |
| `write` | yes | A path it may read and write |
| `network` | no | `off` refuses TCP. Any other value leaves the network open |
| `tcp-connect` | yes | A TCP port it may still connect to with `network = off` |

At most 64 paths of each kind and 64 ports count, with the command line's. An extra path stops it with an
error, and extra ports are dropped. A path that does not exist stops it too. An unknown key is reported and
skipped. `kdos sandbox <profile> --explain` prints what would be enforced.

If the kernel cannot enforce what you asked, the program is not started. See
[`kdos sandbox`](../04-programs/kdos-command.md#kdos-sandbox).

## The machine

Only root may write these files. Edit one with `sudoedit`.

### `/etc/kdos/packd.conf`

| Key | Default | Applies | Means |
|---|---|---|---|
| `retain` | `1` | next start | How many replaced versions of an application pack to keep for a rollback, 8 at most. `0` keeps none, so nothing can be rolled back |

`KDOS_PACK_RETAIN` in the daemon's environment overrides the file. Old versions are removed right after an
install and at no other time.

### `/etc/kdos/zram.conf`

Swap in RAM, compressed. `/etc/init.d/12_zram.sh` reads it at boot.

| Key | Default | Means |
|---|---|---|
| `size` | `50` | How much the swap may hold, as a percentage of RAM, from 1 to 90. It is not what it uses: the pages are compressed. Any other value gives 50 |
| `algorithm` | `zstd` | The compressor. One the kernel lacks is reported, and the kernel's own default is used |

It is used before any swap on a disk, at priority 100. While it is on, zswap is off and `vm.page-cluster` is
0. Stopping the service turns zswap back on and sets `vm.page-cluster` to 3.

### `/etc/kdos/update.conf`

Where updates come from, and how `kdos update install` installs. The file does not ship; create it to change
something. System Settings writes the last two keys.

| Key | Default | Means |
|---|---|---|
| `tree` | `https://github.com/kunaldawn/kdos/releases/latest/download` | Where `kdos-ports.tar.xz` and its `.sig` are. This does not move `binhost` or `image` |
| `binhost` | The release your ports tree names. Its copy on the boot medium or on a mounted KDOS stick or disk is used first | Where the prebuilt packages and their `kdos-update.idx` are |
| `image` | The latest KDOS release | Where the system image's signed index is |
| `carry` | — | A path each update copies from the running version into the new one, beyond what it always keeps. Write it relative to the root and repeat the line for more. Not under `/etc`, which is always kept |
| `install` | `prebuilt` | What `kdos update install` does without `--prebuilt` or `--source`. Discover ignores it and offers both |
| `build-deps` | `prebuilt` | For a source install, whether missing dependencies are downloaded or built (`source`) |

`tree`, `binhost` and `image` take an `https://` or `file:///` address, or a directory such as a USB stick. An
`http://` address fails. An image that was not built from a tagged release has no default `binhost`, so set
one to install prebuilt programs.

An environment variable can name each place too, and the order differs:

| Key | Looked up in this order |
|---|---|
| `tree` | `kdos update fetch --from`, `$KDOS_UPDATE_TREE`, this file, the default |
| `binhost` | This file, `$KDOS_UPDATE_BINHOST`, the default |
| `image` | `--from`, this file, `$KDOS_UPDATE_IMAGE`, the default |

Any value of `install` or `build-deps` but `prebuilt` and `source` makes `kdos update install` exit 2. What
arrives is checked against [`/etc/kdos/keys/`](#etckdoskeys). Data that both versions of the system share,
such as `/srv` and `/var/lib/postgres`, needs no `carry`: the list is `/usr/share/kdos/shared-data`, and
[Packaging](../03-architecture/packaging.md#what-the-arm-carries-into-the-slot) explains it.

### `/etc/kdos/keys/`

The public keys this machine trusts. Copy a `.pub` file in to trust its owner, and delete it to stop.

| Directory | Trusted for | Ships with |
|---|---|---|
| `/etc/kdos/keys/` | The release index, prebuilt packages and system images | `kdos-binhost.pub`, `kdos-release.pub` |
| `/etc/kdos/keys/packs/` | Application packs | `kdos-packs.pub` |
| `/etc/kdos/keys/tree/` | The ports tree `kdos update fetch` installs | `kdos-release.pub` |

Each directory is a separate policy. To trust packages from your own build machine:

```sh
kpkg keygen builder                    # on the machine that builds
sudo cp builder.pub /etc/kdos/keys/    # on every machine that should trust it
```

See [Signing and trust](../03-architecture/security-model.md#signing-and-trust).

### `/etc/sddm.conf.d/`

The login screen. SDDM reads the files in name order, and the last one to set a key wins. A change applies
when SDDM next starts.

| File | Sets |
|---|---|
| `00-kdos.conf` | The greeter on Wayland under `kwin_wayland`, its environment, the theme `kdos`, Wayland sessions only, accounts from UID 1000 to 60000, the last user and session remembered, Num Lock left alone. `InputMethod` is empty because KWin starts the on-screen keyboard |
| `kde_settings.conf` | The automatic login: `[Autologin]` `User`, `Session=plasma` and `Relogin` |

The Login Screen page of System Settings and the installer write `kde_settings.conf`. On the live medium it
names `kdos`. An installed machine has an `[Autologin]` group only if it logs in by itself. The installer
offers that with one account and an encrypted disk, and sets `Relogin=false`, so logging out shows the login
screen.

### `/etc/elogind/logind.conf.d/50-kdos.conf` and `sleep.conf.d/50-kdos.conf`

The lid, the power button and sleep. A change applies at the next boot.

| Key | Value | Means |
|---|---|---|
| `KillUserProcesses`, `RemoveIPC` | `no` | What you left running survives your logout |
| `DelegateSessionCgroups` | `yes` | You may manage your session's own cgroup, which box limits need |
| `HandleLidSwitch`, `HandleLidSwitchExternalPower` | `suspend` | Closing the lid suspends |
| `HandleLidSwitchDocked` | `ignore` | Unless an external screen is connected |
| `HandlePowerKey` | `poweroff` | The power button shuts down |
| `InhibitDelayMaxSec` | `5` | How long a program may hold up a suspend |
| `AllowHibernation` | `no` | Leave it. KDOS turns it on at boot, in `/run/elogind/sleep.conf.d/55-kdos-hibernate.conf`, where the next start can [wake the session](../03-architecture/boot-and-init.md#hibernation). Set here, a start may throw the session away |
| `AllowSuspendThenHibernate`, `AllowHybridSleep` | `no` | Not offered |
| `AllowSuspend` | Unset | A virtual machine with a virtio-gpu display is offered no Sleep, through `/run/elogind/sleep.conf.d/60-kdos-virtio-gpu.conf` |

These hold at the login screen and on a console. In a Plasma session, the Power Management page decides the
lid and the button.

### `/etc/turnstile/turnstiled.conf` and `/etc/kdos/user-services/`

The programs each account gets in the background, from its first login to its last logout. They are the
scripts in `/etc/kdos/user-services/`, run in name order:

| Script | Runs |
|---|---|
| `10_dbus` | The session bus, `$XDG_RUNTIME_DIR/bus` |
| `15_ssh-agent` | One `ssh-agent`, `$XDG_RUNTIME_DIR/ssh-agent.socket` |
| `20_pipewire`, `21_wireplumber`, `22_pipewire-pulse` | Sound |
| `25_mpd` | `mpd`, if it has a configuration file |
| `30_timers` | Your [timed jobs](#etckdostimersd-and-configkdostimersd) |
| `40_boxes` | Stops your boxes at the last logout |

```sh
service --user list
service --user disable NAME      # recorded in ~/.config/kdos/user-services.disabled
```

To keep your services running after you log out, run `loginctl enable-linger`.

### `/etc/nftables.conf`

The firewall, applied at boot before the network starts. Incoming traffic and forwarding are dropped unless
a rule allows them. Everything may go out.

Let in:

- answers to connections this machine made, and loopback
- ping and the ICMP messages IPv4 and IPv6 need
- local discovery: multicast DNS (UDP 5353), and NetBIOS and WS-Discovery answers
- `kdos share` from a private address (UDP 9999, TCP 9009 to 9013)
- DHCPv6 replies (UDP 546)
- DNS and DHCP from your own Wi-Fi hotspot, `10.42.0.0/16`, whose clients are also forwarded

Every `*.nft` file in `/etc/nftables.d` is read last. Put your rules in a file of your own there, and add them
to `table inet filter`: a table of your own would keep old rules after a reload.

| File | Written by | Does |
|---|---|---|
| `40-podman.nft` | KDOS | Lets root's podman networks out |
| `40-libvirt.nft` | The `libvirt` package | Lets its virtual networks out |
| `50-kdos-services.nft` | The Firewall page and `kdos-power firewall` | Opens the services you turned on. It is rewritten at each change |

```sh
sudo nft -c -f /etc/nftables.conf      # check
sudo service start nftables            # apply
```

A file with a mistake is refused whole, and the rules in force stay. At boot, where there are none yet, the
drop-ins are left out, and if the file itself is broken a minimal drop policy is loaded in its place. Both are
reported as `[FAIL]`. `service stop nftables` leaves the machine with no filter. Podman's and NetworkManager's
tables are never touched, and the firewall stays up through a shutdown.

See [The firewall](../02-user-guide/administration.md#the-firewall) to open a service.

### `/etc/fstab`

The filesystems mounted at boot. The installer writes your root, EFI partition and swap first. The shipped
lines follow: the kernel's own filesystems, and `/tmp` and `/run` in memory. Keep them.

`/tmp` must stay mode 1777, or no graphical program can start; `rcS` sets that too. Disks you plug in are
mounted by the desktop under `/run/media`, not from here.

### `/etc/inittab`

What `init` starts. It is read at boot, and again on `sudo telinit q`.

| Entry | Starts |
|---|---|
| `id` | Runlevel 3, the running system. `S` is single-user, `0` powers off, `6` restarts |
| `si` | `/etc/init.d/rcS`, which starts every enabled service |
| `~~` | Single-user: asks root's password and opens a shell. Leave the shell to go on to runlevel 3 |
| `1`, tty1 | `kdos-dm`, which runs the login screen. If SDDM is missing or exits three times in a minute, a password prompt takes its place |
| `2`, tty2 | A text login, the recovery console |
| `S0`, ttyS0 | A serial console. On the live medium it logs root in with no password. An installed system asks for a login |
| `ca` | Ctrl+Alt+Del restarts |
| `kc`, `k0` to `k5` | The steps of a shutdown, in order |
| `h0`, `h6` | Power off, restart |

A shutdown stops each service in reverse order, ends what is left, turns swap off, unmounts everything, and
tells a UPS to cut the power if its battery asked for the shutdown.

### `/etc/service.disabled/<name>`

A file here keeps a system service from starting at boot. Only its name counts:

```sh
sudo touch /etc/service.disabled/cups    # off from the next boot
sudo rm /etc/service.disabled/cups       # on again
```

The name is the script's in `/etc/init.d`, without the number and `.sh`: `42_networkmanager.sh` is
`networkmanager`. Nothing else starts a disabled service, the system bus included. Three markers do more:

- `sshd` ships, so the SSH server is off. `kdos-power firewall ssh on` removes the marker and opens the port.
- `chrony` is the *Set time automatically* switch.
- With `networkmanager` off, `dhcpcd` takes over DHCP.

### `/etc/locale.conf`, `/etc/keymap` and `/etc/kdos/xkb.conf`

The machine's language and keyboard. Change them with System Settings, `kdos locale` or `kdos keymap`.

| File | Holds | Used by |
|---|---|---|
| `/etc/locale.conf` | `NAME=value` lines without quotes. Ships `LANG=en_US.UTF-8` | The login screen and every session |
| `/etc/keymap` | The console keymap's name. Not shipped | The text consoles |
| `/boot/efi/EFI/kdos/keymap` | The same name, kept in step | The disk passphrase prompt |
| `/etc/kdos/xkb.conf` | `XKBMODEL`, `XKBLAYOUT`, `XKBVARIANT`, `XKBOPTIONS`. Ships empty, which follows `/etc/keymap` | The login screen |
| `/etc/xdg/kxkbrc` | The same layout for Plasma. Not shipped. Rewritten when the system layout changes, and removed when that is empty | Accounts with no layout of their own |

Your own layouts are in `~/.config/kxkbrc`, written by the Keyboard page. While it names a layout, a change of
the system's does not reach your session.

### `/etc/hostname`, `/etc/machine-info` and the time zone

Change them with System Settings, `kdos hostname` and `kdos timezone`.

- `/etc/hostname` is the machine's name. The `127.0.1.1` line of `/etc/hosts` must carry it too; the command
  writes both.
- `/etc/machine-info` holds the display name, icon and chassis.
- `/etc/localtime` is the time zone. `/etc/profile.d/20-timezone.sh` exports `TZ=:/etc/localtime`.

### `/etc/modprobe.d/kdos-regdom.conf`

The country whose Wi-Fi rules the radio follows: `options cfg80211 ieee80211_regdom=<CC>`. It is written from
your time zone whenever that is set, and removed for a zone with no country. It applies at the next boot.
`sudo iw reg set <CC>` changes the running radio.

### `/etc/kdos/autologin-xdg/`

Settings for an automatic login only, read before `/etc/xdg`. The installer makes it on a machine that logs in
by itself, with a `kscreenlockerrc` that says `LockOnStart=true`: the desktop then starts behind the lock
screen. Answer "no password after the disk passphrase" and it is not made. A login with a password never reads
it. On the live medium and in a virtual machine, the keys of `xdg-live` and `xdg-vm` win over it.

### `/etc/kpkg.conf`

Where [`kpkg`](glossary.md#kpkg) keeps its trees. An exported variable of the same name wins over the file,
and `KPKG_CONF` names another file. Write `NAME=value` with no space before the `=`: a line with one is
ignored. Every build's shell reads the file too, so a shell expression in it runs there.

| Key | Default | Means |
|---|---|---|
| `PORT_REPO` | `/ports/core /ports/src/system /ports/src/art /ports/src/desktop /ports/src/daemons` | Where ports are looked for, in order, eight at most |
| `SOURCE_DIR` | `/var/cache/kpkg/sources` | Downloaded sources |
| `PACKAGE_DIR` | `/var/cache/kpkg/packages` | Built packages |
| `WORK_DIR` | `/var/cache/kpkg/work` | Where a port is built |
| `PKGDB_DIR` | `/var/lib/kpkg/db` | The installed packages |
| `FACETS` | `run` on an installed system, `all` in the build | `run` leaves out a package's development and documentation files. `all` installs everything. The variable is `KPKG_FACETS` |

`kdos update install --dev` installs one package whole. The variables that change what `kpkg` does, such as
`KPKG_ROOT` and `KPKG_REQUIRE_SIG`, are not in the file; see
[Packaging](../03-architecture/packaging.md#kpkg).

### Other machine files

| Path | Does |
|---|---|
| `/etc/sysctl.conf` | KDOS's kernel settings for security and the network. It is applied after every `sysctl.d` file, so it wins |
| `/usr/lib/sysctl.d/10-kdos.conf` | Limits games, editors and builds run into: `vm.max_map_count` 1048576, `fs.inotify.max_user_instances` 1024, `fs.inotify.max_user_watches` 524288. To change one, use a later name, such as `/etc/sysctl.d/60-local.conf` |
| `/etc/security/limits.d/30-kdos.conf` | For every login: real-time priority 1, which KWin needs, and up to 524288 open files. A program still starts with 1024 and raises it itself. `rcS` gives every service the same limit |
| `/etc/udisks2/mount_options.conf` | How the desktop mounts disks. NTFS uses the kernel's `ntfs` driver with `windows_names` and `errors=remount-ro`, so a disk Windows left unfinished or hibernated opens read-only. It is read at each mount, and does not apply to `/etc/fstab` or `sudo mount` |
| `/etc/ld-musl-x86_64.path` | The library directories, one a line: `/usr/lib` and `/usr/lib64`. It replaces musl's default, so `/usr/local/lib` is not searched unless you add it. No `ldconfig` is needed |
| `/etc/hosts` | `localhost`, and `127.0.1.1` with the host name |
| `/etc/nsswitch.conf` | For glibc programs in boxes. musl ignores it |
| `/etc/shells` | The allowed login shells: `sh`, `bash`, `zsh` and `fish`. zsh and fish must be installed first |
| `/etc/issue` | The banner before a console login |
| `/etc/vtrgb` | The console's sixteen colours. `kdos theme` rewrites it, and a console takes it at its next login prompt |
| `/etc/modules-load.d/*.conf` | Kernel modules always loaded: `tun` and `overlay`, virtual machines' displays, the sensor drivers `nct6775`, `it87` and `drivetemp`, `i2c-dev`, and `ntsync` for Wine |
| `/etc/modprobe.d/kdos-sdr.conf` | Blacklists `dvb_usb_rtl28xxu`, so an RTL-SDR stick is a radio and not a TV tuner |
| `/etc/modprobe.d/kdos-am53c974.conf` | Blacklists `am53c974`, which panics this kernel on QEMU's emulated controller |
| `/etc/alsa/conf.d/99-kdos-pipewire.conf` | ALSA programs play through PipeWire. `KDOS_ALSA_DEFAULT=kdos_card aplay x.wav` goes straight to the card |
| `/etc/default/pcscd` | Options for the smart-card service: `PCSCD_ARGS`, `PCSCLITE_FILTER_IGNORE_READER_NAMES` (readers to hide, `:` between them), `PCSCLITE_FILTER_EXTEND_READER_NAMES`, `PCSCLITE_HP_DROPDIR`. Apply with `sudo service restart pcscd` |
| `/etc/default/useradd` | `GROUPS=audio` for every new account, and `CREATE_MAIL_SPOOL=no`. `-G` replaces the group list and does not add to it |
| `/etc/pipewire/pipewire.conf.d/99-kdos-vm.conf` | Larger sound buffers, in a virtual machine only: 4096 at least, 8192 at most |
| `/etc/samba/smb.conf` | Dolphin's shares, 100 at most, kept in `/var/lib/samba/usershares`. `smbd` starts once an account is in `sambashare` or a share exists. Other machines reach it only with the firewall's `smb` open |
| `/etc/polkit-1/rules.d/50-kdos.rules` | What `wheel` may do at the desktop with no password. See the [security model](../03-architecture/security-model.md) |
| `/etc/udev/rules.d/70-kdos-*.rules` | Which group may use a device. See [the device groups](../02-user-guide/administration.md#the-device-groups-and-the-udev-rules) |

## Shipped configuration for third-party software

KDOS sets up these terminal programs and applications. The files are copied from `/etc/skel` into a new home
and are yours to edit, except the generated ones. Some of the programs are not on the installation medium;
their files wait for `sudo kdos update install <port>`.

| Path | For |
|---|---|
| `~/.config/btop/btop.conf`, `~/.config/tmux/tmux.conf`, `~/.config/lf/lfrc`, `~/.config/lf/preview`, `~/.config/fastfetch/config.jsonc` | `btop`, `tmux`, `lf`, `fastfetch` |
| `~/.config/bat/config`, `~/.config/micro/settings.json`, `~/.config/nvim/init.vim` | `bat`, `micro`, `neovim`: each selects its KDOS colours |
| `~/.config/git/config` | `delta` as git's pager, and its colours |
| `~/.config/newsboat/config` | The feed reader, and its colours |
| `~/.config/starship.toml` | The shell prompt. The block of colours between its markers is generated, and the rest is yours |
| `~/.config/GIMP/3.0/gimprc` | GIMP's system theme |
| `~/.config/keepassxc/keepassxc.ini` | KeePassXC's `classic` theme, which follows the accent |
| `~/.config/vlc/vlcrc` | No first-run privacy question, and nothing fetched about your media |
| `~/.config/tealdeer/config.toml` | `tldr` reads the pages in `/usr/share/tldr`. `tldr --update` needs a `cache_dir` you can write |
| `~/.config/fcitx5/profile` | Your input methods, written at the first login from the system's layout: Pinyin, Anthy and Hangul, and Hindi and Tamil on a machine set up for India. An existing one is never rewritten |
| `~/.config/mimeapps.list` | Your own default applications. See below |
| `/etc/yt-dlp/config` | Uses `quickjs` for YouTube's JavaScript, for `yt-dlp` and the players built on it. Without it most videos do not play. A `~/.config/yt-dlp/config` of your own adds to it |
| `~/.bashrc`, `~/.bash_profile` | bash. They read `/etc/bash.bashrc` |
| `~/.hushlogin` | Empty. It stops `login` printing a second banner |

For helix, write `theme = "kdos"` in its `config.toml` to use the generated colours. Nothing selects them for
you.

### Default handlers

Which application opens a file type is read from these lists, first to last. The *Open With* dialog writes
your own:

| Path | Whose |
|---|---|
| `~/.config/kde-mimeapps.list`, `~/.config/mimeapps.list` | Yours |
| `/etc/xdg/kde-mimeapps.list`, `/etc/xdg/mimeapps.list` | The administrator's |
| `/usr/share/kdos/xdg/kde-mimeapps.list` | KDOS's |

In each, the `[Default Applications]` section decides. A line may name several applications, best first, and
one that is not installed is skipped. `xdg-open` and boxed applications follow the same lists.

Write `[Added Associations]` and `[Removed Associations]` only in a file named `mimeapps.list`. They are
ignored in a `kde-mimeapps.list`. Which application opens what is in
[Applications](../02-user-guide/applications.md).

### Midnight Commander

| Path | Holds |
|---|---|
| `~/.config/mc/ini` | How `mc` behaves: the KDOS skin, `F3` views inside `mc`, `F4` opens `$EDITOR`, no question on exit |
| `~/.config/mc/mc.ext.ini` | What `Enter` does to a file. It replaces the system's list whole. A file it does not name opens in the desktop's application |
| `~/.config/mc/menu` | The `F2` menu |

In `ini`, behaviour goes under `[Midnight-Commander]` and the layout under `[Layout]`. A key under the wrong
header is ignored without a word.

### Shell environment

To set a variable of your own, use `~/.bashrc` for the shell, or a script in
`~/.config/plasma-workspace/env/` for every program Plasma starts.

A login shell reads `/etc/profile` and then every `/etc/profile.d/*.sh`, and the Plasma session starts from
one:

| Path | Sets |
|---|---|
| `/etc/profile` | `PATH=/usr/local/bin:/usr/bin:/usr/sbin:/bin:/sbin`, `PKG_CONFIG_PATH`, and `LANG`, `TERM`, `LINES`, `COLUMNS`, `USER`, `LOGNAME` and `HOME` when they are unset |
| `00locale.sh` | `MUSL_LOCPATH`, for translated messages |
| `10-wayland.sh` | The `XDG_*` directories and `DBUS_SESSION_BUS_ADDRESS`, `XDG_CURRENT_DESKTOP=KDE`, `~/.local/bin` and `/usr/games` on `PATH`, Wayland for each toolkit (`QT_QPA_PLATFORM`, `MOZ_ENABLE_WAYLAND`, `SDL_VIDEODRIVER`, `CLUTTER_BACKEND`), `QT_QPA_PLATFORMTHEME=kde` and `GTK_USE_PORTAL=1`. `GDK_BACKEND` is left unset |
| `20-lesspipe.sh` | `LESSOPEN` and `LESS=-R` |
| `20-timezone.sh` | `TZ`. Written when the time zone is set |
| `30-kdos-colors.sh` | The accent in `FZF_DEFAULT_OPTS` |
| `30-open.sh` | `BROWSER=xdg-open` |
| `40-plocate.sh` | `LOCATE_PATH`, your own file index |
| `45-mpd.sh` | `MPD_HOST`, your `mpd`'s socket |
| `50-ssh-agent.sh` | `SSH_AUTH_SOCK`, your one `ssh-agent` |
| `50-opencl.sh` | `RUSTICL_ENABLE=iris,radeonsi`. Without it no OpenCL program finds a device |
| `50-sfeed.sh` | `SFEED_YANKER`, so `sfeed_curses` copies to the clipboard |
| `podman-docker.sh` | `DOCKER_HOST`, podman's API socket |
| `flatpak.sh` | Flatpak's launchers in `XDG_DATA_DIRS` |
| `bash_completion.sh`, `gawk.sh`, `vte.sh` | Completion, and helper functions |
| `Z97-byobu.sh` | Starts `byobu` at login, if `LC_BYOBU=1` or `/etc/byobu/autolaunch` exists |

`PATH`, `MUSL_LOCPATH`, `LOCATE_PATH`, the toolkit variables and the platform theme are set whatever you
exported before. The others keep your value.

**Every interactive bash** reads `/etc/bash.bashrc`:

| What | Value |
|---|---|
| History | `HISTSIZE=50000`, `HISTFILESIZE=100000`, `HISTCONTROL=ignoreboth:erasedups`, with the time, saved after each command. `HISTIGNORE` leaves out `ls`, `cd`, `pwd`, `exit` and the like |
| Shell options | `histappend`, `checkwinsize`, `cmdhist`, `autocd`, `cdspell`, `dirspell` |
| Aliases | `cp`, `mv` and `rm` ask before they overwrite or delete. `ls`, `ll`, `la`, `lt` and `l` use `eza`, `cat` uses `bat`, `top` uses `btop`, when installed. Run `alias` for all of them |
| Prompt | `starship` when installed |
| `EDITOR`, `VISUAL` | `nvim` when installed, whatever you exported. Otherwise yours, else `nano` |
| `MANPAGER`, `BAT_THEME` | `bat` when installed, in the theme `ansi` |
| `FZF_DEFAULT_OPTS`, `FZF_DEFAULT_COMMAND` | A fixed green colour set, which replaces yours and the accent's in every shell after the login one, and `fd` as the source when installed. `Ctrl+T` and `Alt+C` work too |
| `GPG_TTY` | This terminal, where a passphrase is asked without a display |
| `j`, `lfcd` | `zoxide`'s jump, and `lf` that leaves you in its last directory |
| `Ctrl+R` | `atuin`'s history search. atuin records every command, even one typed after a space |

zsh and fish read `/etc/profile` at login too, through `/etc/zsh/zprofile` and
`/etc/fish/conf.d/kdos-profile.fish`, and both use `atuin` when it is installed. A file of the same name in `~/.config/fish/conf.d` replaces fish's.

These system-wide files come from packages:

| Path | Does |
|---|---|
| `/etc/sudoers.d/00-sudo` | `wheel` may run anything. `secure_path` is `/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin`. `EDITOR`, `VISUAL` and `SUDO_EDITOR` are kept, for `sudoedit` |
| `/etc/resolv.conf` | The DNS servers, written by `resolvconf` for NetworkManager, `dhcpcd` and `wg-quick`. Keep its first line, `# Generated by resolvconf`: without it, `resolvconf` refuses to write the file again |
| `/etc/resolvconf.conf` | `resolvconf`'s settings |
| `/usr/lib/NetworkManager/conf.d/10-kdos-dns.conf` | `dns=dnsmasq`: a local DNS cache on `127.0.0.1`. A file of the same name in `/etc/NetworkManager/conf.d` overrides it |
| `/etc/NetworkManager/dnsmasq.d/kdos-mdns.conf` | Sends `.local` names to [`kdos-mdnsd`](../04-programs/daemons.md#kdos-mdnsd) |
| `/etc/NetworkManager/conf.d/50-kdos-encrypted-dns.conf`, `/etc/kdos/encrypted-dns.toml` | [Encrypted DNS](../02-user-guide/administration.md#encrypted-dns), while it is on. System Settings writes them and replaces your edits |
| `/usr/share/kdos/dns-providers` | The services that page offers |
| `/usr/lib/NetworkManager/conf.d/20-kdos-connectivity.conf` | The check for a network's sign-in page, off. The live medium turns it on |
| `/usr/lib/udev/rules.d/79-kdos-net-name.rules` | Keeps a name such as `eth0` for a [network interface](../02-user-guide/administration.md#network-interface-names) that would otherwise be named after its address |
| `/etc/gitconfig` | Turns on Git LFS |
| `/etc/nanorc` | Syntax colours for `nano` |
| `/usr/share/tor/tor-service-defaults-torrc` | Tor's defaults. Create `/etc/tor/torrc` to start the service and to override them |

### Containers

`podman`, `buildah` and `skopeo` all read `/etc/containers`:

| Path | Sets |
|---|---|
| `containers.conf` | `cgroupfs`, `crun`, `netavark` with nftables, and `pasta` for a rootless container's network |
| `storage.conf` | The overlay driver through `fuse-overlayfs`. Your store is `~/.local/share/containers/storage`, and root's `/var/lib/containers/storage`. Do not set `graphroot` or `runroot` here: rootless podman would try to write root's store and fail. See [Storage drivers](../04-programs/kdos-appbox.md#storage-drivers) |
| `registries.conf` | A short image name is looked up at `docker.io` |
| `policy.json` | Any image is accepted, with no signature checked. Without this file no image can be pulled |

**The API socket.** Nothing serves `$XDG_RUNTIME_DIR/podman/podman.sock` until a program asks. The
*Containers* menu entries start it, through `kdos-podman-api`. At a prompt, do the same:

```sh
kdos-podman-api lazydocker
kdos-podman-api podman-tui
```

It stops after five minutes with no client. A default connection you made with `podman system connection`
is used instead.

**Compose files** run with `podman compose`, after `sudo kdos update install podman-compose`. There is no port
of `docker-compose`.

### Mail, calendar and contacts

None of these ships with an account. [Administration](../02-user-guide/administration.md#mail) sets one up.

| Path | For |
|---|---|
| `~/.mbsyncrc` | Fetching mail with `mbsync`. Mode 600. Blank lines separate its sections, so keep them |
| `~/.msmtprc` | Sending mail with `msmtp`, which is also `sendmail`. Mode 600: a file with a `password` line others can read is refused. `passwordeval` avoids storing it |
| `~/.config/notmuch/default/config`, and `hooks/` beside it | The mail index over `~/Mail`. `notmuch new` fetches first, and stops if that fails |
| `~/.config/khal/config` | The calendar. Each directory in `~/.local/share/calendars` is one, and `personal` ships. khal does not start with no `[calendars]` section |
| `~/.config/vdirsyncer/config` | Syncing calendars and contacts. With no pair configured it does nothing and exits 0. Choose `conflict_resolution` yourself: there is no safe default |
| `~/.config/khard/khard.conf` | Contacts, in `~/.local/share/addressbooks/personal`. An empty book prints `Found no contacts` and exits 1 |
| `~/.config/aerc/aerc.conf` | The mail client. Its `[filters]` say how each part of a message is shown, and replace aerc's own whole |
| `~/.config/aerc/accounts.conf` | Not shipped. aerc's first-run wizard writes it, at mode 600, and aerc refuses one others can read |
| `~/.config/aerc/binds.conf` | Not shipped. aerc has no keys but the ones its file names, so a file of yours must be complete |

### Speech-to-text models

Dolphin's *Transcribe* and `kdos speech transcribe` need a program and a model. Neither is on the medium:

```sh
sudo kdos update install whisper.cpp
kdos speech list                       # the models, from about 32 MB to 3.1 GB
kdos speech get base.en                # into your home; base.en is the default
```

`.en` models know only English, and `-q5_1` ones are smaller copies. To install `base.en` for every account
instead, use `sudo kdos update install whisper-model-base-en`. Each download is checked against a checksum
KDOS carries.

There is no configuration key. The first model found is used:

1. `$KDOS_WHISPER_MODEL`, one file. If it is set, nothing else is searched, even if the file is missing.
2. `~/.local/share/whisper.cpp/models/`
3. `/usr/share/whisper.cpp/models/`

In a directory the file must be named `ggml-*.bin`, and the first by name wins. See
[`kdos speech`](../04-programs/kdos-command.md#kdos-speech).

### `~/.baresip/config`

`baresip`, a SIP phone you add with `sudo kdos update install baresip`, writes this on its first run and never
again. A commented module line loads nothing.

Sound goes through PipeWire. The Opus, H.264, VP8 and VP9 codecs are on, and so is the display. **The camera
is off**: uncomment `v4l2.so` to send yours, which is `/dev/video0` unless you change `video_source`.
`sndfile.so` records calls. Do not uncomment a module that is not installed, such as `x11.so`: baresip then
fails to start.

## Generated files you should not edit

`kdos theme` rewrites these whenever the accent changes, and your edits are lost:

| Path | Read by |
|---|---|
| `~/.config/kdos/ls-colors`, `~/.config/kdos/fzf-colors` | `ls` and `fzf` |
| `~/.config/btop/themes/kdos.theme` | `btop` |
| `~/.config/tmux/themes/kdos.conf` | `tmux` |
| `~/.config/bat/themes/kdos.tmTheme` | `bat` |
| `~/.config/micro/colorschemes/kdos.micro` | `micro` |
| `~/.config/nvim/colors/kdos.vim` | `neovim` |
| `~/.config/helix/themes/kdos.toml` | `helix` |
| `~/.config/git/kdos-delta` | `delta` |
| `~/.config/newsboat/kdos-colors` | `newsboat` |
| `~/.config/aerc/stylesets/kdos` | `aerc` |
| `~/.config/yazi/theme.toml` | `yazi` |
| `~/.local/share/mc/skins/kdos.ini` | Midnight Commander |
| The colours in `~/.config/starship.toml`, and `skin` in `~/.config/mc/ini` | The rest of both files is yours |
| The colours, style, icons and fonts in `~/.config/qt5ct/qt5ct.conf` | Qt 5 programs, while it names a KDOS palette or none. Your other settings stay |

`kdos theme --audit` names any that differ from what this machine's palette produces. A wallpaper or a Konsole
profile you chose yourself is never changed. See [Theming](../02-user-guide/theming.md).

## See also

- [Administration](../02-user-guide/administration.md) — these files in the jobs they belong to
- [Theming](../02-user-guide/theming.md) — the accents and what a change of accent reaches
- [kdos-appbox](../04-programs/kdos-appbox.md) — box profiles in full
- [The `kdos` command](../04-programs/kdos-command.md) — the commands that write many of these files
- [Packaging](../03-architecture/packaging.md) — `kpkg`, the binhost and the ports tree
- [Filesystem and IPC](filesystem-and-ipc.md) — the paths, sockets and bus names these files mention
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#configuration) — plain files beside other systems'
  ways of configuring

<!-- book-nav -->
---

*Part VI — Reference, chapter 40.* Previous: [39. Command index](command-index.md) · [Contents](../README.md) · Next: [41. Filesystem and IPC](filesystem-and-ipc.md)
