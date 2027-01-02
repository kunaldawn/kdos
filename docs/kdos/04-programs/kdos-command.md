# The kdos command

`kdos` is the command you type in a terminal to look after a KDOS machine. It says what the machine
is and what is wrong with it, sets its look, manages applications and backups, and updates the
system.

If you are new to KDOS, run these three first:

```sh
kdos help       # the everyday commands and the keys
kdos status     # what this machine is and what it is running
kdos doctor     # what is wrong with it
```

The same program answers to eleven other names, among them the service supervisor `ksvc`, the
boot-slot tool `kdos-bootctl` and the screenshot tool `kdos-shot`. They are at the end of this
chapter, under [The other names on this binary](#the-other-names-on-this-binary).

Words such as *box*, *pack*, *accent* and *binhost* are in the
[glossary](../06-reference/glossary.md). The same commands arranged by task are in
[Administration](../02-user-guide/administration.md).

## Synopsis

```sh
kdos <subcommand> [arguments...]
kdos <subcommand> --help     # its usage on standard output, exit 0
kdos help [--pager | --keys]
kdos version                 # also --version and -V
```

`kdos` alone is `kdos help`, and `-h` is `--help`. Help is recognised only as the first argument
after the subcommand. An unknown subcommand prints `kdos: unknown command '<name>' — try: kdos help`
on standard error and exits 1.

| Exit | Means |
|---|---|
| 0 | Nothing to report, or done |
| 1 | Something was found, or the action failed |
| 2 | Wrong usage, or it could not run at all |
| 127 | The program it hands over to is not installed |

A subcommand that differs says so in its section. Colour is used only when standard output is a
terminal, so output in a pipe is plain text.

`kpkg`, `ksvc`, `service`, `kdos-pack`, `kdos-appbox`, `kdos-box` and `kdos-boxsock` use the same
table, except that an unknown command exits 2. Their errors always go to standard error. `kpkg`'s
`install`, `remove`, `fetch` and `binhost` exit 1 for a missing operand, because the `kdos update`
of an installed release reads that status.

`kdos` never writes another program's settings file itself. It goes through Plasma's own tools and
`kwriteconfig6`, the session bus, or the daemon that owns the setting: `kdos-settingsd`,
`kdos-sysupdated` or `kdos-powerd`.

### Finding a subcommand

Every subcommand, in alphabetical order. Each name links to its section;
`kdos-doc 04-programs/kdos-command#kdos-theme` opens the one on `kdos theme` from a prompt.

| Subcommand | Answers |
|---|---|
| [`app`](#kdos-app) | Install, launch, remove, export and import containerised applications |
| [`appid`](#kdos-appid) | Does every open window have the launcher it claims? |
| [`backup`](#kdos-backup) | One restic snapshot, as `~/.config/kdos/backup.conf` says |
| [`checklist`](#kdos-checklist) | The first-run checklist, which ticks itself |
| [`clone`](#kdos-clone) | Copy this boot medium onto another, verified by read-back |
| [`cve`](#kdos-cve) | Offline vulnerability tracking against a vendored database |
| [`desk`](#kdos-desk) | Lay the panels out as one of the three desks, or put them back |
| [`doctor`](#kdos-doctor) | Check the machine for the faults KDOS is known to have |
| [`explain`](#kdos-why-and-kdos-explain) | Browse the recorded reasons behind the system's design |
| [`firmware`](#kdos-firmware) | Install the vendor firmware this machine's hardware asks for |
| [`hardware`](#kdos-hardware) | Each device of this machine, its driver, and whether it works |
| [`help`](#kdos-help) | The command list and the global shortcuts |
| [`hey`](#kdos-hey) | Ask KWin about windows, screens and boxes |
| [`hostname`](#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print or set the machine's name |
| [`image`](#kdos-image) | Make, verify and write signed slot images |
| [`in-vm`](#kdos-timezone-hostname-locale-keymap-and-in-vm) | Is this a virtual machine? |
| [`keymap`](#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print or set the console keymap |
| [`locale`](#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print or set the locale |
| [`march`](#kdos-march) | Measure whether a processor tuning flag is worth keeping |
| [`menu`](#kdos-menu) | Open KRunner on a named route |
| [`notify`](#kdos-notify) | Raise a notification |
| [`oracle`](#kdos-oracle) | One recorded lesson, picked for today |
| [`panel`](#kdos-panel) | Hide the panel and bring it back |
| [`persist`](#kdos-persist) | Keep a live session's writes across a reboot |
| [`phosphor`](#kdos-phosphor) | Phosphor mode: the CRT pass, its motion and its accent |
| [`places`](#kdos-places) | Dolphin's Places, and the way to add to them |
| [`privacy`](#kdos-privacy) | Who has the microphone, the camera and the screen |
| [`rebuild`](#kdos-rebuild) | Rebuild KDOS from the sources on this machine, offline |
| [`remind`](#kdos-remind) | Schedule a notification for later |
| [`report`](#kdos-report) | One redacted file to attach to a bug report |
| [`restarts`](#kdos-restarts) | Which running processes still use code an upgrade replaced |
| [`sandbox`](#kdos-sandbox) | Run a native program under a Landlock profile |
| [`search`](#kdos-search) | Find a port, a group or a boxed application by word, offline |
| [`season`](#kdos-season) | The holiday look: winter wallpaper, sounds and snow, on and off |
| [`settings`](#kdos-settings) | System Settings, at a page |
| [`share`](#kdos-share) | Send a file to another machine over one code word |
| [`speech`](#kdos-speech) | Transcribe, read aloud, and manage the models |
| [`status`](#kdos-status) | What this machine is and what it is running |
| [`theme`](#kdos-theme) | Set and audit the accent |
| [`thumb`](#kdos-thumb) | A file's thumbnail in the shared cache |
| [`tiling`](#kdos-tiling) | Auto-tiling on or off |
| [`timezone`](#kdos-timezone-hostname-locale-keymap-and-in-vm) | Print or set the time zone |
| [`toggle`](#kdos-toggle) | Stay-awake, night light, do-not-disturb and reduced motion |
| [`trash`](#kdos-trash) | The desktop's trash, from a prompt |
| [`update`](#kdos-update) | Check for and apply system updates across the A/B slots |
| [`verify`](#kdos-verify) | Check a file against its checksum files and its KDOS signature |
| [`version`](#kdos-version) | Release and build, kernel, C library, userland, session and accent; also `--version` and `-V` |
| [`webapp`](#kdos-webapp) | Web sites as applications: list, add, remove |
| [`why`](#kdos-why-and-kdos-explain) | What provides a path or a port, and why it is that way |

### Tab completion

Press `Tab` after `kdos` in bash or zsh to see its subcommands, and after a subcommand to see what
it takes: accents, desks, options, port names, file names. `kpkg`, `ksvc`, `service`, `kdos-box`,
`kdos-appbox`, `kdos-bootctl` and `kinstall` complete in bash as well. The files are in
`/usr/share/bash-completion/completions`.

`kdos-shot` and `kdos-share` complete only after `kdos` has been completed once in the same shell,
because their words are in its file and bash loads a completion by the command's own name.

zsh is not on the base image (`sudo kdos update install zsh`). It has completions for `kdos`,
`kdos-shot`, `kdos-share`, `kpkg`, `ksvc` and `service`, in `/usr/share/zsh/site-functions`. Its
completion is off until you add these lines to `~/.zshrc`:

```sh
autoload -Uz compinit
compinit
```

fish has no completion file for these commands. Run `fish_update_completions` there to make some
from the manual pages.

### Keyboard shortcuts

KDOS binds two of these commands to keys:

| Key | Runs |
|---|---|
| `Meta+Shift+T` | `kdos tiling toggle` |
| `Meta+Ctrl+Shift+N` | `kdos toggle night-light` |

Every other shortcut, and how to change one, is in [KWin](kwin.md#shortcuts).

---

## Orientation

### kdos help

```sh
kdos help            # print the sheet
kdos help --pager    # the same, through $PAGER (default less)
kdos help --keys     # the global shortcuts alone
```

The sheet says where software lives, lists the everyday commands, and lists the global shortcuts as
they are bound for your account, your own changes included. It needs no desktop session, so it works
at a console and over ssh. Before the first Plasma login there are no shortcuts to list, and the
sheet says so.

If the pager is missing or fails, the sheet is printed instead. The **KDOS Help** menu entry runs
`kdos help --pager` in a terminal.

### Manual pages and the book

This book is on every image, as HTML under `/usr/share/doc/kdos`. `kdos-doc` opens it at a page:

```sh
kdos-doc                                    # the title page
kdos-doc 04-programs/kdos-command           # a chapter
kdos-doc 04-programs/kdos-command#kdos-theme
```

| Where you run it | It opens in |
|---|---|
| A graphical session | The Help Center where it is installed, otherwise your browser |
| A text console or ssh | `lynx`, or `w3m` where `lynx` is absent |
| A pipe or a script, or no viewer installed | Nothing: it prints the page's file path |

A page is named as the book's own links name it, with or without `.md` or `.html`. `kdos-doc` exits
1 when the page is not in the book, 2 on bad usage, 0 when it printed a path, and otherwise with the
viewer's status.

Every `kdos-*` command also has a manual page, and so do `kpkg` and its other names, `ksvc`,
`service`, `kinstall` and `xdg-terminal-exec`. `man kdos` is the [Synopsis](#synopsis) above,
`man 7 kdos` lists the book's chapters, and `apropos kdos` lists the pages. They are made from this
book, and each ends with the `kdos-doc` command that opens its whole chapter.

The second book, *KDOS from Scratch*, builds KDOS package by package. It is not on the image:

```sh
sudo kdos update install kdos-kfs
```

It is then at `/usr/share/doc/kfs/index.html`, and as one file at `/usr/share/doc/kfs/kfs.pdf`.

### kdos status

```sh
kdos status
kdos status --bar      # one line: running boxes, exported applications
```

`kdos status` prints the running kernel, the accent, the number of installed packages, the exported
and boxed applications, the session you are in, and every box with its state. `Session` reads
`none (no elogind session)` over ssh. `Alien apps` counts the applications the image itself carries
in `/usr/share/kdos/alien-apps`, not the ones you installed.

### kdos version

```sh
kdos version
kdos version --json
```

```text
KDOS — Kool Desktop Operating System
  release  0.5
  kernel   7.4.0
  libc     musl
  userland GNU
  session  Plasma 6.8.4 (Wayland)
  accent   bone
```

These figures show the shape. The release comes from `/etc/kdos-release`. A release build reads
`0.5`, and any other build adds its commit, `0.5+<BUILD_ID>`, so a development image can be told from
the release.

`--json` prints one object for a script: `name`, `edition`, `version`, `build`, `build_date`,
`tree`, `slot`, `slot_state`, `previous_slot`, `previous_version`, `live`, `kernel`, `musl`,
`plasma`, `session`, `accent`, `cpu`, `memory` (in bytes), and the release's `home_url`,
`documentation_url`, `support_url` and `bug_report_url`. Every key is always there. One that is not
known is `null`, and the command still exits 0. Any other option exits 2.

### kdos doctor

```sh
kdos doctor [--json]
kdos doctor --cve [...]      # the same as kdos cve
```

`kdos doctor` looks for the faults KDOS is known to have and, where there is a fix, names it. Each
line is `ok`, `warn` or `skip`. A `skip` is something that cannot be checked here, with the reason:
a virtual machine has no Wi-Fi card, for example.

| Section | Checks |
|---|---|
| Kernel | Landlock, and microcode for this processor |
| Hardware | Wi-Fi regulation data, sound and NVIDIA firmware, whether you may open attached serial, camera and instrument devices, and the boot medium on a live session |
| Boxes | `kdos-packd`, the box programs, that you are uid 1000, and each box's confinement |
| Flatpak | That a sandbox can be made, `fusermount3` is setuid, the exported menu entries are on `XDG_DATA_DIRS`, and the document portal answers |
| Boot | Whether the start finished, whether this boot is confirmed, and whether the login screen gave up |
| Session | The Wayland socket, the session bus, elogind, KWin, plasmashell, the polkit agent, the portal and the wallet |
| Services | The KDOS daemons, udisks2, and the last update's problem |
| Containers | `/etc/subuid` and `/etc/subgid`, and whether podman opens your store |
| Desktop | The accent, Xwayland, the lock screen, the setuid helpers, `fcitx5`, and `~/.local/bin` on `PATH` |
| Security | Whether the password of `kdos` is still the shipped one, and whether ssh is on with it. Only root can read this, so an ordinary user gets no such section |

On a live session the box check is a `skip`, because what a box writes there ends with the session.

A lost setuid bit shows no error of its own, so this is worth knowing:

| Helper | Without its setuid bit |
|---|---|
| `unix_chkpwd` | The lock screen refuses every password |
| `newuidmap`, `newgidmap` | No box starts; podman exits 125 |
| `dbus-daemon-launch-helper` | Wi-Fi, fingerprints and firmware updates do not work, because no system service can be started on demand |

It exits 0 with no warnings, 1 with at least one and 2 for an unknown option. `--json` prints
`{"checks": [{"section", "level", "message"}, …], "warnings": N}`.

---

## The desktop

### kdos theme

```sh
kdos theme                    # the accent in force; also show, current
kdos theme <name>             # phosphor amber ice bone norton borland
                              #   perfect paper
kdos theme list | next | prev
kdos theme style <file>
kdos theme --audit [accent]   # also: audit
kdos theme --account <accent>
kdos theme --from-plasma [--account] <accent>
kdos theme --refresh
```

`kdos theme` shows or changes the [accent](../06-reference/glossary.md#accent), the colour set the
whole system wears. There are eight, and `bone` is the default. `list` marks the one in force with
`*`. What each looks like is in [Theming](../02-user-guide/theming.md).

Setting an accent changes, in this order:

1. your accent file, `~/.config/kdos/accent`;
2. Plasma's global theme, `org.kdos.<accent>.desktop`: colours, style, icons, cursor, decoration,
   splash and fonts. Your panels are not touched;
3. the wallpaper of the desktop and of the lock screen;
4. Konsole, including the tabs that are open;
5. the terminal programs: bat, micro, Helix, Neovim, delta, Newsboat, aerc, fzf, tmux, btop,
   Midnight Commander, Yazi, Starship and `LS_COLORS`, and a marked block in `~/.Xdefaults` for
   Tk and FLTK programs;
6. Qt 5 programs, through qt5ct, and Flatpak applications, which are given read access to your GTK
   and KDE colours;
7. Phosphor mode's tint, when the mode is on;
8. the boot menu, the splash, the text consoles and the login screen, which
   [`kdos-powerd`](daemons.md#accent) recolours for you.

It leaves alone what you chose yourself. A wallpaper, lock-screen picture, Konsole profile, qt5ct
palette or Yazi theme changes only while it is still one of KDOS's.

Step 8 cannot be done when the daemon is not running or refuses, or when the boot menu cannot be
written, as on the live medium. The last line then says what stayed as it was, and the exit status
is still 0. A failure in any other step exits 1, with the reason as the last line.

At a console or over ssh there is no desktop to change. Plasma then takes the theme at your next
login, and the command says so.

`--account` does everything but step 8, so it changes your account and not the machine. The
installer uses it for a new account. `--from-plasma` is what the desktop runs after you pick a KDOS
theme on the Global Theme page; it leaves out step 2.

`--refresh` switches nothing. It writes the files of steps 5 and 6 again in your accent, and puts the
accent's picture on the lock screen where the picture is one of KDOS's. The desktop runs it at your
first login on each version of KDOS, because a new version may write more files, or other colours. It
also keeps another Midnight Commander skin, and the style, icons, dialogs and fonts you set in qt5ct.

#### Style files

A style file carries a look to another person or machine. It holds an accent and Phosphor mode's
tuning, one `key = value` a line, and `kdos theme style <file>` applies it:

```ini
accent = amber
crt = 55
crt_scanlines = 60
crt_curve = 30
crt_fullscreen = true
```

Without `accent` the one in force is kept. A key it does not know is ignored with a warning.

#### Auditing

`kdos theme --audit` checks that the accent's files are all installed, that its colours still have
enough contrast, and that the files it generated in your home are what it would write today. It
changes nothing. Name another accent, as in `kdos theme --audit amber`, to see what switching would
change. It exits 0 when everything matches, 1 when something differs and 2 when it could not run.

### kdos phosphor

```sh
kdos phosphor on [--preset subtle|retro] [--terminus | --no-terminus]
kdos phosphor off
kdos phosphor status [--json]
kdos phosphor preset subtle|retro
kdos phosphor terminus on|off
kdos phosphor fullscreen on|off
kdos phosphor collapse | unfold | degauss
```

[Phosphor mode](../06-reference/glossary.md#phosphor-mode) makes the screen look like an old CRT
monitor. It is off by default and no key is bound to it. What it draws is in
[KWin](kwin.md#phosphor-mode), and what it costs in
[Theming](../02-user-guide/theming.md#phosphor-mode).

`on` loads the CRT effect and its login and log-out animations, sets the boot splash to match, and
puts the `phosphor` accent in place of `bone` or `paper`, which do not read as a CRT. With
`--terminus` it also sets the Terminus font.

It needs a graphics card. On a session that renders in software, `on` refuses and changes nothing.

`off` puts back every setting as it was. `on` records them in `~/.config/kdos/phosphor` before it
changes anything. There are two exceptions: the tuning stays for the next `on`, and an accent you
picked while the mode was on is kept.

| Verb | Does |
|---|---|
| `preset` | `subtle`, the default, is strength 55 with no scanlines or curve. `retro` is strength 55, scanlines 60 and curve 30. Values you edited by hand show as `custom` |
| `terminus` | The Terminus font alone |
| `fullscreen` | Whether a full-screen window is drawn through the effect too |
| `collapse`, `unfold`, `degauss` | Plays one of the animations now |
| `status` | The state, and whether this session can run the mode, with the reason when it cannot |

`preset`, `terminus` and `fullscreen` take effect at once while the mode is on, and are remembered
for the next `on` while it is off.

| Exit | Means |
|---|---|
| 0 | Done |
| 1 | A setting could not be written or put back |
| 2 | Wrong usage, or no Plasma session |
| 3 | The session renders in software |
| 4 | An animation was asked for while the mode is off |

When `kdos-powerd` does not answer, the mode still turns on and a line says the boot splash is
unchanged.

### kdos season

```sh
kdos season on [--snow] [--splash]
kdos season off
kdos season status [--json]
```

`kdos season` switches the holiday look on and off. Nothing turns it on by date.

`on` changes the desktop wallpaper, the lock-screen picture and the sound theme to their winter
versions. `--snow` adds falling snow to the wallpaper. `--splash` adds snow to the boot splash and
the winter picture to the login screen. A wallpaper, picture or sound theme you chose yourself is
left as it is.

`off` puts back what `on` found, from its record in `~/.config/kdos/season`. Anything you changed
again in the meantime is kept. Run it in the desktop session: outside one, the wallpaper cannot be
put back yet, so the record stays and the command exits 1.

Falling snow needs a graphics card, because it redraws the whole desktop every frame. `on --snow`
refuses on a session that renders in software. The Snowfall wallpaper can also be picked on the
Wallpaper page at any time of year, and that page does not refuse: on such a session it keeps the
processor busy.

With [Phosphor mode](#kdos-phosphor) on, the boot splash stays the CRT one until you turn that mode
off. From 7 January, a machine still wearing the look asks once whether to put it away.

It exits 0 when done, 1 when something could not be written or put back, 2 on wrong usage or with no
Plasma session, and 3 when `--snow` was refused.

### kdos desk

```sh
kdos desk                          # the desk in force
kdos desk status --json
kdos desk kdos | dock | tiling     # lay the panels out again
kdos desk undo                     # put the last panels back
```

A [desk](../06-reference/glossary.md#desk) is a ready-made arrangement of the panels. The three are
described in [Plasma's shell](plasma-shell.md#the-desks).

**Laying out a desk throws away the panels you arranged.** `kdos desk undo` puts the last ones back,
once. Each time, a dated copy of your panels file is also kept under
`~/.local/share/kdos/desk-backup/`. Nothing deletes those copies, and the path is the last line
printed.

The `tiling` desk turns [auto-tiling](#kdos-tiling) on and the other two turn it off. Outside a
session the desk is laid out at the next login.

`status --json` gives `desk`, `panels_edited` (whether you changed the panels since) and `undo` (the
saved panels, or `null`).

### kdos tiling

```sh
kdos tiling [status] [--json]
kdos tiling on | off | toggle [--only <desktop>[,<desktop>...]]
```

With auto-tiling on, windows are arranged side by side to fill the screen. It is off by default, and
`Meta+Shift+T` toggles it.

`--only` names the virtual desktops to tile and leaves the others floating. It needs a running
session, because it reads the desktops' names from KWin. Without `--only` the command works outside a
session too, and takes effect at the next login.

### kdos toggle

```sh
kdos toggle                  # list them and their state
kdos toggle <name>           # flip it
kdos toggle <name> on|off    # set it
```

| Name | When on |
|---|---|
| `stay-awake` | The machine does not sleep and the screen does not lock |
| `night-light` | The screen is warmed now and stays warm all day, in place of the schedule on the Night Light page |
| `dnd` | Notifications are held back |
| `reduced-motion` | KWin, Plasma and Phosphor mode draw no animations |

These are Plasma's own settings, so the applet or settings page for each shows what you set here.
`night-light on` fails while another program is holding Night Light off.

Run from a key or a menu, the command shows the new state as a notification instead of printing it.
An unknown name exits 2.

### kdos notify

```sh
kdos notify <summary> [body]
kdos notify --time | --battery | --dnd
```

This shows a desktop notification, which is useful at the end of a long job:

```sh
make && kdos notify "the build finished"
```

It plays the new-message sound, unless Do Not Disturb is on, and stays in the notification history.
Its sender is **KDOS Tools**, which has its own settings on System Settings' Notifications page.
When no notification server answers, the command says so and exits 1.

`--time` and `--battery` are meant for keyboard shortcuts. They show the time and date, or the
charge and how worn the battery is. `--dnd` is `kdos toggle dnd`.

### kdos remind

```sh
kdos remind in 20m tea
kdos remind at 15:30 call back
kdos remind tomorrow 9 stand-up
kdos remind ls | clear
kdos remind fire ID
kdos remind --ask            # a dialog asks for the whole line
```

| Form | Means |
|---|---|
| `in N<s\|m\|h\|d>` | That long from now, at most 300 days |
| `at HH[:MM]` | The next time the clock reads that, today or tomorrow |
| `tomorrow HH[:MM]` | That time tomorrow |

Everything after the time is the text of the notification. Any other form of time is refused.

Each reminder is a file, `~/.config/kdos/timers.d/remind-<id>.timer`, so it survives a logout. One
that fell due while the machine was off is delivered when it comes back, up to a day late, and one
you missed waits in the notification history. `ls` lists them, soonest first, and `clear` removes
them all. `fire` is what the timer runs to deliver one.

### kdos panel

```sh
kdos panel toggle
```

This hides the first panel, or brings it back. It exits 1 when plasmashell does not answer.

### kdos menu

```sh
kdos menu summon <route>     # KRunner on a named place
kdos menu toggle [<route>]   # the same; with no route, KRunner's toggle
```

A route is the name of a place in the system, such as `setup.network`. This opens
[KRunner](plasma-shell.md#krunner-and-the-kdos-runner) showing that place, and `Enter` goes there.
Use a route in a script or a shortcut, because it stays the same when menus are rearranged. Routes
are defined in `/etc/kdos/menu.conf` and your own `~/.config/kdos/menu.conf`; see
[Configuration](../06-reference/configuration.md#etckdosmenuconf-merged-under-configkdosmenuconf).

It exits 1 when KRunner does not answer.

### kdos settings

```sh
kdos settings              # System Settings
kdos settings network      # straight to a page
kdos settings kcm_kscreen  # or a module by its id
```

| Words | Page |
|---|---|
| `appearance` | `kcm_lookandfeel` |
| `look`, `accent` | `kcm_kdos_look` |
| `colors`, `fonts` | `kcm_colors`, `kcm_fonts` |
| `network`, `wifi` | `kcm_networkmanagement` |
| `bluetooth` | `kcm_bluetooth` |
| `sound`, `audio` | `kcm_pulseaudio` |
| `display`, `screens` | `kcm_kscreen` |
| `nightlight` | `kcm_nightlight` |
| `power` | `kcm_powerdevilprofilesconfig` |
| `keyboard` | `kcm_keyboard` |
| `shortcuts`, `keys` | `kcm_keys` |
| `mouse`, `touchpad` | `kcm_mouse`, `kcm_touchpad` |
| `time`, `date` | `kcm_clock` |
| `region` | `kcm_regionandlang` |
| `users` | `kcm_users` |
| `printers` | `kcm_printer_manager` |
| `notifications` | `kcm_notifications` |
| `accessibility` | `kcm_access` |
| `firewall`, `dns`, `boxes`, `health` | `kcm_kdos_firewall`, `kcm_kdos_dns`, `kcm_kdos_boxes`, `kcm_kdos_health` |
| `about` | `kcm_about-distro` |
| `system`, `updates` | `kcm_kdos_system` |
| `backup` | `kcm_kup` |
| `autostart` | `kcm_autostart` |
| `defaults` | `kcm_componentchooser` |

Any other word opens System Settings at its start. KDOS's own pages are described in
[KDOS's settings pages](kdos-settings.md).

### kdos places

```sh
kdos places                  # the places, one per line
kdos places add DIR [NAME]   # keep one
```

This lists Dolphin's Places, the folders in its side panel, and adds one. The name defaults to the
folder's own. A folder that is already there is not added twice.

Open Dolphin once before you use `add` in a new account. Until KDE has written its own
`user-places.xbel`, `add` refuses, because a file made here would leave out Home, Downloads and the
other default places. `F2` in `mc` adds the folder you are in.

### kdos thumb

```sh
kdos thumb <file>...          # the cached thumbnail of each
kdos thumb --path <file>      # where its thumbnail is or would be
```

This prints where the desktop keeps the thumbnail of a file, under `~/.cache/thumbnails`. It makes
none: a file manager does that the first time it shows the file. A thumbnail older than the file
counts as missing. It exits 0 when every file has a current one, 1 when any has none or does not
exist, and 2 on wrong usage.

### kdos trash

```sh
kdos trash <file>...          # move to the trash
kdos trash --list             # what is in it (also -l)
kdos trash --restore <name>   # put one back where it came from
kdos trash --rm <name>        # delete one for good
kdos trash --empty [-y]       # delete all of it
```

This is the same trash Dolphin shows, `~/.local/share/Trash`. A second file of the same name becomes
`notes.txt.1`, so nothing in it is overwritten. `--restore` does not overwrite either: when
something is already at the old path, it says so and changes nothing.

`--empty` asks first unless you give `-y`, and refuses when there is no terminal to ask on. A file on
another filesystem is refused, because it could only be copied and deleted, which cannot be undone.

### kdos verify

```sh
kdos verify [--notify] [--] FILE...
```

This checks a file you downloaded against what is beside it, and fetches nothing:

| Looks for | Checks |
|---|---|
| `<file>.sha512`, `<file>.sha256`, or a line naming it in `SHA512SUMS` or `SHA256SUMS` | The checksum |
| `<file>.sig`, in KDOS's own format | The signature, against the keys in `/etc/kdos/keys` |
| The signature inside a `.kpack` | The pack, against `/etc/kdos/keys/packs` |

A `.sig` of another kind, such as GPG's, is named and not checked. `$KPKG_KEYRING` and `$KDOS_KEYS`
name other key directories.

Each file gets one line: `verified`, `FAILED` or `not verified`, with the reason. Read the last one
carefully, because it means that nothing vouches for the file.

| Exit | Means |
|---|---|
| 0 | Every file passed at least one check and failed none |
| 1 | A check failed |
| 2 | A file could not be read, or wrong usage |
| 3 | Nothing vouches for at least one file, and none failed |

Dolphin's **Verify** action runs it with `--notify`, which shows the answer as a notification.

### kdos share

```sh
kdos share FILE...
kdos share --clipboard
kdos share                   # a file dialog asks for a file
```

This sends up to 32 files to another machine with `croc`, and needs no account. It prints a code
word and the command to type on the other machine:

```sh
CROC_SECRET=<code> croc --local     # Linux and macOS
croc --local <code>                 # Windows
```

The two machines must be on the same local network. On KDOS `croc` always passes `--local`, which
keeps the transfer there. On another system you must type `--local` yourself, or croc also tries a
public relay. To use that relay on purpose from KDOS, run `croc-relay`.

The receiver must be a different machine from the sender. KDOS's firewall lets the transfer through
on a local network. A firewall on the other machine must allow UDP port 9999 and TCP ports 9009 to
9013.

Started from KRunner, or from Dolphin's **Send with a Code Word**, it opens a window titled
**Share** that waits for `Enter` at the end. The code word is also shown as a QR code when the
window is large enough, and in a notification. `--clipboard` sends the clipboard as `clipboard.txt`.
`kdos-share` is the same command under another name.

### kdos hey

```sh
kdos hey list [--json]
kdos hey boxes
kdos hey run <action> <id>
kdos hey outputs [--json]
```

`kdos hey` asks KWin about the windows on the screen, so a script can find one and act on it. To
close a window, find its number and use it:

```sh
kdos hey list
kdos hey run close 3
```

| Verb | Does |
|---|---|
| `list` | Every window: its number, its state (`F` active, `m` minimised, `M` maximised, `X` full screen, `a` kept above), its app id, its box and its title |
| `boxes` | The boxes that have a window open |
| `run` | `close`, `activate`, `minimize`, `unminimize`, `maximize`, `unmaximize`, `fullscreen`, `unfullscreen`, `keep-above` or `no-keep-above`, on a window's number or uuid |
| `outputs` | The screens |

It works on the host, from a timer too, and never from inside a box. It exits 0 on success, even
with nothing to list, 1 with no Plasma session or no such window, and 2 on wrong usage.

---

## Applications

### kdos search

```sh
kdos search [--ports | --groups | --apps] [--] <word>...
```

`kdos search` finds software this machine can install. Every word must appear in a name or a
description, so each further word narrows the answer.

```text
$ kdos search postscript interpreter
PORTS                      sudo kdos update install <port>
  ghostscript        10.08.0    installed PostScript and PDF interpreter
$ kdos search molecular dynamics
BOXED APPLICATIONS         kdos app install <id>
  app.gromacs        Science    available Molecular dynamics simulation
```

Results come under up to four headings, each with the command that installs what is below it:

| Heading | Holds | Install with |
|---|---|---|
| `PORTS` | [Ports](../06-reference/glossary.md#port), software of the system itself | `sudo kdos update install <port>` |
| `GROUPS OF PORTS` | Named sets of ports | `sudo kdos update install <group>` |
| `BOXED APPLICATIONS` | Applications that run in a [box](../06-reference/glossary.md#box) | `kdos app install <id>` |
| `GROUPS OF APPLICATIONS` | Named sets of those | `kdos app install <group>` |

`--ports`, `--groups` and `--apps` limit the search, and may be combined. Nothing is fetched: the
ports are those of the tree on this machine, and `sudo kdos update fetch` brings a newer one. It
exits 0 when something matched, 1 when nothing did and 2 on wrong usage.

### kdos app

```sh
kdos app list [--all]
kdos app search <text>
kdos app info <id>                # also: show
kdos app groups
kdos app install <id|group|deb:package>... [--dry-run]
kdos app install --pending
kdos app launch <id>
kdos app update <id|group|deb:package>... [--dry-run]
kdos app update --all [--dry-run]
kdos app remove <id|group|deb:package>...
kdos app export <file.ktar> <id|group>...
kdos app import <file.ktar> [<id>...]
kdos app tui add <name> <command> [--icon NAME] [--category X]
kdos app tui rm <slug>
kdos app tui ls
```

`kdos app` installs, runs, updates and removes boxed applications. Discover does the same from a
window. [Applications](../02-user-guide/applications.md) is the user's guide, and
[kdos-appbox](kdos-appbox.md) describes the program that does the work.

An application is built on this machine, so `install` and `update` need a network. `--dry-run` shows
what would be built and changes nothing. Sizes are estimates.

| Verb | Does |
|---|---|
| `list` | What is installed. `update` in the state column means the catalogue would build it differently today. `--all` lists the whole catalogue |
| `search` | The applications whose name, category or description holds the text. A native program is not in this catalogue; use [`kdos search`](#kdos-search) |
| `info` | One application: its state, what it is built on, and its size with and without what this machine still lacks |
| `groups` | The named groups, which `install`, `update`, `remove` and `export` take in place of an id |
| `install` | Builds it. One that is already installed is left as it is |
| `install --pending` | Builds what you chose in the installer, which only records it in `/var/lib/kdos/apps-pending`. What fails stays listed, so you can run it again |
| `update` | Builds it again and makes its box again, keeping its profile and the files it wrote. A running copy is closed first. `--all` does every one that is out of date or follows its publisher's newest release |
| `launch` | Runs it, installing it first if needed |
| `remove` | Uninstalls it |
| `export` | Writes applications into one `.ktar` file for another machine |
| `import` | Installs from such a file, with no network |

`deb:<package>` names a Debian package the catalogue does not have. It gets a box of its own,
`deb.<package>`, and needs no entry in the catalogue. `launch` takes the id `deb.<package>` and does
not install one.

Before anything is downloaded, `install` prints the licence of an application whose entry names one.
For a proprietary application it says that the file comes from its vendor, under the vendor's terms.
On a machine prepared for someone else, `/var/lib/kdos/apps-pending` belongs to root, so clear it
with `sudo rm` after `install --pending`.

Only `import` needs [`kdos-packd`](../06-reference/glossary.md#kdos-packd) to be running.

#### kdos app tui

`tui` gives a terminal program an entry in the menu, which opens it in Konsole:

```sh
kdos app tui add "Disk usage" ncdu --icon disk-usage-analyzer
kdos app tui ls
kdos app tui rm disk-usage
```

The entry is `~/.local/share/applications/kdos-tui-<slug>.desktop`. The slug is the name in lower
case with dashes. The icon is `system-run` and the category `Utility` unless you name others. `rm`
deletes only entries made this way.

### kdos webapp

```sh
kdos webapp                                    # the web apps there are
kdos webapp known                              # the sites it suggests
kdos webapp add WhatsApp                       # one of those, by name
kdos webapp add --name Tickets https://help.example.com/
kdos webapp remove whatsapp
```

`kdos webapp` gives a web site its own window, icon and menu entry. The
[Web Apps](plasma-shell.md#web-apps) window does the same with the mouse.

| Option of `add` | Does |
|---|---|
| `--name NAME` | The name in the menu, instead of the page's own |
| `--icon FILE` | A PNG, SVG, JPEG, WebP or ICO file, instead of the site's icon |
| `--category CATEGORY` | The menu category |
| `--no-fetch` | Do not read the page; the name is then the address's |

`add` prints the new id. An address without a scheme is taken as `https://`, and only `http` and
`https` are accepted. `list` (the default) and `known` take `--json`.

Each web app has its own Firefox profile in `~/.local/share/kdos/webapps/<id>/`. **`remove` deletes
that profile and the logins in it.** It refuses while the window is open. The command exits 0 on
success, 1 on a failure and 2 for a wrong argument or address.

### kdos sandbox

```sh
kdos sandbox [profile] [--read P] [--write P] [--no-network]
             [--tcp PORT] -- <cmd> [args...]
kdos sandbox [profile] [options] --explain
```

`kdos sandbox` runs a program of the host with limits on the files and the network it can reach. It
uses [Landlock](../06-reference/glossary.md#landlock), a feature of the kernel, and needs no root.

| Option | Allows |
|---|---|
| `--read P` | Reading under `P` |
| `--write P` | Reading and writing under `P` |
| `--no-network` | No TCP at all: the program can neither connect nor listen |
| `--tcp PORT` | With `--no-network`, still allow connections to `PORT` |
| `--explain` | Print what would be allowed, and what Landlock cannot limit, and run nothing |

Everything else is refused, except that the system directories (`/usr`, `/lib`, `/lib64`, `/bin`,
`/sbin`, `/etc` and `/proc`) can be read, and the terminal, `/dev/null`, `/dev/zero`, `/dev/full` and
the random devices can be written. Landlock does not limit UDP, sockets reached by path, or what the
program does to other processes.

A path that does not exist is an error. At most 64 paths of each kind are accepted.

To save a set of options, write `~/.config/kdos/sandbox/<profile>.conf` and give its name first:

```ini
read = /home/kdos/Music
write = /home/kdos/.cache/cmus
network = off
tcp-connect = 6600
```

The keys are in
[Configuration](../06-reference/configuration.md#configkdossandboxprofileconf).

The command never runs a program unconfined. It refuses when the kernel has no Landlock, and it
refuses `--no-network` on a kernel whose Landlock is older than ABI 4.

### kdos appid

```sh
kdos appid
```

Run this when a program shows a second, unnamed icon in the Task Manager beside its launcher. It
prints one line for each open window, and `MISMATCH` marks a window whose app id names no installed
`.desktop` file:

```text
<app id>	OK|MISMATCH	<title>
```

To fix one, name the `.desktop` file after the app id. The file's name is what is matched, not its
`Name` and not its `StartupWMClass`. It exits 0 with no mismatch, 1 with any and 2 with no session to
ask.

---

## Diagnosis

### kdos why and kdos explain

```sh
kdos why <path|port>
kdos explain [topic]
```

`kdos why` says which package a file came from, or which version of a port is installed, and prints
every recorded reason for the way it is set up. A word that does not start with `/` is looked up as a
port. `none — provided by fs/ or 10_bootstrap, or not installed` is a common answer for a file under
`/etc`, where the image's own files belong to no package. A word it does not know at all exits 1.

`kdos explain` lists the titles of those reasons. With a topic it prints each one that mentions it,
as in `kdos explain musl`. They are plain text files under `/usr/share/kdos/reasons`, and
`$KDOS_REASONS` names another directory.

### kdos oracle

```sh
kdos oracle [--plain]
```

This prints the title of one of those reasons, picked anew each day and after each restart.
`--plain` leaves out the colour.

### kdos restarts

```sh
kdos restarts [--quiet] [--json]
```

A program that is running when its files are updated keeps the old code until you restart it, so a
security fix is not in effect for it yet. Run this after an update to see which programs those are:

```text
These are running code that has been replaced or removed.
They keep the old version until they restart:

  pipewire         (pid 2841)  pipewire, alsa-lib
  plasmashell      (pid 3122)  plasma-workspace

2 processes. Restarting them puts the new code in effect.
```

`removed, no newer version` marks a program you uninstalled while it was open. A program whose new
version has another path, such as Python after a minor release, also reads that way.

The list stops at 256 processes and says so. Another user's processes are left out unless you run it
as root. `--quiet` (`-q`) prints nothing, for a script.

| Exit | Means |
|---|---|
| 0 | Nothing runs replaced code. Programs you removed may still be listed |
| 1 | Something does, or the list stopped at 256, or `/proc` is not mounted |
| 2 | Wrong option |

### kdos privacy

```sh
kdos privacy                    # who has what, for a person
kdos privacy --json             # one line, now
kdos privacy --watch --json     # that line, and again at every change
kdos privacy mute|unmute <id>   # a microphone stream
kdos privacy stop <id>          # a camera or screen capture
```

`kdos privacy` says which programs have the microphone, the camera and the screen, and the box each
runs in. The [privacy lamps](plasma-shell.md#privacy-lamps) in the tray show the same.
Each line ends with the id, in brackets, that `mute`, `unmute` and `stop` take.

A program that opened a camera without PipeWire is listed too, but `stop` cannot stop it. Stopping a
screen capture tells the program that asked for it. Stopping a camera only ends its pictures, and
the program is not told. Window previews in the Task Manager are not screen captures and are not
listed.

When the process behind a capture cannot be found, it is listed with no box and a `pid` of 0. It
exits 1 when PipeWire cannot be read or an action failed, and 2 on wrong usage.

### kdos cve

```sh
kdos cve [--json] [<port>]
```

`kdos cve` says which installed packages have a known vulnerability that a newer version fixes. It
compares versions with a database that is on the image, `/usr/share/kdos/secdb.txt`, and fetches
nothing. The rows are Alpine Linux's, which builds the same releases on
[musl](../06-reference/glossary.md#musl), and the kernel's own records for the kernel. How the
comparison is made is in [Packaging](../03-architecture/packaging.md#vulnerability-tracking).

Read the answer with these limits in mind:

- **A package the database does not have is unknown, not clean.** So is a kernel of a series the
  database does not cover. The summary counts them.
- **The kernel's count includes drivers KDOS does not build.** Look at which part a CVE names.
- **The database ages.** One older than 180 days is flagged. A newer one comes with a system update,
  or name your own with `$KDOS_SECDB`.
- **Libraries built into another program** are listed as `<port>/<component>`, from
  `/usr/share/kdos/bundled.txt` (`$KDOS_BUNDLED`).

It exits 0 when nothing is known to be vulnerable, 1 when something is, and 2 with no database or on
wrong usage.

### kdos hardware

```sh
kdos hardware [--json] [--all]
sudo kdos hardware
```

`kdos hardware` lists the devices of this machine, each with its driver and whether it works. Run it
in a live session to see whether KDOS suits a computer before you install. It only reads, and sends
nothing.

```text
  [ ok ] Wi-Fi: Intel Wi-Fi 6 AX200, driver iwlwifi
         wlan0 is on.
  [skip] Sound: AMD Audio Coprocessor
         It carries no sound of its own here; another device does.
```

| Level | Verdict | Means |
|---|---|---|
| `ok` | `works` | The kernel shows that the device answers, not only that a driver is loaded |
| `note` | `limited` | It works in part, such as graphics without 3D in a virtual machine |
| `note` | `off` | The radio is switched off, by software or by a key |
| `warn` | `firmware` | Its firmware is not installed; the line names the package |
| `warn` | `no-driver` | No driver runs it |
| `warn` | `fault` | Its driver is loaded and the device did not start |
| `skip` | `unchecked` | Nothing here can say, as for a fingerprint reader, a mobile modem, or a camera on the processor's own bus |

Run it with `sudo` to include the kernel log, which is where a firmware file that failed to load is
reported. When firmware is missing, the last line says how to get it, usually
[`sudo kdos firmware sync`](#kdos-firmware). That needs a network. If the Wi-Fi card is the part
that lacks firmware, plug in an Ethernet cable, or a phone with USB tethering turned on.

`--all` adds bridges, sensors and other parts with nothing to measure. It exits 0 for any report,
faults included, so a script must read `level` in the `--json` output. It exits 1 when no device
could be read and 2 for an unknown option.

### kdos report

```sh
kdos report [--out FILE] [--root DIR]
sudo kdos report
```

`kdos report` gathers what a developer needs into one text file to attach to a bug report. It writes
`kdos-report-<date>-<time>.txt` in your home, readable by you alone, and prints its path. A file that
already exists is refused, never overwritten.

It holds the output of `kdos version`, `doctor` and `hardware`, the boot slots, the device lists,
and the ends of the logs: the kernel, the system, the session, every service, and the last install,
update, build and application build that left one. With `sudo` it also has the logs only root can
read.

Make a report about a failed install in the live session, before you restart. The installer's log is
only there.

Names, home directories, the host name, network addresses and Wi-Fi names are replaced by words such
as `<user>` and `<ip>`. **Read the file before you attach it.** A secret in any other form, such as a
password typed into a log, is not recognised.

The file stays under 20 MiB, and a part left out to keep it there says so. The Health page's **Save
Bug Report** button runs the same command. `--root DIR` reads the system under `DIR` instead of `/`.
It exits 0 when the file was written, 1 when it could not be and 2 for an unknown option.

---

## The system

### kdos update

```sh
kdos update [check [--json] [--out PATH] [--fetch]]
kdos update fetch [--from URL|DIR] [--binhost-only]
kdos update apply [--image | --binhost | --source]
                  [--acquire | --arm] [--mount] [--dry-run] [--root DIR]
                  [--in-place] [--progress FD] [--drop-data]
kdos update install [--dry-run] [--prebuilt | --source]
                    [--build-deps=prebuilt|source] [--keep MiB]
                    [--root DIR] <port|group>
kdos update install [--dry-run] [--prebuilt | --source] --pending
kdos update install [--dry-run] --dev [--deps] [--root DIR]
                    <port|group>...
kdos update remove [--dry-run] <port>
kdos update removable [--json]
kdos update prune [--dry-run]
kdos update groups [--json]
kdos update notes [--json]
kdos update theme
```

`kdos update` updates the system and installs host software that the image does not carry. Most
people need these:

```sh
kdos update                            # what is out of date
sudo kdos update fetch                 # ask for the newest release
sudo kdos update apply --mount         # write it into the other slot
sudo kdos update install <port|group>  # add a program
```

The update takes effect when you restart. Updating step by step is in
[Updating the system](../../kfs/16-wiki/updating.md), and how an update is built, signed and fetched
is in [Packaging](../03-architecture/packaging.md#updating-a-machine). Discover does the same work
from a window ([Discover](discover.md#system-updates)).

| Verb | Does |
|---|---|
| `check` | Says what is out of date, what is offered and what went wrong. The default |
| `fetch` | Takes the newest signed list of packages from the network |
| `apply` | Writes the newer release into the other slot and starts it at the next boot ([Applying](#applying)) |
| `install` | Adds a port or a group to the running system ([Install routes and groups](#install-routes-and-groups)) |
| `remove` | Takes out a port you installed, with what only it needed |
| `removable` | Lists what `remove` would take, and what it would keep and why |
| `prune` | Frees the space of downloaded packages that are already installed |
| `groups` | Lists the groups and how much each would add |
| `notes` | Prints the release notes, and the `/etc` files an update kept from this machine |
| `theme` | Applies the accent again to the files in your home |

**`check`** asks no server. It reads what the last `fetch` left, and `--fetch` runs one first. It
lists each package older than its recipe, the release offered, and the last problem recorded. When
there is no list of prebuilt packages on the machine, the `binhost:` line names the one command or
setting that would get it. `--json` prints the same for a program, and `--out PATH` writes that to a
file.

It exits 0 when the system is up to date, 1 when something is behind or offered, and 2 when nothing
could be read.

**`fetch`** replaces `/ports`, the tree of recipes, with the newest signed one, then takes the list
of prebuilt packages and the slot image that go with it. Nothing is unpacked before its signature
verifies, and a tree older than yours is refused. `--binhost-only` takes the list of packages for the
tree you have, and no newer tree.

The tree comes from the first of these that is set:

1. `--from URL|DIR`;
2. `$KDOS_UPDATE_TREE`;
3. `tree =` in [`/etc/kdos/update.conf`](../06-reference/configuration.md#etckdosupdateconf);
4. KDOS's latest release on GitHub.

A directory, such as one on a USB stick, must hold `kdos-ports.tar.xz` and `kdos-ports.tar.xz.sig`.

The prebuilt packages, called the [binhost](../06-reference/glossary.md#binhost), come from the first
of these:

1. `binhost =` in `/etc/kdos/update.conf`;
2. `$KDOS_UPDATE_BINHOST`;
3. the boot medium or a mounted stick that carries this release
   ([The offline media](../03-architecture/packaging.md#the-offline-media));
4. this release on GitHub.

Each is an `https://` address or a directory. A plain `http://` address is refused. `image =` in the
same file, or `$KDOS_UPDATE_IMAGE`, names another place for the slot image. An image that was
not built from a tagged release has no binhost until you name one or fetch a published tree.

`fetch` exits 0 when the tree is new or already current, 1 when something was refused or failed, and
2 when it was not tried: you are not root, another update is running, or `/ports` is in a git
checkout.

`check` reports a failure by one of these words, until a later run succeeds:

| Problem | Means |
|---|---|
| `no-tree` | There is no ports tree on this machine |
| `no-key` | No key in `/etc/kdos/keys` or `/etc/kdos/keys/tree` can check the release. Put `kdos-release.pub` from the release page there. `/etc/kdos/keys` on the release's ISO holds it and `kdos-binhost.pub` |
| `no-network`, `fetch-failed` | The machine is offline, or the server did not answer or stopped sending |
| `unverified` | A signature or a checksum did not match. The file was not kept |
| `needs-source` | Some packages are not prebuilt; `apply --source` builds them |
| `no-space` | The release does not fit in the slot |
| `data-held` | The other slot holds files of yours that are nowhere else ([Applying](#applying)) |
| `build-failed` | A package did not build or install |
| `slot-check-failed` | The written slot has damaged files |

`binhost-` or `image-` in front of a word says which download it was. `binhost-absent` means that
nothing is published at the address. The record is `/var/lib/kdos/update.state`.

**`remove <port>`** takes out a port you installed, and the packages it brought that nothing else
needs. It refuses a package that is part of the image, and one that another installed package needs.
It exits 0 when done, 1 when refused and 2 on wrong usage.

It reaches the running slot only. When an update is already waiting in the other slot, run the
command again after you restart into it. `kpkg remove` behaves the same way.

**`prune`** empties `/var/lib/kdos/binhost` of the packages this system has installed. The cost is
that a later update may download a whole package where it could have taken only the difference.

**`notes`** also says which version this system was updated from, or went back from. It exits 1 when
the slot carries no notes.

Every night a timer runs `check` and writes the answer to `/var/lib/kdos/update.json`. It reads only
what is on the machine.

#### Applying

An installed disk with enough room has two [root slots](../06-reference/glossary.md#root-slot), A and
B. `apply` writes the newer release into the one you are not running, checks every file, copies your
configuration into it, and makes it the next boot's
[trial](../06-reference/glossary.md#trial-boot). If the new system does not prove itself, the machine
goes back to the old one ([A/B slot selection](../03-architecture/boot-and-init.md#ab-slot-selection)).

```sh
sudo kdos update apply --mount
```

`--mount` mounts the other slot for you. Without it the slot must already be mounted, which it
normally is not. Add `--dry-run` to see the plan first; that needs no root.

There are three ways to fill the slot:

| Lane | What it does |
|---|---|
| `--image` | Writes the signed image of the release, downloading only what this machine lacks. The ports you installed follow from the binhost |
| `--binhost` | Installs the prebuilt packages that are newer |
| `--source` | Builds them on this machine, which can take hours |

With none named, the image is used when one is offered and there is a second slot, and the binhost
otherwise. A package you built here is built here again in every lane. An image is written without a
port you installed that the new release does not have, and the run names it.

`apply` refuses, before it writes anything, when the binhost lacks a port that you installed
prebuilt. Remove that port, or use `--source`.

**The other slot's system is overwritten.** `apply` compares the release with that slot, not with
the running one. When `kdos update check` says nothing is behind, `apply` can still bring the other
slot up to the same release, and then there is no older system to go back to. Leave it alone if you
want to keep that one.

An image also erases files in the other slot that are not its own. When that slot alone holds files
under a shared data tree, such as `/opt`, `/srv` or a database in `/var/lib`, `apply` refuses and
names the trees. Run `sudo kdos-bootctl carry-data --rescue` to copy them to `/home` first, or give
`--drop-data` to erase them.

At the first start after an update, the other slot's data is copied to `/home`. `apply` refuses while
that copy runs, and then until you restart the computer if part of it finished in the background.

| Option | Does |
|---|---|
| `--acquire`, `--arm` | Only the long half (fill and check the slot), or only the short one (copy the configuration and arm the trial) |
| `--mount` | Mounts the other slot |
| `--dry-run` | Lists what would be fetched and installed |
| `--in-place` | Updates the running system instead, **with no way back**. On the live medium it updates the session, until the next restart unless a [persistence store](#kdos-persist) keeps it |
| `--root DIR` | Installs into `DIR`; arms nothing. **A system image, used whenever one is offered, erases everything in `DIR` that it does not hold**, home directories included, and replaces the files it does. Only filesystems mounted below `DIR` are left. Name `--binhost` or `--source` to keep the rest |
| `--drop-data` | Erases data that only the other slot holds |
| `--progress FD` | Writes one line per event to that descriptor, for a program |

It refuses on the live medium without `--in-place`, and during a trial boot, when the other slot is
your way back. A machine with one slot is updated in place, and a package that fails there leaves the
ones before it installed.

You can stop it with Ctrl-C. A slot it was writing is marked incomplete and is never started; the
next `apply` checks it and finishes it. Once the slot is armed the update stands. Do not stop an
`--in-place` update this way: it can leave half a package in the system you are running.

When the slot fails its check, every fault is in `/var/log/kdos-update-check.log`.

A program that runs the update for you can read these lines from `--progress`:

| Line | Means |
|---|---|
| `refused <reason>` | Nothing was written |
| `verified <key-id> <version> <items> <bytes>` | The signature is good, and the work begins |
| `item <done> <total> <name>` | One more step is done |
| `error <reason>` | The run failed |
| `acquired <slot> <version>` | The slot is filled and checked |
| `armed <slot> <version>` | The slot starts at the next boot |

| Exit | Means |
|---|---|
| 0 | Done, or nothing was behind |
| 1 | A download, a build, an install, the slot's check or the arming failed |
| 2 | Not tried: wrong usage, not root, no ports tree, or another update is running |
| 3 | Refused before anything was written; the reason is on standard error |
| 4 | Stopped by a signal. The slot is not started |

#### Install routes and groups

```sh
sudo kdos update install krusader              # one port
sudo kdos update install office                # a group
sudo kdos update install --source krusader     # built here
kdos update install --dry-run krusader         # the plan, without root
```

`install` adds a port and everything it lacks to the running system. `--prebuilt` downloads signed
packages, and `--source` builds the port here. Name your usual choice in `/etc/kdos/update.conf`:

| Key | Values | Decides |
|---|---|---|
| `install =` | `prebuilt` (the default), `source` | How the port itself is installed |
| `build-deps =` | `prebuilt` (the default), `source` | For a source install, how what it lacks is installed; `--build-deps=` overrides it. What the binhost does not have is built |

Everything is downloaded and checked against the signed list before anything is installed. Each
package remembers its route, in `/var/lib/kdos/origin`, and later updates keep to it. The ports you
asked for by name are listed in `/var/lib/kdos/world`, and every update carries them along.

| Option | Does |
|---|---|
| `--dry-run` | Prints one line per package, and the totals |
| `--keep MiB` | How much room the root must have left afterwards, 128 MiB by default |
| `--root DIR` | Installs into a system that is not running; prebuilt only |
| `--pending` | Installs what the installer could not, from `/var/lib/kdos/groups-pending`. What fails stays listed |
| `--dev`, `--deps` | Bring back [development files](#development-files) |

An install is refused, with nothing changed, in these cases:

- **Something it needs is older than its recipe.** Update the system first.
- **The binhost does not have a package.** The message names the `--source` command.
- **There is not enough room**, for the download, the installed files or the build. The message gives
  the sizes.
- **There is no list of packages on this machine** and it cannot be fetched.

`--dry-run` prints these lines, which a script can read:

```text
<pkg> prebuilt <file> <bytes>
<pkg> source <version>-<release>
<pkg> dev <file> <bytes>
<pkg> dev-source <version>-<release>
total <prebuilt-count> <bytes-to-download> <source-count>
method <label>: installs <n> prebuilt, builds <n> from source
installed <bytes>
build-space <bytes>
```

The two `dev` lines are packages already installed whose development files are brought back.

A download that was cut off goes on from where it stopped when you run the command again. A failed
build leaves installed what came before it, and its work directory is removed. `install` exits 0 when
the port is installed, 1 when it was refused or failed, and 2 on wrong usage.

A **group** is a named set of ports:

`kde-games`, `kde-education`, `kde-pim`, `kde-multimedia`, `kde-graphics`, `kde-utilities`,
`kde-devtools`, `kde-network`, `kde-system`, `kde-artwork`, `kde-extras`, `everyday`, `office`,
`graphics`, `internet`, `multimedia`, `games`, `science`, `development`, `windows`, `gaming`,
`hardware`, `build-tools`, `lang-zh`, `lang-ja`, `lang-ko` and `lang-in`.

`kdos update groups` says how many packages each adds and how large they are.
[Applications](../02-user-guide/applications.md#groups) names the programs in each, and
`/ports/groups` lists every port.
Each member is then a port of its own, which you can remove by itself. On the live medium what you
install is gone at the next restart, unless a [persistence store](#kdos-persist) keeps it.

`build-tools` is the compilers and build programs. A source install brings them by itself, prebuilt,
with the headers it needs.

#### Development files

The image leaves out what only a programmer needs: headers, static libraries, CMake and pkg-config
files, the manual sections 2 and 3, and the manuals under `/usr/share/doc`. Bring them back for an
installed port with `--dev`:

```sh
sudo kdos update install --dev qt6-qtbase          # this package's own
sudo kdos update install --dev --deps qt6-qtbase   # and those it builds against
```

Use `--deps` when you want to compile a program against the package: Qt's own files also look for
those of Mesa, for example. That can be a large set, so try `--dry-run` first. The packages stay
whole through later updates. `--deps` without `--dev` is a usage error.

`kpkg install` refuses to build against a package without these files, and names the command that
restores them. What is left out, and how, is in [Facets](../03-architecture/packaging.md#facets).

### kdos image

```sh
kdos image make ROOT OUTDIR --version V [--tree C] [--time T]
                [--key FILE] [--prev DIR [--prev-root DIR]]...
                [--exclude PATH]... [--level N] [--part-mb N]
kdos image verify DIR [--keys DIR]
kdos image unpack DIR|URL TARGET [--seed ROOT] [--keys DIR]
                  [--drop-data]
kdos image carry RUNNING SLOT [--root-dev UUID=…]
kdos image settle ROOT
```

A slot image is a whole root slot as one signed release. `kdos update apply` uses this code for you;
you need the command only to make a release or to fill a slot by hand. The format is in
[Slot images](../03-architecture/packaging.md#slot-images).

| Verb | Does |
|---|---|
| `make` | Writes a signed image of `ROOT` into `OUTDIR`, with a smaller download for machines that run the release in each `--prev`. The version, commit and time come from `ROOT/ports/TREE` unless you name them |
| `verify` | Checks an image in a local directory: its signature and every file in it |
| `unpack` | Writes an image into `TARGET`, keeping files that are already right and copying what it can from `--seed`. **It removes everything in `TARGET` that the image does not name.** It refuses when that would erase data held nowhere else, unless you give `--drop-data` |
| `carry` | Copies a running system's configuration and state into a slot. `--root-dev` names the slot's own root filesystem, for its `fstab` |
| `settle` | Puts the new defaults in `/etc` in place where you never edited the file ([Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc)) |

For `make`, `--key` is the key that signs the image, `--exclude` leaves a path out, `--level` is the
zstd level, 1 to 19 (12 by default), and `--part-mb` the size a file is cut at (1900 MiB by default).
`--keys` names another directory of trusted keys than `/etc/kdos/keys`. Run `make` as root on a root that root owns; it refuses any other.

When `carry` meets a file in `/etc` that you edited, your file stays and the new release's is beside
it as `<file>.kdos-new`.

It exits 0 when done, 1 when a write failed, 2 on wrong usage, and 3 when something did not verify or
would erase data.

### kdos firmware

```sh
kdos firmware sync [--root DIR] [--dry-run [--json]] [--all]
```

`sudo kdos firmware sync` installs the vendor firmware this machine's devices ask for and do not
have. It needs a network, or a medium that carries the packages. The image already has Intel's,
AMD's, MediaTek's, Realtek's, Qualcomm's and Broadcom's, and a part of NVIDIA's.

| Option | Does |
|---|---|
| `--dry-run` | Names each package and why, and installs nothing. Without root it cannot read the kernel log and says so. `--json` prints it for a program |
| `--all` | Takes every vendor's firmware, whatever the hardware |
| `--root DIR` | Checks and installs into the system at `DIR`, an absolute path |

A file that the kernel asked for and no package has is reported on standard error.

| Exit | Means |
|---|---|
| 0 | Nothing to install, or everything was installed |
| 1 | A dry run that names a package, an install that failed, or a sync without root |
| 2 | Wrong usage |
| 3 | There is no firmware map, so nothing could be decided |

### kdos timezone, hostname, locale, keymap and in-vm

```sh
kdos timezone [Area/City]       # print, or set, the time zone
kdos hostname [name]            # print, or set, the static host name
kdos locale [NAME=value...]     # print, or replace, the locale settings
kdos keymap [map]               # print, or set, the console keymap
kdos in-vm                      # exit 0 inside a virtual machine
kdos in-vm --name               # and print which hypervisor it is
```

With no argument, each of the first four prints the value in force. Setting one goes through
[`kdos-settingsd`](daemons.md#kdos-settingsd), as System Settings does. An account outside `wheel` is
asked for an administrator's password, and has five minutes to answer. The time zone needs no
password in the session at the screen.

**`locale` replaces the whole list**, so give every setting you want to keep:

```sh
kdos locale LANG=de_DE.UTF-8 LC_TIME=en_GB.UTF-8
```

The language must be one this system has a definition or translations for.

`in-vm` prints nothing and exits 0 in a virtual machine, 1 otherwise. `--name` prints `qemu`,
`virtualbox`, `vmware`, `hyperv`, `parallels`, `bochs`, `amazon` or `google`.

They exit 0 when done, 1 when the service refused, with its message, and 2 on wrong usage.

### kdos backup

```sh
kdos backup run
```

This makes one [restic](https://restic.net) snapshot of the folders named in
`~/.config/kdos/backup.conf`. If you would rather set backups up with the mouse, use Kup in System
Settings. Both may share one repository.

| Key | Means |
|---|---|
| `repo` | The restic repository |
| `password-file` | Where its password is; `~/.config/kdos/backup.pass` by default |
| `include` | A path to back up; up to eight lines |
| `exclude` | A restic pattern to leave out; up to eight lines |

The password file must be readable by you alone (`chmod 600`), or the command refuses it. The
repository must exist before the first run; `restic -r <repo> init` makes one. The steps are in
[Configuration](../06-reference/configuration.md#configkdosbackupconf).

To back up every night at 03:40, uncomment the line in `~/.config/kdos/timers.d/10-backup.timer`. It
is off as shipped. A machine that was asleep at that time catches up when it wakes within eight
hours.

The exit status is restic's own: 3 for an incomplete snapshot, 10 for no repository, 11 for a locked
one, 12 for a wrong password. It is 1 when this command refused, 2 on wrong usage, and 127 without
restic.

### kdos checklist

```sh
kdos checklist               # the list, as words
kdos checklist --json
kdos checklist check         # ask about firmware, at most every six hours
kdos checklist dismiss <id>  # hide one item for good
kdos checklist restore       # bring every hidden one back
```

This is the list behind the tray's [Getting Started](plasma-shell.md#getting-started). An item is
done when the machine says so:

| Item | Done when |
|---|---|
| `backup` | `backup.conf` names a repository and a folder, or Kup has a restic plan |
| `phone` | KDE Connect has a paired device |
| `language` | You set formats, or added a second keyboard layout |
| `box` | A box exists |
| `firmware` | fwupd has no update waiting |
| `encryption` | The root filesystem is encrypted |

An item this machine cannot do is left out.

`firmware` shows `?` until `check` has asked fwupd once. `check` asks again only when its last answer
is more than six hours old. In `--json` such an item has `"known": false`. It exits 0 on success, 1
on a failure, such as fwupd not answering, and 2 on wrong usage.

### kdos march

```sh
kdos march [probe]           # the x86-64 levels this processor has
kdos march run <port>...     # build each port twice and measure
kdos march report            # the ledger
kdos march decide <baseline> <optimised> <noise%>
```

`kdos march` measures whether building a port for your processor (`-march=x86-64-v2`, `-v3` or
`-v4`) makes it faster on this machine. `run` builds the port with and without the flag and times
both. Nothing is installed:

```text
lz4  x86-64-v3  baseline 0.321s  -march=x86-64-v3 0.302s  +5.9% (noise 16.7%) -> reverted
```

The verdict is `kept` only when the gain is more than 3% plus the noise of this machine, so close
other programs first. Only a port whose recipe has a `bench =` line can be measured: `bzip2`, `lz4`,
`lzip`, `par2cmdline-turbo`, `rdfind` and `zip`. Any other is `unmeasurable`. Sources that are not on
the machine are downloaded, or taken from `/var/cache/kpkg/sources`.

| Variable | Default | Effect |
|---|---|---|
| `KDOS_MARCH_RUNS` | `5` | Timed runs per build, 3 to 31 |
| `KDOS_MARCH_LEVEL` | the highest this processor has | The level to measure |
| `KDOS_MARCH_LEDGER` | `/var/lib/kdos/march.ledger` | Where verdicts are recorded |

`run` exits 1 when the processor has no level above the baseline or a source cannot be had, and 2
with no port named. `report` exits 1 when nothing has been measured. `decide` applies the rule to
three numbers, for testing. Why KDOS measures instead of choosing one level is in
[Decisions](../01-philosophy/decisions.md#-march-measured-per-machine-not-chosen-for-a-population).

### kdos rebuild

```sh
sudo kdos update install build-tools
sudo kdos rebuild [--dry-run] [--iso-only] <work-dir>
```

`kdos rebuild` builds the whole of KDOS again from its sources, with no network. You need:

- the compilers, which the first command installs;
- a medium or a checkout with every source. It is looked for in `$KDOS_SOURCES`, then
  `/mnt/iso/sources`, `/kdos` and the current directory;
- a work directory on a real disk with at least 25 GB free. A live session's own files are in
  memory, so the command refuses to build there.

`--dry-run` makes the checks, prints the plan and needs no root. `--iso-only` runs only the last
phase, which makes the image. A second run with the same work directory goes on with the copy of the
sources it made there. `sudo` drops variables, so pass the number of jobs like this:

```sh
sudo env KDOS_JOBS=4 kdos rebuild /mnt/disk/work
```

The ordinary installation medium carries no sources, and neither does the full offline ISO. Make one
that does on a build machine:

1. Run `make fetch`, then `make build KDOS_ISO_SOURCES=1`.
2. Write `build/iso-build/kdos-sources.iso` to a USB stick and start from it. The sources are at
   `/mnt/iso/sources`.

The sources take about 40 GiB. A rebuild from a medium has not been run to the end; see
[Known gaps](../06-reference/known-gaps.md#an-offline-kdos-rebuild-from-the-medium-has-not-been-run-to-the-end).
What the build does is in [How KDOS is built](../05-developer/how-kdos-is-built.md).

### kdos persist

```sh
kdos persist [--json]                                # report
sudo kdos persist create [<device>] [--yes]          # -y also works
sudo kdos persist reset [--home | --system] [--yes]  # from a clean one
```

Everything you write in a live session is in memory and is lost at power-off. `create` makes a
persistence store, a partition that keeps those changes, and the next start uses it:

```text
$ sudo kdos persist create
  disk       /dev/sda  (32G)
  partitions 3 now; the store is added after the last
  filesystem ext4, labelled KDOS_PERSIST
```

It uses the free space after the last partition of the boot stick, or of the disk you name. The
partitions already there are not changed. It asks you to type `yes`. For another stick, run `sudo
kdos persist create /dev/sdX`.

It refuses when a store already exists, when the device is a partition, read-only or a Ventoy stick,
and when a disk is one whole filesystem with no partition table. A disc cannot hold a store either, so
if you started KDOS from a disc or a Ventoy stick, name another stick.

- **The store is used from the next start.** Until then the report says `present, NOT in use by this
  session`.
- **If a change stops the desktop from starting**, choose **KDOS Live (clean session)** in the boot
  menu. It ignores the store once. From that session, `reset` deletes the changes: all of them, only
  your home with `--home`, or everything else with `--system`. `reset` refuses while the store is in
  use.
- **The store is found by its label**, `KDOS_PERSIST`, on any disk. With two stores, either may be
  used.
- **A store you make by hand must be ext4 or a filesystem like it.** FAT and exFAT cannot carry the
  label, and NTFS is refused.

How the boot uses it is in
[The live medium and persistence](../03-architecture/boot-and-init.md#the-live-medium-and-persistence).

### kdos clone

```sh
kdos clone                          # list what may be written to
sudo kdos clone /dev/sdb
```

```text
$ kdos clone
source  /dev/sda  9.5G

  DEVICE            SIZE  MODEL
  /dev/sdb          32G   Ultra Fit
  /dev/sdc         8.0G   DataTraveler   (too small)
```

`kdos clone` makes a second KDOS stick from the one you are running, then reads it back to check it.
**Everything on the target is destroyed.** It asks you to type the device's name first.

It never writes to the medium you started from, to a disk with anything mounted, to one named in
`/etc/fstab`, or to one that is too small.

| Flag | Does |
|---|---|
| `-y`, `--yes` | Skips the question |
| `--source <path>` | Clones this image file or device. An installed system needs it, because it has no boot medium |
| `--no-probe` | Skips the test for a counterfeit stick, which runs when `f3probe` is installed and takes minutes |
| `--no-verify` | Skips the read-back |
| `--extent` | Prints the image's size in bytes and stops |

### kdos speech

```sh
kdos speech transcribe [--notify] [--] FILE...  # a .txt beside each
kdos speech say [--voice NAME] [--] [TEXT...]   # TEXT, or stdin, aloud
kdos speech sync              # Klipper's Read Aloud action
kdos speech list              # the transcription models, which are here
kdos speech get [NAME]        # fetch one; base.en when no name is given
kdos speech where             # the directories searched, their models
kdos speech remove NAME
kdos speech voice list        # the Piper voices, and which are here
kdos speech voice get [NAME]  # fetch one; en_US-lessac-medium unnamed
kdos speech voice remove NAME
```

`kdos speech` turns recordings into text and reads text aloud, both on this machine. Nothing you say
or write is sent anywhere. The programs and models are not on the image, so install them first:

```sh
sudo kdos update install whisper.cpp
sudo kdos update install whisper-model-base-en   # or: kdos speech get
sudo kdos update install piper
kdos speech voice get
```

`transcribe` writes `FILE.txt` beside the recording, or `FILE.2.txt` when that name is taken. It uses
the largest model you have, or the one `$KDOS_WHISPER_MODEL` names. Dolphin's
[Transcribe](plasma-shell.md#transcribe) action runs it.

`say` needs a voice. Once `piper` and a voice are installed, Klipper has a **Read Aloud** action,
which `sync` adds or removes at each login.

Models go in `~/.local/share/whisper.cpp/models` and voices in `~/.local/share/piper/voices`. Each
download is checked against a checksum that KDOS carries.

| Transcription model | Size |
|---|---|
| `tiny.en-q5_1` | 32 MB |
| `base.en-q5_1` | 60 MB |
| `tiny.en`, `tiny` | 78 MB |
| `base.en` (the default), `base` | 148 MB |
| `small.en-q5_1` | 190 MB |
| `small.en`, `small` | 488 MB |
| `medium.en` | 1.5 GB |
| `large-v3-turbo` | 1.6 GB |
| `large-v3` | 3.1 GB |

A `.en` model knows English only, and is better at it than the other model of the same size. The
voices are `en_US-lessac-medium` (the default), `en_GB-alan-medium`, `de_DE-thorsten-medium`,
`es_ES-davefx-medium` and `fr_FR-siwis-medium`, 63 MB each.

It exits 1 when a program, model or voice is missing or a download failed, and 2 on wrong usage.

---

## The other names on this binary

`kdos` is one of twelve names of one program, from the `kdos-tools` package. The program does the job
of the name you call it by. `kdos-tools <name>` works too, as in `kdos-tools service list`.

| Name | Installed at | Is |
|---|---|---|
| `ksvc` | `/usr/sbin` | The service supervisor |
| `service` | `/usr/sbin` | The same, under the conventional name |
| `kdos-getty` | `/usr/local/sbin` | Prepares a text console before its login prompt |
| `kdos-bootctl` | `/usr/bin` | The A/B slot tool |
| `kdos` | `/usr/local/bin` | This chapter |
| `kdos-shot` | `/usr/local/bin` | Screenshots |
| `kdos-banner` | `/usr/local/bin` | The login banner |
| `kdos-fetch-app` | `/usr/local/bin` | Installs an application of another distribution into a box |
| `kdos-fetch-static` | `/usr/local/bin` | Downloads one static program and checks it |
| `kdos-sfx` | `/usr/local/bin` | The machine's sounds |
| `kdos-mpctl` | `/usr/local/bin` | Music control |
| `kdos-share` | `/usr/local/bin` | [`kdos share`](#kdos-share) |

### ksvc and service

```sh
service [--user] list
service [--user] status|start|stop|restart <name>
service [--user] enable|disable <name>
```

`service` lists, starts and stops the programs that run in the background. `ksvc` is the same tool,
and is also what keeps them running: it starts one again five seconds after it exits.

```sh
service list                  # every service, and its state
sudo service restart sshd
sudo service disable sshd     # do not start it at boot
```

A service is a script, `/etc/init.d/NN_<name>.sh`, and its name is the part between the number and
`.sh`. For `start`, `stop`, `restart` and `status`, part of the name is enough. **Give `enable` and
`disable` the full name that `service list` prints**, because they write a marker file of exactly
that name, `/etc/service.disabled/<name>`.

`disable` does not stop a running service, and `enable` does not start one. An ordinary user can
run `list` and `status`; the rest needs root.

`--user` works on your own [user services](../06-reference/glossary.md#user-service) instead: the
session bus, the ssh agent, PipeWire, mpd, your timers and your boxes. Their scripts are in
`/etc/kdos/user-services`. They start at your first login and stop at your last. Root cannot use
`--user`.

A service's output is in `/run/kdos-svc.<name>.log` and in the system log, `/var/log/messages`. Your
own services keep theirs in `$XDG_RUNTIME_DIR/ksvc`. A name that matches nothing exits 1, and wrong
usage exits 2.

**In a service script**, `ksvc` has three more verbs:

```sh
ksvc supervise [--final-exit CODE]... [--facility NAME]
               [--stop-grace SECS] [--restart-with NAME]
               <name> <command> [args...]
ksvc stop-supervised <name>
ksvc check <name>
```

`supervise` runs the command in the background and restarts it when it exits. If it is already
running, `supervise` changes nothing and exits 0. The command must stay in the foreground.

| Option | Does |
|---|---|
| `--final-exit CODE` | Do not restart after this exit status. Up to eight |
| `--facility NAME` | The system log's facility: `auth`, `authpriv`, `daemon` (the default), `user` or `local0` to `local7` |
| `--stop-grace SECS` | How long a stop waits before it kills, 1 to 600 seconds; 5 by default |
| `--restart-with NAME` | Restart this one whenever that service restarts. Every daemon with a name on the system bus that does not notice a bus restart needs `--restart-with dbus` |

`check` prints one line and exits 0 for `[ OK ]` and 1 for the others:

| Line | When |
|---|---|
| `[ OK ] <name>  (pid N)` | It is running |
| `[FAIL] <name>  (exited with code N; restarting)` | It failed, and is started again in five seconds |
| `[FAIL] <name>  (crash loop: …)` | It is running again after two or more failures in a row |
| `[FAIL] <name>  (supervisor gone; …)` | The daemon runs with nothing watching it. `ksvc stop-supervised <name>` ends it |
| `[DOWN] <name>` | It is not running |

Writing a script from the start is in
[Writing a service](../../kfs/16-wiki/writing-a-service.md).

### kdos-bootctl

```sh
kdos-bootctl status                    # the slots, and which one is running
sudo kdos-bootctl try b                # start slot b at the next boot, on trial
sudo kdos-bootctl cancel               # forget that
```

`kdos-bootctl` manages the two [root slots](../06-reference/glossary.md#root-slot) and their kernels.
`kdos update`, the start of the machine and the installer run it for you. By hand you need it to look
at the slots and to go back to the other one. How the slots work is in
[A/B slot selection](../03-architecture/boot-and-init.md#ab-slot-selection).

| Verb | Does |
|---|---|
| `status [--json]` | The active slot, the trial, and the version each slot holds. The default |
| `list [--json[=short\|pretty\|off]]` | The boot entries |
| `try <a\|b> [n]` | Starts that slot at the next boot, on trial. Without UEFI boot variables the slot gets `n` boots, 3 by default. It refuses the active slot and one that is incomplete or has no kernel |
| `cancel` | Forgets a trial that has not started |
| `mark-good` | Keeps the running slot. `kdos-sysupdated` runs it once the desktop has stayed up |
| `carry-data [--rescue]` | Mounts the data both slots share, at every start. `--rescue` copies what only the other slot holds |
| `deploy <root> [<a\|b>]` | Puts that slot's kernel and initramfs on the boot partition |
| `set-slot <a\|b> <uuid> [<luks-uuid>]` | Records where a slot is |
| `theme [--print] [<accent>]` | Colours the boot menu and the text consoles |
| `splash phosphor\|snow\|modern` | Chooses the boot splash |
| `palette [<accent>]` | Prints the console colours of an accent |
| `loaders [--print]` | Adds boot entries for the other systems on this machine. Run it after you install or remove one |
| `select`, `crypt`, `settle`, `unfill`, `carry-services`, `hibernate` | Run by the start of the machine and by an update; not for use by hand |

In `status`, a slot can be `incomplete` (an update stopped while writing it: run `sudo kdos update
apply --mount`), `failed` (its trial did not succeed), `abandoned` (you picked the other slot at the
boot menu) or `visiting` (you picked this one for this start only).

The state is `/boot/efi/EFI/kdos/bootstate`, which only root can read. `status` works for everyone,
from a copy in `/run/kdos`. A machine with one root, the live medium, and a machine whose boot
partition is not mounted each say so.

### kdos-shot

```sh
kdos-shot [region|screen|full|window|qr]
```

`kdos-shot` takes a screenshot with Spectacle, saves it, copies it to the clipboard, shows a
notification and prints its path. The files are `~/Pictures/Screenshots/kdos-<date>-<time>.png`, or under
`$XDG_PICTURES_DIR/Screenshots` when that is set.

| Mode | Takes |
|---|---|
| `region` (the default) | A rectangle you drag. Press `Return` to accept it, or `Escape` to cancel |
| `screen` | The screen under the pointer |
| `full` | Every screen |
| `window` | The active window |
| `qr` | A rectangle with a QR code in it, and copies the text of the code |

`qr` keeps no picture and never shows the text, because a code is often a password.

The `Print` key runs Spectacle itself. A wrong mode or option exits 1, and so does a missing
Spectacle.

### kdos-banner and kdos-getty

```sh
kdos-banner [--plain]
kdos-getty <ttyN> <getty...>
```

`kdos-banner` draws the KDOS logo beside a summary of the machine. Any key skips the animation.
`--plain` or the variable `KDOS_NO_ANIM` turns it off. On a short terminal the logo is left out
first, then the last parts of the summary.

`kdos-getty` runs from `/etc/inittab`. It puts the console into text mode, loads the KDOS font and
the accent's colours, and starts the login prompt you name after it.

### kdos-fetch-app and kdos-fetch-static

```sh
kdos-fetch-app [--box <name>] [--image <image>] <app>
kdos-fetch-app --remove [--box <name>] <app>
sudo kdos-fetch-static <name> <url> <sha256>
```

Use `kdos-fetch-app` for a program that another distribution has and KDOS does not. It installs the
program in a box of that distribution and gives you its menu entry and its commands. It is
`kdos-box create`, `install` and `export` in one step:

```sh
kdos-fetch-app firefox-esr
kdos-fetch-app --box arch --image archlinux:latest neovim
kdos-fetch-app --remove firefox-esr
```

`--box` is `kdos-debian` unless you name another. `--image` is used only when the box does not exist
yet, and is `debian:stable` by default. The image needs `apt-get`, `dnf`, `pacman`, `zypper` or
`apk`. The first run needs the network even when you have the image, because the box sets itself up.

The commands go in `~/.local/bin`, and start in the directory you are in when the box has it. A file
already there that is not this box's is left alone. The box is an ordinary one: `kdos-box list` and
the Boxes page show it. A distrobox you made yourself and name with `--box` becomes one too.

When a box never finished its first setup, the command says so. The default box is then made again.
For another, run `kdos-box remove <box> --force --purge` and try again while online.

`kdos-fetch-static` downloads a program, or a `.tar` archive (plain, or compressed with gzip, xz,
bzip2 or zstd) that holds a file called `<name>`, and installs it as `/usr/local/bin/<name>`. It installs
nothing when the checksum is not the one you gave.

### kdos-sfx

```sh
kdos-sfx [--voice kdos|winter] login | notify | error | degauss
kdos-sfx [--voice kdos|winter] logout | warning | complete
kdos-sfx [--voice kdos|winter] added | removed
kdos-sfx --route
kdos-sfx render <dir> [--format oga|wav] [--voice kdos|winter]
```

`kdos-sfx` plays one of the machine's sounds and returns at once. It uses PipeWire when that runs and
`aplay` otherwise; `--route` says which. With no sound device it stays silent and exits 0. Set
`KDOS_NO_SFX` to anything to mute it.

`winter` has bells for `login`, `logout` and `notify`, and the other sounds of `kdos`. `render`
writes the sounds as files, which is how the sound theme is built.

### kdos-mpctl

```sh
kdos-mpctl toggle | stop | next | prev
kdos-mpctl mpris
```

The first four control the music from a script or a shortcut. One player answers: the one that is
playing, or else one that is paused, with mpd first when two are equal. With no player it prints `no
player on this login` and exits 1.

`mpris` connects mpd, the Music Player Daemon, to Plasma, so the media keys, the Media Player applet
and the lock screen control it. It starts by itself at login where mpd is installed.

mpd does not run until you give it a configuration. Save this as `~/.config/mpd/mpd.conf`:

```text
music_directory    "~/Music"
playlist_directory "~/.local/share/mpd/playlists"
db_file            "~/.local/share/mpd/database"
state_file         "~/.local/share/mpd/state"
bind_to_address    "$XDG_RUNTIME_DIR/mpd/socket"
audio_output {
    type "pipewire"
    name "PipeWire"
}
```

Then make its directories and start it. At the next login it starts by itself:

```sh
mkdir -p ~/.local/share/mpd/playlists
service --user start mpd
```

`rmpc`, and any client that reads `MPD_HOST`, finds it.

## See also

- [Administration](../02-user-guide/administration.md): these commands in the jobs they belong to
- [Command index](../06-reference/command-index.md): every command KDOS adds
- [Theming](../02-user-guide/theming.md): the accents and Phosphor mode
- [Applications](../02-user-guide/applications.md): installing and using applications
- [Discover](discover.md): updates and applications from a window
- [The daemons](daemons.md): what `kdos doctor` checks and `ksvc` supervises
- [Packaging](../03-architecture/packaging.md#updating-a-machine): what an update is
- [Boot and init](../03-architecture/boot-and-init.md): slots, persistence and service scripts

<!-- book-nav -->
---

*Part IV — Programs, chapter 28.* Previous: [27. kinstall](kinstall.md) · [Contents](../README.md) · Next: [29. kdos-bb](kdos-bb.md)
