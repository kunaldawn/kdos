## About

`kwin-script-kdos-window-memory` remembers where your windows were. It does three things:

- a program's window opens where its last window closed, at the same size, and maximised when it
  closed maximised;
- a new window that KWin placed while its size was still a placeholder is centred again;
- a program's first window that opens at its widgets' minimum size is grown to a usable size.

KWin is Plasma's window manager, and Wayland is the display system the desktop runs on. On
Wayland a program cannot place its own window, so without this script every window opens wherever
KWin's placement puts it, at the size its program picked.

The port is a KWin script, a small plugin KWin loads, written in QML, Qt's language for
describing interfaces. It is a KWin/Script package installed to
`/usr/share/kwin/scripts/kdos_window_memory/`. It is on by default, and you turn it off on System
Settings' KWin Scripts page.

It records one place per program, by application id, in `$XDG_STATE_HOME/kdos/window-memory`. The
file lists the most recent first and holds at most 200 programs.

## Flags

- `-D BUILD_TESTING=OFF` — Builds no tests. The test is QML (`tests/tst_memory.qml.in`), run by
  `qmltestrunner`; `testing/plasmatest.sh` builds it in the development container, where Qt's test
  runner is.

## Notes

**When the state is read.** The record is the rectangle the window floats at, which means its
place and size while it is not maximised, full screen or tiled. To record that, the script has to
know whether the window is maximised or full screen at each change. It reads that state after the
commit that carries it, through `Qt.callLater` from `frameGeometryChanged`, `maximizedChanged` and
`fullScreenChanged`. The delay matters because KWin emits the new frame before it updates
`maximizeMode` and `fullScreen`. A sample taken in the signal would record the maximised frame as
the floating one and miss the rectangle an un-maximise returns to.

**What it leaves alone.** This matters as much as what it moves. The script does not place:

- a window that opens maximised, full screen or tiled; its first restore is sent to the remembered
  rectangle, because KWin has no floating geometry of its own for it (a KXmlGui program reopens
  maximised from its own state file);
- a dialog, a panel, a window that cannot be resized, or any window that is not a program's
  ordinary top-level window;
- a prelude (a splash or notice, below);
- a window that would land exactly on an open window of the same program;
- the programs in its exclusion list, which place their own windows or are prompts.

A window rule that forces a position wins, because KWin refuses the move; a rule that only sets the
first position is overridden.

**Splashes and notices.** A Wayland client's window carries no type, so `splash` and `dialog` are
false for a `QSplashScreen` or a parentless message box. The script has to recognise these windows
another way:

- The fixed size drops the notices of qBittorrent and KGet and Hydrogen's splash, none of which
  can be resized.
- A resizable splash or notice (FreeCAD's splash, Chromium's terms window) is a prelude. A prelude
  is a window its process closes within three seconds before opening the next, or within three
  seconds after opening the next beside it, as a `QSplashScreen` does on `finish()`. Its rectangle
  is not recorded, and the record is marked `lead`.

Nothing about a splash is known until it closes, so the mark is what spares the next one. The
first window of a launch whose record carries the mark is left at KWin's placement and its own
size. The window that follows it within three seconds, or opens beside it, is restored.

A first window that outlives that interval and has no successor within it was the program's own,
so its close records its rectangle without the mark. A program that stops showing its notice
(Chromium's appears once) is left at KWin's placement for one launch.

**Screens that changed.** A remembered place is moved and shrunk into the usable area of the
screen nearest to it. A window remembered on a screen that is gone, or on a wider one, therefore
opens whole on one that is there. The record keeps the remembered rectangle while the window holds
the shrunk one. It takes a new one only after the window has reached it and then changed, or is
moved or resized by hand.

Each record carries the screen's device pixel ratio, which is its scale factor. A record made at
another ratio restores the place and leaves the size to the program. A record without a ratio
matches any.

**Centring again.** KWin places a window once, at its first size, and a later resize keeps the
top-left. Some programs open at a placeholder size and grow afterwards: VICE maps 1x1 and grows to
789x604, and the Help Center's first commit is tiny. The script takes a window for one of these
when it has no record, its top-left lies within 64 pixels of the centre of the usable area, and it
is larger than 128 pixels in either direction. Such a window is centred again and fitted into the
area.

KWin does not shrink a window a program sizes larger than the usable area either (Chromium's first
window, with no record, maps taller than the screen). Any other new window with no record that
runs past the area is therefore moved and shrunk into it. Both are tried when the window opens and
on each frame change for two seconds, until one fires once or the window is moved by hand.

**Growing a first window.** A KXmlGui program with no saved size opens its first window at its
widgets' minimum, and on Wayland nothing makes it larger. Kate maps at about 640x510 with its
status bar cut, Dolphin at 760x580 with its Places labels cut.

The script grows a window with no record whose first real size (not a placeholder) is under half
the usable area in either direction. The window is grown to at least 60% of the area's width and
70% of its height, never smaller than it opened and never past the area. It is centred in the
usable area of the screen it opened on (`firstSize()` in `memory.js`). On a 1920x1080 screen with
no panel that is 1152x756.

The grow is tried in the same two seconds as the recentre, only for a window `eligible()` passes,
floating and with no record. A dialog, a transient, a window that cannot be resized and a
maximised window therefore keep their size.

`growable()` skips a window with no server-side border, read when its size is. A server-side
border is the frame and title bar KWin draws around a window. A window without one is a splash, a
frameless first-run notice or a program drawing its own title bar, which picks its own first size.
On a first launch nothing else tells a splash from the window after it, so a splash that does
carry a border is grown; its record is dropped as a prelude's when it closes.

The programs whose small window is their design are in `keepOwnSize`: KCalc, Kalk, Qalculate,
KColorChooser, KCharSelect, KTeaTime and KTimer, each by the application id its desktop file names.
The grown rectangle is recorded when the window closes, like any other, so a size the person gives
it wins from the next launch. The window size does not reach Dolphin's Places panel, which opens at
the width its own size hint asks for (see [kio](#port-kio)).

**Settings.** There are two, in `kwinrc` under `[Script-kdos_window_memory]`:

| Key | Default | Effect |
|---|---|---|
| `Exclude` | the built-in list | A comma-separated list of application ids, which replaces the built-in one |
| `RememberDesktop` | off | Also moves a window back to the virtual desktop it closed on, and the view with it |

**Writing the file.** The file is written by QSettings through a temporary file and a rename, so a
crash leaves the old record or the new one, never half of one. A program opened and closed in the
same place costs no write.
