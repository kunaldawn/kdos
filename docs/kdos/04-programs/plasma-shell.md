# The Plasma shell

`plasmashell` draws everything on the screen that is not a window: the wallpaper, the panels, the
Start menu, the system tray and the notifications. KRunner, System Monitor, the Welcome Center and
the session daemon [kded6](../06-reference/glossary.md#kded) run beside it. All of them are KDE's.

This chapter is the reference for what KDOS adds to them: what each part shows, where it reads from
and where it keeps its state. Using the desktop is in [The desktop](../02-user-guide/desktop.md), and
its colours are in [Theming](../02-user-guide/theming.md).

Nothing here reaches the network unless you ask for it. What a part shows comes from files and
programs on the machine.

## The desks

A [desk](../06-reference/glossary.md#desk) is an arrangement of panels, the same on every screen. KDOS
has three:

| Desk | Panels on each screen |
|---|---|
| KDOS, the default | One bottom panel: Start, the virtual desktops, the pinned applications, meters for the processor, memory and network, the tray, the clock and Show Desktop |
| Dock | A top bar with Start, the focused window's menu, the tray and the clock; and a floating dock with the pinned applications, which moves out of a window's way |
| Tiling | One thin top bar: Start, the desktops by name, the window list, the processor and memory as text, the tray and the clock. Automatic tiling is on |

```sh
kdos desk dock      # or kdos, or tiling
kdos desk undo      # put the previous panels back
```

**Laying a desk out removes every panel you have.** `kdos desk` therefore first copies the panels file,
`~/.config/plasma-org.kde.plasma.desktop-appletsrc`, to the undo set and to a dated backup under
`~/.local/share/kdos/desk-backup/`. Nothing ever deletes those backups. The command's last line is the
backup's path.

The pinned applications are Konsole, Dolphin, Firefox ESR and Kate. They are also the first four lines
of a new account's `~/.config/kdos/favorites`, the list of boxes made ready at login, so that a pinned
application in a box opens quickly. Later changes to one list do not change the other.

**On a narrow screen** the KDOS desk leaves parts out. A panel neither wraps nor scrolls, so it
measures the screen in grid units (about 18 logical pixels at the default font) when it is laid out:

| Screen width | Left out |
|---|---|
| 76 grid units or more (about 1,370 logical pixels) | Nothing |
| Under 76 | Start's label and the network meter |
| Under 64 (about 1,150 logical pixels) | The virtual desktops as well |
| Under 50 (about 900 logical pixels) | Nothing more, and the clock can be cut off. Use the Dock or Tiling desk |

After you change the scale, the resolution or the font size, run `kdos desk kdos` to lay it out again.
Only the network meter adjusts by itself: it is hidden while the panel is under 80 grid units.

### How a desk is laid out

Each desk is a Plasma layout template from the `kdos-plasma-look` port: `org.kdos.desk.kdos`,
`org.kdos.desk.dock` or `org.kdos.desk.tiling`, under `/usr/share/plasma/layout-templates/`. Every KDOS
[global theme](../06-reference/glossary.md#global-theme) lays out the desk named by `[Desk] Layout` in
`kdosrc`, so changing the theme never changes your desk. The installer writes the machine's choice
into `/etc/xdg/kdosrc`, and `kdos desk` writes yours into `~/.config/kdosrc`, which wins.

The tiling desk turns KWin's [auto-tiler](kwin.md#tiling) on, and the other two turn it off.

The welcome tour warns you before it lays a desk over panels you changed. It knows from
`kdos desk status --json`, which compares the panels with the record made when the desk was laid out.

A template of your own must be in the `panel` containment category, or Plasma does not find it, and
carry `"NoDisplay": true`, or Add Panel lists it. The build refuses a KDOS desk without either.

## The Start menu

Start is Plasma's Kickoff with the KDOS mark. A Kickoff you add yourself gets the same mark and label.
Its five favourites are the web browser, Konsole, Dolphin, System Settings and Discover. Boxed
applications are in the menu like any other, through the launchers
[`kdos-appbox`](kdos-appbox.md) writes. The Library category lists
[the offline library](#the-library-as-a-folder).

## The system tray

The tray is Plasma's, with two KDOS applets in it. Every desk also turns off or hides four of
Plasma's items, and you can turn any of them back on in the tray's settings:

- the microphone item and the camera indicator, because the privacy lamps show both
- the Input Method item, because fcitx5 has its own
- Merkuro's contacts, which would start the Akonadi mail and calendar service in every session

### Privacy lamps

Three lamps, for the microphone, the camera and the screen, each appear while something is using
them, and name it: "Firefox in box www".

| Action | Does |
|---|---|
| Click a lamp | Mutes every microphone capture, or unmutes them if all are muted; stops the camera or screen captures that can be stopped |
| Middle click | Opens the list, with a Mute or Stop button for each capture |
| Hover | Names every capture |

The lamps run [`kdos privacy --watch`](kdos-command.md#kdos-privacy), which reads PipeWire's streams and
the processes holding a `/dev/video*` node open. It does not take a program's word for what it is: a
program that only calls itself plasmashell is listed. plasmashell's own window previews are not.

A camera captured without PipeWire and without opening a `/dev/video*` node is not seen. A capture
that cannot be matched to one process is listed without its box.

### Getting Started

The first-run checklist is a tray entry, and a page of the welcome tour. Each item has a button that
opens the right place:

| Item | Opens |
|---|---|
| Set up a backup | System Settings' Backups page |
| Pair your phone (optional) | KDE Connect |
| Add a language | System Settings' Region & Language page |
| Create your first box | The [New Box](kdos-settings.md#new-box) steps |
| Check firmware | Discover's updates |
| Confirm disk encryption | The security chapter of this book |

The items come from `kdos checklist --json`, which leaves out what cannot be done on this machine. An
item ticks itself within five seconds while the list is open, and within a minute while it is closed.
**Not Now** puts an item away, and **Show Dismissed Items** brings it back. When nothing is left, the
tray entry goes.

Firmware is asked for only while you look at the list, so the row can read "Checking now…" or "Not
checked yet." Opening the list renews an answer older than six hours.

### Updates

The update icon is Discover's notifier. It reports a system update, the known vulnerabilities the
update closes, and a system version waiting for a restart. It never installs anything. See
[Discover](discover.md#the-update-notifier).

## KRunner and the KDOS runner

KRunner is Plasma's search box, on Alt+Space, Meta+Space, Alt+F2 and the Search key. The same search
is in the Start menu and the Overview. `kdos-runner` adds two sources to it, the palette and the
library. It is a D-Bus service, `io.kdos.Runner`, that starts at the first query and exits after ten
minutes without one.

### The palette

The palette is where you type KDOS commands without a terminal:

| Type | Example | Does |
|---|---|---|
| A `kdos` verb | `accent amber`, `accent next`, `phosphor on`, `tiling off`, `desk dock`, `night light`, `reduced motion`, `update check`, `doctor`, `box stop www`, `box new`, `why /etc/fstab` | Runs it |
| `install` and a name | `install gimp` | Opens Discover on it, from the boot medium if the pack is there |
| A favourite's two letters | `FF` | Runs the line of `~/.config/kdos/favorites` with `code=FF` |
| A [route](../06-reference/glossary.md#route) | the words of its name, or `route:setup.network` | Opens it. Routes are in `/etc/kdos/menu.conf` |
| `lib` and words | `lib photosynthesis` | Searches only [the library](#the-library) |
| `keys` and words | `keys close` | Shows the current shortcuts |
| `ask` and a question | `ask what does a box grant?` | [Asks the local model](#ask) |
| A KDOS settings page's whole title | `KDOS Look` | Opens it |

A verb that prints an answer opens in Konsole and stays open. One that fails in the background posts a
notification with the reason. KRunner shows only a source's first eight rows, so keep typing to narrow
a list: `accent p` brings out Perfect and Paper.

On the live medium, `install kdos` opens the installer.

The palette's rows come first because `/usr/share/kdos/xdg/krunnerrc` names `kdos` under
`[Plugins][Favorites]`.

### The library

The library searches the reading material on the machine, with no network:

| Source | Opens in |
|---|---|
| The headings of this book, and of *KDOS from Scratch* once `kdos-kfs` is installed | The browser |
| The `kdos*` manual pages | Konsole |
| Zeal's docsets | Zeal |
| A typed coordinate, such as `51.5, -0.12` | The map program |
| The ZIM archives `kiwix-serve` serves on `127.0.0.1:8080` | The browser |
| Kolibri's resources on `127.0.0.1:8081` | The browser |

Place names are not searched, because neither Organic Maps nor Marble has an index another program can
read. The library's rows come below every other source's, except a coordinate's.

### Ask

`ask <question>` asks the language model this machine serves. Nothing leaves the computer: the address
`127.0.0.1` is fixed in the code. It needs a language-model pack, which puts a `.gguf` model under
`/usr/share/llama.cpp/models` for [`llama-server`](../03-architecture/boot-and-init.md#the-local-servers)
on port 8082. Without one the row says to install it.

The question is sent when you stop typing. The answer is at most three sentences, and Enter copies it.
If the row says "Still answering", press Enter to look again. An answer has 30 seconds.

## Notifications

Plasma draws every notification, keeps their history and honours Do Not Disturb. KDOS's own are listed
as "KDOS Tools" on the Notifications page of System Settings, where you can silence them.

### kdos-notice

`kdos-notice` tells you what the system knows and you do not. It starts in every session from
`/usr/share/kdos/xdg/autostart/kdos-notice.desktop`.

| Notice | From | Its button |
|---|---|---|
| Programs were updated and still run old code | `kdos restarts` | Show Programs |
| The desktop was updated | `kdos restarts` | Log Out |
| Known vulnerabilities in installed packages | `kdos cve` | Details |
| A system version is running on trial | `kdos-bootctl status` | Details: System Versions |
| Your last update didn't start | `kdos-bootctl status` | Details: System Versions |
| A program in a box was closed to free memory | `/run/kdos-oomd.sock` | — |
| Software chosen during install is not installed yet | `/var/lib/kdos/apps-pending`, `groups-pending` | Open Discover, for boxed applications |
| This computer's hardware needs a firmware package | `kdos firmware sync --dry-run` | Install |
| Put the holiday look away? | `kdos season status` | Put Away, which runs `kdos season off` |

A native program or a group of programs chosen during install waits for a server of prebuilt packages,
and its notice gives the command to run:

```sh
sudo kdos update install --pending
```

An account outside `wheel`, which cannot use sudo, is shown the `su -c` form instead.

A notice is posted once for each change of what it is about, not at every login. What was announced is
kept in `$XDG_STATE_HOME/kdos/notice`; delete that file to hear everything again. A notice goes away
when its cause does. It looks a few seconds after a change, twenty seconds after login, and every six
hours.

- On the live medium there is no vulnerability notice. `kdos cve` still answers there.
- The firmware notice runs as you, who cannot read the kernel log, so it can miss a device.
  `sudo kdos firmware sync --dry-run` reads the log too.
- The holiday notice is asked once a year, from 7 January, and only while the look is on.

The same program confirms a new system version. Run as `kdos-notice --bless` from
`/etc/xdg/autostart/kdos-session-good.desktop`, it waits until Plasma has been up for a minute without a
break; see [Discover](discover.md#restart-trial-and-confirmation).

### Sounds

The login and logout sounds are `desktop-login` and `desktop-logout` of the `kdos` sound theme, named
in `/usr/share/kdos/xdg/plasma_workspace.notifyrc`. Change them on the Notifications page.

## kded-kdos

`kded-kdos` is KDOS's module for kded6. It does four things:

- **It carries your accent to the rest of the system.** When you pick a KDOS colour scheme or global
  theme on one of KDE's pages, it runs `kdos theme --from-plasma <accent>`, which repaints the
  terminals, the lock and login screens, the boot menu and the console. A scheme that is not KDOS's
  changes nothing. At an account's first login only that account is brought into step, because nobody
  chose its default. At the first login on each version of KDOS it runs `kdos theme --refresh`, which
  writes the generated files in your home again. A failure raises a notification with the reason.
- **It offers the application sets on a stick.** When a removable volume is mounted, it looks in the
  top directory for `.ktar` files, the sets `kdos app export` writes, and offers up to three of them.
  The button opens the set in Discover, which checks every pack. The module imports nothing itself.
- **It starts Samba** for a login that belongs to the `sambashare` group, so that Dolphin's Share tab
  works; see [The daemons](daemons.md#starting-samba-for-a-shared-folder).
- **It starts plasmashell again when it stops.**

Each of its notifications can be silenced under KDOS on the Notifications page. Programs can ask it for
its state on the session bus, at `org.kde.kded6`, object `/modules/kdos`, interface `io.kdos.Kded1`.

### How plasmashell is kept running

If the panels and the wallpaper vanish, wait a few seconds. When plasmashell has been gone for three
seconds and the session is not ending, kded-kdos starts it again, whatever stopped it.

It tries at most five times in a minute. After that a window says "Desktop shell keeps stopping", with
a **Start Again** button. You can also run this, or log out and in:

```sh
kstart plasmashell
```

## The welcome tour

The Welcome Center opens at a new account's first login, and on the live medium at every login, where
it opens on a page whose large icon starts the installer. `kdos-welcome` adds KDOS's pages to it:

| Page | Offers |
|---|---|
| Accessibility | The screen reader, reduced motion, sticky, slow and bounce keys, mouse keys, dwell click, text size, the high-contrast accents and the zoom keys. It comes before anything else is asked |
| This Computer | Live medium only: what [`kdos hardware`](kdos-command.md#kdos-hardware) says of each device |
| Holiday Look | December only: [`kdos season`](kdos-command.md#kdos-season) |
| Look | The accents, light and dark, Phosphor mode, Night Light, reduced motion |
| Desk | The three [desks](#the-desks), with undo |
| Your System | The system slots and their versions |
| Keep Your Changes | Live medium only: keeping the session's changes on the stick |
| Keys | The KDOS chords and [the key card](kwin.md#the-key-card) |
| Privacy and Network | The privacy lamps, the firewall, and NetworkManager's check for a sign-in page. That check is off until you turn it on, and on in the live session |
| Help and Library | This book, *KDOS from Scratch*, the offline library and [About KDOS](kdos-settings.md#about-kdos) |
| Getting Started | The [checklist](#getting-started), [Move from Windows](#move-from-windows) and [Web Apps](#web-apps) |
| Make It Yours | [Groups of programs](#make-it-yours) |

Each switch runs the command that owns the setting, and a failure shows that command's last line.
Phosphor mode is not offered while a screen reader or a magnifier is on.

**What's New** is a page of its own. It opens once after an update, or after you go back to an older
version, and says which version the machine came from. Open it any time from Release Notes in the
application menu. The version an account last saw is kept in `$XDG_STATE_HOME/kdos/whatsnew`.

### Make It Yours

This page installs the groups of programs in `/ports/groups`, ready-made. Tick the groups you want; the
button shows their total size. One administrator's password covers them all, and they are installed one
at a time. If you close the window, the group being installed stops, and what is already in stays.

A group has a size only when every package of it is prebuilt. Otherwise:

- **The list of packages is missing.** The page fetches it, and offers **Connect to a Network…** and
  **Look Again** when it cannot.
- **This release names no package server.** No group can be installed ready-made. Discover can build
  the programs on this computer.

On the live medium, an install runs from memory and is gone at the next start.

## System Monitor

KDOS adds figures to System Monitor: what each box uses, the energy each application costs, and the
state of the system slots. `/usr/share/kdos/xdg/systemmonitorrc` opens it on KDOS's own Overview, puts
the KDOS page second and hides KDE's Overview, which asks for sensors that a virtual machine and the
live medium do not have.

### The sensors

Use these in any System Monitor page or widget:

| Sensors | What they read |
|---|---|
| `kdos/box/<box>/{name,icon,cpu,memory,memoryLimit,ioRead,ioWrite,processes,energy}` | One box |
| `kdos/box/all/{boxes,cpu,memory,ioRead,ioWrite,processes}` | Every box together; `boxes` counts the running ones |
| `kdos/energy/<app>[@<box>]/{name,app,box,impact,cpuTime,gpu}`, `kdos/energy/all/…` | The energy ledger of [kdos-energyd](daemons.md#kdos-energyd) |
| `kdos/slot/{status,running,runningVersion,runningState,other,otherVersion,otherState,next,trial,attempts}` | The system slots, from `/run/kdos/bootstate.json` |
| `kdos/look/phosphor`, `kdos/look/phosphorState` | Phosphor mode, as 1 or 0 and as On or Off |

- Only root and `wheel` may read the energy ledger. For anyone else there are no application sensors.
- A stopped box reads 0 for its memory, its limit and its processes.
- Only a pack box created in a login that you own is measured as a whole. Any other box is measured by
  adding up its processes, and shows no memory limit; see
  [known gaps](../06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns).

### KDOS Meters and the KDOS page

KDOS Meters is a way of drawing sensors, which you can choose for any System Monitor page, desktop
widget or panel meter. Each sensor is a row with its name, a small graph in the accent, and its figure.
In a horizontal panel the names go, and when room is short the graphs go before the figures.

The figures change every two seconds in a panel and every half second elsewhere, unless you set the
widget's own update rate. Two more settings:

| Setting | Effect |
|---|---|
| `sensorPattern` | Follows every sensor whose id matches a regular expression, so a box started later gets a row |
| `stepOutBelow` | In a panel narrower than this many grid units, hides the meter. 0, the default, never hides it |

The KDOS page has four sections: Overview, Boxes, Energy and Slots. To end a process or change its
priority, use the Processes page, which asks for an administrator's password for another user's.

### Boxes on the Applications page

The Applications page lists only pack boxes created in a login that you own. It groups processes the
way systemd arranges them, and KDOS has no systemd. Look on the Processes page for everything else. See
[known gaps](../06-reference/known-gaps.md#system-monitors-applications-page-lists-nothing).

## The library as a folder

`library:/` shows the offline library as a folder, in Dolphin and in every file dialog. Nothing can be
written there.

| Shelf | Holds | Found in |
|---|---|---|
| Books | ZIM archives, this book, and *KDOS from Scratch* once `kdos-kfs` is installed | `/var/lib/kiwix/library.xml`, Kiwix Desktop's library, `/usr/share/kiwix`, `~/.local/share/kiwix` |
| Maps | Organic Maps' `.mwm` files | `/usr/share/organicmaps/data`, `~/.local/share/OMaps` |
| Models | llama.cpp's `.gguf` models, whisper.cpp's `ggml-*.bin`, Piper's voices | `/usr/share/{llama.cpp,whisper.cpp,piper}/…`, and the same under `~/.local/share` |
| Docsets | Zeal's `.docset` directories | `~/.local/share/Zeal/Zeal/docsets`, `/usr/share/zeal/docsets` |
| Courses | Kolibri's channels | `/var/lib/kolibri/content/databases` |

Library is added to the Places panel once per account. If you remove it, it stays removed. A data pack
adds its own items with
[a desktop entry](../05-developer/writing-desktop-software.md#data-packs-in-the-library).

## Transcribe

Right-click an audio or video file in Dolphin and choose Transcribe. It writes what is said into a
`.txt` file beside the recording, offline, and posts a notification when it is done. The entry appears
only once whisper.cpp and a speech model are installed, and neither is on the image:

```sh
sudo kdos update install whisper.cpp
sudo kdos update install whisper-model-base-en
```

The command behind it is [`kdos speech`](kdos-command.md#kdos-speech).

## Move from Windows

`kdos-migrate` copies your files and browser data out of a Windows disk. Nothing is written to that
disk.

1. **Choose the volume.** Opening one takes an administrator's password. It is opened read-only, even
   if Windows was not fully shut down, and nothing else can mount it meanwhile. A BitLocker volume opens
   with its recovery key, or with its password if it has one; the key is kept nowhere. A volume Dolphin
   has already mounted is read where it is, without a password. That mount may be a writable one.
2. **Choose what to bring.** One Windows account's folders are listed with their sizes. Downloads starts
   unticked. Copy stays greyed until what you ticked fits with 512 MiB to spare.
3. **Copy.** None of your files is replaced. A different file of the same name is put beside yours with
   "(from Windows)" in its name. Run the assistant again to bring only what is missing.
4. **Read the last page.** It names every file that was not copied, and why: kept online only by
   OneDrive, encrypted by Windows, or unreadable.

| Item | Where it goes |
|---|---|
| Documents, Pictures, Music, Videos, Desktop, Downloads | Your folder of the same name |
| Bookmarks of Chrome, Edge, Brave and other Chromium browsers | `Bookmarks from <browser> on Windows.html` in Documents, which every browser imports |
| Firefox's profile | A new profile named From Windows, with bookmarks, history, passwords, cookies and form entries. Firefox opens it if you had none |

Passwords of other browsers and Wi-Fi keys
[stay behind](../06-reference/known-gaps.md#move-from-windows-leaves-passwords-and-wi-fi-keys-behind).

### A double-clicked Windows program

While Wine is not installed, a `.exe`, `.msi`, `.msix` or `.appx` file opens a window that says what to
do instead. It looks the file's name up in `/usr/share/kdos/windows-programs.tsv`, and never runs the
file by itself. It may offer the same program from Discover, a web app, or the news that the file is not
needed here, as for a graphics driver. Below that is a button that finds Wine in Discover, or runs the
file once Wine is installed.

## Web Apps

Web Apps makes a web site an application with its own window, icon and menu entry. Give it the site's
address and a name, or pick a suggestion. [`kdos webapp`](kdos-command.md#kdos-webapp) does the same from
a terminal.

A web app opens in a Firefox window without tabs, with a Firefox profile to itself. Its logins and
cookies are not Firefox's, so two web apps of one site can be two accounts.

## Add-ons

KDE's online "Get New…" store is switched off for every account, by
`[KDE Action Restrictions][$i] ghns=false` in the shipped `kdeglobals`. You can still install a widget
from a local file. In the store's place, `kdos-addons` installs a small set where Plasma looks for it:

- four wallpapers
- eight colour schemes, with matching Konsole schemes
- two KWin scripts: one keeps a picture-in-picture video above every window, and one opens new windows
  on the screen under the pointer
- two widgets: a clock in the fixed-width font, and a focus timer

Nothing in it is on until you pick it.

## See also

- [The desktop](../02-user-guide/desktop.md): the panels, the menu, KRunner and the tray in use
- [KWin](kwin.md): windows, shortcuts, the key card and Phosphor mode
- [KDOS settings pages](kdos-settings.md): the settings pages these parts open
- [Discover](discover.md): software, updates and the confirmed boot
- [The session](../03-architecture/session.md): what starts these programs
- [The kdos command](kdos-command.md): the commands behind the runner, the tour and the applets
- [Writing desktop software](../05-developer/writing-desktop-software.md): writing a widget, a runner or
  a kded module

<!-- book-nav -->
---

*Part IV — Programs, chapter 22.* Previous: [21. KWin](kwin.md) · [Contents](../README.md) · Next: [23. KDOS settings pages](kdos-settings.md)
