# The panel and the launcher

[plasmashell]{.idx} draws the panel and the desktop. Kickoff, behind the Start button, is the menu, and
[KRunner]{.idx} finds programs and files and runs commands.

## Installation

| Port | Provides |
|---|---|
| [plasma-workspace](#port-plasma-workspace), [plasma-desktop](#port-plasma-desktop) | The panel, the tray, KRunner and Kickoff |
| [kdos-plasma-look](#port-kdos-plasma-look) | The three desks, which are panel layouts |
| [kdos-runner](#port-kdos-runner) | The KDOS commands, the language model and the offline library in KRunner |
| [plasmoid-kdos-checklist](#port-plasmoid-kdos-checklist), [plasmoid-kdos-privacy](#port-plasmoid-kdos-privacy) | The Getting Started entry and the privacy lamps in the tray |
| [kmenuedit](#port-kmenuedit), [kdos-tools](#port-kdos-tools) | The Menu Editor, and `kdos desk` |

## Configuration

### The desks

| Desk | Panels | Windows |
|---|---|---|
| `kdos` | A bottom panel: Start, virtual desktops, pinned applications, meters, tray and clock | Floating, with snapping |
| `dock` | A top bar with Start, the application's menu, tray and clock, and a dock of pinned applications | Floating, with snapping |
| `tiling` | A thin top bar: Start, desktops by name, window list, processor and memory, tray and clock | Tiled side by side |

New accounts start on `kdos`. Plasma saves your changes in
`~/.config/plasma-org.kde.plasma.desktop-appletsrc` and `~/.config/plasmashellrc`.

### The pinned applications

The `kdos` and `dock` desks pin Konsole, Dolphin, Firefox ESR and Kate. Right-click a task → **Pin to
Task Manager** to change that.

[`~/.config/kdos/favorites`]{.idx term="~/.config/kdos/favorites"} does not change the panel. It names
the same four. Each line is a menu entry, without its `.desktop`, or a box:

- At login, the [box](../../kdos/06-reference/glossary.md#box) behind each line starts early, eight at
  most, to open quickly.
- A word `code=XX` gives an entry two letters. Typed alone in KRunner, they open it. Konsole has `TE`,
  Dolphin `FM` and Firefox `FF`.

### The menus

Kickoff and KRunner list the desktop entries in `/usr/share/applications`, `~/.local/share/applications`
and the other `applications` directories of `XDG_DATA_DIRS`. Menu files in
`/etc/xdg/menus/applications-merged/` are merged in.

## Usage

### Switching desks

```bash
kdos desk                 # which desk this is: kdos, dock or tiling
kdos desk dock            # lay the panels out as the Dock desk
kdos desk undo            # put the last panels back
```

**A new desk replaces every panel you have.** The command first saves them, and prints where; `undo`
brings back the last set. The `tiling` desk turns auto-tiling on, and the others turn it off. The
Welcome Center has a preview.

### Searching

`Meta` opens Kickoff. `Meta+Space`, `Alt+Space` or `Alt+F2` opens KRunner. On KDOS it also understands:

- `kdos` commands: `accent amber`, `tiling off`, `desk dock`, `update check`, `why /etc/fstab`;
- the two letters of a favourite, and the routes of `/etc/kdos/menu.conf`, such as `setup network`;
- `keys <words>` for a keyboard shortcut, and `lib <words>` for the offline library.

### Adding an application to the menus

Write a desktop entry, such as `~/.local/share/applications/mytool.desktop`:

```ini
[Desktop Entry]
Type=Application
Name=My Tool
Exec=mytool %F
Icon=utilities-terminal
Categories=Utility;
```

It appears within seconds. `Terminal=true` runs it in Konsole. The Menu Editor (right-click Start →
**Edit Applications**) also hides entries. Boxed applications [get theirs](boxes.md) when they are
installed.

### Adding a widget or a panel

Right-click the panel or the desktop → **Enter Edit Mode**. Drag a widget into place, or choose **Add
Panel**, then **Exit Edit Mode**.

## Tips

- A click on a privacy lamp mutes the microphone, or stops the camera or screen capture. A middle click
  lists what is capturing.

## Troubleshooting

**The panel is gone or frozen.** A stopped panel comes back within seconds, up to
[five times a minute](../../kdos/04-programs/plasma-shell.md#how-plasmashell-is-kept-running). Restart a
frozen one from Konsole or KRunner:

```bash
kquitapp6 plasmashell; kstart plasmashell
```

If it comes back broken, lay the desk out again with `kdos desk kdos`.

**A new application is not in the menu.** Check the entry with `desktop-file-validate <file>`, and that
its `Exec` program is on `PATH`. Then run `kbuildsycoca6`. For a Flatpak, read the Flatpak section of
`kdos doctor`.

**A KDOS command does nothing in KRunner.** `qdbus6 io.kdos.Runner` lists objects when the KDOS runner
works. Its output is in `$XDG_RUNTIME_DIR/ksvc/kdos-svc.dbus.log`.

## Known gaps

- [A boxed X11 window finds its launcher only when its class is known](../../kdos/06-reference/known-gaps.md#a-boxed-x11-window-finds-its-launcher-only-when-its-class-is-known)

## See also

- [The Plasma shell](../../kdos/04-programs/plasma-shell.md): the desks, the tray and the runner in full
- [Shortcuts and window rules](shortcuts-and-window-rules.md),
  [Session and environment](session-and-environment.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 445.* Previous: [444. Shortcuts and window rules](shortcuts-and-window-rules.md) · [Contents](../README.md) · Next: [446. Xwayland and X11 applications](xwayland-and-x11-apps.md)
