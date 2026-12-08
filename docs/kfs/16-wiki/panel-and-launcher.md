# The panel and the launcher

This page is about the parts of the desktop you use to start and find programs. There are three:

- [plasmashell]{.idx} draws the panel, the desktop and the widgets on them. A widget is one thing
  on a panel or the desktop, such as the clock or a tray icon.
- Kickoff, the Application Launcher, is the menu.
- [KRunner]{.idx} is the search that runs commands, finds files and starts programs.

Read on if you want to:

- choose between the three KDOS desks, which are three ways to lay out the panels, and switch
  between them;
- change the pinned applications;
- know what the KDOS entries in the system tray are;
- add an application to the menus;
- use the commands the KDOS runner adds to KRunner.

How the shell is set up on KDOS is in [The Plasma shell](../../kdos/04-programs/plasma-shell.md).

## Installation

All of this is part of the installed system. A port is one piece of software as KDOS builds it,
and these are the ports that provide each part:

| Port | Provides |
|---|---|
| [plasma-workspace](#port-plasma-workspace) | `plasmashell`, KRunner, the task manager, the system tray and the clock |
| [plasma-desktop](#port-plasma-desktop) | Kickoff, the pager, the panel and desktop containments, and the **Menu Editor**'s pages |
| [kmenuedit](#port-kmenuedit) | The Menu Editor, for the application menu |
| [kdeplasma-addons](#port-kdeplasma-addons) | The extra widgets and KRunner plugins |
| [kdos-plasma-look](#port-kdos-plasma-look) | The three desks, `org.kdos.desk.kdos`, `org.kdos.desk.dock` and `org.kdos.desk.tiling`, and the `kdos` Plasma style the panel is drawn in |
| [kdos-runner](#port-kdos-runner) | The KDOS command palette, `ask` for the local language model and the offline library in KRunner |
| [plasmoid-kdos-checklist](#port-plasmoid-kdos-checklist) | The Getting Started tray entry |
| [plasmoid-kdos-privacy](#port-plasmoid-kdos-privacy) | The privacy lamps in the tray, shown only while something captures the microphone, camera or screen |
| [kdos-welcome](#port-kdos-welcome) | The KDOS pages of the Welcome Center, among them the desk picker |
| [kdos-tools](#port-kdos-tools) | `kdos desk` and `kdos tiling` |

You do not start plasmashell yourself. The session starts it, and it is not a service.

plasmashell stops whenever KWin crashes or is replaced. KWin is the program that puts every window
on the screen. Whenever plasmashell stops, the KDOS kded module starts it again a few seconds
later, at most five times a minute. [kded](../../kdos/06-reference/glossary.md#kded) is the KDE
daemon that hosts small session modules in one process. The details are in
[How plasmashell is kept running](../../kdos/04-programs/plasma-shell.md#how-plasmashell-is-kept-running).

## Configuration

### The desks

A desk is one of the three panel layouts KDOS offers. Each one is a Plasma layout template. When
you choose a desk, every panel you have goes, and the template lays the new ones out on each
screen.

| Desk | Panels | Windows |
|---|---|---|
| `kdos` | One opaque bottom panel: Start (the mark and its label), the virtual desktops, the pinned applications, the meters, the tray and the clock | Floating, with snapping |
| `dock` | A top bar with Start, the focused window's application menu, the tray and the clock, and a floating dock of the pinned applications that moves out of a window's way | Floating, with snapping |
| `tiling` | One thin top bar: Start, the desktops by name, the window list, the processor and memory as text, the tray and the clock | Tiled by Krohnkite |

A floating window stays where you put it. Tiled windows are arranged side by side for you, and
Krohnkite is the KWin script that arranges them.

A new account starts on the `kdos` desk. At the first login, the Welcome Center's Desk page offers
the other two.

Plasma saves what you change afterwards in two files:

- `~/.config/plasma-org.kde.plasma.desktop-appletsrc`
- `~/.config/plasmashellrc`

### The pinned applications

A pinned application is one whose launcher stays on the panel. The `kdos` and `dock` desks pin
four applications when they are laid out: Konsole, Dolphin, Firefox ESR and Kate. The list is part
of each desk's layout script.

A second file, [`~/.config/kdos/favorites`]{.idx term="~/.config/kdos/favorites"}, names the same
four. It does not decide what the panel shows. It does two other jobs:

- At every login, the box behind each line is started early. A
  [box](../../kdos/06-reference/glossary.md#box) is the container a boxed application runs in.
  Starting it early means a boxed favourite opens without a cold start.
- A `code=XX` word on a line gives the entry a two-letter code. Type those two letters alone in
  KRunner to open the entry.

From `fs/etc/skel/.config/kdos/favorites`:

<!-- kfs:include fs/etc/skel/.config/kdos/favorites lines=8-33 pin=4cece8b412cd -->

Pinning or unpinning a launcher on the panel (right-click a task → **Pin to Task Manager**) changes
the panel alone; editing this file does not change the panel.

### The menus

Kickoff and KRunner both list applications from one menu, and this section says where that menu
comes from.

- The menu is `plasma-applications.menu`, named by `XDG_MENU_PREFIX=plasma-`. `XDG_MENU_PREFIX`
  and `XDG_DATA_DIRS` below are environment variables: named settings that every program of the
  session can read.
- Every file in `/etc/xdg/menus/applications-merged/` is merged into it. KDOS ships
  `kdos-boxes.menu` there, which puts the launchers of boxed applications in their categories. The
  offline library adds `kdos-library.menu`.
- Each launcher is a desktop entry: a small text file that gives an application's name, icon and
  the command that starts it. Desktop entries are under `/usr/share/applications`,
  `~/.local/share/applications` or another `applications` directory of `XDG_DATA_DIRS`.
- The menu is cached by `kbuildsycoca6`, which Plasma reruns when a directory changes.

## Usage

### Switching desks

You can switch desks from a terminal with `kdos desk`:

```bash
kdos desk                 # which desk this is: kdos, dock or tiling
kdos desk dock            # lay the panels out as the Dock desk
kdos desk undo            # put the last panels back
```

Before it changes anything, `kdos desk <name>` copies the panels file to an undo set and to a dated
backup, and prints the backup's path. The `tiling` desk turns auto-tiling on and the other two turn
it off.

The Welcome Center's Desk page does the same with a preview. Open it from Kickoff as **Welcome
Center**.

### Opening the launcher and searching

- `Meta` alone, or a click on Start, opens Kickoff. Typing searches at once.
- `Meta+Space`, `Alt+Space`, `Alt+F2` or the Search key open KRunner on its own.

KDOS adds a command palette to KRunner. It understands:

- the `kdos` verbs with their arguments filled in, for example `accent amber`, `accent next`,
  `tiling off`, `desk dock`, `update check` or `why /etc/fstab`;
- the two letters of a favourite's `code=`;
- the routes of `/etc/kdos/menu.conf` (`setup network`);
- `keys <words>`, which lists the chords that match. A chord is a key combination.

The palette's rows rank above Applications and System Settings.

Two other searches work in KRunner:

- KDOS's own System Settings pages are found by System Settings' runner, by what they are for as
  well as their names.
- `lib <words>` opens KRunner again with only the offline library: the KDOS books, the manual
  pages, Zeal's docsets and the Kiwix archives.

### Adding an application to the menus

To put a program of your own in Kickoff and KRunner, give it a desktop entry.

1. Write a desktop entry in `~/.local/share/applications/`, for example `mytool.desktop`:

   ```ini
   [Desktop Entry]
   Type=Application
   Name=My Tool
   Exec=mytool %F
   Icon=utilities-terminal
   Categories=Utility;
   ```

   `Terminal=true` runs it in Konsole.
2. It appears in Kickoff and KRunner within a few seconds. `kbuildsycoca6` rebuilds the cache by
   hand if it does not.

The Menu Editor (right-click Start → **Edit Applications**) does the same without a file. It also
hides or moves an entry.

You do not write an entry for a boxed application. `kdos-appbox` writes its launcher when the
application is installed; see [Boxes](boxes.md).

### Adding a widget or a panel

1. Right-click the panel or the desktop → **Enter Edit Mode** (or **Add Widgets**).
2. Drag a widget onto the panel or the desktop. **Add Panel** adds another panel.
3. **Exit Edit Mode** keeps the result.

## Tips

- The privacy lamps appear in the tray only while a capture is running. A click mutes the
  microphone or stops a screen or camera capture, and the middle button lists what is capturing.
- The Getting Started entry hides itself once every item is done or dismissed.
- A desk replaces the panels whole. `kdos desk undo` brings back the panels from before the last
  switch; older ones are in the dated backups the command printed.

## Troubleshooting

**The panel is gone or broken.** A shell that stopped comes back by itself within a few seconds.
One that is still running but frozen is restarted with `kquitapp6 plasmashell; kstart plasmashell`
from Konsole or KRunner. The first command asks plasmashell to quit and the second starts it
again; `kstart` detaches it, so closing the Konsole leaves it running. If it comes back broken, lay
a desk out again with `kdos desk kdos`.

**A new application is not in the menu.** Check the entry with `desktop-file-validate
~/.local/share/applications/mytool.desktop`, and check that its `Exec` program is on `PATH`, the
list of directories the system searches for programs. Then run `kbuildsycoca6` to rebuild the menu
cache.

**A KDOS command does nothing in KRunner.** The runner is a separate program that the session bus
starts on the first query. The session bus is the message service the programs of your login use
to talk to each other. To see whether the runner is running, use `qdbus6 io.kdos.Runner`: it lists
its objects when it runs. Its output is in the session bus's log,
`$XDG_RUNTIME_DIR/ksvc/kdos-svc.dbus.log`.

## Known gaps

- [Known gaps](../../kdos/06-reference/known-gaps.md): the desktop's open items

## See also

- [The Plasma shell](../../kdos/04-programs/plasma-shell.md): the desks, the panel, Kickoff, KRunner and the KDOS widgets
- [The desktop](../../kdos/02-user-guide/desktop.md): the desktop from a user's side
- [Shortcuts and window rules](shortcuts-and-window-rules.md), [Boxes](boxes.md),
  [Session and environment](session-and-environment.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 439.* Previous: [438. Shortcuts and window rules](shortcuts-and-window-rules.md) · [Contents](../README.md) · Next: [440. Xwayland and X11 applications](xwayland-and-x11-apps.md)
