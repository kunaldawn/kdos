# Configuration

This chapter is for anyone who wants to change how the desktop looks or behaves, and for whoever
administers the machine. A configuration file is a text file that a program reads to learn its
settings. This chapter lists:

- every configuration file on a KDOS system that a person may edit, every key in each one, its
  default, and when a change takes effect;
- the defaults KDOS gives Plasma and the other KDE programs;
- the files the image ships for third-party programs;
- the environment a login sets;
- the generated files that must not be edited.

It is a reference. The chapters on [the session](../03-architecture/session.md) and
[administration](../02-user-guide/administration.md) explain the same files in the context of the
jobs they belong to.

There is no settings database. The program that acts on one of KDOS's own files reads that file
directly, so the file *is* the setting. Plasma and the KDE applications keep their settings in
[KConfig](glossary.md#kconfig) files, which are plain INI files under `~/.config`. System Settings
writes those same files, so you get the same result whether you use System Settings, edit a file
by hand, or run the command `kwriteconfig6`.

**How to use this page.** Find the file in the contents below, or search for the key. Each section
says who reads the file, what every key does, and when an edit starts to count. Read
[Where configuration lives](#where-configuration-lives) and
[When a change takes effect](#when-a-change-takes-effect) first, because every table afterwards
uses their terms. For the paths, sockets and bus names these files mention, see
[Filesystem and IPC](filesystem-and-ipc.md). Terms such as *accent*, *desk*, *box* and *pack* are
defined in the [Glossary](glossary.md).

## Where configuration lives

The place a file sits tells you who owns it and whether your edit will last. KDOS has five tiers:

| Tier | Path | Belongs to |
|---|---|---|
| Machine | `/etc/kdos/`, `/etc/`, `/etc/xdg/` | The administrator |
| Distribution defaults | `/usr/share/kdos/xdg/`, with the overlays `/usr/share/kdos/xdg-vm/` and `/usr/share/kdos/xdg-live/` | The image. An update replaces them, so change a default by writing the same key in `/etc/xdg` or in your own file |
| Per user | `~/.config/kdos/`, `~/.config/kdosrc`, and the KConfig files of Plasma and the KDE programs (`~/.config/kwinrc`, `~/.config/kdeglobals` and the rest) | You |
| Per user, generated | The terminal programs' colour files listed under [Generated files you should not edit](#generated-files-you-should-not-edit) | `kdos theme`. Edits are overwritten |
| State, not configuration | `~/.local/state/kdos/`, `~/.cache/kdos/`, `/var/lib/kdos/` | The programs that write them |

A new account's home directory is filled from `/etc/skel`. Editing a file there changes the
defaults for accounts created afterwards and leaves existing accounts alone.

**How a KDE setting is found.** A KDE program looks for a KConfig file by its name in every
directory on `XDG_CONFIG_HOME` and `XDG_CONFIG_DIRS`, the two environment variables that list
where configuration is kept. It merges the files it finds key by key, and the first directory
that has a key wins. A KDOS session's order is:

1. `~/.config` — what you, System Settings and `kdos` write
2. `/usr/share/kdos/xdg-live` — on the live medium only
3. `/usr/share/kdos/xdg-vm` — in a virtual machine only
4. `/etc/xdg` — the administrator's
5. `/usr/share/kdos/xdg` — KDOS's defaults

Three details complete the picture:

- Plasma also puts `~/.config/kdedefaults` in front of the system directories. Plasma writes that
  directory when a global theme is applied.
- `/etc/profile.d/10-wayland.sh` appends `/usr/share/kdos/xdg` to every login and puts
  `~/.config/kdedefaults` in front, so a console reads the global theme the desktop wears. For the session
  that [SDDM](glossary.md#sddm), the login screen's program, starts, `kdos_session_xdg_dirs` in
  `/usr/local/lib/kdos/session-common.sh` adds `/etc/xdg` when missing and the two overlays where
  they apply.
- A key marked `[$i]` in a system file is locked: nothing later in the order can change it.

Where a program honours `$XDG_CONFIG_HOME`, `~/.config` below means that directory. Two files are
always looked up under `$HOME/.config` whatever that variable says: box profiles and `kdos/a11y`.

## When a change takes effect

An edit does not always count the moment you save the file. Some programs watch their file, and
others read it only when they start. Where a key table has an *Applies* column, it uses one of
these words. The other tables say in prose when a change counts.

| Word | Meaning |
|---|---|
| immediate | At once: the program watches the file, or the command that writes it tells the program |
| next start | The next time that program starts |
| next login | Read once per session |
| create time | When a box is created. A running box keeps what it was created with |
| boot | Read once during startup |
| next launch | The next time an application in that box is launched |
| next collection | The next `kdos-box gc` pass |
| — | Recorded only; nothing acts on the key |

A KDE program reads its KConfig files when it starts, and most watch them while they run.
[KWin](glossary.md#kwin), the program that puts every window on the screen, and Plasma pick up a
hand edit of their own files on a reconfigure. For KWin, the command
`qdbus6 org.kde.KWin /KWin reconfigure` asks for one. For the rest, log out and in. A change made
through System Settings or through `kdos` is announced to the running programs as it is made.

## File format

Most KDOS configuration files hold one `key = value` per line. The few that do not (`favorites`,
`timers.d`, and the files whose presence alone is the setting) show their format in their own
section.

These rules apply to the `key = value` files:

- A line whose first non-blank character is `#` is a comment.
- The files are *parsed, never sourced*. The program reads each line as data and does not run it
  as a script, so there is no shell, no command substitution and no variable expansion.
- A `#` after a value is part of the value, not a comment. The exception is `backup.conf`, where a
  `#` anywhere on a line starts a comment, so a path there cannot contain `#`.

Where a key takes yes or no, `yes`, `true`, `on` and `1` mean yes, and `no`, `false`, `off` and `0`
mean no, in lower case. Box profiles and sandbox profiles report a key they do not recognise, by
name, on standard error, the stream a program prints its error messages to.

KDOS files that belong to a KDE program (`kdosrc`, `kdos/phosphor`, the files under
`/usr/share/kdos/xdg`) are KConfig files. A KConfig file has `[Group]` headers, `Key=value` lines
with no spaces round the `=`, and `[Group][Subgroup]` for nested groups.

---

## The desktop

### `~/.config/kdos/accent`

This file records which [accent](glossary.md#accent), one of KDOS's eight colour palettes, is in
force. It holds one word: `phosphor`, `amber`, `ice`, `bone`, `norton`, `borland`, `perfect` or
`paper`.

Change the accent with `kdos theme <accent>` and leave this file alone. The word is what
`kdos theme` compares against when it decides which files still name a KDOS default. An accent
changed here alone leaves Plasma, the boot menu and the terminal programs in the old one. See
[`kdos theme`](../04-programs/kdos-command.md#kdos-theme) and [Theming](../02-user-guide/theming.md).

Three things write the file:

- `kdos theme <accent>` writes it. `kdos theme` with no argument prints it.
- The `kded-kdos` module writes it through `kdos theme --from-plasma` when you pick a KDOS global
  theme in System Settings. The module runs inside [kded](glossary.md#kded), the KDE daemon that
  hosts small session modules.
- An account's first login writes it through `kdos theme --from-plasma --account`. That brings
  only that account into step, and leaves `/etc/kdos/accent` and the boot menu, splash and login
  screen alone. `kded-kdos` knows a first login by the absence of
  `$XDG_STATE_HOME/kdos/accent-synced`, which is written at that login.

Where the starting value comes from:

- The image's `/etc/skel` carries the file with the default accent, `bone`.
- The installer's [Theme step](../04-programs/kinstall.md#the-install-steps) re-seeds `/etc/skel`
  and the new account's home with the accent chosen at installation (`kdos theme --account`), so
  every account made later starts in it.
- A home without the file means `bone`.

### `~/.config/kdos/phosphor`

This file belongs to [Phosphor mode](glossary.md#phosphor-mode). It holds the mode's own state
and a record of what switching it on changed, so that switching it off can put everything back.
`kdos phosphor` writes it. It is a KConfig file with up to four groups:

| Group | Holds |
|---|---|
| `[Settings]` | Options that outlast the mode, such as `Terminus`: `kdos phosphor terminus on\|off` records it whether the mode is on or off |
| `[State]` | `On=true` while the mode is on, and `PreviousAccent`, the accent it replaced |
| `[Saved]` | The value each key the mode changed had in your own file before it changed it |
| `[Unset]` | The name of each key the mode set that your own file did not have |

`kdos phosphor off` writes every `[Saved]` value back, removes every `[Unset]` key, and clears
`[State]`. Switching the mode off therefore returns your files to what they were, key for key.
The file itself stays, holding `[Settings]`.

Leave the file alone while the mode is on, because a wrong `[Saved]` value is what `off` would
write back. See [`kdos phosphor`](../04-programs/kdos-command.md#kdos-phosphor).

The mode changes these settings:

- KWin's keys in `kwinrc`: under `[Plugins]`, `kdos_crtEnabled`, `kdos_unfoldEnabled`,
  `kdos_loginEnabled` and `kdos_quitEnabled`, with `loginEnabled` and `sessionquitEnabled` off so
  that the KDOS motion replaces KWin's own; and the effect's settings under `[Effect-kdos_crt]`.
- The accent.
- With the Terminus option, the fixed-width font in `kdeglobals` and the Konsole profile.

### `~/.config/kdosrc`

This is KDOS's own KConfig file. It holds the settings that belong to the desktop as a whole
rather than to one program. A [desk](glossary.md#desk) is one of the three panel layouts KDOS
offers.

| Group | Key | Means |
|---|---|---|
| `[Desk]` | `Layout` | The desk in force: `kdos`, `dock` or `tiling`. `kdos desk <name>` and the Welcome Center's desk page write it |
| `[Desk]` | `LaidOut` | When a desk was last laid out, in seconds since 1970, written by the desk's layout script |
| `[Desk]` | `LaidOutPanels` | A SHA-256 fingerprint of the panels as the desk laid them out: each panel's place and alignment, its widgets in order, Start's icon and label, the task manager's pinned launchers and each meter's face. `kdos desk status` compares it with the panels as they are now, to tell whether you have rearranged them since. `kdos desk` writes it after a layout, or the first `kdos desk status` after the first login's layout does. A desk whose Start has no icon, whose task manager has no launchers or whose meter has no face is not recorded, and `status` reports it as arranged by you |

`/usr/share/kdos/xdg/kdosrc` does not exist. A system default would go in `/etc/xdg/kdosrc`.

Before `kdos desk` replaces the panels it copies them to two places:

- `~/.config/kdos/desk-undo/`, which `kdos desk undo` restores;
- a dated directory under `~/.local/share/kdos/desk-backup/`, which nothing ever removes.

See [`kdos desk`](../04-programs/kdos-command.md#kdos-desk).

### `~/.config/kdos/favorites`

This file does two jobs. It names the [boxes](glossary.md#box) that are started ahead of time at
login, and it gives applications the two-letter codes that the KDOS runner offers in KRunner, Plasma's search and
command launcher.

Each line holds one desktop-entry identifier or a box's name. A desktop-entry identifier is the
entry's file name under `/usr/share/applications` or `~/.local/share/applications`, without
`.desktop`. Blank lines and lines starting with `#` are skipped. The file ships with four rows:

```
org.kde.konsole code=TE
org.kde.dolphin code=FM
firefox-esr code=FF
org.kde.kate
```

**Warm-up.** At every login, before Plasma starts, `kdos-appbox warmup` starts the box behind each
line, with its bus proxy, the program that forwards to the session bus only what the box is
allowed. The first launch of the session then finds the box running and does not wait for a cold
start.

- A boxed application's launcher id names its box. The id is `app.<id>`, or `app.<id>.<launcher>`
  for a pack with several launchers. A box's name names its box too.
- A host application's id names no box and is skipped.
- At most eight boxes are started, in the order listed.
- A box that stays idle past its profile's `autostop` is stopped again by `kdos-box gc`.

**Two-letter codes.** A line may carry `code=XX`, two letters or digits. Typing those two letters
alone in KRunner offers that entry first, through the KDOS runner. The runner reads your file. When
you have none, it reads the first `kdos/favorites` along `XDG_CONFIG_DIRS`. It takes at most 64
lines, and it silently skips a line whose application is not installed.

Every reader takes the first word of a line as the identifier and ignores anything after it but a
`code=` word.

The panel's pinned launchers are Plasma's own (right-click a task, then *Pin to Task Manager*) and
are not read from here. The desks pin the same applications this file ships with, so a fresh
account whose pinned application is boxed starts that box warm.

### `/etc/kdos/menu.conf`, merged under `~/.config/kdos/menu.conf`

These two files define routes. A *route* is a stable name for a place in the system, such as
`setup.network`, that a script, a document or another program can refer to. For example,
`kdos menu summon setup.network` opens the network settings, and it keeps working when a shortcut
is rebound or a settings page moves. Typing a route's name in KRunner offers it through the KDOS
runner.

Each line holds one `route = command`:

```
setup.network      = systemsettings kcm_networkmanagement
style.font         = systemsettings kcm_fonts
toggle.night       = kdos toggle night-light
```

The name is `verb.noun`. The verb describes what you are doing, not which program does it: someone
looking for Wi-Fi is setting something up, whichever page owns it. The system file ships 35 routes
under eight verbs: `setup` (10), `system` (9), `style` (4), `capture` (4), `toggle` (3),
`learn` (2), `share` (2) and `about` (1):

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

The command is split on spaces and run without a shell. There is no quoting, so a route cannot
become a way to run arbitrary shell code from a file you own.

The system file is read first and yours second:

- A route named in both takes your value.
- A route only in yours is added.
- Routes cannot be deleted, so a name a script depends on keeps resolving.
- A key beginning `@` is skipped.

### The switches `kdos toggle` sets

`kdos toggle` turns four desktop switches on and off from the command line. It keeps no state of
its own. Each switch is the setting that the Plasma control for it writes, so the applet shows what
`kdos toggle` set, and a click there undoes it.

| Toggle | Where the state is |
|---|---|
| `stay-awake` | An inhibition of sleep and of the screen locker, held by a `kdos` process for as long as the switch is on; its pid is in `$XDG_RUNTIME_DIR/kdos/stay-awake.pid`, and the battery applet lists it as blocking |
| `night-light` | `~/.config/kwinrc`, `[NightColor]` `Active`, which KWin watches, with `Mode=Constant` written on the way on so it warms at once and all day; `Active=false` to switch it off |
| `dnd` | `~/.config/plasmanotifyrc`, `[DoNotDisturb]` `Until`, set far ahead; deleted to switch it off |
| `reduced-motion` | `~/.config/kdeglobals`, `[KDE]` `AnimationDurationFactor=0`; deleted to switch it off, so the shipped factor applies again |

`kdos toggle` lists them, `kdos toggle <name>` flips one, and `kdos toggle <name> on|off` sets it.
The routes `toggle.night`, `toggle.quiet` and `toggle.awake` do the same. See
[`kdos toggle`](../04-programs/kdos-command.md#kdos-toggle).

### `~/.config/kdos/backup.conf`

This file says what `kdos backup run` copies with [restic](https://restic.net), a backup program,
and where it copies it to.

- `include` and `exclude` may repeat, up to eight of each. Any other key repeated keeps its last
  value.
- The paths become separate arguments, so a directory with a space in its name stays one path.
- An `exclude` is a restic pattern and is passed as written: `*.iso` excludes every ISO image.

| Key | Default | Means |
|---|---|---|
| `repo` | — | The restic repository |
| `password-file` | `~/.config/kdos/backup.pass` | The file holding the repository's password |
| `include` | — | A directory to back up. Repeatable, eight at most |
| `exclude` | — | A pattern to leave out. Repeatable, eight at most |

The file ships with every line commented out, because the first run over a home directory can take
hours and should be a choice. Every snapshot it makes is tagged `kdos`.

To set it up:

1. Create the repository: `restic -r <repo> init`. It asks for a password twice.
2. Put that password alone in `~/.config/kdos/backup.pass` and make it mode 0600
   (`chmod 600 ~/.config/kdos/backup.pass`). `kdos backup run` refuses to run while the file
   grants its group or other users any access at all.
3. Uncomment `repo` and the `include`/`exclude` lines you want.
4. Run `kdos backup run`, or uncomment the nightly line described in the next section.

**Kup.** The Backups page of System Settings is Kup, and it may use the same repository. Kup keeps
its plans in `~/.config/kuprc`. A plan with `[Plan/N]` `Backup type=2` is a restic plan, with
`Restic use password file`, `Restic password file` and `Restic forget` beside it. Kup's own pruning
forgets only the snapshots it tagged `kup`, so neither ever removes the other's.

### `/etc/kdos/timers.d/` and `~/.config/kdos/timers.d/`

These directories hold periodic jobs: commands that run at set times, such as a nightly backup.
Each `*.timer` file holds one job per line:

```
NAME  TIMESPEC...  --  COMMAND...
```

`NAME` names the job. `TIMESPEC` says when it runs, and is the options of
[`snooze`](https://github.com/leahneukirchen/snooze), unchanged: `-H 9 -M 0` for nine in the
morning, `-d /2` for every second day. `snooze` is the program that waits for the time, and
`snooze(1)`, its manual page, is the full reference. `--` marks where the timespec ends and the
command begins.

The command is an argument vector, a plain list of words: no pipe, no redirection, no `&&`. That is
what lets the file be parsed rather than run as a script. It also means an argument cannot contain
a space. The line is split into words and never unquoted, so `-- kdos notify "Good morning"`
reaches the command as `"Good` and `morning"`. A program that needs a sentence reads it from a
file. `kdos remind` writes its message as its timer file's first comment line for this reason.

**Missed runs.** `-s SLACK` lets a job run late. A machine asleep at the slot runs the job once
when it wakes, if that is within the slack. The slack does not cover a machine that was switched
off, because a `snooze` started at boot looks for the next slot from that moment. `-t FILE` makes
it look from that file's modification time instead, and the slack then covers the gap.

There are three tables, a table being one directory of timer files. They differ in when a job can
fire:

| Table | Started by | Fires |
|---|---|---|
| `/etc/kdos/timers.d/` | The system supervisor, at boot (`/etc/init.d/18_timers.sh`), as root | Every occurrence, whether or not anybody is logged in |
| `/etc/kdos/user-services/timers.d/` | The `timers` user service, for every user | From a user's first login, on any console, over SSH or in Plasma, to the last logout |
| `~/.config/kdos/timers.d/` | The `timers` user service, for you | The same; `kdos remind` writes its reminders here |

Choose the table by who must be there. A job that must run on a machine nobody has logged into
goes in the system table. A job that writes into `$HOME` goes in yours.

`snooze` waits for its slot, runs the command once and exits, so something has to start it again:

- **The system table.** The supervisor, [`ksvc`](glossary.md#ksvc), starts it again. Each system
  job is a service named `kdos-timer-NAME`.
- **The two user tables.** One supervised process, `/usr/local/lib/kdos/user-timers`, runs a loop
  per row. After an edit, `service --user restart timers` reads both tables again. The user
  services' stop at the last logout ends every loop. A job of the user tables keeps running past a
  logout only for a user `loginctl enable-linger` names.

A job's standard output is discarded. Its standard error is kept, in the service's log under
`$XDG_RUNTIME_DIR/ksvc` and in syslog.

Before a row's loop starts, the command's first word must be on `PATH` and `snooze -n` must accept
the timespec. A row that fails either check is reported and not started.

The shipped jobs run at deliberately different times, so that a laptop waking up is not running
several at once:

| File | Table | When | Runs |
|---|---|---|---|
| `/etc/kdos/timers.d/10-update-check.timer` | System | 04:17, slack 8 h | `kdos update check --out /var/lib/kdos/update.json`, which reads what the last fetch left and reaches no network |
| `/etc/kdos/timers.d/20-fstrim.timer` | System | 12:47, slack 20 h | `fstrim -a` |
| `/etc/kdos/user-services/timers.d/40-box-gc.timer` | Every user | every ten minutes | `nice -n 10 kdos-box gc` |
| `~/.config/kdos/timers.d/20-updatedb.timer` | Yours | 03:05, slack 8 h | `kdos-updatedb`; the first index is built at login when there is none |
| `~/.config/kdos/timers.d/10-backup.timer` | Yours, commented out | 03:40, slack 8 h | `kdos backup run` |

No shipped timer downloads anything: `kdos update fetch` and `fwupdmgr refresh` run when you ask.

### `~/.config/kdos/a11y`

This file decides whether boxed applications always get the accessibility bus, the channel a
screen reader uses to read what an application shows. The file ships absent, and its contents do
not matter: its existence is the setting, so an empty file is enough.

- **With the file**, boxed applications are given the accessibility bus whether or not a screen
  reader is running.
- **Without it**, a box is given the bus only when assistive technology is in use: the screen
  reader is on in System Settings, or the running accessibility registry reports a tool attached.
- `KDOS_A11Y=1` or `0` decides one launch.

The bus is unfiltered, which is why it is not given by default: a client on it can read the text
of every other application on it. A box's bus policy is set when the box starts, so a screen
reader switched on later reaches a box from its next start. See
[Accessibility](../02-user-guide/accessibility.md).

### `~/.config/kdos/checklist`

This file is the first-run checklist's own state. It holds the items you dismissed.
`kdos checklist dismiss` and the checklist widget write it, and `kdos checklist restore` clears it.
Whether an item is done is never stored. It is measured each time the list is asked for. See
[`kdos checklist`](../04-programs/kdos-command.md#kdos-checklist).

### Window memory

The KDOS window memory script opens a program's window where its last one closed, at the same
size. It is a KWin script, and it is on by default. Its two settings are in `kwinrc`, under
`[Script-kdos_window_memory]`.

The script has no settings dialog, so set them with `kwriteconfig6`. Then switch the script off
and on again on System Settings' KWin Scripts page, or log out and in. This command turns
`RememberDesktop` on:

```sh
kwriteconfig6 --file kwinrc --group Script-kdos_window_memory --key RememberDesktop true
```

| Key | Default | Means |
|---|---|---|
| `Exclude` | A built-in list: Plasma's shell, KRunner, Spectacle, Yakuake, the polkit and wallet prompts, the Welcome Center and the Xwayland video bridge | The application ids the script leaves alone, comma-separated. A value replaces the built-in list rather than adding to it, so copy the ones you want to keep |
| `RememberDesktop` | `false` | Whether a window also returns to the virtual desktop it closed on |

The remembered places are kept in `$XDG_STATE_HOME/kdos/window-memory`, by default
`~/.local/state/kdos/window-memory`.

---

## Plasma's files KDOS ships

This section lists the defaults KDOS gives Plasma and the KDE programs. Read it to find which key
makes a KDE program behave differently on KDOS, and where to override it.

The defaults are KConfig files in `/usr/share/kdos/xdg`, the last directory on `XDG_CONFIG_DIRS`.
Each sets only the keys KDOS decides. Every other key keeps upstream's default, the value the
program's own authors chose. A file of the same name in `/etc/xdg` is read before it, and your own
in `~/.config` before both, key by key. To change one of these defaults, write the same key in
`/etc/xdg` or in your own file.

| File | Read by | Sets |
|---|---|---|
| `kdeglobals` | Every KDE and Qt 6 program | The look-and-feel `org.kdos.bone.desktop` (dark) and `org.kdos.paper.desktop` (light), not switched automatically; the fonts, Noto Sans 10 for text and JetBrains Mono 10 fixed-width; Konsole as the terminal; the icon theme `KDOS` and the sound theme `kdos`; animations at half length (`AnimationDurationFactor=0.5`); double-click to open; and `ghns=false` under `[KDE Action Restrictions]`, locked, so no *Get New…* button downloads anything. Installed by `kdos-plasma-look`, with the greeter's colours generated into it |
| `kwinrc` | KWin | Four virtual desktops in one row, named `main`, `www`, `hack` and `misc`; one window switcher entry per application; the zoom following the text cursor; auto-tiling (Krohnkite) off; and fcitx5 as the input method KWin starts |
| `kglobalshortcutsrc` | `kglobalacceld` | The KDOS chords beside KDE's defaults: `Meta+Q` closes a window, `Meta+F1` and `Meta+/` show the key card, `Meta+Return` and `Ctrl+Alt+T` open Konsole, `Alt+Space`, `Alt+F2` and `Meta+Space` open KRunner, `Print` takes a screenshot, `Shift+Print`, `Meta+Shift+Print` and `Meta+Shift+S` a screenshot of a region, and `Meta+Shift+R`, `Meta+R` and `Alt+Print` record a region. The auto-tiling (Krohnkite) shortcuts are left unbound, so they do not take these keys. A shortcut you set in System Settings is yours and is kept |
| `kconf_updaterc` | `kconf_update` | Two upgrade steps marked done, because each would undo what a new account's first login sets up. The first is KWin's `kwin-6.1-remove-gridview-expose-shortcuts`, which would delete the Present Windows keys (`Meta+F9`, `Meta+F10`, `Meta+F7`) the Window View effect has just registered. The second is plasma-workspace's `migrate-calendar-plugins`, which empties and rewrites the panels file in the same second as the desk's first layout, so plasmashell could save the emptied file and the account keep Plasma's default panel settings for good |
| `kscreenlockerrc` | The screen locker | Lock after 10 minutes idle and on resume, with 5 seconds' grace; the clock and the media controls on the lock screen; the bone wallpaper behind it |
| `powerdevilrc` | PowerDevil | On mains power, dim after 5 minutes and switch the screen off after 15; in every profile the power button shuts down (`PowerButtonAction=8`), at a locked screen too, where Plasma's own default, the logout screen, waits with no countdown and is not shown when locked. Holding the button for a second still opens the logout screen |
| `plasmarc` | `plasmashell` | The Plasma style `kdos` |
| `krunnerrc` | KRunner | `kdos` first among the favourite runners, whose categories KRunner sorts above every other, so the KDOS palette's rows lead; then KRunner's own default favourites |
| `breezerc` | The Breeze window decoration | Square corners with an outline, no title-bar gradient, the title on the left |
| `ksmserverrc` | ksmserver and Plasma's fallback session save | `excludeApps=org.kde.plasma-welcome.desktop,plasma-welcome`: a Welcome window open at a logout is not restored at the next login, where it would open as the full tour. The login mode keeps upstream's default, which is to restore the previous session |
| `startkderc` | `startplasma` | `systemdBoot=false`: the session is started by `startplasma` itself, with no systemd user manager |
| `kaccessrc` | `kaccess` | `[ScreenReader] SystemdManaged=false`, locked, so turning the screen reader on starts Orca directly |
| `kcm-about-distrorc` | About this System | The KDOS logo, the project's address, the release from `/etc/os-release`, and the KDOS rows (slot, update, tree, accent, C library, boxes) from the `about-*` scripts in `/usr/libexec/kdos` |
| `baloofilerc` | The file indexer | Basic indexing only, file names and metadata, never contents; package caches, containers and KDOS's own data left out |
| `discoverrc` | Discover | The KDOS backend first; no ratings fetched from KDE's review server; no offline updates; lists sorted by name |
| `PlasmaDiscoverUpdates` | Discover's update notifier | No unattended updates; at most one notice a day |
| `freespacenotifierrc` | Plasma's free-space notifier | Warn when a volume has 10% of its size free, or 100000 MiB on a volume of more than about a terabyte. The notifier warns below the smaller of its two thresholds, so the fixed one is raised to its maximum |
| `systemmonitorrc` | System Monitor | Opens on KDOS's Overview; the pages Overview, KDOS, Applications, History and Processes, in that order; the stock Overview hidden |
| `spectaclerc` | Spectacle | Starting it from the menu takes a full-screen shot |
| `knightsrc` | Knights | Stockfish as both engines |
| `qmlkonsolerc` | QMLKonsole | The terminal colour scheme `KDOS-Bone`, from `/usr/share/konsole`. Upstream's default, `Breeze`, is a scheme no package installs, so the widget would fall back to black on white. Installed by `qmlkonsole`. `kdos theme` writes the accent's scheme into `~/.config/qmlkonsolerc` while the value in force names a `KDOS-` scheme |
| `ksystemlogrc` | KSystemLog | The system tab reads `/var/log/messages` and the cron tab `/var/log/cron`, the files sysklogd writes, at the Information level. There is no process filter, since upstream's keeps only `/usr/sbin/cron` and cronie logs as `crond`. The window opens on the system tab, which an administrator (a member of `wheel`) can read; any other account sees a permission error there and reads the cron tab |
| `KDE/Sonnet.conf` | Sonnet, the spell checker of every KDE program, and the Spell Check page | `en_US` as the default language, which both English dictionaries carry. Without it the C locale names no dictionary and the page opens with unsaved changes. A QSettings file, so its comments start with `;` |
| `plasma_workspace.notifyrc` | Plasma's notifications | The KDOS sounds for login and logout |
| `kde-mimeapps.list` | Every program that opens files, inside Plasma and out | The default application for each file type; see [Default handlers](#default-handlers) |
| `qt5ct/qt5ct.conf` | Qt 5 programs, through qt5ct | The bone palette, the KDOS icons, the Fusion style and the desktop's fonts, copied into `~/.config/qt5ct` by the first Qt 5 program you start; `kdos theme` keeps that copy in the accent |
| `plasma-workspace/env/kdos.sh`, `kdos-shortcuts.sh` | `startplasma`, before anything else starts | The session's environment, and the one-time seeding of the KDOS chords into your `kglobalshortcutsrc`, recorded in `$XDG_STATE_HOME/kdos/kglobalshortcutsrc.seeded` |
| `plasma-workspace/shutdown/kdos.sh`, `kdos-boxes.sh`, `kdos-speech.sh` | `plasma-shutdown`, at Log Out, Restart and Shut Down | In turn: `kdos-box gc --session-end`, which stops every box past its `autostop`; `kdos-appbox session save`, which records the running boxes for the next login; and the end of the session's Speech Dispatcher when no other login of yours still uses it |
| `plasmasetuprc` | Plasma Setup, the first-boot account wizard | The groups the account it creates joins: `wheel`, `users`, `audio`, `video`, `render`, `input`, `kvm`, `cdrom`, `dialout`, `lpadmin` and `tty`, the same as an account the installer makes. Installed by `plasma-setup` |
| `autostart/` | Plasma's autostart | The entries of `kdos-notice` and the firewall's question, `kdos-fwask` |

**The overlays.** Two more directories hold defaults that suit one situation only: a virtual
machine, or the live medium. Each goes in front of `/etc/xdg`, and only where it applies. Your own
`~/.config` still outranks them, so you can turn any of their settings back on.

| Directory | Applies | Sets |
|---|---|---|
| `/usr/share/kdos/xdg-vm` | In a virtual machine (`kdos in-vm`) | No idle dimming, no screen blanking, no timed lock and no idle or lid suspend, which from outside the guest look like a hung machine. Software video decoding in Haruna (`HWDecoding=no`), since a guest without 3D acceleration draws a black or corrupted picture when libmpv tries hardware decoders |
| `/usr/share/kdos/xdg-live` | On the live medium | No file index. No timed lock, since the live session is SDDM's autologin of the `kdos` account, whose password, like root's, is `kdos` (Meta+L and a lock on resume still lock, and `kdos` unlocks them). The wallet off (`Enabled=false`), since an autologin gives no password to open it, so a program that stores a secret gets an error and keeps nothing. No update notices. The Welcome Center on its live page, offering the installer |

**What `/etc/xdg` carries.** The image's own `/etc/xdg` holds the files that every desktop must
read, Plasma or any other:

| Path | Sets |
|---|---|
| `/etc/xdg/kdeglobals` | `LookAndFeelPackage=org.kdos.bone.desktop`, so a program run outside the session, under `sudo` or `pkexec`, still wears the KDOS look. The installer rewrites it with the accent you choose |
| `/etc/xdg/konsolerc` | Konsole's default profile, `KDOS Bone` when Plasma is dark and `KDOS Paper` when it is light |
| `/etc/xdg/mimeapps.list` | The handlers for the types no desktop application opens, `kdos-openarchive` for comic books packed as 7z or rar, and the removed associations KDOS ships: Ark off the OpenDocument and Office Open XML types, which are zip files underneath, and Kate and Okular's text viewer off `text/calendar`, which both claim as plain text. Until an office program is installed, an office document opens the note of `kdos-nooffice.desktop`. That entry claims those types so that GLib, which honours a removed row only for the type it names, does not fall through to Ark's `application/zip`. Until a calendar program is installed, an invitation shows the *Open With* chooser and Default Applications names no calendar. |
| `/etc/xdg/fcitx5/config` | The keys that move between input-method groups, `Super+Alt+Space` and `Super+Alt+Shift+Space` |
| `/etc/xdg/fcitx5/conf/wayland.conf` | `Allow Overriding System XKB Settings=False`, so fcitx5 never writes its group's layout into `~/.config/kxkbrc` and the layout list stays KWin's: the installer's, locale1's and the Keyboard page's |
| `/etc/xdg/fcitx5/conf/classicui.conf` | `UseDarkTheme=True` with `DarkTheme=default-dark` and `UseAccentColor=True`, so the candidate window follows the portal's colour scheme (dark under the seven dark accents, light under Paper) and takes its highlight from the accent. A copy the Input Method page saves in `~/.config/fcitx5/conf/` replaces it whole |
| `/etc/xdg/autostart/kdos-boxes-restore.desktop` | `kdos-appbox session restore` at login: the boxes that were running when the last session ended |
| `/etc/xdg/autostart/kdos-session-good.desktop` | `kdos-notice --bless` at login: confirms the booted system version once Plasma has stayed up |
| `/etc/xdg/autostart/kdos-mpris.desktop` | `kdos-mpctl mpris`, the bridge that puts mpd on the session bus for the media keys and the Media Player widget |
| `/etc/xdg/autostart/kdos-speech-sync.desktop` | `kdos speech sync` at login: offers Klipper's *Read Aloud* action while a voice is installed, and takes it away when none is |
| `/etc/xdg/menus/applications-merged/kdos-boxes.menu` | A *Boxes* submenu in the application launcher for the boxed applications |

The installer writes `/etc/xdg/kdeglobals`, `/etc/xdg/kdosrc` and `/etc/xdg/kxkbrc` with the
accent, the desk and the keyboard chosen at install, so every account on the machine starts with
them. `/etc/xdg/kdeglobals` is the only one of the three the image ships.

`kdos-settingsd` rewrites `/etc/xdg/kxkbrc` on every locale1 layout change, and removes it for an
empty layout. The layout that plasma-setup or the Keyboard page sets through locale1 therefore
replaces the installer's.

---

## Programs

### `~/.config/kdos/boxes/<name>.conf`

A box profile says what one box may reach: your files, the network, the graphics card, sound and
so on. There is one file per box. A *box* is the container a boxed application runs in (see
[Packs and boxes](../03-architecture/packs-and-boxes.md#the-box)). A container is a group of
processes the kernel gives its own view of the filesystem.

Most keys become a container-engine flag or something KDOS enforces itself. A few are only
recorded, and the *Applies* column below marks them `—`.

To change a profile, run `kdos-box profile <name> key=value`, or use System Settings' Boxes page.
The page runs that command and does not write the file itself. `kdos-box profile <name>` with no
setting prints what each key turns into on that box, and says so where a value cannot be enforced.

A box with no profile file takes every default below. That means everything is shared with your
session, as a plain `distrobox create` would make it.

**Three kinds of box.** `base` decides how a box is made, and the kinds honour different subsets of
the keys:

| Kind | `base` | Made by |
|---|---|---|
| Pack box | `pack:<id>` | `podman create --rootfs` over the pack the pack daemon composes |
| Store box | `image:kdos/<id>` | `podman create` over an image that `kdos-appbox install` built on this machine |
| Development box | `image:<ref>`, any other image | `distrobox create` over somebody else's image. It shares your session's runtime directory, so it is never confined as tightly as the other two |

[kdos-appbox](../04-programs/kdos-appbox.md#box-profiles) has the flag-by-flag mapping for each
kind.

**Values.** For `ipc`, `processes`, `devices` and `home`, `private`, `yes`, `on`, `1` and `true`
give the box its own, and `shared`, `no`, `off`, `0` and `false` share yours.

`kdos-box create` and `kdos-box profile` refuse a value that a key does not take, with a line
ending `nothing was written`. In a file you edit by hand, such a line is ignored, and it is named
under the profile when the profile is printed. The key keeps its default or the value an earlier
line gave it.

| Key | Default | Applies | Means |
|---|---|---|---|
| `base` | — | create time | `pack:<id>`, `image:<ref>` or `box:<name>`. `kdos-box create` resolves `box:<name>` to that box's own `pack:` or `image:` base and saves the result in the profile, so the new box starts from the same software with an empty writable layer. `kdos-box create` refuses a box with no base, or with `pack:` or `image:` and nothing after it |
| `image` | — | create time | An image reference. A profile with `image` and no `base`, such as one for a box distrobox made directly, is treated as a development box of that image. `kdos-box create` writes `image` from `base = image:<ref>`, so set `base` rather than this |
| `persistence` | `persistent` | create time | `persistent` keeps the box's writes. On a pack box `ephemeral` lays a throwaway layer over the box and removes the container when it stops, and `frozen` keeps the container but discards its writes; on a store box `ephemeral` removes the container when it stops and `frozen` is not enforced; a development box enforces neither |
| `network` | `host` | create time | `host` shares your network, `private` gives the box a namespace of its own with an interface, and `none` gives it no interface at all. `no`, `off`, `0` and `false` are refused, since they could mean either `host` or `none` |
| `ipc` | shared | create time | Whether the box has its own IPC namespace, which holds its shared memory and message queues |
| `processes` | private for a pack box and a store box, shared for a development box | create time | Whether the box has its own PID namespace, which is its own list of processes, and so cannot see your processes. A pack box or a store box with its own starts each application at one of its tray pids, so a Chromium or Electron tray icon shows (see [The tray pids](../04-programs/kdos-appbox.md#the-tray-pids)) |
| `devices` | shared | create time | Whether the host's `/dev` and `/sys` are shared with the box |
| `home` | shared | create time | `private` gives the box its own home under `$XDG_DATA_HOME/kdos/boxes/<name>` (by default `~/.local/share/kdos/boxes/<name>`) instead of your `$HOME`. On a pack box or a store box a shared home also binds `/run/media`, where udisks mounts USB sticks and second disks, and `private` leaves it out; a development box has `/run/media` whatever this key says |
| `init` | `no` | create time | Development boxes only: `yes` passes `--init` to `distrobox create`, which runs the image's own init system as the container's first process. A pack box and a store box always run KDOS's `kdos-boxinit` first |
| `wayland` | `yes` | next launch | `no` leaves the tagged Wayland socket `kdos-boxsock` makes out of its private runtime directory, so it can open no window. Not enforced on a development box |
| `audio` | `yes` | next launch | `no` leaves the PipeWire and PulseAudio sockets out of the box's private runtime directory. Not enforced on a development box; see below for the sound devices |
| `x11` | `yes` | next launch | Whether the box is handed the X11 display and your session's cookie. `yes` lets a program written for X11 alone (Tk, Java's AWT and Swing, Motif, FLTK, GTK 2) open its window through Xwayland; `no` withholds it, and such a program finds no display and exits. An X11 program can read every other X11 program's windows and keys, so on a pack or store box `x11 = no` is what confines it fully. Not enforced on a development box, nor where the session's cookie is reachable through `$XAUTHORITY`; `kdos-box profile <name>` says so |
| `gpu` | `yes` | create time | The graphics card's device nodes |
| `render` | `auto` | next launch | Which graphics the box's applications get: `auto`, `gpu`, or `software` |
| `memory` | — | create time | A memory limit such as `512m` or `4G`, at least 6 MiB, or `unlimited`; passed to the engine as `--memory`. The kernel enforces it for a box started in a login the user owns, and a box with a limit does not start from a login of root's. The memory daemon also kills a box over its limit first when memory runs short |
| `cpus` | — | create time | A CPU quota such as `2` or `1.5`, or `all`; the engine's `--cpus` |
| `pids` | — | create time | A process-count limit (`--pids-limit`); `0` for none |
| `autostop` | `0` | next collection | Running time, counted from when the box started, after which `kdos-box gc` stops it if none of its windows is open: `90s`, `30m`, `2h`, or bare seconds. `0` disables |
| `accent` | `session` | immediate | The box's colour, an accent name. Its windows' title bars take that accent's colour scheme through the KWin window rule `kdos-box-<name>` in `kwinrulesrc`, which `kdos-box profile` and `kdos-appbox genlaunchers` rewrite, and `kdos-box enter` opens Konsole in it. `session`, or `none`, which is stored as `session`, gives the title bars the scheme `KDOSBox`. A window that draws its own title bar takes no colour |
| `grant` | — | next client | Desktop features the sandbox otherwise refuses, comma-separated (see below). A running client keeps what it bound |
| `export` | `manual` | — | Recorded only. `auto` does not create launchers by itself: `kdos-appbox genlaunchers` covers every installed pack and store box, and `kdos-box export` covers one application |
| `display` | `window` | — | Recorded only; nothing on this desktop reads it. It is kept so that rewriting a profile does not drop it |

**Development boxes.** A development box handles four keys in its own way:

- It passes `memory`, `cpus`, `pids` and `network = none` to podman through
  `distrobox create --additional-flags`.
- It turns `network = private` into `distrobox create --unshare-netns`.
- It refuses, with a warning, a `memory` or `cpus` value made of anything but letters, digits and
  dots.

**Create-time keys** cannot be changed on a container that exists. Changing one tells you to
recreate the box, so that the change is never silently ignored.

**`gpu` and `audio`** cannot subtract anything from a shared `/dev`, the directory that holds the
machine's device nodes. A device node is a special file through which a program reaches a piece
of hardware. There is no engine flag that grants a box a speaker and denies it a camera.

- With `devices = shared` the box sees every device.
- With `devices = private`, `gpu = yes` binds `/dev/dri` back in by itself. Nothing binds the
  sound devices back, which leaves the PipeWire socket as the box's way to sound.

The profile printer states each case as it is.

**`render`** is separate from `gpu` because `gpu` is about device nodes and `render` is about who
draws. Its three values work like this:

- `auto` resolves by *opening* a `/dev/dri/renderD*` node: hardware where one opens, software
  where none does.
- `gpu` asks for the same.
- `software` refuses the card whatever is present.

For a software box the launch sets `LIBGL_ALWAYS_SOFTWARE=1`, which is advisory — an application
may unset it. For a box that can see no device node (`devices = private` with `gpu = no`) the
answer is software without probing.

**`grant`** names one or more of these, in the order the Boxes page lists them:

| Grant | Lets the box |
|---|---|
| `window-list` | List and act on every window (`org_kde_plasma_window_management`) |
| `fake-input` | Type and click into other windows (`org_kde_kwin_fake_input`) |
| `screencast` | Record the screen without asking (`zkde_screencast_unstable_v1`) |
| `data-control` | Read and set the clipboard at any time (`ext_data_control_manager_v1`) |
| `layer-shell` | Draw panels and overlays (`zwlr_layer_shell_v1`) |
| `output-management` | Change the screens' modes and layout (`kde_output_management_v2`) |
| `dpms` | Switch the screens off and on (`org_kde_kwin_dpms_manager`) |
| `plasma-shell` | Place its windows as the shell does (`org_kde_plasma_shell`) |
| `input-method` | Pass KWin's filter for the input-method globals, which KWin still offers only to the input method it started |
| `secrets` | Reach the password store (`org.freedesktop.secrets` on the session bus) |

The first nine are Wayland globals, the interfaces KWin offers to the programs that connect to it.
KWin refuses them to a sandboxed client unless its box's profile names them. `secrets` is a rule
of the box's bus proxy. A name not in this list grants nothing, and `kdos-box profile` says so.
See [KWin](../04-programs/kwin.md#what-a-box-may-bind).

`base = image:` pulls from a registry, so it needs the network, and says so before doing anything.

### `~/.config/kdos/sandbox/<profile>.conf`

These files are profiles for `kdos sandbox`, which runs a *native* (non-boxed) program with limits
on the files and network ports it may use. The limits are a Landlock ruleset.
[Landlock](glossary.md#landlock) is the kernel's access-control interface that an unprivileged
process applies to itself. The kernel reports which version of it (its ABI) it supports, and rules
about TCP need ABI 4.

You name a profile on the command line, as `kdos sandbox <profile> -- <cmd>`. The profile combines
with the command-line options.

| Key | Repeatable | Means |
|---|---|---|
| `read` | yes | A path the program may read |
| `write` | yes | A path the program may read and write |
| `network` | no | `off` denies TCP bind and connect. Any other value leaves the network open. Needs Landlock ABI 4 |
| `tcp-connect` | yes | A TCP port the program may still connect to while `network = off` |

The limits and errors are:

- A run takes at most 64 `read` paths, 64 `write` paths and 64 ports, counting the profile's and
  the command line's together. A 65th path stops `kdos sandbox` with an error, and ports past 64
  are dropped.
- A named path that cannot be added to the ruleset, such as one that does not exist, also stops
  it.
- An unknown key is reported and skipped.

`kdos sandbox <profile> --explain` prints exactly what will be asked for, including what this
kernel cannot enforce.

Nothing runs unconfined. With no Landlock at all, or with `network = off` on a kernel below ABI 4,
`kdos sandbox` refuses to start the program, so it never runs with less confinement than the
profile asked for. See [`kdos sandbox`](../04-programs/kdos-command.md#kdos-sandbox).

---

## The machine

The files in this part belong to the whole machine and not to one account. Nearly all of them sit
under `/etc`, where only root, the administrator account, may write. Edit one as root, for example
with `sudoedit`.

### `/etc/kdos/packd.conf`

This file sets how many old versions of an application [pack](glossary.md#pack) the machine keeps,
so that you can go back to one. It is read by the pack daemon,
[`kdos-packd`](glossary.md#kdos-packd), the background program that installs and mounts packs.

| Key | Default | Applies | Means |
|---|---|---|---|
| `retain` | `1` | next start | How many superseded versions of a pack the store keeps, at most 8 |

Retention is what makes rollback possible:

- `1` keeps the version you just replaced.
- `0` keeps none, and a rollback then answers that no earlier version is kept.
- A negative value counts as `0`, and a value above 8 keeps 8.

The environment variable `KDOS_PACK_RETAIN`, when set, overrides the file.

Old versions are removed right after an install and at no other time. A background job therefore
never deletes a rollback while you are deciding whether to use it.

### `/etc/kdos/zram.conf`

This file sets up compressed swap in RAM. Swap is space the kernel moves memory pages to when
memory runs short. The swap this file configures is a zram device, which keeps the pages
compressed in memory and not on a disk.

| Key | Default | Range | Applies | Means |
|---|---|---|---|---|
| `size` | `50` | 1–90 | boot | Swap size as a percentage of RAM |
| `algorithm` | `zstd` | a compressor the kernel carries | boot | Compression algorithm |

The service that reads the file is `/etc/init.d/12_zram.sh`.

`size` is how much swap the device may claim to hold. It is not how much memory the device uses,
because the compressed pages live in that same memory. The value is read in this way:

- Only the leading run of letters and digits is read, so `12.5` is taken as 12.
- A run that contains a letter is ignored, leaving 50.
- A value outside 1–90 is reported and 50 is used.

An algorithm the kernel does not carry is reported, and the kernel's default stands.

The device is swap at priority 100, ahead of any disk swap. While it is active, two kernel
settings change:

- zswap, the kernel's compressed cache in front of disk swap, is turned off, so no page is
  compressed twice.
- `vm.page-cluster` is 0, because read-ahead on zram is wasted decompression.

Stopping the service turns zswap back on and sets `vm.page-cluster` to the kernel default of 3.

### `/etc/kdos/update.conf`

This file tells `kdos update` three things: where a newer system comes from, what an armed
[slot](glossary.md#slot) keeps, and how `kdos update install` installs software when its command
line names no route. It is not shipped, so every key has its default until you create the file.
System Settings' System Versions page writes `install` and `build-deps` through `kdos-sysupdated`
(`io.kdos.Slots1.SetInstallRoute`).

| Key | Default | Means |
|---|---|---|
| `tree` | `https://github.com/kunaldawn/kdos/releases/latest/download` | Where `kdos-ports.tar.xz` and `kdos-ports.tar.xz.sig` are: an `https://` or `file:///` URL, or a directory such as a USB stick or an NFS mount. `kdos update` fetches with curl `--proto =https,file`, so an `http://` address fails, and System Versions (`io.kdos.Slots1.SetChannel`) refuses one. It moves only the tree: `binhost` and `image` keep their own lines |
| `binhost` | for a tree whose stamp names its release, the boot medium's `/mnt/iso/sources/binhost`, or a mounted stick's or disk's `sources/binhost` or application volumes, when the index there names that release ([The offline media](../03-architecture/packaging.md#the-offline-media)), else the release `<version>` | Where the *binhost*, the host of prebuilt packages that `kdos update apply` and `kdos update install` take, is found: the place that holds its signed release index, `kdos-update.idx`. An `https://` or `file:///` URL, or a directory such as `build/binhost` copied to a stick. An `http://` address fails, and `kdos update fetch` says `binhost takes an https:// URL or a directory`. When the last fetch found no binhost at the address, `kdos update check` reports a `binhost-absent` problem and tells you to publish one there or name another here. A result is kept with the address it was fetched from, so after you change or remove this line `check` reports only on the address named now. A tree names its release when it is a published one or the image was built from a clean checkout of a tagged commit; on any other image prebuilt installs need this line, or `$KDOS_UPDATE_BINHOST` |
| `image` | the latest KDOS release | Where the signed release index is through which the slot image and its manifest are found, for `kdos update apply --image`: a URL, or a directory such as the one `script/release-image.sh` wrote |
| `carry` | — | A path, relative to the root, that an armed slot keeps from the running one beyond what is always carried; repeatable. Never under `/etc`, which is carried file by file anyway |
| `install` | `prebuilt` | The route `kdos update install` takes with neither `--prebuilt` nor `--source`: `prebuilt` from the release binhost, or `source`, built on this machine. Discover does not read it: each of its two origins names its route |
| `build-deps` | `prebuilt` | For a source install, whether each dependency the machine lacks is downloaded prebuilt (one the binhost does not cover is built) or built too (`source`); `--build-deps=` overrides it. A prebuilt install takes its dependencies prebuilt whatever it says |

Each of `tree`, `binhost` and `image` also has an environment variable. The three do not all rank
the same way against the file:

| Key | Looked up in this order |
|---|---|
| `tree` | `kdos update fetch --from`, then `$KDOS_UPDATE_TREE`, then this file, then the latest release |
| `binhost` | This file, then `$KDOS_UPDATE_BINHOST`, then the boot medium's binhost of the release the tree names, then that release |
| `image` | `--from`, then this file, then `$KDOS_UPDATE_IMAGE`, then the latest release |

So `$KDOS_UPDATE_TREE` overrides a `tree =` line, while `$KDOS_UPDATE_BINHOST` and
`$KDOS_UPDATE_IMAGE` apply only when the file names no `binhost` or `image`.

Three more points about this file:

- A value of `install` or `build-deps` other than `prebuilt` or `source` makes
  `kdos update install` exit 2.
- Whatever arrives is checked against [`/etc/kdos/keys/`](#etckdoskeys) before it is used.
- Sources are not configured here. `kpkg` fetches them from the KDOS source archive and then
  upstream, and `KDOS_SOURCES_BASE` moves the archive as it does for `ports/fetch`.

See [`kdos update`](../04-programs/kdos-command.md#kdos-update).

### `/etc/kdos/keys/`

This directory holds the keys the machine trusts. A key here is used to check a signature: a
piece of data that only the holder of a secret key can produce and that anyone with the matching
public key can check.

The directory *is* the policy: every public key (`*.pub`) here is one this machine accepts a
signature from. You trust a key by copying its file in, and you remove that trust by deleting the
file. There is no revocation list and no online check.

| Directory | Trusted for |
|---|---|
| `/etc/kdos/keys/` | The release index, host package indexes (a binhost's `PACKAGES.sig`), package signatures and the slot image's manifest |
| `/etc/kdos/keys/packs/` | Application packs and pack indexes |
| `/etc/kdos/keys/tree/` | The ports tree `kdos update fetch` installs as `/ports` |

Keys are read from each directory without descending into subdirectories. That keeps the three
policies separate: a key copied into `packs/` or `tree/` alone cannot become a trusted source of
host packages. A key trusted for two purposes is a file in each ring, as the build's release key
is: it signs both the ports tree and the release index, so the image carries it in `tree/` and in
the host directory, and in the host directory it verifies a package signature as any key there
does.

**The host directory** ships a `README` stating the policy and the image's own build's two keys,
each when the build had it: `kdos-binhost.pub`, which signs that build's binhost, and
`kdos-release.pub`, which signs its release index and slot image. They vouch for nothing another
builder made. Deleting them leaves a machine that takes no prebuilt package and no slot image; it
still builds every port from source, checked against the `sha256` in its recipe. To trust another
[binhost](glossary.md#binhost), make a key pair where the packages are built and copy the public
half to each machine that installs them:

```sh
kpkg keygen builder                 # on the machine that builds
cp builder.pub /etc/kdos/keys/      # on every machine that should trust it
```

**The pack directory** ships one key, `kdos-packs.pub`. A pack or pack index signed with its
private half would be accepted. Nothing the build makes is signed with it, though, and the build
does not hold it, so the key verifies nothing on a fresh system. To trust packs you sign yourself,
add your own `.pub` from `kdos-pack keygen`, and delete `kdos-packs.pub` if you want only yours.
See [Security model](../03-architecture/security-model.md#signing-and-trust).

**The tree directory** holds `kdos-release.pub`, the public half of the release key of the build
that made the image. The image step copies it from `build/keys/kdos-release.pub`. The secret half,
`build/keys/kdos-release.key`, is what `ports/publish --release` signs each release's tree with. An
image built without `build/keys/kdos-release.pub` ships the directory with only its `README`, and
fetches no tree. Put the key of whoever publishes the trees you follow here.

### `/etc/sddm.conf.d/`

These files configure the login screen, which is drawn by [SDDM](glossary.md#sddm). SDDM reads
every file in this directory in name order, and where two files set the same key the later file
wins.

| File | Sets |
|---|---|
| `00-kdos.conf` | Runs the [greeter](glossary.md#greeter), the program that draws the login screen, on Wayland, under `kwin_wayland --no-global-shortcuts --no-lockscreen --inputmethod plasma-keyboard --locale1`. Sets the greeter's environment (`GreeterEnvironment`), which its KWin and the on-screen keyboard KWin starts inherit: the layer-shell Wayland shell integration (`QT_WAYLAND_SHELL_INTEGRATION=layer-shell`); KDOS's `XDG_CONFIG_DIRS`; `QT_QPA_PLATFORMTHEME=kde`, so plasma-keyboard takes the `sddm` account's KDOS colours rather than Qt's light palette; greyscale Qt Quick text; `QML_XHR_ALLOW_FILE_READ=1`, so the theme can read the release from `/etc/kdos-release` for its footer and the `sddm` account's `/var/lib/sddm/.config/kaccessrc` to start Orca as the greeter appears; and `KDOS_ALSA_DEFAULT=kdos_card`, so the screen reader the greeter starts on `Meta+Alt+S` speaks straight to the sound card, as the `sddm` account runs no PipeWire. Leaves `InputMethod` empty, so SDDM does not load the Qt virtual keyboard into the greeter as a second on-screen keyboard beside plasma-keyboard, and sets `Numlock=none`. Makes `kdos-session-wrapper` every session's command. Allows Wayland sessions only, and accounts from UID 1000 to 60000. Remembers the last user and session. Selects the theme `kdos`, the Breeze cursor at 24 and Noto Sans 10 |
| `kde_settings.conf` | Autologin: `[Autologin]` `User`, `Session=plasma` and `Relogin=true`. Ships naming `kdos`, the live medium's account |

`kde_settings.conf` is the file System Settings' Login Screen page writes, and the installer
rewrites it. Autologin, which logs an account in without asking for its password, differs between
the live medium and an installed machine:

- On the live medium, `Relogin=true` logs the live account in again after it logs out. Switch User
  still shows a greeter.
- An installed machine has an `[Autologin]` group only when it logs in by itself. The installer
  offers that on a single-account machine with an encrypted root, with `Relogin=false`, so a
  person who logs out meant to. Everywhere else the machine shows the login screen.

A change applies at the next start of SDDM, which is the next boot or the next return to the
greeter. See [Boot and init](../03-architecture/boot-and-init.md).

### `/etc/elogind/logind.conf.d/50-kdos.conf` and `sleep.conf.d/50-kdos.conf`

These two files hold the settings KDOS gives [elogind](glossary.md#elogind), the program that
tracks who is logged in and handles the lid, the power button and suspend. They are drop-ins:
small files whose keys are laid over elogind's own `logind.conf` and `sleep.conf`.

| Key | Value | Means |
|---|---|---|
| `KillUserProcesses` | `no` | A user's processes survive their logout, so a lingering user's boxes and timers keep running |
| `RemoveIPC` | `no` | A user's shared memory and semaphores are kept at logout |
| `DelegateSessionCgroups` | `yes` | Each session gets a cgroup of its own that the user may manage |
| `HandleLidSwitch`, `HandleLidSwitchExternalPower` | `suspend` | Closing the lid suspends, on battery or on mains |
| `HandleLidSwitchDocked` | `ignore` | Closing the lid with an external screen does nothing |
| `HandlePowerKey` | `poweroff` | The power button shuts down |
| `InhibitDelayMaxSec` | `5` | How long a program holding a delay lock may hold up a suspend |
| `AllowHibernation` | `no`; `yes` in `/run/elogind/sleep.conf.d/55-kdos-hibernate.conf` | `kdos-bootctl hibernate refresh` writes the second file at boot, and only on a machine whose next start can wake the session; see [Hibernation](../03-architecture/boot-and-init.md#hibernation). Set to `yes` here, elogind hibernates a machine whose next start may throw the session away |
| `AllowSuspendThenHibernate`, `AllowHybridSleep` | `no` | Sleep first and hibernate later is not offered |
| `AllowSuspend` | `no` on a virtio-gpu display, unset elsewhere | Written by `40_elogind.sh` to `/run/elogind/sleep.conf.d/60-kdos-virtio-gpu.conf` before elogind starts. A virtio-gpu driver without freeze and restore hooks hangs the console and a reboot after a resume; the kernel's driver has both hooks, and until a resume is measured on it such a machine is offered no Sleep |

A change applies at the next start of elogind, which is the next boot. These keys apply at the
login screen and on a console login. Inside a Plasma session, PowerDevil (Plasma's power manager)
takes the lid and power-key inhibitors, and its own settings decide; KDOS's `powerdevilrc` sets
its power button to shut down as well, so a press powers the machine off whether or not anyone is
logged in.

### `/etc/turnstile/turnstiled.conf` and `/etc/kdos/user-services/`

These files decide which background programs run for each logged-in account, such as the sound
server. `turnstiled`, the daemon of [turnstile](glossary.md#turnstile), starts a user's own
services at that user's first login and stops them at the last.

The shipped `turnstiled.conf` does four things:

- It names [`ksvc`](glossary.md#ksvc) as its backend (`/usr/lib/turnstile/ksvc`).
- It makes the runtime directory `/run/user/<uid>`.
- It exports the session bus address into each login. The session bus is the D-Bus message bus
  that one account's programs talk over.
- It lingers, which means it keeps a user's services running after the last logout, only for a
  user `loginctl enable-linger` names.

The services themselves are `/etc/kdos/user-services/*.sh`. `ksvc` runs them in name order, as the
user:

- `10_dbus`: the session bus at `$XDG_RUNTIME_DIR/bus`
- `15_ssh-agent`: one `ssh-agent` per account, at `$XDG_RUNTIME_DIR/ssh-agent.socket`
- `20_pipewire`, `21_wireplumber` and `22_pipewire-pulse`
- `25_mpd`: only when an mpd configuration file exists
- `30_timers`: the user timer tables above
- `40_boxes`: stops your running boxes at the last logout

`service --user list` shows them. `service --user disable NAME` keeps one from starting, and the
choice is recorded in `~/.config/kdos/user-services.disabled`. See
[ksvc and service](../04-programs/kdos-command.md#ksvc-and-service).

### `/etc/nftables.conf`

This file is the firewall: the rules that decide which network traffic the machine accepts.
`/etc/init.d/25_nftables.sh` applies it at boot, before the network starts. The script checks the
syntax first (`nft -c`), so a ruleset that does not load is never half-applied.

What happens when the file does not load depends on what is in force at that moment:

- When a firewall is already loaded, it stays standing.
- When none is because a stop just removed it, as in `service restart nftables`, the script puts
  back the table the stop removed. The stop keeps a copy in `/run/nftables-stopped.nft`, readable
  by root alone, and a start that loads this file deletes the copy.
- When none is, as at boot, the script loads this file without its `/etc/nftables.d` drop-ins.
- When that does not load either, the script loads a minimal drop policy written to
  `/run/nftables-fallback.nft`. It allows this machine's own connections, loopback, the ICMP and
  ICMPv6 that IPv4 and IPv6 need, and the DHCPv6 client.

The script reports `[FAIL]` either way, so one broken drop-in never boots a machine with no input
filter.

The file replaces only its own `inet filter` table. Podman's `inet netavark` table and
NetworkManager's `nm-shared-*` tables therefore survive a reload, and changing the firewall does
not cut off running containers or hotspot clients.

The shipped policy:

- **Input** is dropped by default, and packets in the `invalid` connection state are dropped
  explicitly. These are accepted:
  - established and related traffic, and loopback;
  - the necessary ICMP and ICMPv6 types, including neighbour discovery and router advertisements;
  - multicast DNS (UDP 5353) and NetBIOS name service (UDP 137 to 137);
  - WS-Discovery answers from the local network (UDP from port 3702, from a private or link-local
    address, to an ephemeral port), so Dolphin's network view finds Windows machines;
  - croc's local discovery (UDP 9999) and its connections (TCP 9009 to 9013) from a private or
    link-local address, so `kdos share` reaches another machine on the local network;
  - DHCPv6 client replies (UDP 546);
  - DNS and DHCP from the NetworkManager hotspot range `10.42.0.0/16`.
- **Forwarding** is dropped by default, except established traffic and traffic to or from
  `10.42.0.0/16`, so a hotspot's clients reach the network.
- **Output** is accepted.

Anything else that should be reachable needs a rule, and the file has commented examples. Every
`*.nft` in `/etc/nftables.d` is included last and adds to `table inet filter`. A separate table
would keep stale rules across a reload. The drop-ins are:

| File | Written by | Does |
|---|---|---|
| `40-podman.nft` | Shipped | Lets rootful podman's bridges forward and reach their DNS |
| `40-libvirt.nft` | The `libvirt` package | Lets libvirt's `virbr*` NAT bridges forward and reach their dnsmasq for DHCP and DNS |
| `50-kdos-services.nft` | Shipped empty; rewritten by System Settings' Firewall page and `kdos-power firewall`, through `kdos-powerd` | Opens the services you turned on |

The firewall is the one service `/etc/init.d/rcK`, the shutdown script, does not stop. The machine
is therefore never unprotected while the other services wind down.

See [The firewall](../02-user-guide/administration.md#the-firewall) for opening a service.

### `/etc/fstab`

This file lists the filesystems mounted at startup. A change applies at boot. The shipped entries
mount:

- the kernel's pseudo-filesystems, which show kernel data as files and are stored on no disk:
  `/proc`, `/sys`, `/dev`, securityfs at `/sys/kernel/security`, tracefs, debugfs and bpf, the
  last four `nosuid,nodev,noexec`;
- the cgroup v2 hierarchy with `nsdelegate`;
- two temporary filesystems, both `nosuid,nodev`: `/tmp` at mode 1777 and `/run` at mode 0755.

`/tmp` must be mode 1777, or no ordinary user can write there, and every graphical application
depends on it. A tmpfs (a filesystem held in memory) that is already mounted ignores a mode change
on remount, so [`/etc/init.d/rcS`](glossary.md#rcs) also sets a few modes itself:

- It runs `chmod 1777 /tmp`.
- It creates `/run/lock` at mode 1777 for the same reason: the serial-port tools take their locks
  there as the user.
- It creates `/tmp/.X11-unix` and `/tmp/.ICE-unix`, root-owned at mode 1777. KWin starts no
  Xwayland without the first, and libICE refuses a second account an ICE directory the first
  session's user made.
- It creates `/run/media`, root-owned at mode 0755, where udisks mounts removable media. Every box
  with a shared home binds it in, and a box whose bind source is missing does not start.

`mount -a` ignores swap lines, so `rcS` turns on any swap entry with `swapon -a`. The installer
writes one for a swap partition or a swap file. The installer keeps every shipped entry: it writes
its own lines (root, the EFI partition, swap) first and the shipped file after them.

### `/etc/inittab`

This file tells `init`, the program that runs as process 1 and starts everything else, what to
run at boot, on each console and at shutdown. The `init` here is
[sysvinit](glossary.md#sysvinit)'s. It reads the file at boot, and again on `telinit q`. Several
entries name a [runlevel](glossary.md#runlevel), one of the states the system can be in, such as
running, single-user or powering off. What each entry starts:

| Entry | Starts |
|---|---|
| `id`, `initdefault` | Runlevel 3, the running system. `S` is single-user, `0` powers off, `6` reboots |
| `si`, `sysinit` | `/etc/init.d/rcS`, which starts every enabled service script in order |
| `~~`, runlevel `S` | `/sbin/sulogin -p`: root's password, then a root login shell on the console, which reads `/etc/profile` and so finds the KDOS commands in `/usr/local/bin`; leaving it continues to runlevel 3 |
| `1`, tty1 | `kdos-dm`, which runs SDDM, the graphical login; when SDDM is missing or exits three times in a minute it puts a password prompt on tty1 instead, never an autologin |
| `2`, tty2 | An ordinary `agetty` login through `kdos-getty`, never automatic: the recovery console |
| `S0`, serial line `ttyS0` | `/etc/init.d/serial-getty`, which runs `agetty --autologin root`: root, logged in without a password prompt, on the live medium. The installer removes `--autologin root` from an installed system's copy, which then asks for a login. With no UART at `ttyS0` (its sysfs `type` is `0`) the script sleeps instead of running `agetty`, which would fail at every respawn |
| `ca`, `ctrlaltdel` | `/sbin/shutdown -r now` |
| `kc`, runlevels 0 and 6 | Clears the console and hides its cursor, before the shutdown entries print |
| `k0` to `k5`, runlevels 0 and 6 | In order, each to completion: `rcK`, `killprocs`, `swapoff -a`, a read-only remount of the persistence store at `/mnt/persist` when one is mounted there, `umount -a -r`, `killpower` |
| `h0`, `h6` | `halt -d -f -p` in runlevel 0, `reboot -d -f` in runlevel 6 |

Both consoles and the serial line respawn when their program ends, and all three belong to
runlevels 2 to 5. On shutdown, init ends them, and then these steps run in order:

1. `/etc/init.d/rcK` runs every enabled service script's `stop` in reverse order. The firewall is
   the exception: it stays loaded to the end.
2. `/etc/init.d/killprocs` ends every process still running.
3. `swapoff -a` turns swap off.
4. A persistence store at `/mnt/persist` is remounted read-only.
5. `umount -a -r` unmounts every filesystem or remounts a busy one read-only.
6. `/etc/init.d/killpower` tells a UPS to cut the power when NUT's `upsmon` began the shutdown on a
   low battery (its flag file `/etc/killpower` is present). Otherwise it does nothing.

### `/etc/service.disabled/<name>`

Use this directory to keep a system service from starting. A file here is a marker, not a setting:
its name is all that counts. Creating one stops the matching init script from running at boot. The
command below makes an empty marker named `cups`, and it needs `sudo` because the directory is
under `/etc`:

```sh
sudo touch /etc/service.disabled/cups
```

The name is the init script's with the order prefix and `.sh` removed: `42_networkmanager.sh` is
`networkmanager`. Delete the file to enable the service again.

Three markers have a part in other settings:

- **`sshd`** is the one marker the image ships. The SSH server stays off until
  `kdos-power firewall ssh on`, the Firewall page's switch for it, or the installer's SSH choice,
  removes it.
- **`chrony`**'s marker is also the state of *Set time automatically*: `timedate1`'s `SetNTP`
  creates or removes it and starts or stops the service.
- **`networkmanager`** has a second effect. `30_network` starts `dhcpcd` only when NetworkManager
  is absent or disabled this way. Turning NetworkManager off therefore hands DHCP back to `dhcpcd`
  and does not leave the machine with no DHCP client.

The marker is the only switch a supervised daemon needs. The system bus is the D-Bus message bus
that system programs talk over, and it can start a daemon when a program calls its name, if a
D-Bus activation file says how. No daemon a service script supervises (NetworkManager,
ModemManager and `polkitd` among them) has a D-Bus activation file, so the system bus never starts
one of them itself. A call to the name of one that is stopped or disabled fails
with `org.freedesktop.DBus.Error.ServiceUnknown` and starts nothing. A stopped service therefore
stays stopped, and `service restart` leaves exactly one copy, the supervised one.

### `/etc/locale.conf`, `/etc/keymap` and `/etc/kdos/xkb.conf`

These files hold the language and the keyboard layout of the machine. `kdos-settingsd` writes them
for `locale1` (System Settings' Region and Keyboard pages, `kdos locale`, `kdos keymap`), and so
does the installer.

| File | Holds | Read by |
|---|---|---|
| `/etc/locale.conf` | `NAME=value` lines with no quotes; ships `LANG=en_US.UTF-8` | `kdos-dm` and SDDM, for the login screen and every session |
| `/etc/keymap` | The console keymap name; not shipped | `kdos-getty`, on every console it starts |
| `/boot/efi/EFI/kdos/keymap` | The same name, one line, on the ESP; written by the installer and kept equal to `/etc/keymap` by `kdos-settingsd` | The initramfs, which loads it on `tty1` before the disk passphrase prompt |
| `/etc/kdos/xkb.conf` | `XKBMODEL`, `XKBLAYOUT`, `XKBVARIANT` and `XKBOPTIONS`, the graphical layout; ships with all four empty | `kdos-settingsd`, which answers `locale1`'s X11 properties from it; the login screen's KWin reads those. An empty layout follows `/etc/keymap` |
| `/etc/xdg/kxkbrc` | `[Layout]` `LayoutList`, `VariantList`, `Use=true`, with `Model` and `Options` (and `ResetOldOptions=true`) when set: the same layout; not shipped. Written by the installer when a layout was named, rewritten by `kdos-settingsd` on every locale1 layout change and removed for an empty one | KWin and the lock screen, before the `XKB_DEFAULT_*` environment startplasma builds from `xkb.conf`, in every session of an account with no `~/.config/kxkbrc` |

Your own keyboard layout in Plasma is in `~/.config/kxkbrc`, and it outranks these files inside
your session. The system layout reaches a session only for an account whose `kxkbrc` names no
layout, so an account that has one keeps it when the system layout changes.

The Keyboard page writes `~/.config/kxkbrc` on Apply. Turning its layout list on over an empty one
starts the list from the layout the session runs, so adding German to a US session saves
`LayoutList=us,de`.

### `/etc/hostname`, `/etc/machine-info` and the time zone

These files hold the machine's name and its time zone. `kdos-settingsd` writes them for
`hostname1` and `timedate1` (System Settings' About and Date & Time pages, `kdos hostname`,
`kdos timezone`), and so does the installer.

- `/etc/hostname` is the static host name. The `127.0.1.1` line of `/etc/hosts` names it too, so
  the machine's own name resolves without a network.
- `/etc/machine-info` holds the pretty name, icon and chassis.
- The time zone is `/etc/localtime`, with `/etc/profile.d/20-timezone.sh` exporting
  `TZ=:/etc/localtime`.

### `/etc/modprobe.d/kdos-regdom.conf`

This file tells the kernel's Wi-Fi layer which country's radio rules to follow. It holds the Wi-Fi
regulatory country, as `options cfg80211 ieee80211_regdom=<CC>`.

`kdos-settingsd` and the installer write it from the time zone's row in `zone.tab` whenever the
time zone is set. The two differ for a zone with no country: `kdos-settingsd` removes the file,
while the installer writes nothing and removes nothing, so a file already on the installed system
stays.

The file applies when the kernel loads `cfg80211`, the module that is its Wi-Fi layer, which is
the next boot. `iw reg set <CC>` changes the running radio.

### `/etc/kdos/autologin-xdg/`

This directory holds settings that apply to an automatic login and to nothing else. The
installer uses it to bring the session up locked on a machine that logs in by itself.

PAM is the library that runs the checks and the setup of a login, as a list of modules called a
stack. SDDM's `sddm-autologin` PAM stack runs `pam_env` with `/etc/security/sddm-autologin.conf`,
which puts this directory first on `XDG_CONFIG_DIRS`, ahead of `/etc/xdg`. On the live medium
and in a virtual machine the session puts its overlay directories in front of it, and their keys
win over this directory's. A password login never reads it.

The image ships no such directory. The installer creates it on a single-account machine with an
encrypted root that logs in by itself. It then holds a `kscreenlockerrc` of
`[Daemon] LockOnStart=true`: the session comes up behind the lock screen, which is that machine's
login. Answering "no password after the disk passphrase" leaves the directory out.

The setting belongs to the automatic login and not to the account. Turning autologin off in System
Settings later therefore does not leave every password login locked as well.

### `/etc/kpkg.conf`

This file says where the package manager [`kpkg`](glossary.md#kpkg) keeps its trees: the
directories it reads [ports](glossary.md#port) from and the ones it downloads, builds and records
packages in.

**How the file is read.** The file is written as shell assignments, `NAME="${NAME:-default}"`,
and two programs read it:

- `kpkg` parses it itself, reading `NAME=value` with no space before the `=` (a line spelt
  `NAME = value` is ignored) and unwrapping the `${...:-...}`.
- It is also sourced by bash at the start of every port's build, so a shell expression in it runs
  there.

`KPKG_CONF` names a different file.

**The environment wins.** An exported environment variable of the same name always wins over the
file. The build phases from `40_lang` to `60_kernel` rely on that. Each one's `phase.env` exports
a `PORT_REPO` that names `/ports/core` and then the checkout's own `src/<area>` directories as the
build [chroot](glossary.md#chroot) sees them: `/kdos/src/system` and `/kdos/src/art` in every one
of them, and `/kdos/src/desktop` and `/kdos/src/daemons` as well in `50_desktop`.

**Variables that are not in the file.** The variables that change what `kpkg` does, as opposed to
where its trees are, are environment only. They are `KPKG_ROOT`, `KPKG_REQUIRE_SIG`,
`KPKG_STRICT_RECIPE`, `KPKG_KEEP_CACHE`, `KPKG_SKIP_INDEX`, the package store's `KPKG_STORE`,
`KPKG_STORE_CHECK`, `KPKG_STORE_SALT` and `KPKG_STORE_BASE`, and the rest, and they are listed in
[Packaging](../03-architecture/packaging.md#kpkg). The build sets the store's from
`make build KDOS_PKG_STORE=0|1|check` and `KDOS_PKG_STORE_MAX`; see
[Build](filesystem-and-ipc.md#build).

| Key | Default | Means |
|---|---|---|
| `PORT_REPO` | `/ports/core /ports/src/system /ports/src/art /ports/src/desktop /ports/src/daemons` | The port repositories — by default the ports tree, then the four areas of KDOS's own programs — separated by spaces and searched in order, at most eight; more warn and are ignored. A port is found as `<repo>/<name>/` or one shelf down as `<repo>/<shelf>/<name>/`, and a name at two paths in one repository is an error. See [Writing ports](../05-developer/writing-ports.md#shelves-and-how-a-port-is-found) |
| `SOURCE_DIR` | `/var/cache/kpkg/sources` | Downloaded source archives |
| `PACKAGE_DIR` | `/var/cache/kpkg/packages` | Built packages |
| `WORK_DIR` | `/var/cache/kpkg/work` | Where a port is unpacked and built |
| `PKGDB_DIR` | `/var/lib/kpkg/db` | The installed-package database |
| `FACETS` | `all`; `run` in the image's copy | Which [facets](../03-architecture/packaging.md#facets) of a package an install places: `all` every file, `run` the package without its development and documentation files, each left out listed in `$PKGDB_DIR/.facets/<name>`. Its line is `FACETS="${KPKG_FACETS:-all}"`, so the environment variable is `KPKG_FACETS`, not `FACETS`. Any other value warns and installs every facet. The build chroot keeps `all`; `70_image/017_stage.sh` writes `run` into the image's copy, so the medium and every machine installed from it have `run`, and `kdos update install --dev` installs a package whole there |

See [Packaging](../03-architecture/packaging.md).

### Other machine files

This table lists the remaining files the image ships under `/etc` that an administrator may need
to find. Each is in the format of the program that reads it.

| Path | Read by | Does |
|---|---|---|
| `/etc/ld-musl-x86_64.path` | musl's dynamic loader, at every program start | The shared-library search path, one directory per line: `/usr/lib`, then `/usr/lib64`. It replaces musl's built-in default, so `/usr/local/lib` is not searched. There is no cache to rebuild, and `ldconfig` (from the `musl` port) exits 0 without doing anything: a directory added here applies to the next program started |
| `/etc/sysctl.conf` | `/etc/init.d/10_sysctl.sh`, at boot | Unprivileged ICMP sockets for every group (`ping` needs no setuid bit), the `protected_*` link, FIFO and regular-file protections, fatal-signal logging and per-task delay accounting. On the network side: ICMP redirects neither accepted (IPv4 and IPv6) nor sent, and the loose reverse-path filter (`rp_filter = 2`). Kernel addresses in `/proc` are hidden from accounts other than root (`kernel.kptr_restrict = 1`). The script runs `sysctl --system`, which applies every file in `/etc/sysctl.d` first and this file last, so a setting here wins over a drop-in |
| `/etc/hosts` | The resolver | `localhost` for both address families, and `127.0.1.1 kdos`, which `kdos-settingsd` and the installer rewrite with the host name, so the machine's own name resolves without a network |
| `/etc/nsswitch.conf` | glibc programs | musl ignores this file. It is there for glibc tools inside boxes and anything else that consults it, and names `files`, then `dns` for hosts |
| `/etc/shells` | `chsh`, and programs that check a login shell | `sh`, `bash`, `zsh` and `fish`, each under both `/bin` and `/usr/bin`. zsh and fish are ports, so their lines name a shell that is there only once it is installed |
| `/etc/issue` | `agetty`, before each console login, because every `agetty` line in `/etc/inittab` and `kdos-dm` names it with `--issue-file`: agetty built against musl reads no issue file unless one is named | The pre-login banner: the system name, kernel release, architecture, host name and terminal line |
| `/etc/vtrgb` | `kdos-getty`, on every console it starts | The sixteen console colours, in `setvtrgb`'s format. `kdos theme` rewrites it in the new accent, through `kdos-powerd` and `kdos-bootctl theme`, and each console takes it at its next login prompt |
| `/etc/modules-load.d/*.conf` | `/etc/init.d/02_modules.sh`, at boot | Modules loaded unconditionally: `tun` and `overlay` for containers, the virtual-machine display drivers, the `nct6775`, `it87` and `drivetemp` sensor drivers, and `i2c-dev` |
| `/etc/modprobe.d/kdos-sdr.conf` | `modprobe` | Blacklists `dvb_usb_rtl28xxu`, so an RTL-SDR stick is free for the SDR tools rather than claimed as a TV tuner |
| `/etc/modprobe.d/kdos-am53c974.conf` | `modprobe` | Blacklists `am53c974`, the AMD Am53C974 SCSI driver, whose `esp_scsi` panics this kernel as it probes QEMU's `am53c974` controller; udev never loads it |
| `/etc/alsa/conf.d/99-kdos-pipewire.conf` | Every ALSA program | Defines two devices, `kdos_pipewire` (through PipeWire) and `kdos_card` (the sound card directly, with no sound server), and makes ALSA's default whichever the environment variable `KDOS_ALSA_DEFAULT` names, `kdos_pipewire` when it is unset: `KDOS_ALSA_DEFAULT=kdos_card aplay x.wav` plays straight to the card |
| `/etc/default/pcscd` | `/etc/init.d/47_pcscd.sh`, at each start | pcsc-lite's own keys, every one commented out: `PCSCD_ARGS` (extra `pcscd` arguments), `PCSCLITE_FILTER_IGNORE_READER_NAMES` (readers to hide, by a word of their name, `:` between words), `PCSCLITE_FILTER_EXTEND_READER_NAMES` (text added to every reader's name) and `PCSCLITE_HP_DROPDIR` (the USB driver directory). One `KEY=value` per line, parsed and not sourced: the quotes are removed, `$HOSTNAME` is the one expansion, and any other key is reported and skipped. `sudo service restart pcscd` applies an edit |
| `/etc/default/useradd` | `useradd`, at each new account | `GROUPS=audio`: every ordinary account joins `audio`, whose members get PipeWire's real-time limits, whether System Settings, AccountsService, Plasma Setup or a hand-run `useradd` makes it; `-G` replaces this list rather than adding to it, and `useradd -r` ignores it. `CREATE_MAIL_SPOOL=no`: no mailbox for a new account, as `/etc/login.defs` names no `MAIL_DIR` and the image has no mail spool. Every key it does not set keeps `useradd`'s compiled default, which `useradd -D` prints beside it; `useradd -D` with a flag (`-s` for the shell, `-b` for the home base) writes every key into the file |
| `/etc/pipewire/pipewire.conf.d/99-kdos-vm.conf` | PipeWire | In a virtual machine only, raises the audio quantum (the block of frames PipeWire processes in one cycle) and its floor to 4096, and its ceiling to 8192 |
| `/etc/security/limits.d/30-kdos.conf` | `pam_limits`, at every login | Real-time priority 1 for every account, so KWin may run the threads that read input and commit frames at the lowest real-time priority; a file capability on `kwin_wayland` does not survive kpkg's archive. PipeWire's `25-pw-rlimits.conf` gives the `audio` group priority 95 for the sound graph, and a group entry outranks this one |
| `/etc/samba/smb.conf` | Samba, for Dolphin's *Share* tab | A standalone server with user shares under `/var/lib/samba/usershares`, at most 100, guests allowed on a share that asks for them, and no printers. `/etc/init.d/83_samba.sh` starts `smbd` at boot only when the `sambashare` group has a member, a usershare exists or this file defines a share below `[global]`; an account just added to `sambashare` starts it at its next login, through `kded-kdos` and `kdos-powerd`, because `net usershare add` needs a running `smbd`. Other machines reach a share only once the firewall's `smb` service is opened |
| `/etc/polkit-1/rules.d/50-kdos.rules` | `polkitd` | Grants members of `wheel` at the machine the named polkit actions the desktop calls, without a prompt; see the [security model](../03-architecture/security-model.md) |
| `/etc/udev/rules.d/70-kdos-*.rules` | `udevd` | Device access by group: serial, SDR, logic-analyser, debug-probe, instrument, scanner, camera, security-key and GPIO devices to `dialout`, gamepads to `input`, the graphics card's I²C buses (DDC/CI, through which PowerDevil sets an external monitor's brightness) to `video` and to the user at the seat, and Brother P-touch label printers to `lpadmin`. Two more hide devices from the desktop: the PC floppy controller's drives, which udisks would list with no disk in them, and the live medium itself |

---

## Shipped configuration for third-party software

KDOS ships settings for programs it did not write, so that a new account gets a working,
consistently coloured setup and not each program's own defaults. Most of these files are in
`/etc/skel`, the directory a new account's home is filled from, so the table shows them at their
place in your home. They are yours to edit, except the ones marked *Generated*, which `kdos theme`
rewrites.

Many of these programs are not on the installation medium, which carries a base set of
applications. Their files are in every home all the same, so a program you add later with
`sudo kdos update install <port>` starts already set up. That command installs a
[port](glossary.md#port), and it runs through `sudo` because it changes the system. The
[ports catalogue](ports-catalogue.md) lists every port.

| Path | For | Notes |
|---|---|---|
| `~/.config/btop/btop.conf` | The system monitor `btop` | |
| `~/.config/btop/themes/kdos.theme` | btop's colours | Generated |
| `~/.config/kdos/ls-colors` | `LS_COLORS`, loaded by `~/.bashrc` from `${XDG_CONFIG_HOME:-~/.config}/kdos/ls-colors`, where `kdos theme` writes it | Generated |
| `~/.config/kdos/fzf-colors` | fzf's `--color` flags, sourced by `/etc/profile.d/30-kdos-colors.sh` | Generated. See the note on `FZF_DEFAULT_OPTS` under [Shell environment](#shell-environment) |
| `~/.config/bat/config` | The pager `bat` | One line: `--theme="kdos"` |
| `~/.config/bat/themes/kdos.tmTheme` | bat's theme, selected by file name | Generated |
| `~/.config/micro/settings.json` | The editor `micro` | Selects the generated colour scheme |
| `~/.config/micro/colorschemes/kdos.micro` | micro's colour scheme | Generated |
| `~/.config/helix/themes/kdos.toml` | helix's theme | Generated. Read by the host's helix and by a helix installed in a box, which shares this `$HOME`. Nothing selects it: write `theme = "kdos"` in helix's `config.toml` yourself |
| `~/.config/nvim/init.vim` | The editor `neovim` | Turns on `termguicolors` and selects the generated colour scheme |
| `~/.config/nvim/colors/kdos.vim` | neovim's colour scheme | Generated |
| `~/.config/git/config` | git | Sets `delta` as the pager and includes the generated colours |
| `~/.config/git/kdos-delta` | delta's colours | Generated |
| `~/.config/newsboat/config` | The feed reader `newsboat` | Includes the generated colours |
| `~/.config/newsboat/kdos-colors` | newsboat's colours, as 256-colour indices | Generated |
| `~/.config/aerc/stylesets/kdos` | aerc's style set | Generated |
| `~/.config/tmux/tmux.conf` | The terminal multiplexer `tmux` | |
| `~/.config/tmux/themes/kdos.conf` | tmux's colours | Generated |
| `~/.config/starship.toml` | The shell prompt `starship` | Only the palette block between its markers is generated; the rest is yours |
| `~/.config/yazi/theme.toml` | The file manager `yazi` | Generated; see [below](#configyazithemetoml) |
| `~/.config/fastfetch/config.jsonc` | The system-information tool `fastfetch` | The login banner runs it with its own logo turned off |
| `~/.config/lf/lfrc`, `~/.config/lf/preview` | The terminal file manager `lf` | |
| `~/.config/GIMP/3.0/gimprc` | GIMP | Selects the system theme; without it GIMP keeps its own |
| `~/.config/keepassxc/keepassxc.ini` | KeePassXC | Selects the `classic` theme, so the KDOS colour scheme applies; without it KeePassXC draws its own grey or light style in every accent |
| `~/.config/fcitx5/profile` | The input method `fcitx5` | Not in `/etc/skel`: the session writes it at the first login, before KWin starts fcitx5, when the home has none (`kdos_session_fcitx5_profile` in `/usr/local/lib/kdos/session-common.sh`). One group, `Default`, whose `Default Layout` is the system layout from `/etc/kdos/xkb.conf` — the first entry of `XKBLAYOUT`, with the first of `XKBVARIANT` after a dash, such as `de-nodeadkeys`; locale1's layout when the file names none, else `us` — and its items: `keyboard-<layout>`, `pinyin`, `anthy` and `hangul`, then `m17n_hi_inscript` and `m17n_ta_tamil99` when fcitx5-m17n's add-on is installed and the machine is set up for India (`in` among `XKBLAYOUT`'s layouts, or `/etc/localtime` linking to `Asia/Kolkata`, the rule the installer ticks `lang-in` by). With *Allow Overriding System XKB Settings* on, fcitx5 writes the group's layout into `~/.config/kxkbrc`, so a profile naming another layout would replace the system's in the session and at the lock screen; `/etc/xdg/fcitx5/conf/wayland.conf` turns that option off, and the Input Method page can turn it back on. A profile that exists is never rewritten |
| `~/.config/vlc/vlcrc` | VLC | `qt-privacy-ask=0` under `[qt]`, so the first-run privacy dialog never opens, and `metadata-network-access=0` under `[core]`, so no album art or track details are fetched, the dialog's own default. VLC rewrites the file whole, without its comments, when its preferences are saved |
| `/etc/yt-dlp/config` | `yt-dlp`, and Haruna, mpv and PlasmaTube through it; AudioTube for its JavaScript runtimes | Not in `/etc/skel`: the system-wide file every run of the `yt-dlp` command reads. A program that imports yt-dlp as a Python module reads no configuration file; AudioTube is patched to take `--js-runtimes` and `--remote-components` from it, and nothing else. `--js-runtimes quickjs`, so yt-dlp solves YouTube's JavaScript challenges with `qjs` from quickjs-ng and the solver scripts of python3-yt-dlp-ejs; without a runtime most YouTube videos list no playable format. A `~/.config/yt-dlp/config` of your own adds to it, and `--ignore-config` skips both |
| `~/.config/mimeapps.list` | Your own choices of which application opens which file type | Ships with an empty `[Default Applications]` section. This file outranks the system tables, and the *Open With* dialog's *Remember* writes to it |
| `~/.config/tealdeer/config.toml` | The `tldr` client `tealdeer` | Installed into `/etc/skel` by the `tealdeer` package. `cache_dir` is `/usr/share/tldr`, where the pages ship, so nothing is downloaded. `tldr --update` needs a `cache_dir` you can write |
| `~/.bashrc`, `~/.bash_profile` | bash | `.bashrc` reads `/etc/bash.bashrc` — through `/run/host` inside a box, since `$HOME` is shared with every box — and `kdos/ls-colors` under `$XDG_CONFIG_HOME` (`~/.config` when unset), the file `kdos theme` writes. `.bash_profile` reads `.bashrc` |
| `~/.hushlogin` | `login` | Empty. Its presence stops `login` printing `/etc/motd` and the last-login line, so the banner `/etc/bash.bashrc` draws is the only one. Deleting it makes each console login print both before that banner |

The standard user directories (Documents, Downloads and the rest) are made at the first login by
`xdg-user-dirs`, which writes `~/.config/user-dirs.dirs`.

### Default handlers

A default handler is the application that opens a given type of file. Edit these lists when you
want a file type to open in a different application.

Dolphin, every KDE program and `kdos-appbox open` (which is also `xdg-open`) all decide which
application opens a file type the same way, in freedesktop's order. Inside the session and out,
`XDG_CURRENT_DESKTOP` is `KDE`, so the desktop-named lists are `kde-mimeapps.list`. The lists are
read from top to bottom:

| Path | Scope |
|---|---|
| `~/.config/kde-mimeapps.list`, then `~/.config/mimeapps.list` | This account |
| `/etc/xdg/kde-mimeapps.list`, then `/etc/xdg/mimeapps.list` | The administrator's, system-wide |
| `/usr/share/kdos/xdg/kde-mimeapps.list` | KDOS's defaults, one line per file type. A line may name several applications, best first: every video type, `audio/webm` and `audio/ac3` read `org.kde.haruna.desktop;vlc.desktop;`, so they open in Haruna, and in VLC once Haruna is removed; the installation medium carries both |

The sections of those files are read in this order:

1. In each file the `[Default Applications]` section is read first.
2. The account files' `[Added Associations]` are read after the account defaults and before the
   system tables.
3. The generated `mimeinfo.cache` files beside the installed launchers are consulted last.

Three more rules apply:

- KService and GLib read `[Added Associations]` and `[Removed Associations]` only from a file
  named `mimeapps.list`, never from a `kde-mimeapps.list`. A removal KDOS ships therefore goes in
  `/etc/xdg/mimeapps.list`.
- An entry counts only while its application is installed, so a list naming a removed application
  falls through to the next one.
- `testing/mimecheck.py`, which the tree's preflight check runs, fails when the shipped list names
  an application no port installs.

Which application each shipped line names is in [Applications](../02-user-guide/applications.md).

### Midnight Commander

Midnight Commander, `mc`, is a file manager that runs in a terminal. KDOS ships three files for
it:

| Path | Holds |
|---|---|
| `~/.config/mc/ini` | How `mc` behaves: the KDOS skin, `F3` views internally, `F4` edits with `$EDITOR`, no exit confirmation, and the panel's directory in the window title |
| `~/.config/mc/mc.ext.ini` | What `Enter` does on a file |
| `~/.config/mc/menu` | `mc`'s `F2` user menu |

**`ini`.** The section is part of the key. `mc` reads its behaviour flags from
`[Midnight-Commander]` and its screen layout from `[Layout]`, and a key under the wrong header is
silently ignored. `kdos theme` merges `skin` into `ini` and does not replace the file. It writes
the skin itself to `~/.local/share/mc/skins/kdos.ini`, because `mc` looks for skins only under
`<data>/mc/skins`, `/etc/mc/skins` and `/usr/share/mc/skins`.

**`mc.ext.ini`.** This file replaces the system file entirely, because `mc` does not merge the
two. It carries only the archive rows whose helper is on the image. Every other file falls through
to `kdos-appbox open`.

**`menu`.** The `F2` menu has nine entries, each naming a program on the image:

- open with the desktop's handler
- show in Dolphin
- edit
- find in this folder
- terminal here
- add to Places
- share
- move to trash
- git status

### Shell environment

The environment is the set of named values, such as `PATH`, that every program receives when it
starts. The files below set it. Read this section when you want to know where a variable comes
from, or where to set one of your own.

A login shell, the shell that a login starts, reads these files, and so does the session:
`kdos-session-wrapper` starts Plasma from a login shell, so every desktop program inherits them.
`/etc/profile` runs first, and it runs every `*.sh` file in `/etc/profile.d`.

| Path | Sets |
|---|---|
| `/etc/profile` | `PATH=/usr/local/bin:/usr/bin:/usr/sbin:/bin:/sbin`, replacing any inherited value; `PKG_CONFIG_PATH` to the `pkgconfig` directories under `/usr` and `/usr/local`, followed by any value already set; `LANG=en_US.UTF-8` when `LANG` is unset; `TERM` only when it is empty or `dumb` (`linux` on a `/dev/ttyN` console, `vt100` elsewhere); `LINES` and `COLUMNS` when unset, to 24 and 80; and `USER`, `LOGNAME` and `HOME` from the account when the login did not set them. In bash it then reads `/etc/bash.bashrc` (below), *before* the `profile.d` files. In any other shell on a terminal it clears the screen and prints `/etc/motd` after them |
| `/etc/profile.d/00locale.sh` | `MUSL_LOCPATH` to `/usr/share/i18n/locales/musl`, where musl finds translated messages for a non-English `LANG`. From `musl-locales` |
| `/etc/profile.d/10-wayland.sh` | The session basics: `HOME` from `/etc/passwd` when it is empty; `XDG_RUNTIME_DIR` to `/run/user/<uid>` when unset and that directory exists; `XDG_CURRENT_DESKTOP=KDE`, `KDE_SESSION_VERSION=6` and `XDG_MENU_PREFIX=plasma-` unless already set, so a console or SSH shell opens files in the applications the desktop does; `DBUS_SESSION_BUS_ADDRESS` to `$XDG_RUNTIME_DIR/bus` when that bus exists; the defaults of `XDG_DATA_HOME`, `XDG_CONFIG_HOME`, `XDG_CACHE_HOME` and `XDG_DATA_DIRS` (not `XDG_STATE_HOME`, which each program then takes as `~/.local/state`); `/usr/share/kdos/xdg` appended to `XDG_CONFIG_DIRS`; `~/.local/bin` and `/usr/games` on `PATH`; the toolkit back ends (`QT_QPA_PLATFORM=wayland;xcb`, `MOZ_ENABLE_WAYLAND=1`, `SDL_VIDEODRIVER=wayland`, `CLUTTER_BACKEND=wayland`, and no `GDK_BACKEND`, so GDK tries Wayland first and an application that asks for X11 gets Xwayland); `GTK_USE_PORTAL=1`, so GTK 3's native file chooser and print dialog use the KDE portal; and `QT_QPA_PLATFORMTHEME=kde`, so Qt 6 applications read `kdeglobals` and Qt 5 applications read the qt5ct files `kdos theme` writes |
| `/etc/profile.d/20-lesspipe.sh` | `LESSOPEN` to `lesspipe.sh` from the `lesspipe` port, which the image carries, unless `LESSOPEN` is already set or `/usr/bin/lesspipe.sh` is missing; and `LESS=-R` unless `LESS` is set |
| `/etc/profile.d/20-timezone.sh` | `TZ=:/etc/localtime`. Written by `kdos-settingsd` and by the installer; not shipped with the image |
| `/etc/profile.d/30-kdos-colors.sh` | Sources the generated `~/.config/kdos/fzf-colors` and appends its colours to `FZF_DEFAULT_OPTS` |
| `/etc/profile.d/30-open.sh` | `BROWSER` to `xdg-open`, which on this image is `kdos-appbox open`, so the variable and the handler tables above agree |
| `/etc/profile.d/40-plocate.sh` | `LOCATE_PATH` to this account's own file index |
| `/etc/profile.d/45-mpd.sh` | `MPD_HOST` to `$XDG_RUNTIME_DIR/mpd/socket`, the socket the mpd user service serves, so `rmpc`, the ported mpd client, and any other that reads `MPD_HOST` reach the same daemon `kdos-mpctl` does |
| `/etc/profile.d/50-ssh-agent.sh` | `SSH_AUTH_SOCK` to `$XDG_RUNTIME_DIR/ssh-agent.socket`, once that socket exists; it starts nothing. The `ssh-agent` user service serves the socket from the account's first login to its last logout: one agent per account, shared by every login and everything the desktop starts, so `ssh-add` asks for a passphrase once. From `openssh` |
| `/etc/profile.d/50-sfeed.sh` | `SFEED_YANKER` to `wl-copy -n`, so `sfeed_curses`'s yank reaches the clipboard. From `sfeed` |
| `/etc/profile.d/50-opencl.sh` | `RUSTICL_ENABLE` to `iris,radeonsi`, the Intel and AMD drivers of Mesa's OpenCL implementation, the `mesa-opencl` port. Without it Rusticl offers no device and every OpenCL program finds none. `llvmpipe` is left out, so a machine with no supported GPU has no OpenCL device |
| `/etc/profile.d/bash_completion.sh` | No variables: in an interactive bash where bash-completion is not yet loaded, loads `~/.config/bash_completion` and then bash-completion. In a login bash `/etc/bash.bashrc` has already loaded it, so this file does nothing there. From `bash-completion` |
| `/etc/profile.d/gawk.sh` | No variables: the `gawkpath_*` and `gawklibpath_*` functions, which edit `AWKPATH` and `AWKLIBPATH`. From `gawk` |
| `/etc/profile.d/podman-docker.sh` | `DOCKER_HOST` to the rootless Podman API socket, `$XDG_RUNTIME_DIR/podman/podman.sock` (root's is `/run/podman/podman.sock`), so a Docker API client such as `lazydocker` finds `podman system service` while it runs — see [Containers](#containers) for what starts it. `/usr/bin/docker` is Podman's `docker` shim |
| `/etc/profile.d/vte.sh` | No variables: in a VTE-based terminal (GNOME Terminal and the like, which set `VTE_VERSION`), a prompt hook that reports the current directory, so a new tab opens where you are. Nothing in Konsole. From `vte3`, which also installs `vte.csh` for csh, a shell this image does not ship |
| `/etc/profile.d/Z97-byobu.sh` | Starts `byobu` at login, but only when asked: `LC_BYOBU=1`, an `LC_TERMTYPE` naming byobu, or the file `/etc/byobu/autolaunch`. Otherwise nothing. From `byobu` |

**Which files overwrite your own value.** Some of these set their values unconditionally:

- `/etc/profile` (`PATH`)
- `00locale.sh`
- `10-wayland.sh` (the toolkit back ends and the platform theme)
- `40-plocate.sh` (`LOCATE_PATH`)

`30-kdos-colors.sh` appends to whatever `FZF_DEFAULT_OPTS` holds. None of the others overwrites a
value you already exported.

The `less` filter decides what a file is with `file -L -s -b --mime` and nothing else, which is
why the image ships `file` with a full magic database.

**Inside Plasma.** `kdos-session-wrapper` then sets `XDG_CURRENT_DESKTOP=KDE` and the session's
`XDG_CONFIG_DIRS`, and removes `TERM`, `LINES`, `COLUMNS`, `QT_IM_MODULE` and `GTK_IM_MODULE`. A
variable you want in every Plasma program goes in a script in `~/.config/plasma-workspace/env/`,
which Plasma runs after it.

**In an interactive bash.** What depends on the terminal is set in every interactive bash instead,
in `/etc/bash.bashrc`, which guards itself so it runs once per shell. Its entries fall into two
kinds:

- Set in every interactive shell: the history settings, the shell options, the aliases that need
  no other program, the `nano` fallback for `EDITOR`, and `GPG_TTY`.
- Every other entry first checks that its program is installed.

The table lists them all:

| Variable or hook | Is |
|---|---|
| History | `HISTSIZE=50000`, `HISTFILESIZE=100000`, `HISTCONTROL=ignoreboth:erasedups`, timestamps (`HISTTIMEFORMAT='%F %T  '`), and `history -a` after every command, so concurrent shells do not lose each other's history. `ls`, `ll`, `la`, `cd`, `pwd`, `exit`, `clear` and `history` typed alone are not recorded (`HISTIGNORE`) |
| Shell options | `histappend`, `checkwinsize` and `cmdhist`; `autocd` (a directory name typed alone changes to it), `cdspell` and `dirspell` (small spelling mistakes in a directory name are corrected) |
| Aliases | Colour for `grep` and `diff`; `-i` on `cp`, `mv` and `rm`; `-p` on `mkdir`; `-h` on `df`, `du` and `free`; `path` prints `PATH` one directory per line; `ports` counts the installed packages; `..`, `...` and `....` go up one, two and three directories; `kfetch`, `kstatic` and `khelp` for `kdos-fetch-app`, `kdos-fetch-static` and `kdos help`. When their programs are installed: `ls`, `ll`, `la`, `lt` and `l` through `eza` (plain `ls` with colour otherwise); `cat` through `bat`; `top` through `btop`; `lg` for lazygit; `dud`, `dff` and `psx` for `dust`, `duf` and `procs` |
| Prompt | `starship` when installed, else a plain prompt that names the box inside one. Every prompt emits the OSC 133 marks a terminal uses to find where each command's output starts and ends |
| `EDITOR`, `VISUAL` | `nvim` when neovim is installed, replacing any exported value (with `vi` and `vim` aliased to it). Otherwise an `EDITOR` you exported is kept, else `nano`. `VISUAL` always equals `EDITOR` |
| `MANPAGER` | When `bat` is installed, `/usr/libexec/bat/man-pager`, from `bat`: it strips the page's overstrike and hands it to `bat -l man`. It is a script rather than a pipeline because `mandoc`'s `man` splits the variable on spaces and runs it without a shell. Without `bat`, and when nothing set it before, `less -Ps?e(END):?pB%pB\%..`: `mandoc` hands the pager the page as a temp file, and this prompt shows the position (a percentage, or `(END)`) in place of that file's `/tmp/man.…` name |
| `BAT_THEME` | `ansi` |
| `FZF_DEFAULT_OPTS`, `FZF_DEFAULT_COMMAND`, fzf's keys | fzf's layout and a fixed phosphor-green colour set, and, when `fd` is installed, `fd --type f --hidden --follow --exclude .git` as the file source. fzf's own key bindings (`Ctrl+T`, `Alt+C`) and completion are loaded too. The login shell itself runs this file before the `profile.d` files, so there `30-kdos-colors.sh` appends the accent colours afterwards and they win; every shell started after it, such as each terminal window, runs this file again and the assignment replaces them |
| `GPG_TTY` | This shell's terminal, where `pinentry` asks for a passphrase when the session has no display to draw its dialog on |
| `lfcd` | A function from `lf`'s `lfcd.sh`: runs `lf` and leaves the shell in the directory `lf` quit in |
| `j` | `zoxide`'s jump command |
| `atuin init bash` | `Ctrl+R` searches atuin's history database, and every command is recorded there. The Up arrow stays readline's. atuin brings its own `bash-preexec`, which removes `ignorespace` from `HISTCONTROL`, so a command typed after a space is recorded too |
| Completion | bash-completion's programmable completion, outside POSIX mode |
| Banner | In the first shell of a login (`SHLVL` 1), on a terminal and outside a box: `kdos-banner`, or `fastfetch` where that is missing, or `/etc/motd` where both are |

Packages also install system-wide files for the tools above:

| Path | From | Does |
|---|---|---|
| `/etc/gitconfig` | `git-lfs` | Registers the `lfs` filter, so cloning an LFS repository checks out content rather than pointer files, with no `git lfs install` |
| `/etc/nanorc` | `nano` | Includes every syntax definition under `/usr/share/nano` |
| `/usr/lib/NetworkManager/conf.d/10-kdos-dns.conf` | `networkmanager` | `dns=dnsmasq`: a local caching `dnsmasq` on `127.0.0.1`, with split DNS for VPNs. A file of the same name in `/etc/NetworkManager/conf.d` overrides it |
| `/etc/NetworkManager/conf.d/50-kdos-encrypted-dns.conf` | `kdos-settingsd`, while [encrypted DNS](../02-user-guide/administration.md#encrypted-dns) is on | Gives that `dnsmasq` the proxy on `127.0.0.54` for general names (`[global-dns-domain-*]`), with `resolve-mode=prefer` so a VPN's and a network's private domains keep their own servers. Turned on and off in System Settings; the next change there replaces it |
| `/etc/kdos/encrypted-dns.toml` | `kdos-settingsd`, while encrypted DNS is on | `dnscrypt-proxy`'s configuration: where it listens and the services it may ask. `41_encrypted-dns` starts the proxy only when it exists |
| `/usr/share/kdos/dns-providers` | `kdos-settingsd` | The encrypted DNS services System Settings offers, one per line |
| `/run/NetworkManager/conf.d/30-kdos-live.conf` | `04_live-root`, on the live medium only | Turns on the captive-portal check that `/usr/lib/NetworkManager/conf.d/20-kdos-connectivity.conf` ships off |
| `/usr/lib/udev/rules.d/79-kdos-net-name.rules` | `eudev` | Leaves a network interface the kernel's name, such as `eth0`, when it has no onboard, slot or path name, where udev would otherwise name it after its MAC address. The same package builds udev with `eudev` as its default naming scheme, which `net.naming_scheme=` on the kernel command line overrides; see [Network interface names](../02-user-guide/administration.md#network-interface-names) |
| `/etc/NetworkManager/dnsmasq.d/kdos-mdns.conf` | the base filesystem | `server=/local/127.0.0.1#5380`: that `dnsmasq` forwards every `.local` name to [`kdos-mdnsd`](../04-programs/daemons.md#kdos-mdnsd), which asks Avahi. Without it no program but Avahi's tools and libcups resolves a `.local` name |
| `/etc/resolvconf.conf` | `openresolv` | `resolvconf`'s own settings. It is the one writer of `/etc/resolv.conf`, for NetworkManager, `dhcpcd` and `wg-quick` alike |
| `/etc/resolv.conf` | the base filesystem | Read by musl's resolver at every name lookup. Before a network is up it names only `nameserver 127.0.0.1`, where nothing answers until NetworkManager starts its `dnsmasq`, so an early lookup fails at once and reaches no outside resolver. `resolvconf` replaces it with the servers of the link that comes up. Its first line, `# Generated by resolvconf`, is openresolv's signature: `resolvconf` refuses to replace a file that does not start with it, and every `resolvconf -a` then fails |
| `/etc/sudoers.d/00-sudo` | `sudo` | Mode 0440. Members of `wheel` may run anything. `secure_path` is `/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin`, which is what lets `sudo kdos` find `kdos`. `EDITOR`, `VISUAL` and `SUDO_EDITOR` survive `env_reset`, so `sudoedit` and `visudo` open your editor; with none of the three set they open `nvim`, or `nano` where neovim is not installed |
| `/etc/zsh/zprofile`, `/etc/zsh/zshrc` | `zsh` | A login zsh reads `/etc/profile`; every interactive one runs `atuin init zsh` |
| `/etc/fish/conf.d/kdos-profile.fish`, `/etc/fish/conf.d/atuin.fish` | `fish` | A login fish runs `/bin/sh` to read `/etc/profile` and takes the variables it sets, adding the `PATH` directories fish lacks at the end of its own; every interactive one runs `atuin init fish` when atuin is installed. A file of the same name in `~/.config/fish/conf.d` replaces either |
| `/usr/share/tor/tor-service-defaults-torrc` | `tor` | The defaults `69_tor` starts Tor with: `User tor` and `DataDirectory /var/lib/tor`. `/etc/tor/torrc`, which the package does not ship and whose existence starts the service, overrides them |

### Containers

The files under `/etc/containers` set how the container tools behave. A container is a group of
processes the kernel gives its own view of the filesystem, so a program inside it sees its own
system files and not the machine's. The container engine on KDOS is podman, and a
[box](glossary.md#box) is a podman container.

`/etc/containers` belongs to one package, `containers-common`. `podman`, `buildah` and `skopeo`
all depend on it, because all three read all of it.

| Path | Sets |
|---|---|
| `/etc/containers/containers.conf` | `cgroupfs` as the cgroup manager (there is no systemd to delegate one); the file event logger; `crun` as the runtime; `netavark` with the `nftables` firewall driver; `pasta` for a rootless container's network |
| `/etc/containers/storage.conf` | The overlay driver, mounted through `fuse-overlayfs`, and no store path: root's store is the engine's default, `/var/lib/containers/storage`, and an ordinary account's is its own under `~/.local/share/containers/storage`. A `graphroot` or `runroot` here is read by rootless podman too, which cannot write root's store, so every rootless container would fail with `mkdir /var/lib/containers/storage: permission denied`. When an installed system moves an account to the kernel's own overlay driver is in [Storage drivers](../04-programs/kdos-appbox.md#storage-drivers) |
| `/etc/containers/registries.conf` | `docker.io` as the one registry a short image name is looked up in |
| `/etc/containers/policy.json` | Upstream's default: any image is accepted and no signature is checked. Without this file every pull refuses to start |

A pod's infra container and `podman run --init` use `catatonit`, a static init at
`/usr/lib/podman/catatonit`. A box profile's `init = yes` is a different thing: it asks distrobox
to boot the image's own init system.

**The Podman API socket starts on demand.** Some tools talk to Podman through a socket that
`podman system service` serves. Both *Containers* menu entries, `podman-tui` and `lazydocker`, run
through `kdos-podman-api`, which does three things:

- It starts `podman system service` when nothing answers on
  `$XDG_RUNTIME_DIR/podman/podman.sock` (`/run/podman/podman.sock` for root).
- It sets `DOCKER_HOST` to that socket.
- It gives `podman-tui` a default connection named `kdos-local` through
  `CONTAINERS_CONF_OVERRIDE`.

A default connection you set with `podman system connection default` takes precedence, and a
`CONTAINERS_CONF_OVERRIDE` you exported yourself is left alone. The service exits after five
minutes with no client.

The two programs behave differently when you type their names at a prompt:

- `lazydocker` reaches the socket only while a service is running, through the `DOCKER_HOST` that
  `podman-docker.sh` exports. `kdos-podman-api lazydocker` starts one first.
- A bare `podman-tui` has no connection at all, running service or not, unless it runs through
  `kdos-podman-api` or you add one with `podman system connection add`.

**Compose files run through `podman-compose`**, from the `development` group or `kdos update
install podman-compose`. A compose file describes several containers that are started together.
`podman compose` hands its arguments to the first compose provider it finds on `$PATH`
(`compose_providers` in `containers.conf`, unset here, keeps upstream's list), and
`podman-compose` is the one KDOS ports. It starts each service through the podman command, so it
needs no API socket. `docker-compose`, which talks to the socket, is not a port.

### Mail, calendar and contacts

These are the files of the mail, calendar and address-book tools that run in a terminal.

| Path | For | Notes |
|---|---|---|
| `~/.mbsyncrc` | Fetching mail with `mbsync` | Mode 600, because it holds a password. Blank lines separate sections, so a commented-out block must keep its blank lines or a `Channel` ends up inside the `Store` above it. Ships with no accounts |
| `~/.msmtprc` | Sending mail with `msmtp` | Mode 600: msmtp refuses a file with a `password` line that others can read (`passwordeval` avoids the question). `/usr/sbin/sendmail` and `/usr/bin/sendmail` are links to msmtp. Ships with no accounts |
| `~/.config/notmuch/default/config` | The mail index `notmuch` | `mail_root` is relative and expands against `$HOME`, so one shipped file suits every account. It names `~/Mail`, as do the other two files |
| `~/.config/notmuch/default/hooks/` | What `notmuch new` does around the scan | `pre-new` fetches with `mbsync -a`, `post-new` tags. A failing `pre-new` stops `notmuch new`, so a failed fetch is not reported as an empty inbox |
| `~/.config/khal/config` | The calendar `khal` | Active, not commented out: khal with no `[calendars]` section refuses to start, so it points at a store holding one empty calendar. It uses `type = discover` over `~/.local/share/calendars/*`, so each directory there is a calendar; the image ships one, `personal`, which `khal import` writes into, and with none khal has no calendar to import into. The `[locale]` dates are ISO, which scripts that parse khal's output depend on |
| `~/.config/vdirsyncer/config` | Syncing a calendar or address book | Active but with no pair configured: `vdirsyncer sync` then exits 0 silently and creates nothing. `[general]` and `status_path` are the minimum that parses. `conflict_resolution` has no safe default, and the commented example says so |
| `~/.config/khard/khard.conf` | The address book `khard` | Active for the same reason: khard with no entry exits 3. Its one book is `~/.local/share/addressbooks/personal`, outside `~/.local/share/contacts`, which Akonadi's default address book claims. `khard list` on an empty book prints `Found no contacts` and exits 1, which means "nothing matched", not a fault |
| `~/.config/aerc/aerc.conf` | The mail client `aerc`: what it shows and how it renders a message part | Only the keys that differ from aerc's built-in defaults, plus `[filters]`, which has no defaults behind it and so replaces the whole set |
| `~/.config/aerc/accounts.conf` | Your mail accounts | Not shipped. aerc refuses to start with one that group or others can read, and every shipped file is mode 644; with no file, aerc's setup wizard writes it at mode 600 |
| `~/.config/aerc/binds.conf` | aerc's keys | Not shipped. aerc's built-in bindings are empty and this file is the only source, so a partial file would unbind every key it did not name |

In `aerc.conf`, a `[filters]` row names the program that turns one type of message part into text
aerc can show. Every `[filters]` row except `colorize` goes through `kdos-part`, one script
installed in aerc's filter directory. Its error output becomes the message body, so a row naming a
program that is not installed shows the shell's `command not found` where the message should be.
A type with no `[filters]` row gets aerc's *No filter configured* card.

### `~/.config/yazi/theme.toml`

This file gives the file manager `yazi` the colours of the current accent. `kdos theme` generates
it, and edits are overwritten.

The file is partial on purpose. yazi layers it *over* its own `theme-dark.toml` preset key by key,
so only what the palette decides is written, and the preset's icons, separators and file-type
rules stay. `[flavor]` is not written, because it is the one part the preset splits between dark
and light mode.

### Speech-to-text models

Speech-to-text turns a recording of someone speaking into written text. Dolphin's *Transcribe*
action and `kdos speech transcribe` do it with a
[whisper.cpp](https://github.com/ggml-org/whisper.cpp) model, the data file the program
recognises speech with.

Neither whisper.cpp nor a model is on the installation medium. You add them in two steps:

- `sudo kdos update install whisper.cpp` adds the program.
- Either `sudo kdos update install whisper-model-base-en`, which puts `base.en` in
  `/usr/share/whisper.cpp/models/`, or `kdos speech get` adds a model.

With no model anywhere, Dolphin offers no *Transcribe* entry.

There is no configuration key. Three locations are searched in order and the first hit wins.

| Order | Location |
|---|---|
| 1 | `$KDOS_WHISPER_MODEL` — one file, named exactly |
| 2 | `$XDG_DATA_HOME/whisper.cpp/models/`, by default `~/.local/share/whisper.cpp/models/` |
| 3 | `whisper.cpp/models/` under each system data directory, `/usr/share/whisper.cpp/models/` among them |

Four rules apply:

- When `$KDOS_WHISPER_MODEL` is set it is the only candidate. No directory is searched after it.
  A file that is missing or fails the check below leaves transcription unavailable; a different
  model is never quietly used in its place.
- In a directory the pattern is `ggml-*.bin`, and the first in sorted name order wins. It is not
  the newest that wins, so the choice is reproducible.
- A file counts only if its first four bytes are `lmgg`, the model format's magic (the fixed bytes
  that identify the format). A half-finished download therefore reads as *no model* and does not
  cause a crash.
- The directory name is upstream's own, so a model fetched by upstream's
  `models/download-ggml-model.sh` and one fetched by KDOS land in the same place.

**Getting a model.** `kdos speech list` prints the catalogue of twelve, grouped by size from about
32 MB to about 3.1 GB: `tiny.en-q5_1`, `tiny.en`, `tiny`, `base.en-q5_1`, `base.en`, `base`,
`small.en-q5_1`, `small.en`, `small`, `medium.en`, `large-v3-turbo` and `large-v3`. A name
containing `.en` is English-only. A `-q5_1` suffix marks a quantised, smaller copy of the model
named without it.

`kdos speech get <name>` downloads one into `$XDG_DATA_HOME/whisper.cpp/models` (no privilege
needed); with no name it gets `base.en`. It needs whisper.cpp's `whisper-cli`, and says so, naming
the install command, before downloading anything.

The download is guarded in three ways:

- The name is looked up in a table, never pasted into a URL.
- The download is checked against a SHA-256 built into the tool. A SHA-256 is a checksum: a short
  number computed from a file's bytes, which changes when any byte does.
- The file is moved into place only after both that and the `lmgg` check pass, so an interrupted
  download never leaves a file behind.

Upstream signs nothing; the checksum only says the bytes are the ones this tree was written
against (see the [security model](../03-architecture/security-model.md)). See
[`kdos speech`](../04-programs/kdos-command.md#kdos-speech).

`whisper-stream`, which transcribes a live microphone, uses the same model. It runs in a terminal
and opens no window.

### `~/.baresip/config`

This is the configuration of `baresip`, a SIP phone: a program for voice and video calls over the
internet. It is installed with `sudo kdos update install baresip`.

`baresip` writes `~/.baresip/config` on its first run, and only when the file does not exist. The
defaults below are therefore what a new account gets, and an edited file is never overwritten.
A module line in the file loads one of baresip's plug-ins, and a commented line loads nothing.

**Codecs and display.** Five module lines that upstream leaves commented are uncommented, because
the `baresip` port builds those modules: `opus.so`, `avcodec.so`, `vp8.so`, `vp9.so` and `sdl.so`.
(A line naming a module that is not installed is a startup error, which is why upstream comments
them all.)

**Audio.** The audio module is `pipewire.so`; `alsa.so` is written commented out. The build sets
baresip's default audio device to `pipewire,default`, so `audio_player`, `audio_source` and
`audio_alert` all name the PipeWire default and a call goes straight to PipeWire. `sndfile.so`
(call recording), `snapshot.so` and `ctrl_dbus.so` are built and left commented as upstream writes
them. The `aac.so` codec is built and not mentioned in the generated file.

**Video.** The display is on and the camera is off: which screen a picture goes to is a property
of the build, while sending your camera is a choice.

- Uncommenting `v4l2.so` turns the camera on. The generated `video_source` line already names
  `v4l2,/dev/video0`.
- `avformat.so` is the other video source, for a stream or file named in `video_source`.
- `x11.so` is not built.
- `fakevideo.so` (a null sink) and `vidbridge.so` (a loopback) stay commented.

## Generated files you should not edit

These files carry the current accent's colours into the terminal programs and into Qt 5
programs. `kdos theme` rewrites all of them whenever the accent or style changes, and seeds them
into `/etc/skel` when the image is built. Your edits are lost at the next change.

| Path | Read by |
|---|---|
| `~/.config/btop/themes/kdos.theme` | `btop` |
| `~/.config/tmux/themes/kdos.conf` | `tmux` |
| `~/.config/kdos/ls-colors`, `~/.config/kdos/fzf-colors` | `ls` and fzf |
| `~/.config/bat/themes/kdos.tmTheme`, `~/.config/micro/colorschemes/kdos.micro`, `~/.config/nvim/colors/kdos.vim`, `~/.config/helix/themes/kdos.toml` | The pager and editors |
| `~/.config/git/kdos-delta`, `~/.config/newsboat/kdos-colors`, `~/.config/aerc/stylesets/kdos`, `~/.config/yazi/theme.toml` | delta, newsboat, aerc and yazi |
| `~/.local/share/mc/skins/kdos.ini`, and the `skin` key in `~/.config/mc/ini` | Midnight Commander |
| The palette block in `~/.config/starship.toml` | The shell prompt, between its markers. The rest of the file is yours |
| `~/.config/qt5ct/qt5ct.conf` | Qt 5 programs. Merged: while `color_scheme_path` names a KDOS palette or none, the theme sets `color_scheme_path`, `custom_palette`, `style`, `standard_dialogs` (`xdgdesktopportal`, KDE's dialog through the portal) and `icon_theme` under `[Appearance]` and `general` and `fixed` under `[Fonts]`, and your other settings in it survive |

Plasma's own half of an accent is not generated here. Every colour scheme, Konsole profile, qt5ct
palette, wallpaper and [global theme](glossary.md#global-theme) was generated when the image was
built, by `kdos-theme` and `kdos-plasma-look`, and `kdos theme` chooses among them. It applies the
global theme, the colour scheme, the wallpaper and the Konsole profile through Plasma's own
settings. It moves each only while it still names a KDOS file, so a wallpaper or profile you chose
is left as it is.

To find out whether a generated file has drifted, run `kdos theme --audit`. It reports any of the
generated files that differ from what this machine's palette produces. See
[`kdos theme`](../04-programs/kdos-command.md#kdos-theme) and
[Theming](../02-user-guide/theming.md).

## See also

- [Administration](../02-user-guide/administration.md) — using these files in the jobs they belong to
- [Theming](../02-user-guide/theming.md) — the accents, Phosphor mode and what an accent switch changes
- [KWin](../04-programs/kwin.md) — the KWin defaults in context
- [kdos-appbox](../04-programs/kdos-appbox.md) — box profiles in full
- [The `kdos` command](../04-programs/kdos-command.md) — `kdos theme`, `kdos phosphor`,
  `kdos toggle`, `kdos update`, `kdos sandbox`
- [Packaging](../03-architecture/packaging.md) — `kpkg`, the binhost and the ports tree behind
  `kpkg.conf` and `update.conf`
- [The ports catalogue](ports-catalogue.md) — every port, several of which install the
  third-party files listed here
- [How KDOS is built](../05-developer/how-kdos-is-built.md) — how the `fs/` overlay that carries
  the shipped defaults in this chapter reaches the image
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#configuration) — configuration through
  plain files, compared with declarative systems and settings databases
- [Filesystem and IPC](filesystem-and-ipc.md) — the paths, sockets and bus names these files name

<!-- book-nav -->
---

*Part VI — Reference, chapter 40.* Previous: [39. Command index](command-index.md) · [Contents](../README.md) · Next: [41. Filesystem and IPC](filesystem-and-ipc.md)
