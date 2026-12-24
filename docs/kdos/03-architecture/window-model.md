# The window model

This chapter explains where a window goes on a KDOS desktop and what moves it. Read it when you want
to know why a window opened where it did, or when you plan to change KDOS's window defaults as a
contributor.

It covers, in this order:

- which files hold the settings KDOS ships;
- how a new window gets the focus and its first position;
- how a program's window returns to the place it last closed;
- snapping a window to an edge or a corner, custom tiles and the automatic tiler;
- the virtual desktops, the window switcher and Overview;
- the keys that drive all of this;
- the rules KDOS writes for the windows of boxed applications;
- what happens with more than one screen, and with X11 programs.

Windows are managed by [KWin](../06-reference/glossary.md#kwin), which is Plasma's compositor and
window manager: the program that draws every window on the screen and decides where each one sits.
Every mechanism on this page is KWin's. KDOS does not patch where KWin puts windows. It ships
defaults, two KWin scripts, a KWin effect, a bundled tiling script, and the window rules for boxes.

Two other pages cover the same ground from other sides. The user's view of this behaviour (the
shortcut table, the panel, the desks) is in [The desktop](../02-user-guide/desktop.md). The reason
windows float rather than tile by default is in
[Decisions](../01-philosophy/decisions.md#floating-windows-with-smart-snap-tiling-on-request).

## What KDOS sets, and where

Use this table to find the file behind a behaviour. Each row names what KDOS sets, the file that
holds it and the program that reads that file.

| What | File | Read by |
|---|---|---|
| Four virtual desktops in one row, one window switcher entry per application, the zoom following the text cursor, the input method, the auto-tiler's switch | `/usr/share/kdos/xdg/kwinrc` | KWin |
| Centred placement, the thumbnail-grid window switcher, the Breeze decoration | Each global theme's `contents/defaults` | Plasma, which writes them into the account's defaults when the theme is applied |
| Square corners, the accent outline, the title alignment | `/usr/share/kdos/xdg/breezerc` | The Breeze decoration, through the two options the `breeze` port's patch adds |
| The shortcuts KDOS adds or moves | `/usr/share/kdos/xdg/kglobalshortcutsrc` | `plasma-workspace/env/kdos-shortcuts.sh`, which seeds them into the account's own file at login |
| The colour of each box's title bars | `~/.config/kwinrulesrc`, groups `kdos-box-<box>` | KWin's window rules |
| Window memory, run-or-raise, the key card | KWin scripts and a KWin effect under `/usr/share/kwin/` | KWin |
| Automatic tiling | The Krohnkite script, `/usr/share/kwin/scripts/krohnkite/`, off | KWin, while `kwinrc [Plugins] krohnkiteEnabled` is true |

Every value KDOS ships is a default, in the sense that
[the design language](design-language.md#where-the-defaults-live) gives the word. Your account's
own setting, written by any System Settings page, outranks it.

## Focus and stacking

The window with the focus is the one that receives what you type. Stacking is the order in which
windows lie on top of each other. KDOS ships no focus setting, so KWin's own behaviour applies:

- A click focuses a window and raises it.
- A newly opened window takes the focus. The exception is when KWin's focus-stealing prevention
  judges it an interruption of the window you are typing into.
- A dialog stays above the window it belongs to, and moves to another desktop with it.

Global shortcuts are KWin's too. KWin holds the keyboard before any application sees a key. A key
combination bound in System Settings therefore works whichever window has the focus. The input
method is the program that composes the characters a keyboard has no key for, and on KDOS it is
fcitx5. It receives keys only after KWin has passed on them.

## Placement

Placement is the choice of where a new window first appears. A new window with no remembered place
opens **centred** on the screen that has the focus. A
[global theme](../06-reference/glossary.md#global-theme) is a set of appearance choices that Plasma
applies together. Every global theme sets `kwinrc [Windows] Placement=Centered`, which is also
KWin's own default.

A Wayland client (any program that draws its windows through Wayland, the display protocol KDOS
uses) cannot choose its own position. On KDOS the place where a window first appears is therefore
always KWin's decision, or the decision of the window memory described below.

KWin places a window once, at its first size. When the program resizes the window later, the
top-left corner stays where it is. Three kinds of first window would come out wrong under that rule.
The [window memory](#window-memory) script corrects each of them in the first two seconds after the
window opens. The first two corrections apply to any window the script does not move to a recorded
place. The third applies only to a window the script has no record of. In all three, the usable
area is the part of the screen that the panels leave free.

- **A placeholder size.** Some windows open at a placeholder size: a 1x1 window of a program that
  uses X11, the older display protocol, or a Wayland surface whose first commit is tiny. A surface
  is the Wayland object that a window's picture is drawn on. A
  [commit](../06-reference/glossary.md#commit) is the Wayland request by which a program makes its
  changes to a window take effect. Such a window would keep its top-left corner at the centre of
  the screen and grow off the bottom right, under the panel. The script centres it again, inside
  the usable area, when it takes its real size, as long as nobody has moved it.
- **Too large for the screen.** A window its program sizes larger than the usable area is moved and
  shrunk into the area. Chromium's first window is one example: it is taller than the screen.
- **Too small to use.** This applies to a window with no record. KXmlGui is the KDE library that
  builds an application's main window, with its menus and toolbars. A KXmlGui program with no saved
  size opens its first window at its widgets' minimum: Kate at about 640x510, Dolphin at 760x580,
  with labels cut off. The script looks for a resizable top-level window whose first real size is
  under half the usable area in either direction. It grows that window to at least 60% of the
  area's width and 70% of its height, never past the area, and centres it on the screen it opened
  on.

Some windows keep their own size:

- dialogs;
- windows that cannot be resized;
- borderless windows (a splash, a frameless notice, a program drawing its own title bar);
- the programs whose small window is their design (KCalc, Kalk, Qalculate, KColorChooser,
  KCharSelect, KTeaTime, KTimer).

A splash that does carry a border is grown on any launch the script has no record for, which is
normally the first. This is the one case where nothing yet tells the splash apart from the window
that follows it.

The grown rectangle is recorded when the window closes, like any other. Once you resize the window
yourself, your size wins.

## Window memory

`kwin-script-kdos-window-memory` makes a program's window open where its last window closed, at the
same size, and maximised when it closed maximised. It is a KWin script, which is a small add-on
that KWin loads and runs. It is on by default, and you turn it off on System Settings' KWin Scripts
page.

The script records one place per program:

- The record is keyed by the window's desktop-file name, or by its class when it has none. A
  desktop file, also called a desktop entry, is the small file that describes a program to the
  desktop's menus. The class is a name the program gives its windows.
- The record includes the device pixel ratio of the screen the window was on. That ratio is the
  screen's scale factor.
- The records are kept in `$XDG_STATE_HOME/kdos/window-memory`, most recent first, and at most 200
  programs. `XDG_STATE_HOME` is `~/.local/state` unless your account sets it.
- The file is written through a temporary file and a rename, so a crash leaves the old record or
  the new one.

The rectangle the script records is the one a window has while it floats, which here means while
it is not maximised, full screen or in a tile. KWin reports a commit's new frame before its new
maximised or full-screen state. The script therefore reads a window's state once the commit is
done. As a result, a window maximised by a double-click on its title still has its own rectangle
remembered.

### What the script leaves alone

- **A window that opens maximised, full screen or tiled**, as its program or a rule asked. Its
  first restore goes to the remembered rectangle. KWin has no such rectangle of its own for a
  window that never floated.
- **A dialog, a panel, a window that cannot be resized, or any window that is not a program's
  ordinary top-level window.** The application id is the name by which a program identifies its
  windows to KWin. A dialog carries its parent's application id, so remembering one would put the
  next document window where the last dialog was. A Wayland client's window carries no type, so a
  parentless message box or notice is told apart only by its fixed size.
- **A prelude**, such as a splash screen or a first-run notice. The script counts a window as a
  prelude when its process closes it within three seconds before opening the next, or within three
  seconds after opening the next beside it. The details are under
  [Preludes](#preludes) below.
- **A window whose remembered top-left corner is within eight pixels of an open window of the same
  program's.** Restoring it would hide that window, so KWin's own placement handles it.
- **The programs on its exclusion list**, which place their own windows or are prompts: the panel,
  KRunner, Spectacle, Yakuake, the polkit and wallet prompts, the Welcome tour and the Xwayland
  video bridge.

### Preludes

A prelude's rectangle is not recorded. The program's record is marked instead, as one that opens
with a prelude. On that program's next launch:

- the first window is left where KWin places it, at its own size;
- the window that follows it within three seconds, or opens beside it, is restored.

A first window that stays open longer than that and has no successor was the program's own.
Closing it records its rectangle and clears the mark.

This handling has two costs. One update is missed when a program closes a window and opens another
within three seconds. One launch is left where KWin places it after a program stops showing its
splash or notice.

### Restoring onto a different screen

A remembered place is moved and shrunk into the usable area of the screen nearest to it. A window
remembered on a screen that is gone, or on a wider one, therefore opens whole on a screen that is
there.

The shrink is not remembered. While the window keeps the rectangle it was given, its record keeps
the remembered one. Only a size that you or the program then set replaces it.

A record made at another device pixel ratio gives the place only. The window keeps the size its
program picked for this ratio. There are two reasons: a logical size from another scale is too
large or too small there, and an X11 client handed one is cut off.

A window rule that forces a position wins over the window memory, because KWin refuses the move.

### Settings

Two settings in `kwinrc [Script-kdos_window_memory]` change the script's behaviour:

- `Exclude` is a comma-separated list of application ids. It replaces the built-in exclusion list.
- `RememberDesktop`, off by default, also moves a window back to the virtual desktop it closed on.

## Snapping and custom tiles

Windows float, and snap. A floating window stays wherever you put it, at whatever size you give
it. Snapping fits a window to a half, a quarter or the whole of the screen. These are KWin's
defaults and KDOS leaves them on:

| Gesture | Result |
|---|---|
| Drag a window to the top edge | Maximise |
| Drag to the left or right edge | The half of the screen on that side |
| Drag to a corner | That quarter |
| Meta+Left, Right, Up, Down | The same halves and quarters from the keyboard |
| Meta+PgUp, Meta+PgDown | Maximise, minimise |
| Meta+T | The tile editor: divide the screen into custom tiles |
| Drag a window with Shift held | Drop it into one of the custom tiles |

Custom tiles are kept per virtual desktop and per screen. A desktop used for writing can be split
in two, and another in three columns. A tiled window that is dragged away returns to the size it
had before it was tiled.

## Auto-tiling

An automatic tiler places and sizes windows for you, in a layout, so you do not arrange them by
hand. The one KDOS bundles is **Krohnkite**, a KWin script (the maintained fork on Codeberg). It
places every new window into a layout (tile, monocle, three columns, spiral and others) and moves,
resizes and swaps them from the keyboard.

Krohnkite is bundled and **off**. KWin loads it only while `kwinrc [Plugins] krohnkiteEnabled` is
true, and the shipped `kwinrc` says false.

### Turning it on and off

One switch turns it on and off: `kdos tiling on|off|toggle`. The command writes that key and asks
KWin to reconfigure, which loads or unloads the script at once. The same switch is reachable in
three other ways:

- Meta+Shift+T. This is the action "Toggle Auto-Tiling", a KDOS desktop entry under
  `/usr/share/kglobalaccel` that runs `kdos tiling toggle`.
- A checkbox on the Welcome tour's desk page.
- The desks. A [desk](../06-reference/glossary.md#desk) is one of the three panel layouts KDOS
  offers. The Tiling desk turns the tiler on, and the KDOS and Dock desks turn it off, so a desk is
  the whole arrangement and not half of one.

### Tiling only some desktops

`kdos tiling on --only <desktop>[,<desktop>…]` tiles only the named virtual desktops and leaves
windows floating on the rest.

Krohnkite itself names the desktops it ignores (`kwinrc [Script-krohnkite] ignoreVDesktop`). The
command therefore writes the list of every *other* desktop's name, which it reads from KWin. For
that reason it needs a running session. A plain `on` clears the list.

### Krohnkite's shortcuts

Krohnkite's own default shortcuts collide with keys KDE and KDOS already use. The shipped
`kglobalshortcutsrc` leaves eight of them unbound. Each is listed here with its key and the
existing owner of that key (Rotate and Rotate Part share a line):

- Focus Next (Meta+., the emoji picker)
- Focus Right (Meta+L, the lock)
- Decrease (Meta+D, Show Desktop)
- Increase (Meta+I, System Settings)
- Rotate and Rotate Part (Meta+R and Meta+Shift+R, Spectacle's recording)
- Set Master (Meta+Return, Konsole)
- Select Layout – Tile (Meta+T, the tile editor)

You can bind each of them on System Settings' Shortcuts page.

The [key card](#the-key-card), KDOS's on-screen list of shortcuts, leaves out Krohnkite's rows
while the script is off, because kglobalaccel, KDE's global-shortcut service, goes on listing a
script's keys after the script is unloaded.

## Virtual desktops

A virtual desktop is a separate workspace with its own set of windows. You see one at a time and
switch between them. KDOS has four virtual desktops in one row, named `main`, `www`, `hack` and
`misc`, and the KDOS desk's panel shows them in a pager, the small panel widget that pictures the
desktops and switches between them.

- Ctrl+F1 to Ctrl+F4 switch to each.
- Meta+Ctrl+Left and Right step between them.
- Overview's grid shows all four.

Each desktop has its own custom tiles, and Krohnkite can be confined to some of them, as
[Tiling only some desktops](#tiling-only-some-desktops) describes.

An activity is Plasma's way of keeping a separate set of windows and files for each task. Plasma's
activities service runs, because Dolphin, Gwenview and the recent-documents lists use it. No
activity switcher is offered, though: its key, Meta+Q, closes a window instead.

## Overview and switching windows

These keys and gestures show the open windows, or move between them.

| Key or gesture | Result |
|---|---|
| Meta+W, or the pointer pushed into the top-left corner | Overview: every window of this desktop, with a search field |
| Meta+G | The grid of every virtual desktop |
| Alt+Tab, Meta+Tab | Walk the applications, one entry each for its most recent window, shown as a grid of thumbnails |
| Alt+\`, Meta+\` | Walk the windows of the current application |
| Meta+1 to Meta+9 | The task manager's entry in that position |
| Meta+D | Show the desktop |
| Meta+F9, Meta+F10, Meta+F7 | Present Windows: the windows of this desktop, of every desktop, or of the current application (Ctrl+F9, Ctrl+F10 and Ctrl+F7 too) |

## Run or raise

`kwin-script-kdos-runraise` gives each of KDOS's terminal programs one key. What the key does
depends on what is open:

- When the program has a window open, the key raises it.
- When it has none, the key opens one in Konsole, the terminal application.
- Pressed again from one of the program's windows, the key moves to the next. Repeated presses walk
  all of them.

| Key | Program |
|---|---|
| Meta+Shift+M | `mc`, files |
| Meta+Shift+E | `aerc`, mail |
| Meta+Shift+B | `lynx`, the web |
| Meta+Shift+U | `rmpc`, music |
| Meta+Shift+C | `ikhal`, the calendar |
| Meta+Shift+G | `iamb`, chat |
| Meta+Shift+W | `micro`, the editor |

The keys are KWin actions, and you can change them on the Shortcuts page.

### How the script finds and opens a window

Konsole gives every window one application id, so the script finds a program's window by its
caption, the text in its title bar. It matches two forms:

- A window the key opened runs `konsole --hold -p tabtitle=<program> -e <program>`.
- A window opened any other way carries Konsole's own tab title `<directory> : <program>`.

`--hold` keeps the window, and whatever the program printed, after the program exits. A program
that cannot start therefore leaves its error readable. The held window keeps its caption, and the
key raises it until it is closed.

A KWin script cannot start a program. Each program therefore has a desktop entry under
`/usr/share/kglobalaccel`, and the script invokes that entry over D-Bus to open a window. D-Bus is
the message system that desktop programs use to call each other.

## The shortcuts KDOS changes

KDE's defaults own the window-management keys. KDOS adds keys only where KDE leaves the chord
free, and moves two of KDE's. A chord is a
[key combination pressed together](../06-reference/glossary.md#key-chord).

| Chord | Action | KDE's own use of it |
|---|---|---|
| Meta+Q | Close the window (beside Alt+F4) | The activity switcher, which KDOS does not offer |
| Meta+F1 | Open the key card | Switch to desktop 1, which keeps Ctrl+F1 |
| Meta+/ | Open the key card | None |
| Meta+Space | KRunner (beside Alt+Space, Alt+F2 and Search) | None |
| Meta+Return | Konsole (beside Ctrl+Alt+T) | None |
| Meta+Shift+T | Toggle auto-tiling | None |
| Shift+Print, Meta+Shift+S | Spectacle: a rectangular region (beside Meta+Shift+Print) | None |
| Alt+Print, Meta+R | Spectacle: record a region (beside Meta+Shift+R) | None |
| Meta+Ctrl+Shift+N | Turn Night Light on, warm all day, or off (`kdos toggle night-light`) | None; KWin's Suspend/Resume Night Light stays without a key |

Three more points about keys:

- Print opens Spectacle, KDE's screenshot and screen-recording tool.
- [Phosphor mode](../06-reference/glossary.md#phosphor-mode) has no key, so a stray chord cannot
  flash the whole screen.
- Meta+Space is also the default key in fcitx5, the input method, for switching input-method
  groups. KWin sees every key first, so the shipped `/etc/xdg/fcitx5/config` moves fcitx5's group
  switch to Meta+Alt+Space and Meta+Alt+Shift+Space.

### How the shipped shortcuts reach your account

kglobalaccel reads only the account's own `~/.config/kglobalshortcutsrc`, never one in a
configuration directory. So `plasma-workspace/env/kdos-shortcuts.sh` copies each shipped entry into
that file at login. It copies once per entry, and only where the account has no value of its own.
A key you change or reset stays as you set it.

`testing/chordcheck.py` is the check that guards against two actions claiming one chord. It fails
in two cases:

- a chord has two owners among everything KDOS ships, KDE's defaults and fcitx5's;
- a chord would gain a second owner once KDOS's own switch turns on a script that is off.

### The key card

The **key card** (`kwin-effect-kdos-keys`) is a full-screen, searchable card of every global
shortcut the session holds. It groups them into Windows, Desktops, Launch, KDOS, Accessibility and
System.

The card asks kglobalaccel each time it opens, so a chord changed on the Shortcuts page is on the
card the next time. It opens under software rendering too, where the processor draws the screen
with no help from a graphics card. Tab and the arrow keys walk its rows, and a screen reader speaks
each as its action and keys.

## Window rules KDOS writes

A [box](../06-reference/glossary.md#box) is a container that an application runs in. Everything
outside the boxes is the host. KDOS marks a boxed application's windows with the box's colour, so
that you can tell them apart from the host's.

A window rule is a KWin setting that applies to every window matching a pattern. `kdos-appbox`
writes one KWin window rule per box into `~/.config/kwinrulesrc`, in a group named
`kdos-box-<box>`. The rule forces the title bar's colour scheme to one of two values:

- `KDOS<Title>` of the [accent](../06-reference/glossary.md#accent) in the box's profile
  (`accent =` in `~/.config/kdos/boxes/<box>.conf`);
- `KDOSBox` for a box with none, whose grey title bar is lighter than any accent's.

### Why the rule is per box

The rule is per box and not per application because of how KWin names a sandboxed window. A
sandboxed window is one whose program carries a box's security context.

The security context is the tag that every program of a box carries when it connects to KWin. It
holds an engine name, an application id and an instance id, and the program can neither see nor
change it. The Wayland protocol behind it is
[security-context-v1](../06-reference/glossary.md#security-context-v1).

Unless the window's own application id already starts with the security context's app id, KWin
replaces it with that app id. `kdos-boxsock`, the KDOS program that creates the Wayland socket a
box's programs connect through, sets that app id to the box's launcher id. A launcher is the
desktop entry that `kdos-appbox` writes to start one application of a box. The id is `<box>` for a
box with one launcher, `<box>.<stem>` for each launcher of a box with several. KWin also takes the
window's class and desktop-file name from it.

A rule keyed on the application's upstream class would therefore match no boxed window. One keyed
on `^<box>(\.[^.]+)?$` matches every window of every launcher in the box and nothing else.

### What kdos-appbox leaves alone

Only the `kdos-box-*` groups are `kdos-appbox`'s. It drops and rewrites them whole. It keeps every
other group and key of the file exactly as it was, with your own rules first in the order lists.
Rules made on System Settings' Window Rules page are never touched.

### Windows that draw their own title bar

The decoration is the title bar and frame that KWin draws round a window. A window that draws its
own title bar takes no decoration colour, and KWin has no rule that would outline it instead. Such
a window is still marked by its entry in the task manager.

A window whose frame KWin draws also carries the box glyph that Breeze puts before a sandboxed
window's caption. What the tag and the glyph do and do not guarantee is in
[Sandboxed clients](security-model.md#sandboxed-clients).

## More than one screen

Screens are arranged by KScreen, Plasma's screen-configuration service, on System Settings' Display
Configuration page. KScreen writes the layout per set of connected screens and restores it when the
same set returns.

A new window opens on the screen that has the focus. The window memory moves a remembered window
onto the nearest screen that exists. It gives the window its remembered size only when that screen
has the pixel ratio the window was remembered at.

The `kdos-addons` package carries two more KWin scripts. Both are off until you enable them on
System Settings' KWin Scripts page:

- `org.kdos.activescreen` opens each new window on the screen under the pointer instead. A
  remembered window opens there too: the script moves it once the window memory has placed it,
  and the memory then records where the window closes, as for any move of yours.
- `org.kdos.pinpip` keeps a browser's picture-in-picture video above every window and on every
  desktop.

## X11 windows

X11 is the older display protocol that Wayland replaces. A program with no Wayland path runs
through [Xwayland](../06-reference/glossary.md#xwayland), an X server that runs as a Wayland
client. KWin starts it when the first X11 client connects.

KWin manages X11 windows like any other: they snap, tile, follow the rules and appear in Overview.

An X11 window carries no security-context tag, because its surface is Xwayland's, and Xwayland is
one client to KWin. A boxed X11 application is therefore not marked as sandboxed, and none of the
box's Wayland restrictions apply to it.

## See also

- [The desktop](../02-user-guide/desktop.md) — the desks, the panel and the full table of keys, as a user meets them
- [KWin](../04-programs/kwin.md) — the compositor itself, its settings, the KDOS scripts and effects, and how to debug them
- [The design language](design-language.md) — the decoration, the colours and the desks
- [Decisions](../01-philosophy/decisions.md#floating-windows-with-smart-snap-tiling-on-request) — why windows float and tiling is on request
- [The security model](security-model.md#sandboxed-clients) — what KWin refuses a boxed window
- [kdos-appbox](../04-programs/kdos-appbox.md) — box profiles and the launcher ids the rules are keyed on
- [The kdos command](../04-programs/kdos-command.md) — `kdos tiling` and `kdos desk`
- [Configuration](../06-reference/configuration.md) — `kwinrc`, `kglobalshortcutsrc` and the other files KDOS ships
- [Glossary](../06-reference/glossary.md) — KWin, box, desk, key chord and the other terms used here

<!-- book-nav -->
---

*Part III — Architecture, chapter 19.* Previous: [18. The design language](design-language.md) · [Contents](../README.md) · Next: [20. The programs](../04-programs/README.md)
