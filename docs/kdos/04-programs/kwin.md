# KWin

KWin is the program that puts windows on the screen of the KDOS desktop. It does two jobs. As the
*compositor* it combines the picture of every window into the one image the display shows. As the
*window manager* it decides where each window goes and draws its title bar.

In practice that means KWin:

- owns the display and the input devices;
- places, decorates and draws every window;
- runs the effects, the window switcher, the global shortcuts and the lock screen.

KDOS does not fork KWin, which would mean keeping a separate copy of its source. The `kwin`
[port](../06-reference/glossary.md#port) builds Plasma's own release. Four things make it KDOS's:

- a set of shipped defaults;
- four patches carried against the release (a *patch* is a file of changes applied to the source
  before it is built);
- four KWin effects and two KWin scripts of KDOS's own;
- the window rules `kdos-appbox` writes for boxes (a *box* is the container a sandboxed application
  runs in; see the [glossary](../06-reference/glossary.md)).

This chapter is the reference for all of that. Read it when you want to know why a window behaves
as it does on KDOS, before you change a KDOS default or one of the patches, or when you are
debugging the compositor.

Three other places cover what this chapter leaves out:

- Using windows day to day is in [The desktop](../02-user-guide/desktop.md).
- The rules KWin is configured to follow are in
  [The window model](../03-architecture/window-model.md).
- Everything KWin does that is not mentioned here is upstream's and is documented by KDE.

Why KDOS patches KWin rather than forking it, and where the line between the two falls, is
argued in [Decisions](../01-philosophy/decisions.md#kwin-is-the-compositor).

## How KWin runs

This section says which KWin processes run on a machine, who starts them, and what happens when
one crashes.

On KDOS KWin runs only as `kwin_wayland`, a Wayland compositor. Wayland is the protocol a program
uses to hand its windows to the compositor; X11 is the older protocol that some programs still
speak. There is no X11 session and no `kwin_x11`. X11 programs are served by Xwayland, which KWin
starts itself (see [Xwayland](#xwayland)).

Two copies run on a machine with somebody logged in:

| Copy | Started by | Command |
|---|---|---|
| The login screen's | SDDM, from `CompositorCommand` in `/etc/sddm.conf.d/00-kdos.conf` | `kwin_wayland --no-global-shortcuts --no-lockscreen --inputmethod plasma-keyboard --locale1` |
| The session's | `startplasma-wayland`, through `kwin_wayland_wrapper` | `kwin_wayland --xwayland` with the session's options |

### The login screen's copy

[SDDM](../06-reference/glossary.md#sddm) is the program that shows the login screen, which is
called the [greeter](../06-reference/glossary.md#greeter). The copy of KWin it starts has no
global shortcuts, no lock screen and no Xwayland.

It starts plasma-keyboard as its input method, so the greeter has an on-screen keyboard. KWin
shows the keyboard when the password field is touched. For a mouse, the footer's Virtual Keyboard
button shows and hides it.

`--locale1` takes the keyboard layouts from `org.freedesktop.locale1`, which
[kdos-settingsd](daemons.md#kdos-settingsd) serves. The greeter therefore types in the layout the
machine was installed with. With more than one layout, the footer's layout button switches between
them.

Both buttons work through D-Bus, the message system that desktop programs use to call each other.
Each is a D-Bus call to this KWin (`org.kde.KWin` `/VirtualKeyboard`, `org.kde.keyboard`) on the
greeter's session bus, the bus that belongs to one login session. That bus is the one user
service the `sddm` account gets (see [Session](../03-architecture/session.md#the-users-services)).

### The session's copy

The session's copy runs under `kwin_wayland_wrapper`, which holds the Wayland socket. The socket is
the file through which programs connect to the compositor.

- When KWin exits with anything but a clean shutdown, the wrapper starts it again. The session's
  clients reconnect to the new compositor instead of dying with it.
- After its eleventh crash in a session the wrapper gives up. The session ends and SDDM's login
  screen comes back.
- The count does not reset with time, however far apart the crashes come. Only a restart KWin asks
  for itself resets it.

plasmashell, the program that draws the panels and the desktop, is the exception to reconnecting.
It exits when its compositor goes away, and the KDOS
[kded](../06-reference/glossary.md#kded) module starts it again a few seconds later (see
[How plasmashell is kept running](plasma-shell.md#how-plasmashell-is-kept-running)).

### What a crash leaves behind

There is no crash dialog. KDOS builds no crash handler. The core-file limit is the kernel's default
of zero, so the kernel writes no *core file*, the copy of a crashed program's memory that a
debugger reads. A KWin crash leaves two things:

- a line in the session log;
- the kernel's `potentially unexpected fatal signal` line in `/var/log/messages`.

To collect a core, start the program from a shell that has run `ulimit -c unlimited`. That command
lifts the core-file limit for the shell and for the programs started from it.

### Real-time priority

KWin asks for real-time scheduling (`SCHED_RR`, at the lowest real-time priority) for the threads
that read input and commit frames. The kernel runs a real-time thread ahead of ordinary ones, so a
busy machine does not stall the pointer.

KWin is allowed to ask by the `rtprio 1` limit in `/etc/security/limits.d/30-kdos.conf`, which
`pam_limits` applies at every login. Upstream's install grants the same right through a file
capability on the binary, a privilege stored on the program file. A file capability does not
survive KDOS's package archive, so the limit is the only route. Without it KWin logs
`Failed to gain real time thread priority` and composites at normal priority.

## What the port builds

This section says which KWin features KDOS turns on and which changes it carries against
upstream's source.

The `kwin` port builds KWin 6.8.4 with its X11 window management on, for Xwayland. KWin is built
with CMake, which drops an optional feature in silence when what it needs is missing. The port
makes each optional feature KDOS relies on a requirement of the configure instead:

- activities;
- emulated input through libei (the RemoteDesktop and InputCapture portals, KDE Connect's remote
  input);
- the zoom's AT-SPI focus and caret trackers (AT-SPI is the interface assistive programs such as
  screen readers use);
- the handbooks of the settings pages;
- screencasting through PipeWire;
- game controllers through libevdev.

Every flag, and the reason for it, is in the port's own note,
[`ports/core/kde/kwin/kfs.md`](../../../ports/core/kde/kwin/kfs.md), which *KDOS from Scratch*
renders as the port's page. The note is the authority, and this chapter does not repeat it.

KWin's systemd user unit is removed from the package, since KDOS runs no systemd. KWin is not
linked to a session library either. Its build looks for `libsystemd.pc`, which
[elogind](../06-reference/glossary.md#elogind) does not install, so the systemd watchdog and the
systemd sandbox check are compiled out. The only thing that marks a client as sandboxed is the
security-context tag described under [Boxes at the compositor](#boxes-at-the-compositor).

The port carries four patches, applied in this order. Each opens with a `Subject:` line, and the
port's note describes each in full.

| Patch | Subject | What it does |
|---|---|---|
| `sandbox-policy.patch` | wayland: deny desktop-shell globals to sandboxed clients unless granted | Widens the set of interfaces a box may not bind, and lets a box's profile grant named sets back ([below](#what-a-box-may-bind)) |
| `sandbox-badge.patch` | Expose a window's sandbox engine, app id and instance id | Hands the box a window came from to the decoration, so the title bar can mark it ([below](#the-sandbox-badge)) |
| `kdos-crt.patch` | Add the kdos_crt full-screen CRT effect | Builds the CRT pass of Phosphor mode into KWin ([below](#phosphor-mode)) |
| `sandbox-dmabuf.patch` | wayland: offer sandboxed clients linux-dmabuf at version 5 | Gives a box the linux-dmabuf version its toolkit implements ([below](#what-a-box-may-bind)) |

`sandbox-badge.patch` needs the patches of the same name in the `kdecoration` and `breeze` ports.
Against an unpatched kdecoration KWin does not compile. The three sandbox patches are to be
offered upstream. `kdos-crt.patch` is KDOS's own and is rebased at every Plasma minor release.

## Where its settings come from

This section tells you which file holds a KWin setting, and which file wins when two of them set
the same thing. You need it before you change a default, for yourself or for every account on a
machine.

KWin reads its configuration through [KConfig](../06-reference/glossary.md#kconfig), KDE's
configuration library. KConfig looks for each file in a list of directories, called its cascade.
For each file the first directory that sets a key wins:

1. `~/.config`, where System Settings writes a person's own choices.
2. `~/.config/kdedefaults`, where the global theme in force writes its defaults.
3. `/usr/share/kdos/xdg-vm`, put at the front of `XDG_CONFIG_DIRS` only in a session that runs in
   a virtual machine, and `/usr/share/kdos/xdg-live`, only on the live medium.
4. `/etc/xdg`, which belongs to the machine's administrator.
5. `/usr/share/kdos/xdg`, KDOS's defaults.
6. KWin's compiled-in defaults.

`XDG_CONFIG_DIRS` is the environment variable that lists the system-wide configuration
directories.

KDOS's KWin defaults are all in `/usr/share/kdos/xdg`, the bottom of the cascade. Two things follow
from that:

- A setting changed in System Settings always outranks them.
- An administrator overrides one for every account by setting the same key in `/etc/xdg`.

There are two exceptions, both described below. The global shortcuts are one: KWin reads them only
from the person's own file. The box colour rules are the other: `kdos-appbox` writes them into the
person's `kwinrulesrc`.

### `kwinrc`

`kwinrc` is KWin's main configuration file. `/usr/share/kdos/xdg/kwinrc` sets five things:

| Group | Keys | What they do |
|---|---|---|
| `[Desktops]` | `Number=4`, `Rows=1`, `Name_1`…`Name_4` = `main`, `www`, `hack`, `misc`, and a fixed `Id_<n>` for each | Four virtual desktops in one row. The ids are fixed because KWin restores a window to its desktop by id, and an id generated at each login would scatter a restored session onto desktop 1 |
| `[TabBox]` | `ApplicationsMode=1` | Alt+Tab lists applications, not windows: one entry per application, its most recent window (KWin's `OneWindowPerApplication`) |
| `[Effect-zoom]` | `EnableTextCaretTracking=true` | The zoom follows the text cursor as well as the pointer ([Accessibility](#accessibility)) |
| `[Plugins]` | `krohnkiteEnabled=false` | The bundled auto-tiler is installed and off ([Tiling](#tiling)) |
| `[Wayland]` | `InputMethod=/usr/share/applications/org.fcitx.Fcitx5.desktop` | KWin starts fcitx5 as the session's input method and restarts it if it dies; nothing else starts it |

A [global theme](../06-reference/glossary.md#global-theme) sets the rest of KWin's look. KDOS ships
one global theme per [accent](../06-reference/glossary.md#accent). When one is applied, it adds
these keys through `~/.config/kdedefaults`:

| Group | Keys |
|---|---|
| `[org.kde.kdecoration2]` | `library=org.kde.breeze`, `theme=Breeze`, and no border size, so KWin takes the size Breeze recommends: none. A window has no side or bottom border, and its edges resize through the margins Breeze keeps for the pointer outside the frame |
| `[WindowSwitcher]` | `LayoutName=thumbnail_grid` |
| `[Windows]` | `Placement=Centered` |

So a window opens centred on the screen and Alt+Tab shows a grid of thumbnails.

The title-bar buttons are KWin's own arrangement: the window menu on the left, and minimise,
maximise and close on the right. Each global theme's layout defaults (`contents/layouts/defaults`
in the theme package) name that arrangement as `ButtonsOnLeft=M` and `ButtonsOnRight=IAX`. Applying
a global theme therefore writes them into `~/.config/kdedefaults/kwinrc` beside the keys above, and
a person's own button layout in `~/.config/kwinrc` still wins. The global themes are described in
[Theming](../02-user-guide/theming.md).

### The title bar

The *decoration* is the frame and title bar KWin draws round a window. On KDOS the decoration is
Breeze's, configured by `/usr/share/kdos/xdg/breezerc`:

- every corner square;
- a one-pixel outline round the active window, in the accent;
- no gradient on the title bar;
- the title on the left.

Square corners and the accent outline are `SquareCorners` and `OutlineHighlight`, two keys the
`breeze` port's `square-corners.patch` adds. An inactive window's outline is Breeze's usual mix of
the frame and text colours.

The colours come from the colour scheme in force:

- The title bar takes its colours from the scheme's `[Colors:Header]` set, which KWin uses in place
  of `[WM]` whenever a scheme has one.
- The outline takes the window palette's link colour, which every KDOS scheme holds at the accent
  itself. The selection colour is darker on a dark accent, so it cannot serve.

Both therefore follow all eight accents with nothing regenerated. A window rule that forces a
colour scheme on one window (a box's colour, [below](#the-box-colour)) tints that window's title
bar the same way. When Breeze cannot be loaded KWin falls back to Aurorae, so a window keeps a
frame.

### Animation speed

`AnimationDurationFactor=0.5` in the distribution's `kdeglobals` makes every KWin animation half
KDE's length. `0` turns animation off, which every KDOS effect honours as reduced motion. The
Animation speed slider in System Settings writes the same key to `~/.config/kdeglobals`.

## Shortcuts

This section lists the keyboard shortcuts KDOS adds or changes, and explains how they reach your
account. A *chord* is a set of keys pressed together, such as Meta+Q (see
[key chord](../06-reference/glossary.md#key-chord)). Meta is the key with the Windows or Command
logo.

KDOS keeps KDE's default chords, gives three of them a different job, and adds chords KDE leaves
free:

| Chord | Does | KDE's default |
|---|---|---|
| Meta+Q | Close the window, beside Alt+F4 | The activity switcher, which KDOS ships no interface for |
| Meta+F1, Meta+/ | The key card ([below](#the-key-card)) | Meta+F1 switches to desktop 1, which keeps Ctrl+F1 |
| Meta+Space | KRunner, beside Alt+Space, Alt+F2 and the Search key | — |
| Meta+Return | Konsole, beside Ctrl+Alt+T | — |
| Meta+Shift+T | Turn auto-tiling on or off | — |
| Meta+Ctrl+Shift+N | Night Light on, warm at once and all day, or off: `kdos toggle night-light` | — |
| Print | Spectacle on the whole screen | — |
| Shift+Print | Spectacle on a rectangle, beside Meta+Shift+Print and Meta+Shift+S | Spectacle's whole desktop |
| Alt+Print | Record a rectangle, beside Meta+Shift+R and Meta+R | — |
| Meta+Shift+M, E, B, U, C, G, W | Run or raise a terminal program ([below](#run-or-raise)) | — |

Meta+Shift+T and Meta+Ctrl+Shift+N are desktop entries (`.desktop` files, each describing one
launchable command) in `/usr/share/kglobalaccel/`, installed by `kdos-tools`, so each is a `kdos`
verb with a key. KWin's own *Suspend/Resume Night Light* action
stays without one. Phosphor mode has no chord.

The bundled auto-tiler would claim eight chords: Meta+L, Meta+D, Meta+T, Meta+., Meta+I, Meta+R,
Meta+Shift+R and Meta+Return. KDOS binds them to nothing for it. Turning tiling on can therefore
never take the lock key, the terminal key or System Settings' key from the session. You can bind
any of them on the Shortcuts page.

### How the KDOS chords reach a person

KGlobalAccel, which lives inside KWin, reads only `~/.config/kglobalshortcutsrc` and never a copy
in an XDG directory. A default placed in the cascade above would therefore not be read.

KDOS's chords are kept in `/usr/share/kdos/xdg/kglobalshortcutsrc`. The script
`/usr/share/kdos/xdg/plasma-workspace/env/kdos-shortcuts.sh`, which `startplasma` sources before
KWin starts, copies each entry into the person's file once:

- An entry is copied only when the person's file holds no value of its own for it.
- An entry is copied only if it has never been copied before. What was copied is recorded in
  `$XDG_STATE_HOME/kdos/kglobalshortcutsrc.seeded`, so a chord a person resets to KDE's default
  stays reset at the next login.
- A `kglobalshortcutsrc` in `/etc/xdg` is read as a layer above KDOS's, so an administrator can
  change a chord for every new account.
- The file is rewritten whole through a temporary file and a rename, so KWin never reads half of
  it. A failure costs the KDOS chords for one login and nothing else.

Every chord KDOS ships passes `testing/chordcheck.py`. The check holds each chord against KDE's
compiled-in defaults, every installed desktop entry's `X-KDE-Shortcuts` and fcitx5's hotkeys. A
script that is off but named under `[Plugins]` in a KDOS `kwinrc`, as the auto-tiler is, counts as
KDOS's. A chord it would take from a binding already in force fails the check until the shipped
`kglobalshortcutsrc` unbinds it.

A new account's first login runs every upgrade step KDE ships for `kconf_update`, KDE's
configuration-migration tool, while KWin and plasmashell are already running. Two of those steps
would undo what that same login sets up:

- KWin's `kwin-6.1-remove-gridview-expose-shortcuts` deletes the Present Windows actions to drop
  Plasma 5's keys. Run at a first login, it deletes the actions the Window View effect has just
  registered, so Meta+F9, Meta+F10 and Meta+F7 would do nothing until the next login.
- plasma-workspace's `migrate-calendar-plugins` empties and rewrites the panels file in the same
  second as the desk's first layout, and plasmashell can save over it, leaving the panels without
  the settings the desk wrote (see [How a desk is laid out](plasma-shell.md#how-a-desk-is-laid-out)).

`/usr/share/kdos/xdg/kconf_updaterc` records both steps as already done. `kconf_update` reads its
record along `XDG_CONFIG_DIRS`, so no account runs them, and a new account has nothing either step
would migrate.

fcitx5, the input-method framework, would otherwise switch input-method groups on Meta+Space, the
KRunner chord. `/etc/xdg/fcitx5/config` moves that switch to Meta+Alt+Space (and
Meta+Alt+Shift+Space backwards). KWin sees a chord before any application does, so without the move
fcitx5's switch would stop working with no message.

### The key card

The key card is where you look up a shortcut you have forgotten. It is a full-screen, searchable
list of every global shortcut the session holds, grouped into Windows, Desktops, Launch, KDOS,
Accessibility and System.

- Meta+F1 or Meta+/ opens it, and the same keys close it. Esc clears the search when there is
  one, and otherwise closes the card.
- Tab, Down and Up walk from the search field through the rows with a visible focus frame,
  scrolling the list to keep the row in sight.
- A screen reader speaks each row as "<action>: <keys>", and after a search announces how many
  shortcuts are left.
- A chord too long for its column wraps inside its chip rather than being cut short.

An action with several keys lists them in the same order in every session:

1. its default keys first;
2. then the chord with fewer modifier keys (Meta, Ctrl, Alt, Shift, Num; the Plus key is a key, so
   Meta++ has one modifier);
3. then plain text order, which does not depend on the language.

The spoken "<action>: <key> or <key>" follows the same order.

The card is `kwin-effect-kdos-keys`, a KWin effect written in QML, the Qt language for describing
interfaces. It is installed to `/usr/share/kwin/effects/kdos_keys/`. A QML effect loads whatever
the renderer, so the card opens under software rendering too.

Each time the card opens it asks kglobalacceld, the service that holds the global shortcuts, over
D-Bus for every component's shortcuts with their current keys. A chord changed on the Shortcuts
page is therefore on the card the next time it opens.

The grouping is `groups.conf`, a table of component and action patterns read top to bottom and
compiled into the card at build time. The same table is installed as
`/usr/share/kdos/keycard-groups.conf` so `kdos help --keys` prints the chords the way the card
groups them. The build, and `testing/selftest.sh`, fail when a chord KDOS ships falls only to the
table's fallback group.

Two limits come from kglobalacceld:

- kglobalacceld keeps reporting a KWin script's keys after the script is unloaded. The card asks
  KWin which scripts are loaded each time it opens and leaves out the rows of one that is off, so
  the auto-tiler's keys appear only while tiling is on.
- kglobalacceld sends only the first key of a multi-key sequence, so a sequence such as Meta+K,
  Meta+L shows as Meta+K.

### Run-or-raise

Run-or-raise gives a program one key that brings you to it whether or not it is already running.
`kwin-script-kdos-runraise` gives seven terminal programs a key each:

- The key raises the program's window when one is open.
- It opens one in Konsole when none is.
- Pressed again from one of the program's windows, it moves to the next.

| Key | Program |
|---|---|
| Meta+Shift+M | `mc`, files |
| Meta+Shift+E | `aerc`, mail |
| Meta+Shift+B | `lynx`, the web |
| Meta+Shift+U | `rmpc`, music |
| Meta+Shift+C | `ikhal`, the calendar |
| Meta+Shift+G | `iamb`, chat |
| Meta+Shift+W | `micro`, the editor |

Only `lynx` is on the installation medium.
`for p in mc aerc rmpc khal iamb micro; do sudo kdos update install "$p"; done` installs the other
six, one name a command as `kdos update install` takes them; `ikhal` comes with `khal`. The
command needs `sudo` because it writes to the running system. Until a program is
installed its key opens a Konsole window titled after the program and holding a shell. Konsole's
"could not find" line comes before the shell's greeting, which scrolls it out of view.

The rest of this section is how the script finds and opens a window.

The application id is the name a program gives the compositor for its windows. Konsole gives every
window the same application id, `org.kde.konsole`, so the script finds a program's window by its
caption instead. It opens a window with
`konsole --hold -p tabtitle=<program> -e <program>`. It also matches Konsole's own
`<dir> : <program>` title, so a window opened some other way is found too.

`--hold` keeps the window open after the program exits. A program that cannot start (`rmpc` with no
MPD music server running, `iamb` with no configuration) therefore leaves its error on screen. A
window held after a normal quit keeps its caption, and the key raises it until it is closed.

A KWin script cannot start a program. Each program therefore has a desktop entry with no key of its
own in `/usr/share/kglobalaccel/`, and the script opens a window by invoking that entry's `_launch`
action. On System Settings' Shortcuts page the entries are listed as "<program> in a New Window"
and the script's actions as "Raise or Open <program> (<what>)", such as "Raise or Open mc (files)".

## Window memory

Window memory makes a program's window open where you last left it. On Wayland a program cannot
place its own window, so KDOS does this in the compositor.

`kwin-script-kdos-window-memory`, on by default, makes a program's window open where its last one
closed, at the same size, and maximised if it closed maximised. It keeps one place per application
id, at most 200, in `$XDG_STATE_HOME/kdos/window-memory`, written through a temporary file and a
rename.

What it records is the rectangle the window floats at. It reads a window's maximised and
full-screen state only after the commit that carries it, because KWin reports the new frame
before it updates that state.

It leaves these windows alone:

- a window that opens maximised, full screen or tiled; its first restore then goes to the
  remembered rectangle;
- a dialog, a panel, a window that cannot be resized, and any other window that is not a program's
  ordinary top-level window;
- a splash screen or first-run notice, meaning a window its process closes within three seconds
  before or after opening the next one. Its rectangle is not recorded, and on the program's next
  launch it is left where KWin places it while the window after it is restored;
- a window that would land exactly on an open window of the same program;
- the programs in its exclusion list (Plasma's own shell and KRunner, Spectacle, Yakuake, the
  password and wallet prompts, Welcome Center and the Xwayland video bridge, unless `Exclude`
  replaces the list).

A window rule that forces a position always wins.

When it restores a window:

- A remembered place is moved and shrunk into the screen nearest it, so a window remembered on a
  screen that has gone opens whole on one that is there. The shrink is not recorded until the
  window is resized.
- A place remembered at another device pixel ratio (display scale) is restored without its size,
  which the program picks for the ratio it is on.

For a window it has no record of:

- If KWin centred it while its size was still a placeholder, it is centred again inside the usable
  area when it takes its real size within two seconds of opening. One that opens larger than the
  usable area is moved and shrunk into it in the same two seconds.
- If it is resizable and its first real size is under half the usable area in either direction, it
  is grown to at least 60% by 70% of the area and centred on its screen. That first size is the
  widgets' minimum size a KXmlGui program (most KDE applications) opens at when it has no saved
  size.
- Some small windows are not grown. A borderless window (a splash, a frameless notice, a program
  drawing its own title bar) is one kind. KCalc, Kalk, Qalculate, KColorChooser, KCharSelect,
  KTeaTime and KTimer are the others: their small window is their design. A splash with a border
  is grown on a launch with no record.

The size a window closes at is recorded, so a size the person picks wins from the next launch on.

Two keys change what the script does:

| `kwinrc [Script-kdos_window_memory]` | Default | Effect |
|---|---|---|
| `Exclude` | built in | A comma-separated list of application ids that replaces the built-in list |
| `RememberDesktop` | `false` | Also move a window back to the virtual desktop it closed on |

The script is turned off on System Settings' KWin Scripts page.

## Tiling

Tiling arranges windows side by side so that none overlaps another. This section says what KWin
tiles by hand and how to turn automatic tiling on.

Windows float: each stays where it is put and may overlap others. KWin's own tiling works by hand
and is on by default:

- Dragged to a screen edge, a window takes half the screen.
- Dragged to a corner, it takes a quarter.
- Meta+T opens KWin's tile editor, where each virtual desktop keeps its own layout of custom
  tiles.

Automatic tiling is Krohnkite, a KWin script from the `krohnkite` port, installed and off
(`[Plugins] krohnkiteEnabled=false`). Three things turn it on or off. All three write the same key
and ask KWin to reconfigure, which loads or unloads the script:

- `kdos tiling on|off|toggle`, and Meta+Shift+T, a desktop entry in `/usr/share/kglobalaccel/`
  that runs `kdos tiling toggle`.
- The tiling desk: `kdos desk tiling` turns it on, and the other two desks turn it off
  ([The desks](plasma-shell.md#the-desks)).
- The KWin Scripts page of System Settings.

## Boxes at the compositor

A [box](../06-reference/glossary.md#box) is the container a sandboxed application runs in. This
section explains how KWin knows which box a window came from, what it refuses such a window, and
how the title bar shows you the box.

A boxed application's windows reach KWin through a Wayland socket that tells KWin which box they
came from:

1. The box's launcher runs `kdos-boxsock`, which binds a socket in the box's private runtime
   directory, `$XDG_RUNTIME_DIR/kdos/box/<box>/`.
2. `kdos-boxsock` registers the socket with KWin through the `wp_security_context_v1` protocol. It
   gives the launcher's id as the application id, the box as the instance id, and the engine
   `io.kdos.appbox+private` or `io.kdos.appbox+tagged`.
3. Every client that connects on that socket is tagged by KWin itself and never sees the tag, so it
   cannot drop or forge it.

The engine's suffix records which boundary held for the launch:

- `+private` is a confined box. Its private runtime directory holds no session Wayland socket
  (`wayland-1`), no unfiltered session bus (the box gets a filtered proxy of it instead) and no X11
  display, so the tagged socket is the only Wayland socket the boxed program can reach.
- `+tagged` is a box whose windows carry the tag but which has some other way past it.

A launch that cannot get the tagged socket at all is refused with the reason rather than started
untagged. `kdos-boxsock` is described in
[The daemons](daemons.md#kdos-boxsock) and the launch path in
[kdos-appbox](kdos-appbox.md).

KWin gives every window of a tagged client the tag's application id as its own, unless the
window's id already starts with it. That is how the Task Manager and the application menu match a
boxed window to its launcher, `app.<id>.desktop`, which `kdos-appbox genlaunchers` writes.

### What a box may bind

A Wayland client *binds* an interface to use one of the compositor's services. Some of those
services reach well beyond the client's own windows, so KWin refuses them to a boxed program.

Upstream KWin refuses a tagged client seven interfaces:

- window management (`org_kde_plasma_window_management`);
- fake input;
- screencasting;
- activation feedback;
- the lock-screen overlay;
- data control (clipboard managers' access to every clipboard);
- the security-context manager itself.

`sandbox-policy.patch` also refuses it the layer shell, output management and external brightness,
DRM leases, DPMS, the Plasma shell surface, screen edges, the keyboard state and virtual-desktop
management. These are interfaces through which a program reaches the rest of the desktop rather
than its own windows.

A box gets named sets of them back through the `grant` key of its profile,
`~/.config/kdos/boxes/<box>.conf`. KWin reads the profile once per client for the engine
`io.kdos.appbox` (with any `+<state>` suffix) and no other:

| Grant | Opens |
|---|---|
| `window-list` | Window management (the list of every window, and acting on them), activation feedback and virtual-desktop management |
| `fake-input` | Emulated pointer and key events |
| `screencast` | Streaming outputs and windows |
| `data-control` | Every clipboard, as a clipboard manager sees it |
| `layer-shell` | Panels, docks and overlays |
| `output-management` | Changing the displays' modes and layout, their brightness, and DRM leases |
| `dpms` | Turning displays off and on |
| `plasma-shell` | Plasma's shell surface, which places a window anywhere, screen edges and the keyboard state |
| `input-method` | Nothing: the input-method interfaces stay with the input method KWin starts |

The security-context manager and the lock-screen overlay are never granted. A box granted
`fake-input` or `window-list` can act on the whole desktop, which is what the grant is for.

One interface is offered to a box at an older version than to the host. KWin serves
`zwp_linux_dmabuf_v1`, the interface through which an application hands it a picture already on
the graphics card, as two globals: version 6 for host clients and version 5 for tagged ones, and
`sandbox-dmabuf.patch` shows each client one of them. A box brings its own toolkit, and Debian
13's GTK 4.18 binds the version KWin advertises although it implements version 5. Version 6 stops
sending the `main_device` event, and GTK 4.18 dereferences a null pointer at the end of the first
feedback tranche, so every boxed GTK 4 and libadwaita program would die as it opens its display.
Either global still passes the filter every other interface does, so a profile's denials and
grants apply to it unchanged. What a box gives up is version 6's sampling flag and
`set_sampling_device`, which tell a client that more than one card can read its buffers. Version
5's main device names the one card KWin reads them with. A GTK 4.18 program that reaches KWin
untagged, an application `kdos-fetch-app` put in a distrobox among them, still gets version 6 and
still crashes; see
[known gaps](../06-reference/known-gaps.md#a-gtk-418-program-outside-a-box-crashes-as-it-opens-its-display).

The profile file and the rest of its keys are in [kdos-appbox](kdos-appbox.md), and System
Settings' [Boxes](kdos-settings.md#boxes) page edits it. What the tag does and does not protect is
in [The security model](../03-architecture/security-model.md).

### The sandbox badge

The badge is a small mark in a window's title bar that tells you the window belongs to a box.

`sandbox-badge.patch` gives each window three constant properties read from its client's security
context, `sandboxEngine`, `sandboxAppId` and `sandboxInstanceId`, and hands them to the decoration.
Breeze, with its own patch, draws a small box before the caption of a sandboxed window, in the
caption's colour:

| Engine suffix | Badge |
|---|---|
| `+private` | A solid box: the box's private runtime directory held |
| `+tagged` | A dashed box: only the tag held |
| `+unconfined` | A warning triangle, drawn for any engine ending `+unconfined`. Nothing on KDOS registers one: `kdos-appbox` refuses a launch it cannot tag |

A window with no security context has no badge. An X11 window always reads as unsandboxed,
because its surface belongs to Xwayland.

The Task Manager's tooltip names the box as well ("In box: www"). That comes from the
`plasma-workspace` and `plasma-desktop` patches of the same name, which read the launcher's
`X-KDOS-Box` key.

### The box colour

A box's colour is its security domain: the colour a window wears in its title bar marks the domain
it belongs to (see [box colour](../06-reference/glossary.md#box-colour)).

A window rule is a KWin setting that forces a property on every window it matches. For each box,
`kdos-appbox` writes one window rule into `~/.config/kwinrulesrc`, a group named
`kdos-box-<box>`. The rule matches every window whose application id is `<box>` or `<box>.<stem>`.
It forces `decocolor` to the colour scheme `KDOS<Accent>` of the box's colour, or `KDOSBox` for a
box with none. The title bar of a window KWin decorates (a *server-side-decorated* window) then
wears that colour.

`KDOSBox` is grey, with title bars lighter than any accent's: 36% of the way from its background
to its text when active and 28% when inactive. An accent's active title bar sits at 7%, and its
inactive one at the scheme's deep shade itself. The default accent is itself nearly grey, so a
neutral box at an accent's own mix would look like a host window. `kdos-theme` refuses to write a
`KDOSBox` whose title bars measure under 1.5:1 contrast against any accent's.

A program that draws its own title bar (a *client-side-decorated* window) takes no decoration
colour, and KWin 6.8 has no rule that outlines such a window instead.

Only the `kdos-box-*` groups are `kdos-appbox`'s. Every other rule in the file, including the
person's own, is kept as it was, and KDOS's rules are listed after the person's. A new account's
`kwinrulesrc` comes from `/etc/skel` with the rules for the boxes the medium carries.

## Phosphor mode

Phosphor mode makes the screen look like a CRT, the glass picture tube of an old monitor, in the
current accent. It is made of:

- a pass over every output;
- CRT motion for windows;
- CRT motion for the login, the lock screen and logout;
- with the bone or paper accent, a switch to the phosphor accent.

It is off for every new account and has no chord. Three things turn it on:

- `kdos phosphor on`;
- the Look page of the welcome tour;
- System Settings' [KDOS Look](kdos-settings.md#kdos-look) page.

`kdos phosphor off` puts back every key it changed, as the person's own file had it, except the
effect's tuning, which it keeps for the next `on`. The command is
described in [The kdos command](kdos-command.md), and what the mode changes in the rest of the look
in [Theming](../02-user-guide/theming.md). Why it is opt-in is in
[Decisions](../01-philosophy/decisions.md#kdos-modern-with-phosphor-mode-on-request).

Phosphor mode needs GPU rendering. A *software renderer* draws on the processor instead of the
graphics card. Under one (llvmpipe, softpipe, the Software Rasterizer):

- the CRT pass refuses to load;
- `kdos phosphor on` refuses before it writes anything;
- the welcome tour's switch is disabled with the reason.

A virtual machine with a plain display renders in software; `make run-hw` and the rig's `--gl` run
KWin on the host's GPU.

### The CRT pass

`kdos_crt` is a built-in effect that `kdos-crt.patch` adds to KWin. It paints each output into an
offscreen texture and draws it back through one fragment shader, a small program the GPU runs for
every pixel. The shader adds:

- a three-tap horizontal bleed, weighted 1/4, 1/2, 1/4;
- scanlines on every third row of the output's pixels;
- a vignette and barrel curvature, normalised so no curvature crops the desktop;
- a faint floor in the accent, so black is never quite black.

It is built in rather than shipped as a plugin because KWin refuses an effect built outside it
against any other KWin release, point releases included. A built-in effect is a static plugin,
which KWin never checks.

| `kwinrc [Effect-kdos_crt]` | Range | Default | `subtle` | `retro` |
|---|---|---|---|---|
| `Strength` | 0–100 | 55 | 55 | 55 |
| `Scanlines` | 0–100 | 0 | 0 | 60 |
| `Curve` | 0–100 | 0 | 0 | 30 |
| `Fullscreen` | `true`, `false` | `false` | | |

A preset is only a set of values for the three numbers; nothing stores which one was picked.
`kdos phosphor preset subtle|retro` writes them. The effect's own settings page,
`kwin_kdos_crt_config`, shows whichever preset the values match, or Custom. The effect is on when
`[Plugins] kdos_crtEnabled=true`.

### When a frame goes through the pass

The pass does not run on every frame, and this section tells you how to find out why a screen is or
is not showing it.

The pass decides per output and per frame. `qdbus6 org.kde.KWin /Effects debug kdos_crt` prints its
state and each output's last verdict:

| Verdict | Meaning |
|---|---|
| `pass` | The frame went through the shader |
| `off` | The effect is not running on this output |
| `refused (hdr)` | An HDR output: the shader's arithmetic assumes white at 1.0 |
| `exempt (fullscreen)` | With `Fullscreen=false`, the active window is full screen on this output, which goes back to direct scanout, so a game or a video keeps it |
| `aside (zoom)` | Zoom or the magnifier is on: a magnified picture is read without scanlines |
| `cooldown` | A run-time failure put this output on the plain picture for a while, 5 seconds doubling to 60 and reset by a frame that passes |

A screenshot, a screencast or the colour picker paints through a view of its own, with no output
behind it. That frame always gets the plain picture, so a capture keeps true pixels, and it records
no verdict: an output's line keeps the verdict of its last frame on screen, `pass` while Phosphor
mode draws there, during a capture as before it. Look at the captured image, not the line, to see
that a capture skipped the pass.

While the pass runs on an output, that output gives up two things:

- direct scanout, in which a window's picture goes straight to the display without being
  composited;
- the hardware cursor plane, the display hardware's separate layer for the pointer.

The pointer is drawn into the picture and curves with it, and every frame is composited whole. That
is the mode's cost in power and latency.

### Degauss and power-down

The effect also moves the whole screen:

| Motion | When | Length |
|---|---|---|
| Degauss | The colour scheme's accent changes | One pulse of at most 400 ms, never more than three a second |
| Collapse | The session locks or quits | About 350 ms to a bright line, then 100 ms to a dot |
| Unfold | The lock screen comes up, or a collapse is undone | The collapse, backwards |

Nothing the effect does may leave a session black:

- After a collapse the screen stays dark only until a deadline (2 seconds for a lock, 30 for a
  logout, 10 for a collapse asked for over D-Bus), and then the picture comes back whatever is on
  it.
- A stronger hold replaces a weaker one and never the reverse, so a lock during a logout cannot
  unfold the logout.

`AnimationDurationFactor=0` turns off the degauss and the collapse; the still pass is not motion
and stays.

The power-down is exported as `io.kdos.Crt1` at `/io/kdos/Crt1` on the session bus name
`org.kde.KWin`, with the methods `Collapse`, `Unfold` and `Degauss` and the property `Phase`
(`live`, `collapsing`, `dark` or `unfolding`). `kdos phosphor collapse|unfold|degauss` calls them.

### Window motion

`kdos-kwin-motion` holds three KWin effects written in JavaScript, each a package under
`/usr/share/kwin/effects/`:

| Effect | Does | Replaces |
|---|---|---|
| `kdos_unfold` | A window opens out of a hairline across its middle, and closes by folding to a line and pinching to a dot | Scale, Fade and Glide step aside for it, because it takes each window's open and close grabs |
| `kdos_login` | When KSplash closes, the desktop opens out of a line across the splash, with a hot seam on the edge of the opening | KWin's `login` |
| `kdos_quit` | While the session quits, each window folds away, and the desktop is held on screen until KWin exits | KWin's `sessionquit` |

All three are switched on and off with the CRT pass by `kdos phosphor`, which also turns KWin's
`login` and `sessionquit` off while the mode is on. They are switched on only after `kdos_crt` has
loaded, which also refuses a software renderer by name, so they are seen only with GPU rendering.
Every duration goes through KWin's animation time, so `AnimationDurationFactor` scales it.

A scripted effect has no tie to KWin's C++ interface, so a KWin release does not break them. A
change in the scripting interface shows as a script error in the session log and a window that
opens without the motion.

### Inspecting it without looking

Environment variables let a test check the pass without a person watching the screen.

`KWIN_KDOS_CRT_DUMP=<prefix>` in KWin's environment writes the pass's input and output once, as
`<prefix>-in.png` and `<prefix>-out.png`; `KWIN_KDOS_CRT_DUMP_FRAME=<n>` waits for the n-th passed
frame. The variable is read only from KWin's own environment, so no client can use it to capture
the screen.

`KWIN_EFFECTS_FORCE_ANIMATIONS=1` lets the effect load on a software renderer, for a test and
nothing else.

## Idle, lock and lid

This section says what happens when you leave the machine alone, and which file sets each timer.
Four programs share the work:

- KWin draws the lock screen.
- kscreenlocker decides when the screen locks.
- PowerDevil decides when the screen dims and turns off.
- elogind owns suspend and the lid.

| Event | Default | Set in |
|---|---|---|
| The screen dims | 5 minutes idle, on mains power | `/usr/share/kdos/xdg/powerdevilrc`, `[AC][Display]` |
| The screen locks | 10 minutes idle, with a 5-second grace in which a key or a move unlocks without a password | `/usr/share/kdos/xdg/kscreenlockerrc`, `[Daemon]` |
| The screen turns off | 15 minutes idle, on mains power | `powerdevilrc` |
| On battery | PowerDevil's own shorter timers | — |
| After a resume | The screen is locked | `kscreenlockerrc`, `LockOnResume=true` |
| Meta+L | Locks now | KDE's default |

In a virtual machine `/usr/share/kdos/xdg-vm` turns off the timed lock, both screen timers, idle
suspend and the lid's suspend, because a guest that locks, blanks or sleeps reads from outside as
one that has stopped. Meta+L and lock-on-resume still lock.

PowerDevil's own virtual-machine check asks systemd's manager on the system bus, which KDOS does
not run. Without these keys it would therefore sleep a guest after 15 idle minutes like bare metal.

On the live medium `/usr/share/kdos/xdg-live` turns the timed lock off. Both directories set the
lock timeout to zero as well as turning auto-lock off, so System Settings → Screen Locking reads
"Never" there.

The lock screen's layout is the Plasma shell's own. Its clock and media controls are shown, and its
wallpaper is the accent's, which `kdos theme` moves while it still names a `KDOS-*` wallpaper.

PAM is the framework Linux programs use to check who you are. A password is checked through the
PAM service `kde`, which includes the system's `system-auth` stack; a fingerprint through
`kde-fingerprint`. The lid's action, suspend and the inhibitor PowerDevil takes are elogind's and
PowerDevil's, configured as [Administration](../02-user-guide/administration.md) describes.

## Accessibility

This section covers the aids KWin provides for people who need the screen larger, the colours
changed or the keyboard and mouse to behave differently.

The accessibility aids are KWin's own plugins and System Settings' Accessibility page:

- zoom and the magnifier;
- sticky, slow and bounce keys;
- mouse keys;
- dwell click;
- colour-blindness correction and colour inversion.

KWin's zoom follows the pointer. Through `[Effect-zoom] EnableTextCaretTracking=true` in the
shipped [`kwinrc`](#kwinrc) it also follows the text cursor, which it learns from the input
method's text-input protocol.

The zoom does not follow the keyboard focus. On Wayland KWin leaves its AT-SPI focus and caret
trackers off unless `KWIN_WAYLAND_ZOOM_FORCE_LEGACY_FOCUS_TRACKING` or
`KWIN_WAYLAND_ZOOM_FORCE_LEGACY_TEXT_CARET_TRACKING` is set in its environment, because their
blocking D-Bus calls can stall the compositor.

Colour inversion's Meta+Ctrl+I and Meta+Ctrl+U work once the Invert effect is turned on under
Desktop Effects; it is off by default. The on-screen keyboard is chosen on the Virtual Keyboard
page; KDOS's default input method is fcitx5, which KWin starts (see [`kwinrc`](#kwinrc)).

Phosphor mode stands aside while zoom or the magnifier runs, and the welcome tour does not offer it
while a screen reader or a magnifier is on. How the desktop reads aloud and what a boxed
application's assistive stack sees is in [Accessibility](../02-user-guide/accessibility.md).

## Xwayland

[Xwayland](../06-reference/glossary.md#xwayland) is the X server that lets a program written for
X11 run in a Wayland session. You need this section when an X11 program finds no display.

KWin starts Xwayland the first time an X11 client connects, and gives it `DISPLAY`, the environment
variable that tells an X11 program which display to connect to. No X server runs before that, and
the login screen's copy of KWin starts none.

KWin listens on the display's sockets in `/tmp/.X11-unix`, which it does not create. The boot
script [`rcS`](../06-reference/glossary.md#rcs) makes the directory at boot, root-owned with mode
`1777` (see
[Mount points that must be right](../03-architecture/boot-and-init.md#mount-points-that-must-be-right)).
Without it KWin starts no Xwayland and the session has no `DISPLAY`.

Before it takes the X11 window-manager selections, KWin runs every file in
`/etc/xdg/Xwayland-session.d` with `DISPLAY` set, in name order, and then plasma-workspace's
`plasma-setup-xwayland`.

An X11 window is managed like any other, but its surface is Xwayland's, so it carries no box tag
and no sandbox badge. How an X11 program in a box is given a display is in
[kdos-appbox](kdos-appbox.md). Why Xwayland is the only X server is in
[Principles](../01-philosophy/principles.md#no-xorg-server-and-one-carve-out).

## Debugging

When KWin misbehaves, start with its log and with what it reports about itself. `qdbus6` is the
command that makes a D-Bus call from a terminal; run the commands below from a terminal in the
session.

| What | How |
|---|---|
| The log | KWin writes to the session's standard error, which SDDM keeps in `~/.local/share/sddm/wayland-session.log` |
| Everything KWin knows about itself | `qdbus6 org.kde.KWin /KWin supportInformation`: version, compositing backend and renderer, every option, loaded effects and scripts, outputs |
| Windows, surfaces and input as KWin sees them | `qdbus6 org.kde.KWin /KWin showDebugConsole` |
| One effect's state | `qdbus6 org.kde.KWin /Effects debug <effect>`, for example `kdos_crt` |
| Frame rate | `qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect showfps`, and `unloadEffect showfps` to take it away; KWin marks the effect internal, so Desktop Effects does not list it |
| A loaded KWin script | `qdbus6 org.kde.KWin /Scripting isScriptLoaded <id>` |
| Restart the compositor without logging out | `kwin_wayland --replace` from a terminal in the session, or `qdbus6 org.kde.KWin /KWin replace`; the wrapper keeps the socket and every window reconnects |

A KWin that keeps crashing ends the session at its eleventh crash; the session log and the kernel's
`fatal signal` lines in `/var/log/messages` are the record. Whether the session renders on the GPU
is in `supportInformation`'s compositing section, and it decides whether Phosphor mode can run.

## Working on KWin and its plugins

This section is for a contributor who wants to change one of the patches or one of KDOS's own KWin
plugins.

The four patches live beside the recipe in `ports/core/kde/kwin/`. A Plasma minor release is the
moment they are rebased, which means remade against the new source:

1. Unpack the new tarball.
2. Apply each patch with `patch -p1`.
3. Fix what does not apply.
4. Regenerate the patch and keep its `Subject:` header.

The `kdecoration`, `breeze`, `plasma-workspace` and `plasma-desktop` sandbox-badge patches move
with `sandbox-badge.patch`. Rebuild with
`make build BUILD_ARGS="--phases 50_desktop --rebuild kwin"`.

KDOS's own KWin plugins are ports under `src/desktop/`: `kdos-kwin-motion`,
`kwin-effect-kdos-keys`, `kwin-script-kdos-runraise` and `kwin-script-kdos-window-memory`. They are
JavaScript and QML packages, so a KWin release rebuilds none of them.

Two tools help while you work on them:

- Their QML tests run under `testing/plasmatest.sh` in the development container, which also
  installs every KWin package with `kpackagetool6` into a scratch root.
- `testing/quick.sh` puts a rebuilt package onto a booted ISO and restarts what reads it. KWin is
  replaced for a compiled effect, a QML effect or a QML script, because a loaded plugin or QML type
  is never reloaded in place. A JavaScript effect or script is unloaded and loaded again.

Writing a new effect, script or other desktop component is in
[Writing desktop software](../05-developer/writing-desktop-software.md).

## See also

- [The desktop](../02-user-guide/desktop.md): windows, desktops and shortcuts from the user's side
- [The window model](../03-architecture/window-model.md): the placement, focus and tiling rules
  KDOS configures
- [The Plasma shell](plasma-shell.md): the panels, KRunner and the rest of the session around KWin
- [KDOS settings pages](kdos-settings.md): the Boxes and KDOS Look pages
- [kdos-appbox](kdos-appbox.md): box profiles, grants and the launchers KWin matches windows to
- [The security model](../03-architecture/security-model.md): what the box tag protects
- [Theming](../02-user-guide/theming.md): the accents, the title bar's colours and Phosphor mode
- [Decisions](../01-philosophy/decisions.md#kwin-is-the-compositor): why KWin is patched and not
  forked

<!-- book-nav -->
---

*Part IV — Programs, chapter 21.* Previous: [20. The programs](README.md) · [Contents](../README.md) · Next: [22. The Plasma shell](plasma-shell.md)
