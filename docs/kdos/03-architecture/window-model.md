# The window model

This chapter explains where a window goes on a KDOS desktop, and what moves it. Windows are managed by
[KWin](../04-programs/kwin.md), Plasma's compositor. KDOS does not change where KWin puts a window. It
ships defaults, two KWin scripts, a list of shortcuts, an automatic tiler that is off, and a colour for
the title bars of boxed applications.

Every setting here is a default: your own choice in System Settings wins over it. The full table of
keys is in [The desktop](../02-user-guide/desktop.md), and the reason windows float is in
[Decisions](../01-philosophy/decisions.md#floating-windows-with-smart-snap-tiling-on-request).

## What KDOS sets, and where

| What | File |
|---|---|
| Four virtual desktops, one window-switcher entry per application, the input method, the tiler's switch | `/usr/share/kdos/xdg/kwinrc` |
| Centred placement, the thumbnail switcher, the Breeze title bar | Each global theme |
| Square corners, the accent outline, the title's position | `/usr/share/kdos/xdg/breezerc` |
| The shortcuts KDOS adds or moves | `/usr/share/kdos/xdg/kglobalshortcutsrc` |
| The title bar colour of each box | `~/.config/kwinrulesrc`, groups `kdos-box-<box>` |
| Window memory, run-or-raise, the key card, the tiler | `/usr/share/kwin/` |

Your own settings are in `~/.config/kwinrc`.

## Focus and stacking

- A click gives a window the focus and raises it.
- A new window takes the focus, unless KWin judges that it would interrupt what you are typing.
- A dialog stays above the window it belongs to, and moves to another desktop with it.

KWin sees every key before any application does, so a shortcut bound in System Settings works whichever
window has the focus. The input method gets only the keys that KWin passes on.

## Placement

A new window opens in the centre of the screen that has the focus, unless KDOS remembers a place for it.
A Wayland program cannot choose its own position.

KWin places a window once, at its first size, so a window that changes size right after it opens could
end up half off the screen. The [window memory](#window-memory) script corrects this in the first two
seconds:

- A window that opens tiny and then takes its real size is centred again, unless you have moved it.
- A window larger than the free part of the screen is moved and shrunk to fit.
- A resizable window with no remembered size, that opens at less than half the free area in either
  direction, is grown to at least 60% of its width and 70% of its height, and centred.

Dialogs, windows with no border and windows that cannot be resized keep their size. So do a few programs
that are meant to be small, such as KCalc. Once you resize a window yourself, your size wins.

## Window memory

A program's window opens where its last window closed, at the same size, and maximised if it was. The
script `kwin-script-kdos-window-memory` does this. It is on by default, and you can turn it off on
System Settings' KWin Scripts page.

It remembers one place for each program, for 200 programs at most, in
`$XDG_STATE_HOME/kdos/window-memory` (`~/.local/state/kdos/window-memory` unless you changed that).

Some windows are left to KWin:

- dialogs, panels, and windows that cannot be resized;
- a window that opens maximised, full screen or in a tile;
- a window that would open on top of another window of the same program;
- a splash screen, or a first-run notice that closes within three seconds of the real window opening;
- programs that place their own windows, such as KRunner, Spectacle and Yakuake, and password prompts.

A place on a screen that is gone is moved and shrunk into the nearest one. On a screen with another
scale factor the window gets its place back but not its size. A window rule that forces a position wins
over the memory.

The script's two settings, `Exclude` and `RememberDesktop`, are in
[KWin](../04-programs/kwin.md#window-memory).

## Snapping and custom tiles

Windows float. To fit one to part of the screen, snap it:

| Gesture or key | Result |
|---|---|
| Drag to the top edge | Maximise |
| Drag to the left or right edge | That half of the screen |
| Drag to a corner | That quarter |
| Meta+Left, Right, Up, Down | The same halves and quarters |
| Meta+PgUp, Meta+PgDown | Maximise, minimise |
| Meta+T | The tile editor, which divides the screen into tiles of your own |
| Drag with Shift held | Drop the window into one of those tiles |

Your tiles are kept for each virtual desktop and each screen. A tiled window that you drag away returns
to the size it had before.

## Auto-tiling

An automatic tiler arranges every window for you. KDOS ships one, **Krohnkite**, and it is off:

```sh
kdos tiling on                    # or off, or toggle
kdos tiling on --only hack,misc   # tile these desktops, and float on the rest
```

Meta+Shift+T toggles it, and so does a checkbox on the Welcome tour's desk page. Choosing a
[desk](../06-reference/glossary.md#desk) sets it too: the Tiling desk turns it on, and the KDOS and Dock
desks turn it off.

`--only` takes the names of virtual desktops and needs a running session. A plain `on` tiles them all
again.

Eight of Krohnkite's own shortcuts would take keys that are already in use, so KDOS leaves them without a
key:

| Krohnkite action | Its own key | What the key does here |
|---|---|---|
| Focus Next | Meta+. | The emoji picker |
| Focus Right | Meta+L | Lock the screen |
| Decrease | Meta+D | Show the desktop |
| Increase | Meta+I | System Settings |
| Rotate, Rotate Part | Meta+R, Meta+Shift+R | Record a region |
| Set Master | Meta+Return | Konsole |
| Select Layout – Tile | Meta+T | The tile editor |

Give them keys of your own on System Settings' Shortcuts page.

## Virtual desktops

There are four virtual desktops in one row: `main`, `www`, `hack` and `misc`.

- Ctrl+F1 to Ctrl+F4 go to each one.
- Meta+Ctrl+Left and Meta+Ctrl+Right step between them.
- Meta+G shows all four.

KDOS does not offer Plasma's activities: the key of their switcher, Meta+Q, closes a window instead. The
service behind them still runs, because Dolphin and the lists of recent documents use it.

## Overview and switching windows

| Key or gesture | Result |
|---|---|
| Meta+W, or the pointer pushed into the top-left corner | Overview: every window of this desktop, with a search field |
| Meta+G | The grid of all virtual desktops |
| Alt+Tab, Meta+Tab | The next application, one entry for each |
| Alt+\`, Meta+\` | The next window of this application |
| Meta+1 to Meta+9 | The task manager's entry in that position |
| Meta+D | Show the desktop |
| Meta+F9, Meta+F10, Meta+F7 | The windows of this desktop, of every desktop, or of this application. Ctrl with the same keys works too |

## Run or raise

Each of KDOS's terminal programs has one key. The key raises the program's window, or opens one in
Konsole when there is none. Pressed again, it goes to that program's next window. Meta+Shift+M, for
example, is the file manager `mc`. The seven keys, and which of the programs you have to install first,
are in [KWin](../04-programs/kwin.md#run-or-raise).

## The shortcuts KDOS changes

KDE's own shortcuts stay as they are, except for two that KDOS moves. The rest are added on keys KDE
leaves free:

| Key | Action | What KDE uses it for |
|---|---|---|
| Meta+Q | Close the window, as Alt+F4 does | The activity switcher |
| Meta+F1 | The key card | Switch to desktop 1, which keeps Ctrl+F1 |
| Meta+/ | The key card | |
| Meta+Space | KRunner, as Alt+Space does | |
| Meta+Return | Konsole, as Ctrl+Alt+T does | |
| Meta+Shift+T | Toggle auto-tiling | |
| Shift+Print, Meta+Shift+S | A screenshot of a region | |
| Alt+Print, Meta+R | Record a region | |
| Meta+Ctrl+Shift+N | Night Light: on, warm all day, or off | |

fcitx5 would use Meta+Space to change input-method groups. `/etc/xdg/fcitx5/config` moves that to
Meta+Alt+Space.

[Phosphor mode](../06-reference/glossary.md#phosphor-mode) has no key, so that a stray press cannot flash
the whole screen.

### How the shipped shortcuts reach your account

KDE reads shortcuts only from your own `~/.config/kglobalshortcutsrc`. A script copies each of KDOS's
into that file at login, once, and only where you have set nothing. A key that you change or reset stays
as you left it.

If you add a shortcut to KDOS itself, run `python3 testing/chordcheck.py`. It fails when two actions
claim one key.

### The key card

Press Meta+F1 or Meta+/ for a searchable card of every global shortcut in force, your own changes
included. Tab and the arrow keys move through it, and a screen reader reads each row.

## Window rules KDOS writes

The title bar of a boxed application carries the colour of its [box](../06-reference/glossary.md#box), so
you can tell it from a program on the host. Set the colour with `accent =` in the box's profile,
`~/.config/kdos/boxes/<box>.conf`. A box with none has a grey title bar.

`kdos-appbox` does this with one KWin rule for each box in `~/.config/kwinrulesrc`, in a group named
`kdos-box-<box>`. It rewrites only those groups. Your own rules are kept, and come first.

If you write a rule for a boxed application, match its window class as `<box>`, or `<box>.<launcher>` for a
box with several launchers. KWin gives a boxed Wayland window the box's id as its class in place of the
program's own.

A program that draws its own title bar takes no colour from this. What the mark does and does not prove
is in [Sandboxed clients](security-model.md#sandboxed-clients).

## More than one screen

Arrange your screens on System Settings' Display Configuration page. The layout is remembered for each
set of screens, and comes back when you connect that set again.

The `kdos-addons` package has two more KWin scripts. Both are off until you turn them on, on the KWin
Scripts page:

- `org.kdos.activescreen` opens each new window on the screen where the pointer is.
- `org.kdos.pinpip` keeps a browser's picture-in-picture video above every window, on every desktop.

## X11 windows

A program that cannot use Wayland runs through [Xwayland](../06-reference/glossary.md#xwayland), which
KWin starts when the first one connects. Its windows snap, tile and follow rules like any other.

**An X11 window from a box is not marked as sandboxed, and the box's Wayland restrictions do not apply to
it.** To close that gap for a box, set `x11 = no` in its profile.

## See also

- [The desktop](../02-user-guide/desktop.md): the desks, the panel and the full table of keys
- [KWin](../04-programs/kwin.md): the compositor's settings, scripts and effects
- [The design language](design-language.md): the title bar, the colours and the desks
- [The security model](security-model.md#sandboxed-clients): what KWin refuses a boxed window
- [kdos-appbox](../04-programs/kdos-appbox.md): box profiles
- [The kdos command](../04-programs/kdos-command.md): `kdos tiling` and `kdos desk`
- [Configuration](../06-reference/configuration.md): the files KDOS ships

<!-- book-nav -->
---

*Part III — Architecture, chapter 19.* Previous: [18. The design language](design-language.md) · [Contents](../README.md) · Next: [20. The programs](../04-programs/README.md)
