# KWin

KWin is the compositor and window manager of the KDOS desktop. It owns the display and the input
devices, places and decorates every window, and runs the effects, the window switcher, the global
shortcuts and the lock screen.

The `kwin` [port](../06-reference/glossary.md#port) builds Plasma's own release. KDOS adds shipped
defaults, a few patches, effects and scripts of its own, and a window rule for each
[box](../06-reference/glossary.md#box). This chapter is the reference for those. Using windows day
to day is in [The desktop](../02-user-guide/desktop.md), and everything not mentioned here is
upstream's.

## How KWin runs

KWin runs only as `kwin_wayland`. There is no X11 session. With somebody logged in, two copies run:

| Copy | Started by | Command |
|---|---|---|
| The login screen's | SDDM, from `CompositorCommand` in `/etc/sddm.conf.d/00-kdos.conf` | `kwin_wayland --no-global-shortcuts --no-lockscreen --inputmethod plasma-keyboard --locale1` |
| The session's | `startplasma-wayland`, through `kwin_wayland_wrapper` | `kwin_wayland --xwayland` with the session's options |

The login screen's copy has an on-screen keyboard, which appears when you touch the password field;
with a mouse, use the footer's Virtual Keyboard button. `--locale1` gives it the keyboard layouts the
machine was installed with.

If the session's KWin crashes, its wrapper starts it again and your programs reconnect to it.
plasmashell exits instead, and [is started again](plasma-shell.md#how-plasmashell-is-kept-running) a
few seconds later. At the eleventh crash of a session, however far apart the crashes are, the wrapper
gives up and the login screen comes back.

KWin asks for real-time priority for its input and display threads, so a busy machine does not stall
the pointer. The `rtprio 1` line in `/etc/security/limits.d/30-kdos.conf` allows it. Without that line
KWin logs `Failed to gain real time thread priority` and runs at normal priority.

## What the port builds

The port builds KWin 6.8.4 and requires the optional features KDOS relies on at configure time, so a
missing one stops the build. Its flags and patches are explained in its note,
[`ports/core/kde/kwin/kfs.md`](../../../ports/core/kde/kwin/kfs.md).

| Patch | What it does |
|---|---|
| `sandbox-policy.patch` | Refuses a box more interfaces than upstream does, and lets its profile [grant some back](#what-a-box-may-bind) |
| `sandbox-badge.patch` | Tells the decoration which box a window came from, for [the badge](#the-sandbox-badge) |
| `kdos-crt.patch` | Adds the CRT effect of [Phosphor mode](#phosphor-mode) |
| `sandbox-dmabuf.patch` | Offers a box version 5 of linux-dmabuf, which the GTK 4.18 of a Debian 13 box needs |
| `decoration-focus-colour.patch` | Gives the title bar's outline the accent itself |

KWin does not compile with `sandbox-badge.patch` unless `kdecoration` carries its patch of the same
name.

## Where its settings come from

KWin looks for each setting in these places, and the first one that has it wins:

1. `~/.config`, where System Settings writes your own choices
2. `~/.config/kdedefaults`, written by the global theme in force
3. `/usr/share/kdos/xdg-vm` in a virtual machine, and `/usr/share/kdos/xdg-live` on the live medium
4. `/etc/xdg`, for the machine's administrator
5. `/usr/share/kdos/xdg`, KDOS's defaults
6. KWin's compiled-in defaults

To change a default for every account, set the same key in `/etc/xdg`. Global shortcuts are the
exception: see
[How the KDOS chords reach a person](#how-the-kdos-chords-reach-a-person).

### `kwinrc`

`/usr/share/kdos/xdg/kwinrc` sets:

| Group | Keys | What they do |
|---|---|---|
| `[Desktops]` | `Number=4`, `Rows=1`, names `main`, `www`, `hack`, `misc`, fixed `Id_<n>` | Four virtual desktops in one row. KWin restores a window to its desktop by id, so the ids must not change |
| `[TabBox]` | `ApplicationsMode=1` | Alt+Tab lists one entry per application |
| `[Effect-zoom]` | `EnableTextCaretTracking=true` | The zoom follows the text cursor too |
| `[Plugins]` | `krohnkiteEnabled=false` | The auto-tiler is installed and off ([Tiling](#tiling)) |
| `[Wayland]` | `InputMethod=/usr/share/applications/org.fcitx.Fcitx5.desktop` | KWin starts fcitx5, and restarts it if it dies |

Each KDOS [global theme](../06-reference/glossary.md#global-theme) adds the rest when it is applied:
new windows open centred (`[Windows] Placement=Centered`), Alt+Tab shows a grid of thumbnails
(`[WindowSwitcher] LayoutName=thumbnail_grid`), and the decoration is Breeze, with no side or bottom
border. A borderless window still resizes from its edges.

### The title bar

The title bar is Breeze's, set by `/usr/share/kdos/xdg/breezerc`: square corners, a one-pixel outline
in the accent round the active window, no gradient, and the title on the left. The window menu is on
the left and minimise, maximise and close on the right. `SquareCorners` and `OutlineHighlight` are
keys that KDOS's Breeze patches add. `SquareCorners` squares buttons, fields, menus and tabs as well.

The colours come from the colour scheme in force, so they follow every accent, and
[a box's colour](#the-box-colour) too.

### Animation speed

`AnimationDurationFactor=0.5` in the shipped `kdeglobals` makes every animation half KDE's length.
The Animation speed slider in System Settings writes your own value to `~/.config/kdeglobals`. `0`
turns animation off.

## Shortcuts

KDOS keeps KDE's shortcuts and adds or changes these:

| Chord | Does | In KDE |
|---|---|---|
| Meta+Q | Closes the window, as Alt+F4 does | The activity switcher, which KDOS does not ship |
| Meta+F1, Meta+/ | [The key card](#the-key-card) | Meta+F1 goes to desktop 1; Ctrl+F1 still does |
| Meta+Space | KRunner, as Alt+Space does | — |
| Meta+Return | Konsole, as Ctrl+Alt+T does | — |
| Meta+Shift+T | Automatic tiling on or off | — |
| Meta+Ctrl+Shift+N | Night Light on, warm at once and all day, or off: `kdos toggle night-light` | — |
| Print | A screenshot of the whole screen | — |
| Shift+Print | A screenshot of a rectangle | The whole desktop |
| Alt+Print | Records a rectangle | — |
| Meta+Shift+M, E, B, U, C, G, W | [A terminal program](#run-or-raise) | — |

The auto-tiler's own eight chords, Meta+L and Meta+Return among them, are left unbound, so that
turning tiling on never takes the lock key or the terminal key. Bind them on the Shortcuts page if you
want them. Phosphor mode has no chord.

### How the KDOS chords reach a person

KDE reads global shortcuts only from `~/.config/kglobalshortcutsrc`. So at each login, before KWin
starts, a script copies KDOS's chords from `/usr/share/kdos/xdg/kglobalshortcutsrc` into that file.
It copies each chord once, and only where your file has no value of its own, so a chord you reset
stays reset. What it copied is recorded in `$XDG_STATE_HOME/kdos/kglobalshortcutsrc.seeded`.

To change a chord for every new account, put a `kglobalshortcutsrc` in `/etc/xdg`.

fcitx5 would take Meta+Space to switch input-method groups, so `/etc/xdg/fcitx5/config` moves that to
Meta+Alt+Space, and Meta+Alt+Shift+Space backwards. `testing/chordcheck.py` fails a shipped chord
that two owners want.

Two of KDE's configuration upgrade steps would undo what a new account's first login sets up.
`/usr/share/kdos/xdg/kconf_updaterc` records them as done, so no account runs them.

### The key card

Press Meta+F1 or Meta+/ for a searchable list of every global shortcut. The same keys close it, and
Esc clears the search first. A chord you change on the Shortcuts page is on the card the next time it
opens, and `kdos help --keys` prints the list in a terminal.

For a shortcut made of several keys in turn, the card shows only the first: Meta+K, Meta+L reads as
Meta+K.

### Run-or-raise

Seven terminal programs have a key each. The key raises the program's window, opens one in Konsole if
there is none, and moves to the next if you are already in one:

| Key | Program |
|---|---|
| Meta+Shift+M | `mc`, files |
| Meta+Shift+E | `aerc`, mail |
| Meta+Shift+B | `lynx`, the web |
| Meta+Shift+U | `rmpc`, music |
| Meta+Shift+C | `ikhal`, the calendar |
| Meta+Shift+G | `iamb`, chat |
| Meta+Shift+W | `micro`, the editor |

Only `lynx` is on the installation medium. Until a program is installed, its key opens a Konsole
window with a shell in it. This installs the other six:

```sh
for p in mc aerc rmpc khal iamb micro; do sudo kdos update install "$p"; done
```

A program that fails to start, such as `rmpc` with no music server running, leaves its error in the
window.

## Window memory

A program's window opens where its last one closed, at the same size, and maximised if it was. KDOS's
script `kwin-script-kdos-window-memory` does this, because on Wayland a program cannot place its own
window. It keeps one place per application, at most 200, in
`$XDG_STATE_HOME/kdos/window-memory`. Turn it off on System Settings' KWin Scripts page.

- It restores only a program's ordinary windows. Dialogs, panels, splash screens and windows that
  cannot be resized are left alone.
- A place on a screen that has gone is moved and shrunk into the nearest one.
- A window that would land exactly on another window of the same program is not moved there.
- A window rule that forces a position always wins.
- A resizable window it has no record of, opening at under half the usable area either way, is
  grown to at least 60% by 70% of it and centred. A few programs made to be small, such
  as KCalc, are not.

| `kwinrc [Script-kdos_window_memory]` | Default | Effect |
|---|---|---|
| `Exclude` | built in | A comma-separated list of application ids to leave alone. It replaces the built-in list, which names Plasma's own shell, Spectacle, Yakuake and the password prompts among others |
| `RememberDesktop` | `false` | Also move a window back to the virtual desktop it closed on |

## Tiling

Windows float, and you can tile them by hand: drag one to a screen edge for half the screen or to a
corner for a quarter, or press Meta+T for KWin's tile editor.

Automatic tiling is Krohnkite, from the `krohnkite` port, installed and off. Turn it on with:

```sh
kdos tiling on          # or off, or toggle
```

Meta+Shift+T toggles it. `kdos desk tiling` also turns it on, and
[the other two desks](plasma-shell.md#the-desks) turn it off. The KWin Scripts page has the same
switch.

## Boxes at the compositor

A boxed application reaches KWin through a socket of its own, made by
[`kdos-boxsock`](daemons.md#kdos-boxsock) for the launch. KWin tags every window that comes through it
with the box's name. The application never sees the tag, so it cannot drop or forge it. A launch that
cannot get a tagged socket is refused.

The tag also says how well the launch was confined:

- `io.kdos.appbox+private`: the tagged socket is the only Wayland socket in reach, the session bus is
  filtered, and there is no X11 display.
- `io.kdos.appbox+tagged`: the windows are tagged, but the box has some other way past.

A program in a distrobox you entered with `distrobox enter` has no tag, and neither has a host
program.

### What a box may bind

A Wayland client binds an interface to use one of the compositor's services. Some of those reach the
whole desktop, so KWin refuses them to a box unless its profile, `~/.config/kdos/boxes/<box>.conf`,
names them under `grant`:

| Grant | Opens |
|---|---|
| `window-list` | The list of every window and acting on them, activation feedback, and virtual desktops |
| `fake-input` | Emulated pointer and key events |
| `screencast` | Streaming outputs and windows |
| `data-control` | Every clipboard, as a clipboard manager sees it |
| `layer-shell` | Panels, docks and overlays |
| `output-management` | The displays' modes, layout and brightness, and DRM leases |
| `dpms` | Turning displays off and on |
| `plasma-shell` | Plasma's shell surface, which places a window anywhere; screen edges; the keyboard state |
| `input-method` | Nothing: those interfaces stay with the input method KWin starts |

A box with `fake-input` or `window-list` can act on your whole desktop. The lock-screen overlay and
the security-context manager, which makes the tags, are never granted. A Flatpak is tagged
`org.flatpak`; it is refused the same interfaces, and has no grants.

A GTK 4.18 program that reaches KWin with no tag, such as one in a distrobox you entered yourself,
crashes as it opens its display; see
[known gaps](../06-reference/known-gaps.md#a-gtk-418-program-outside-a-box-crashes-as-it-opens-its-display). Set grants on the
[Boxes](kdos-settings.md#boxes) page. What the tag does not protect is in
[The security model](../03-architecture/security-model.md#sandboxed-clients).

### The sandbox badge

Breeze draws a small mark before the title of a boxed window:

| Badge | Means |
|---|---|
| A solid box | Confined (`+private`) |
| A dashed box | Only the tag held (`+tagged`) |
| No badge | No tag. An X11 window never has one, because its surface belongs to Xwayland |

The Task Manager's tooltip names the box as well.

### The box colour

For each box, `kdos-appbox` writes a window rule into `~/.config/kwinrulesrc`, in a group named
`kdos-box-<box>`. The rule gives the box's title bars its colour: one of the accents, or grey for a
box with none. Your own rules in that file are kept, and come first.

A program that draws its own title bar takes no colour from this.

## Phosphor mode

Phosphor mode makes the screen look like a CRT in the current accent. It is off for a new account.

```sh
kdos phosphor on
kdos phosphor preset retro     # or subtle
kdos phosphor off
```

The [KDOS Look](kdos-settings.md#kdos-look) page and the welcome tour have the same switch. `off` puts
back every key `on` changed, except the effect's tuning, which it keeps for the next time. With the
Bone or Paper accent, the mode switches to the Phosphor accent while it is on.

It needs KWin to draw on a graphics card. Under a software renderer, as in a virtual machine with a
plain display, `kdos phosphor on` refuses and changes nothing. `make run-hw` gives a virtual machine
the host's graphics card. The command is in [The kdos command](kdos-command.md#kdos-phosphor).

### The CRT pass

`kdos_crt` is an effect built into KWin. It draws each screen through a shader that adds a soft bleed,
scanlines, a vignette, curvature and a faint glow in the accent. No amount of curvature crops the
desktop.

| `kwinrc [Effect-kdos_crt]` | Range | Default | `subtle` | `retro` |
|---|---|---|---|---|
| `Strength` | 0–100 | 55 | 55 | 55 |
| `Scanlines` | 0–100 | 0 | 0 | 60 |
| `Curve` | 0–100 | 0 | 0 | 30 |
| `Fullscreen` | `true`, `false` | `false` | | |

While it runs, every frame is composited whole and the pointer is drawn into the picture. That costs
power and a little latency.

### When a frame goes through the pass

To see why a screen does or does not show the effect:

```sh
qdbus6 org.kde.KWin /Effects debug kdos_crt
```

| Verdict | Meaning |
|---|---|
| `pass` | The effect is drawn |
| `off` | It is not running on this screen |
| `refused (hdr)` | The screen is in HDR, which the shader does not handle |
| `exempt (fullscreen)` | The active window is full screen here and `Fullscreen` is `false`, so a game or a video keeps the plain picture |
| `aside (zoom)` | The zoom or the magnifier is on |
| `cooldown` | It failed on this screen and will try again, after 5 seconds at first and at most 60 |

Screenshots, screencasts and the colour picker always get the plain picture.

### Degauss and power-down

| Motion | When |
|---|---|
| Degauss, one pulse of at most 400 ms | The accent changes; never more than three a second |
| Collapse to a line, then a dot | The session locks or quits |
| Unfold | The lock screen comes up, or a collapse is undone |

The picture always comes back: after at most 2 seconds for a lock, 30 for a logout and 10 for
`kdos phosphor collapse`. `AnimationDurationFactor=0` turns these motions off and leaves the still
effect. Programs can call them as `Collapse`, `Unfold` and `Degauss` on `io.kdos.Crt1` at
`/io/kdos/Crt1`, on the session bus name `org.kde.KWin`.

### Window motion

Three effects of `kdos-kwin-motion` are switched on and off with the mode:

| Effect | Does |
|---|---|
| `kdos_unfold` | A window opens out of a line, and closes by folding back into one |
| `kdos_login` | The desktop opens out of a line across the splash |
| `kdos_quit` | At logout each window folds away |

### Inspecting it without looking

For a test, set these in KWin's own environment:

- `KWIN_KDOS_CRT_DUMP=<prefix>` writes the pass's input and output once, as `<prefix>-in.png` and
  `<prefix>-out.png`. `KWIN_KDOS_CRT_DUMP_FRAME=<n>` waits for the n-th frame.
- `KWIN_EFFECTS_FORCE_ANIMATIONS=1` lets the effect load on a software renderer.

## Idle, lock and lid

| Event | Default | Set in |
|---|---|---|
| The screen dims | 5 minutes idle, on mains power | `/usr/share/kdos/xdg/powerdevilrc`, `[AC][Display]` |
| The screen locks | 10 minutes idle; for the first 5 seconds a key or a move unlocks it with no password | `/usr/share/kdos/xdg/kscreenlockerrc`, `[Daemon]` |
| The screen turns off | 15 minutes idle, on mains power | `powerdevilrc` |
| On battery | PowerDevil's own shorter timers | — |
| After a resume | The screen is locked | `kscreenlockerrc`, `LockOnResume=true` |
| Meta+L | Locks now | KDE's default |

Change them in System Settings. In a virtual machine `/usr/share/kdos/xdg-vm` turns off the timed
lock, the screen timers, idle suspend and the lid's suspend, because a guest that sleeps looks like
one that has stopped. On the live medium `/usr/share/kdos/xdg-live` turns off the timed lock. Meta+L
still locks.

The lock screen checks a password through the PAM service `kde` and a fingerprint through
`kde-fingerprint`. Suspend and the lid are in
[Administration](../02-user-guide/administration.md).

## Accessibility

Zoom, the magnifier, sticky, slow and bounce keys, mouse keys, dwell click and colour correction are
on System Settings' Accessibility page. Three things to know:

- The zoom follows the pointer and the text cursor, but not the keyboard focus. KWin leaves that off
  on Wayland because it can stall the desktop. To force it, set
  `KWIN_WAYLAND_ZOOM_FORCE_LEGACY_FOCUS_TRACKING` in KWin's environment.
- Colour inversion, Meta+Ctrl+I for the screen and Meta+Ctrl+U for a window, works once you turn on
  the Invert effect under Desktop Effects.
- Phosphor mode stands aside while the zoom or the magnifier runs.

Screen reading, and accessibility inside a box, are in
[Accessibility](../02-user-guide/accessibility.md).

## Xwayland

KWin starts Xwayland the first time an X11 program connects, and gives the session its `DISPLAY`. The
login screen has none. First KWin runs each file in `/etc/xdg/Xwayland-session.d`, in name order.

If an X11 program finds no display, look at `/tmp/.X11-unix`. It must be owned by root with mode
`1777`, and [`rcS`](../03-architecture/boot-and-init.md#mount-points-that-must-be-right) makes it at
boot. Without it KWin starts no Xwayland.

An X11 window is managed like any other, but carries no box tag and no badge. How a box gets a display
is in [kdos-appbox](kdos-appbox.md). Why there is no other X server is in
[Principles](../01-philosophy/principles.md#no-xorg-server-and-one-carve-out).

## Debugging

Run these from a terminal in the session:

| What | How |
|---|---|
| The log | `~/.local/share/sddm/wayland-session.log` |
| Version, renderer, options, effects and scripts | `qdbus6 org.kde.KWin /KWin supportInformation` |
| Windows, surfaces and input as KWin sees them | `qdbus6 org.kde.KWin /KWin showDebugConsole` |
| One effect's state | `qdbus6 org.kde.KWin /Effects debug <effect>` |
| Frame rate | `qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect showfps`, and `unloadEffect showfps` to take it away |
| Whether a script is loaded | `qdbus6 org.kde.KWin /Scripting isScriptLoaded <id>` |
| Restart KWin without logging out | `kwin_wayland --replace`, or `qdbus6 org.kde.KWin /KWin replace` |

There is no crash dialog and no core file. A crash leaves a line in the session log and
`potentially unexpected fatal signal` in `/var/log/messages`. To get a core file, run
`ulimit -c unlimited` in a shell and start the program from it.

## Working on KWin and its plugins

The patches are beside the recipe in `ports/core/kde/kwin/`. At every Plasma minor release, apply each
one to the new source with `patch -p1`, fix what does not apply, and write it again with its
`Subject:` header. The `sandbox-badge.patch` of `kdecoration`, `breeze`, `plasma-workspace` and
`plasma-desktop` move with KWin's. Then rebuild:

```sh
make build BUILD_ARGS="--phases 50_desktop --rebuild kwin"
```

KDOS's own plugins are in `src/desktop/`: `kdos-kwin-motion`, `kwin-effect-kdos-keys`,
`kwin-script-kdos-runraise` and `kwin-script-kdos-window-memory`. They are JavaScript and QML, so a
KWin release does not rebuild them. How to write and test one is in
[Writing desktop software](../05-developer/writing-desktop-software.md).

## See also

- [The desktop](../02-user-guide/desktop.md): windows, desktops and shortcuts from the user's side
- [The window model](../03-architecture/window-model.md): placement, focus and tiling rules
- [The Plasma shell](plasma-shell.md): the panels, KRunner and the rest of the session
- [KDOS settings pages](kdos-settings.md): the Boxes and KDOS Look pages
- [kdos-appbox](kdos-appbox.md): box profiles and launchers
- [Theming](../02-user-guide/theming.md): the accents and the title bar's colours
- [Decisions](../01-philosophy/decisions.md#kwin-is-the-compositor): why KWin is patched and not
  forked

<!-- book-nav -->
---

*Part IV — Programs, chapter 21.* Previous: [20. The programs](README.md) · [Contents](../README.md) · Next: [22. The Plasma shell](plasma-shell.md)
