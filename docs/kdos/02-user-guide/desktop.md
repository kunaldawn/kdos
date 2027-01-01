# The desktop

This chapter is for anyone who uses the KDOS desktop day to day. It tells you what is on the screen,
how to start programs, how to arrange windows and which keys do what.

The desktop is KDE Plasma 6.8, the desktop made by the KDE project. Its compositor and window
manager is KWin: the program that draws every window on the screen and decides where each one
goes. KDOS sets Plasma up and gives it its own look, and adds these things:

- three *desks* to choose from. A [desk](../06-reference/glossary.md#desk) is a ready-made
  arrangement of panels;
- the KDOS Modern look in eight accents. An [accent](../06-reference/glossary.md#accent) is a
  colour palette;
- floating windows that snap to the edges of the screen;
- KRunner, Plasma's search box, as a command palette;
- a key card that lists every shortcut;
- the KDOS pieces Plasma does not have, such as the privacy lamps, the update tray and box-aware
  windows. A [box](../06-reference/glossary.md#box) is a container that one application, or one
  working environment, runs in.

The chapter describes the screen as it comes up, the panel, the Start menu and KRunner, windows and
workspaces, every keyboard shortcut KDOS adds or moves, notifications, files and the clipboard,
locking and power, displays, removable media, and what to do when something misbehaves.

KDOS changes Plasma's defaults. It does not change how Plasma works, so Plasma's own documentation
applies to everything that is not described here. Other chapters cover the neighbouring subjects:

- [Theming](theming.md) covers the colours and the look.
- [Applications](applications.md) covers installing software.
- [Administration](administration.md) covers the machine as a whole, including networking,
  printers and users.
- [Decisions](../01-philosophy/decisions.md) explains why the desktop is shaped this way.
- [KWin](../04-programs/kwin.md) and [The Plasma shell](../04-programs/plasma-shell.md) explain how
  KWin and Plasma are configured and patched.

`Meta` below is the key with the Windows or Command logo.

## What is on the screen

This section is a map of the desktop as it first appears, so you know what each part is called in
the rest of the chapter.

After the login screen and the splash, the desktop shows the wallpaper of the accent in force. On
the default KDOS desk there is also one opaque panel along the bottom of each screen. On the first
login the Welcome Center opens over the desktop with the KDOS tour. You can close it, or walk
through it to choose the look, the desk and groups of programs to install.

| Where | What |
|---|---|
| Bottom-left | **Start**: the KDOS mark and the word Start. It opens Kickoff, the application menu |
| Beside it | The pager: the four desktops, `main`, `www`, `hack` and `misc` |
| Middle | The task manager: pinned applications, and a button for each open window |
| Right of the tasks | The meters: processor, memory and network, drawn by the KDOS Meters face |
| Right | The system tray: volume, network, Bluetooth, battery, notifications, devices, the update tray and, while something is capturing, the privacy lamps (see [The system tray](#the-system-tray)) |
| Far right | The clock with the date, in the clock's own font, which grows with the display scale and the font size; then Show Desktop |
| The desktop | The wallpaper. Right-click it for **Enter Edit Mode** and **Desktop and Wallpaper** (`Ctrl+Shift+D`), beside Create New, Icons and Display Configuration; widgets are added from Edit Mode's **Add or Manage Widgets…** |

Every panel, applet and widget is Plasma's, and you change it the Plasma way: right-click an empty
part of the panel and choose **Add or Manage Widgets…** or **Show Panel Configuration**. A change
you make there is yours. It outlives every accent switch and every update. Only laying out a desk
again replaces it (see [The desks](#the-desks)).

KWin draws the whole screen with the GPU, the graphics processor, where there is one. In a virtual
machine with no 3D acceleration it draws through Mesa's software renderer, which does the drawing
on the main processor. Everything works, but more slowly, and Phosphor mode cannot be turned on
(see [Phosphor mode](theming.md#phosphor-mode)).

## The desks

A *desk* is a whole arrangement of panels, with the window behaviour that goes with it. Choosing a
desk is how you decide what the screen looks like and whether windows float or tile. KDOS ships
three:

| Desk | Panels | Windows |
|---|---|---|
| **KDOS**, the default | One opaque panel along the bottom of each screen: Start, the desktops, pinned applications, the meters, the tray, the clock and Show Desktop | Float, and snap to the edges and corners |
| **Dock** | A thin bar across the top with the Start mark, the focused window's application menu, the tray and the clock; and a floating dock at the bottom, as long as its contents, holding the pinned applications and Show Desktop, that moves out of a window's way | Float, and snap |
| **Tiling** | One thin bar across the top: the Start mark, the desktops by name (the names alone, with no window outlines drawn over them), the window list, the processor and memory as text, the tray and the clock. No launchers | Every new window is tiled edge to edge: laying out this desk turns auto-tiling on |

There are three ways to choose a desk:

- on the **Desk** page of the Welcome tour;
- by typing `desk dock` (or `desk kdos`, `desk tiling`) in KRunner;
- from a prompt, with the `kdos desk` command:

```sh
kdos desk                 # which desk this account is on
kdos desk tiling          # lay the panels out as the Tiling desk
kdos desk undo            # put back the panels the last desk replaced
```

Laying out a desk replaces every panel. Before it does, KDOS copies the current panels twice:

- once for `kdos desk undo` and the tour's **Undo** button;
- once as a dated backup under `~/.local/share/kdos/desk-backup/`. Nothing removes this backup,
  and its path is printed.

When your panels were changed since they were last laid out, the tour asks before replacing them.

The desk also sets auto-tiling. The Tiling desk turns it on and the other two turn it off, so a
desk is the whole arrangement and never half of one.

**On a narrow screen.** The KDOS desk's panel needs about 1,400 *logical pixels* to hold
everything. A screen's logical width is its width divided by its scale. 1,400 logical pixels is 78
grid units at the default font size; a grid unit is Plasma's unit of layout. When the desk is laid
out on a narrower screen, it leaves things out:

| Logical width | Examples | What the panel leaves out |
|---|---|---|
| 1,400 or more | 1920 wide at 100% or 125% | Nothing |
| Under 1,400 | 1920 wide at 150%; 1366×768 at 100% | The word Start (the mark stays) and the network meter |
| Under 1,150 | 1920 wide at 175% or 200%; 1024 wide at 100% | The pager as well |
| Under 900 | | The panel does not fit; use the Dock or Tiling desk |

These widths are measured once, when the desk is laid out. After that, two things adjust to the
width the panel has at the moment:

- **The network meter steps aside** while the panel is narrower than about 1,480 logical pixels.
  That is 82 grid units, which is room for six applications in the task manager. The meter leaves
  its room to the pinned and running applications, and comes back when the panel is wide enough
  again.
- **When the screen becomes narrower later**, through its scale, its resolution or a larger font,
  the panel first drops the meters' charts and then shrinks the pinned applications' icons. It
  keeps the figures whole. Whatever still does not fit is cut off at the right edge, the clock and
  Show Desktop first: a 1920-pixel screen switched to 200% loses both.

After you change the scale, the resolution or the font size, run `kdos desk kdos` to lay the panel
out again for the new width.

**The pinned applications.** On the KDOS and Dock desks these are Konsole, Dolphin, Firefox ESR and
Kate. They are Plasma's own launchers. To pin another application, right-click its task and choose
**Pin to Task Manager**. To unpin one, drag it off.

`~/.config/kdos/favorites` is a separate list. It names the boxes that are started in the
background at login, so a boxed application named there opens without waiting for its box (see
[Launching](applications.md#launching)). A new account's list names the same four applications,
and editing it changes no pin.

**Where the choice is kept.** The first login of every account lays out the desk named in
`/etc/xdg/kdosrc`, a file the installer writes. An account's own choice is kept in
`~/.config/kdosrc`. Each desk is also a Plasma layout, applied by the global theme of every accent;
a global theme is Plasma's bundle of settings for the look, which can carry a panel layout. System
Settings' Global Theme page therefore lays out the same desk when it is asked to replace the
layout.

## The panel

The panel is the bar you start programs from and read the machine's state on. This section
describes the panel of the KDOS desk.

The panel is not floating. It sits on the screen edge, so the edge stays a target the pointer
cannot overshoot. It is opaque, and the KDOS Plasma style draws it with a one-pixel rule, a thin
line, in the accent. Its height follows the font size.

### The meters

The meters show at a glance how busy the machine is. Three small charts show the processor, memory
and network through the **KDOS Meters** face. Each has a sparkline (a small line chart) in the
accent and the current figure in the monospace face. When Phosphor mode is on, both sit over a
scanline ground. The network meter is two, side by side: ↓ download and ↑ upload. On the Tiling
desk the processor and memory are plain text.

- **Click a meter** for a larger chart of its sensors in a popup. Resizing the popup grows its
  charts.
- **Right-click it and choose Configure** to pick other sensors. Each meter is a Plasma System
  Monitor widget, so it offers every sensor Plasma knows, KDOS's among them. The KDOS sensors are
  each box's processor, memory, disk and energy use, the energy each application has used, and the
  state of the two system slots (the A/B copies of the system that updates switch between).
- **System Monitor**, in the Start menu, opens on an Overview of the processor, graphics card,
  memory, disks, network and applications. Its **KDOS** page shows the same KDOS sensors in four
  sections: Overview, Boxes, Energy and Slots.

### The system tray

The tray is the row of small icons on the right of the panel, where you check and change things
such as the volume and the network. It holds three kinds of item:

- Plasma's own items: volume, network, Bluetooth, battery and brightness, notifications, the Device
  Notifier, Night Light, Plasma Vaults, the weather, display configuration, and KDE Connect when
  paired. The clipboard and the printers appear when they have something to show.
- Fcitx 5's input-method item. An input method lets you type a language whose characters are not
  on the keyboard, and Fcitx 5 is the program that provides it.
- Three of KDOS's:

| Item | Shows | Acts |
|---|---|---|
| **Software updates** | A system update ready to install, one installed and waiting for a restart, and known vulnerabilities an update closes | Opens Discover's Updates page. Nothing is ever installed unasked |
| **Privacy lamps** | A lamp for the microphone, the camera and the screen, each only while something captures it, naming the program and its box | A click mutes every microphone or stops every camera or screen capture; the middle button lists each capture with its own Mute or Stop. See [Who is using the camera and microphone](#who-is-using-the-camera-and-microphone) |
| **Getting started** | A first-run checklist that ticks itself as the machine finds each step done: a backup set up, a phone paired, the regional formats set, a box made, no firmware update waiting, the disk encrypted. An item whose program is not installed is left out, and the item hides once everything is done | Opens the list, where an item can be dismissed |

A few items do not show in the tray. Each can be turned back on in the tray's settings.

- Plasma's own microphone item and camera indicator are kept out, because the privacy lamps show
  both and name the box behind each.
- Plasma's Input Method item is hidden, because Fcitx 5's own item is the one that shows which
  input method is on and switches it.
- Merkuro's contacts widget is kept out too, because loading it starts Akonadi, KDE's store for
  mail, calendars and contacts, and its agents at every login.

## The Start menu

The Start menu is where you find and start every installed application. **Start**, or `Meta` on its
own, opens Kickoff, Plasma's application menu. Its favourites are your browser, Konsole, Dolphin,
System Settings and Discover. The categories below them hold every installed application, KDOS's
own among them, with two KDOS categories added:

| Category | Holds |
|---|---|
| **Boxes** | Applications exported from a box with `kdos-box export`, whose own categories describe another system. An application installed from the catalogue or a pack keeps its own categories and is filed with them |
| **Library** | The offline books, maps, models, docsets and courses on this machine, the same as Dolphin's `library:/` (see [Files](#files)) |

A boxed application has a row like any other, with its own icon. Its first launch in a session is
slower, because its container has to start (see [Applications](applications.md#launching)).

Typing in Kickoff searches through KRunner, so everything in the next section is found from Start
as well.

Terminal programs such as `htop` open in Konsole, the terminal window. Right-click any row for
**Add to Favourites**, **Pin to Task Manager**, **Add to Desktop** and **Edit Application**. **Edit
Applications…** opens the menu editor.

## KRunner and the KDOS runner

KRunner is for reaching something by typing its name: an application, a file, a settings page or a
command. `Meta+Space`, `Alt+Space` or `Alt+F2` opens it as a search box at the top of the screen.
KRunner:

- finds applications, files, settings pages, open windows, bookmarks and contacts;
- does arithmetic and unit conversion;
- runs a command line typed as it is (`ls -la` offers *Run ls -la*).

Each kind of result comes from a *runner*, a plugin that answers what you type. KDOS adds two
runners: the KDOS command palette and the offline library. One small program, `kdos-runner`, serves
both. The session bus, the message service that the programs of your desktop session talk over,
starts it on the first query.

**The KDOS command palette** offers the `kdos` verbs with their arguments filled in, so a word or
two runs them. A verb is a subcommand of the `kdos` command, such as `kdos desk`. The palette's
rows come first, above Applications and System Settings, so `night light` and `Enter` run the verb
and not an application whose name starts the same way:

| Type | Gets |
|---|---|
| `accent amber`, `accent next`, `phosphor on`, `night light`, `reduced motion` | The accent, or the next or previous one; Phosphor mode, Night Light, reduced motion |
| `desk dock`, `tiling off` | A desk; auto-tiling on or off |
| `update check`, `doctor`, `do not disturb`, `stay awake` | The update check; `kdos doctor`; the switches of `kdos toggle` |
| `box stop www`, `box enter www` | A box's lifecycle: start, stop, restart, or a shell inside it |
| `install gimp` | A search for it in Discover, and any pack or set on the boot medium that matches, opened in Discover. On the live medium `install kdos` offers nothing, so the **Install KDOS** entry is first and `Enter` starts the installer |
| `why /etc/fstab` | What provides a file and why it is that way |
| `keys tile` | The global shortcuts whose names match, with their current keys |
| a favourite's two-letter code | The favourite: the `code=` field of its line in `~/.config/kdos/favorites` |
| `setup network` | A route of `/etc/kdos/menu.conf` by the words of its name, shown as *Set up network* over its name `route:setup.network` |
| `lib photosynthesis` | KRunner again, with the offline library alone |
| `ask what is a box?` | The answer of the language model on this machine, when a model pack is installed; Enter copies it ([Ask](../04-programs/plasma-shell.md#ask)) |

**KDOS settings pages.** Typing the whole title of a KDOS System Settings page, such as `KDOS
Look`, gives the palette row *Open KDOS Look* over *System Settings*, and `Enter` opens the page.
Anything shorter is left to System Settings' own runner, which finds KDOS's pages by their names
and by the keywords in their metadata: `previous version` finds System Versions. The offline
library never shows a row under a page's bare name, whole title or part of it. A book heading named
*KDOS Look* reads *KDOS Look in KDOS book*, beside System Settings' own *KDOS Look*.

**Files** are found from the file index, a list of file names that an installed system keeps. The
live [medium](../06-reference/glossary.md#medium), the USB stick or disc image KDOS boots from,
keeps no index. There KRunner offers recent documents and typed paths. To find a file by name
there, use Dolphin's search, which walks the folder.

**The offline library** searches the reference material stored on this machine. It finds:

- headings in the KDOS book (and in *KDOS from Scratch* once it is installed with
  `sudo kdos update install kdos-kfs`), each row subtitled with the chapter it is in;
- `kdos*` manual pages;
- entries of every Zeal docset;
- a typed coordinate as a map location;
- title suggestions from the ZIM archives `kiwix-serve` serves;
- Kolibri's resources.

A ZIM archive is an offline copy of a website, a Zeal docset is a set of programming documentation,
and Kolibri is a program for offline courses.

The library's results rank below everything else. `lib <words>` opens KRunner again on those words
with the library alone.

## Windows

This section explains where a window opens, how to place it by hand, and how to have windows
arranged for you.

Windows float: each one keeps the place and size you give it and may overlap others. KWin centres a
new window on the screen that has the focus. A program's window opens again where its last window
closed, at the same size, and maximized if it was. KDOS's window-memory script does this. It
records one place per application in `~/.local/state/kdos/window-memory`. If you would rather every
window opened centred, turn the script off on System Settings' KWin Scripts page.

**Snapping.** Dragging a window to an edge or a corner snaps it: to the left or right half, a
quarter, or the whole screen at the top. `Meta` with an arrow key does the same from the keyboard.
Beyond halves and quarters, `Meta+T` opens the tile editor, where you draw your own tiles for each
screen. Holding `Shift` while dragging a window drops it into one of them. The full model, with
focus, placement and rules, is in [The window model](../03-architecture/window-model.md).

**Auto-tiling** arranges every new window into tiles instead of letting it float. It is the bundled
Krohnkite script, and it is off by default. You can switch it on and off in four ways:

- `Meta+Shift+T`;
- `kdos tiling on|off|toggle` from a prompt;
- the Welcome tour's Desk page;
- the KWin Scripts page.

`kdos tiling on --only hack,misc` tiles those desktops alone.

While auto-tiling is on, its own keys are listed on the key card. Krohnkite would take eight chords
(key combinations) from the session: `Meta+L`, `Meta+D`, `Meta+T`, `Meta+.`, `Meta+I`, `Meta+R`,
`Meta+Shift+R` and `Meta+Return`. KDOS leaves those eight unbound for it, so turning auto-tiling on
never moves a key you use.

**Boxed windows** wear the box's colour. Each box gets a KWin window rule that paints its windows'
title bars in the colours of one of the accents. You choose the accent on the box's page in System
Settings. This lets you tell the windows of one box from the host's and from another box's at a
glance; the host is the KDOS system itself, outside any box. The task manager's tooltip for a boxed
window names its box. See [Boxes](applications.md#boxes).

**The title bar** is Breeze's decoration with square corners, a one-pixel outline in the accent
around the active window and the title on the left. Right-click it, or press `Alt+F3`, for the
window menu: move, resize, keep above, move to another desktop or screen, fullscreen, and **More
Actions → Configure Special Window Settings**, which writes a rule for that window.

## Workspaces

A virtual desktop is a separate screenful of windows that you switch between, so one job's windows
stay out of the way of another's. KDOS sets up four, named `main`, `www`, `hack` and `misc`, in one
row.

- `Ctrl+F1` to `Ctrl+F4` go to each.
- `Meta+Ctrl+←` and `Meta+Ctrl+→` move along the row.
- `Meta+W` opens the Overview, which shows every window and every desktop and searches like
  KRunner.
- `Meta+G` shows the desktops as a grid.

Desktops are added, removed and renamed on System Settings' Virtual Desktops page. Each desktop has
a fixed id, so a restored session puts each window back on its own desktop.

## Keyboard shortcuts

This section lists the keys worth learning first and tells you how to look up and change the rest.
A *chord* is a key combination pressed together, such as `Meta+Return`. A *global* shortcut works
whichever window has the focus.

Every global shortcut is KDE's, with a thin KDOS layer on top. The layer gives a few KDE chords to
something else (`Meta+Q`, `Meta+F1` and the `Print` keys), and makes some additions on chords KDE
leaves free. Each chord KDOS takes from KDE is named as such in the tables below. The live list is
the key card:

| Key | Opens |
|---|---|
| `Meta+F1`, `Meta+/` | The key card: every global shortcut the session holds, grouped into Windows, Desktops, Launch, KDOS, Accessibility and System, with a search box; `Tab` and the arrow keys move from the search box through the rows. It asks KWin's shortcut daemon for the current keys each time it opens, so a chord you rebound is shown as it now is. The same keys, or `Esc`, close it |

`kdos help --keys` prints the same list in a terminal.

The Welcome tour's **Powerful When Needed** page has a Keyboard Shortcuts card. It reads its `Meta`
chords from the same daemon (a daemon is a program that runs in the background), so it too shows
your current keys, such as `Meta+Alt+S` for the screen reader and `Meta+1 to Meta+9` for the task
manager's entries. It shows only chords that start with `Meta` and leaves out an action that has
none. The page has no Activities card, since KDOS ships no activities interface.

The tables below are the shortcuts KDOS adds or moves, and the KDE ones a newcomer reaches for
first.

### Applications and the command palette

| Key | Action | Whose |
|---|---|---|
| `Meta` | Kickoff | KDE's |
| `Meta+Space`, `Alt+Space`, `Alt+F2` | KRunner | `Meta+Space` is KDOS's; KDE's other two stay |
| `Meta+Return`, `Ctrl+Alt+T` | Konsole | `Meta+Return` is KDOS's |
| `Meta+E` | Dolphin | KDE's |
| `Meta+V` | The clipboard history | KDE's |
| `Meta+Shift+T` | Auto-tiling on or off | KDOS's |

### Terminal programs, one key each

Seven terminal programs each have a key of their own, so you can reach the program without looking
for its window. The key works like this:

- When the program has a window open, the key raises it.
- When it has none, the key opens one in Konsole.
- Pressed again from one of the program's windows, the key moves to the program's next window.

The Konsole window stays open after the program exits, so an error it printed stays readable. Until
you close that window, the key raises it and does not start the program again.

| Key | Program |
|---|---|
| `Meta+Shift+M` | `mc`, files |
| `Meta+Shift+E` | `aerc`, mail |
| `Meta+Shift+B` | `lynx`, the web |
| `Meta+Shift+U` | `rmpc`, music |
| `Meta+Shift+C` | `ikhal`, the calendar |
| `Meta+Shift+G` | `iamb`, chat |
| `Meta+Shift+W` | `micro`, the editor |

Only `lynx` is on every machine. `kdos update install` takes one name a command, so this loop
installs the other six; the `khal` package brings `ikhal`. `sudo` runs each command with
administrator rights:

```sh
for p in mc aerc rmpc khal iamb micro; do sudo kdos update install "$p"; done
```

Until a program is installed, its key opens a Konsole window titled after it, holding a shell.
Konsole prints a line saying it could not find the program, but the line is above the shell's
greeting, which scrolls it out of view.

The seven keys are KWin actions. The Shortcuts page lists them under KWin as **Raise or Open mc
(files)**, **Raise or Open aerc (mail)** and so on, and each can be changed there. The Shortcuts
page also lists a *program* **in a New Window** entry for each, such as **mc in a New Window**. That
entry opens a second window where the key would raise the one already open.

### Windows

| Key | Action |
|---|---|
| `Meta+Q`, `Alt+F4` | Close the window. `Meta+Q` is KDOS's; KDE gives it to the activity switcher, and KDOS ships no activities interface |
| `Alt+Tab`, `Alt+Shift+Tab` | Switch applications: one entry for each, its most recent window |
| `Meta+↑`, `Meta+↓`, `Meta+←`, `Meta+→` | Snap to the top, bottom, left or right half; twice towards a corner for a quarter |
| `Meta+PgUp`, `Meta+PgDown` | Maximize; minimize |
| `Meta+T` | The tile editor |
| `Alt+F3` | The window menu |
| `Meta+W`, `Meta+G` | The Overview; the desktop grid |
| `Meta+D` | Peek at the desktop |

### Workspaces

| Key | Action |
|---|---|
| `Ctrl+F1` … `Ctrl+F4` | Go to desktop 1 to 4. KDE also puts desktop 1 on `Meta+F1`, which KDOS gives to the key card |
| `Meta+Ctrl+←`, `Meta+Ctrl+→` | The desktop to the left or right |

### Notifications and session switches

| Key | Action |
|---|---|
| `Meta+Ctrl+Shift+N` | Night Light on or off, at once: on warms the screen now and all day, whatever schedule the Night Light page had; KDE leaves it without a chord, and this one is KDOS's |

Do Not Disturb, Night Light, staying awake and reduced motion can also be switched from a prompt
or from KRunner. Each is the same switch that Plasma's own applet or settings page shows:

```sh
kdos toggle                  # every switch and its state
kdos toggle dnd              # Do Not Disturb on or off
kdos toggle night-light on
kdos toggle stay-awake       # hold off sleep and the screen locker until switched off
kdos toggle reduced-motion   # every animation off
```

When `kdos toggle` is run from a key binding, it has no terminal to print to. It then says the new
state in a notification titled with the switch's name, such as *Night Light on*.

### Session, screen and media

| Key | Action |
|---|---|
| `Meta+L` | Lock the screen |
| `Ctrl+Alt+Del` | The logout screen: log out, restart, shut down, sleep |
| `Print` | Screenshot of the whole screen, with Spectacle |
| `Shift+Print`, `Meta+Shift+Print`, `Meta+Shift+S` | Screenshot of a rectangle you draw |
| `Alt+Print`, `Meta+Shift+R`, `Meta+R` | Record a rectangle to a video |
| `Meta+P` | Display configuration: extend, mirror or switch screens |
| Volume, brightness and media keys | Plasma's: the volume and brightness show an on-screen level, and the media keys drive whichever player is playing, `mpd` included |

Spectacle is KDE's screenshot program. `Print`, `Shift+Print` and `Alt+Print` are KDOS's bindings.
KDE's own defaults start Spectacle's window on `Print`, take the whole desktop on `Shift+Print`,
and give `Alt+Print` to nothing. Spectacle's window, opened from Kickoff, offers every other mode,
and `kdos-shot` takes the same shots from a prompt.

### Accessibility

| Key | Action |
|---|---|
| `Meta+Alt+S` | The Orca screen reader on or off, on the desktop and on the login screen |
| `Meta+=`, `Meta+-`, `Meta+0` | Zoom in, zoom out, back to actual size |

The rest is in [Accessibility](accessibility.md).

### Changing the bindings

To change a key, open System Settings → Keyboard → Shortcuts. The page lists every action with its
keys, KDOS's among them, and changes any of them. Resetting a row puts back the key it shipped
with. Your changes are kept in `~/.config/kglobalshortcutsrc`.

KDOS's own chords reach that file once. They are shipped in
`/usr/share/kdos/xdg/kglobalshortcutsrc`. As the session starts, a small step copies into your file
every KDOS chord that your file does not hold and that the step has not copied before. A chord you reset to KDE's default therefore stays
reset, and a chord you moved stays moved. The chords are copied, and not read in place, because
Plasma's shortcut daemon reads only your own file. It never reads the cascade of configuration
directories that other KDE settings follow.

The input-method switch is not a global shortcut. fcitx5, the input-method program, turns the
input method on and off on `Ctrl+Space` and cycles its input-method groups on `Meta+Alt+Space`.
That second chord is moved off `Meta+Space` so KRunner can have it. Keyboard layouts switch with
KWin's `Meta+Alt+K` (see [Input methods](administration.md#input-methods)).

## Notifications

A notification is a short message that pops up to tell you something happened. Plasma draws every
notification, keeps their history in the tray's bell and honours Do Not Disturb. A program in a box
notifies through the same service as a host program, and the notification names the program.

KDOS's own notifications carry the KDOS mark and stay in the history after their popup closes. They
come from `kdos notify` and `kdos remind`, the toggles, the notices below, a failed KRunner verb,
`kdos-shot`, `kdos share` and `kdos speech`. System Settings → Notifications lists them as **KDOS
Tools**, where they are configured like any application's.

KDOS posts a few notices of its own, through `kdos-notice`, a small program the session starts:

| Notice | Stays until dismissed |
|---|---|
| Programs or the desktop were updated and are still running the old version of a library or program, with Log Out for the desktop. Installing an application raises none | yes |
| Known vulnerabilities in installed packages, on an installed system: the live medium shows none, since an update installed there lasts only until the restart | yes |
| Applications chosen during the install that are not installed yet, with Open Discover, which lists them under *Selected during install* | yes |
| A device on this machine needs firmware that is not installed, naming the firmware package and the `kdos firmware sync` that installs it | yes |
| This version is running on trial after an update | no |
| The last update did not start, so the previous version is running | no |
| A program, boxed or not, was closed to free memory | no |

Plasma's own free-space notifier warns when a disk falls to 10% free, or to about 98 GiB free
on a disk larger than about a terabyte. From the warning you can open the disk in Filelight or in
Dolphin, or change the thresholds (Configure Warning…).

You can raise a notification yourself from a prompt or a script. `kdos notify "text"` raises one at
once (`make && kdos notify done`), and `kdos remind in 10m "tea"` one later.

## Files

Dolphin is the file manager: the program you browse, open, copy and delete files with. It is on
`Meta+E` and pinned to the panel.

Its **Places**, the list at the side of the window, hold:

- your home and its folders;
- the trash;
- network locations and removable devices as they appear;
- the KDOS **Library**, `library:/`.

The Library holds the offline material on this machine, each item with its size:

- Books: ZIM archives, the KDOS book, and *KDOS from Scratch* once `kdos-kfs` is installed;
- Maps;
- Models: language models, speech models and voices;
- Docsets;
- Courses.

Opening an item opens it with its program; a map opens Organic Maps. `kdos places` lists the Places
and `kdos places add DIR` adds one from a prompt.

Dolphin keeps its own defaults, which KDOS does not change:

- folders sort before files;
- every folder shows previews (pictures, documents and, through ffmpegthumbs, video frames);
- `F4` opens a Konsole panel in the folder.

Dolphin's right-click menu gains up to five KDOS actions. **Send with a Code Word** and **Verify**
are always there. Each of the other three appears once what it runs is installed:

| Action | Does |
|---|---|
| **Open in a throwaway box** | Offered on the file types a boxed application opens, once one is installed. Opens the file with the boxed application for its type, in a box made for that one file: no network, an empty home, no camera, nothing of the session's processes, and only the file itself, read-only. Whatever the application writes is destroyed with the box when it exits. For a document from somewhere you do not trust |
| **Send with a Code Word** | Sends the selected files or folders to another machine over one code word, with [`kdos share`](../04-programs/kdos-command.md#kdos-share), in a Konsole window that shows the code and its QR code |
| **Git Status Here** | On a folder: opens lazygit in Konsole there. Offered once `lazygit` is installed (`sudo kdos update install lazygit`) |
| **Verify** | On any file: checks it against a `.sha256`, `.sha512`, `SHA256SUMS` or `SHA512SUMS` beside it, and a `.kpack`'s or a package's KDOS signature, with [`kdos verify`](../04-programs/kdos-command.md#kdos-verify), and says in a notification whether it matched |
| **Transcribe** | On a local audio or video file: writes its speech as text beside it, with the local Whisper model. Offered only while `whisper-cli` and a model are installed, which the image carries neither of: `sudo kdos update install whisper.cpp` and `sudo kdos update install whisper-model-base-en` bring them |

Double-clicking a `.ktar` application set or a `.kpack` pack opens it in Discover, which installs it
offline (see [Carrying a set to another machine](applications.md#carrying-a-set-to-another-machine)).

Dragging something between two folders on one filesystem moves it without asking. Across
filesystems the Move/Copy/Link menu still opens. A filesystem here is one disk partition or
device.

### The trash

The trash holds deleted files until you empty it, so a file deleted by mistake can be put back.
Deleting in Dolphin moves the file to the trash, `~/.local/share/Trash`. That is the location the
freedesktop standard names, which every desktop and file manager shares. The same trash works from
a prompt:

```sh
kdos trash report.odt          # move a file to the trash
kdos trash --list              # what is in it
kdos trash --restore <name>    # put one back where it came from
kdos trash --empty             # delete everything in it
```

### Opening a file

Double-clicking a file opens it with its type's default application. The defaults are KDE's
applications unless a ported application is clearly better at the job:

- folders open in Dolphin;
- PDF opens in Okular;
- text opens in Kate;
- pictures open in Gwenview;
- music opens in Elisa;
- video opens in Haruna;
- web links open in Firefox ESR.

The installation medium carries all of them, and VLC, which Calligra plays sound through, takes
video when Haruna is removed. Three kinds of file depend on what you have installed:

- E-books open in Calibre's viewer once it is installed.
- Office documents open in LibreOffice once it is installed, and until then in Calligra, which the
  medium carries.
- Mail links open in Thunderbird once it is installed. Nothing on the medium handles them, so until
  then opening one shows a note naming the group to install.

The full table is in [Default applications](applications.md#default-applications).

You can change a default in three places:

- Right-click a file for **Open With** and *Other Application…*, where *Set as default app to open
  … files* makes the choice the default for that type.
- System Settings' Default Applications page sets the default for each role.
- System Settings' File Associations page sets it for one type.

Your choices are kept in `~/.config/mimeapps.list` and outrank the shipped ones.

A boxed application can open a file like any other. A link clicked inside a box opens on the host
through the desktop [portal](../06-reference/glossary.md#portal), the service a boxed application
asks when it needs the host to do something for it.

## The clipboard

The clipboard holds what you last copied, ready to paste. Klipper, in the tray and on `Meta+V`,
keeps a history of what was copied, text and images, and pastes any entry back.

Wayland, the display system the desktop runs on, keeps two things apart: the clipboard and the
primary selection (select to copy, middle-click to paste). Both work across native, boxed and
[Xwayland](../06-reference/glossary.md#xwayland) windows. `wl-copy` and `wl-paste` reach the
clipboard from a prompt.

## Locking, idle and power

This section covers what the machine does when you leave it alone, and how to lock it, put it to
sleep or switch it off yourself.

On mains power the screen dims after 5 minutes idle, locks after 10 and turns off after 15. The
lock has a 5-second grace, in which a key or a move unlocks without a password. On battery the
dimming and switching off come sooner, as Plasma's power settings ship them. The screen also locks
before every sleep, so a machine never wakes unlocked. `Meta+L` locks at once.

| Setting | Where |
|---|---|
| When the screen dims, turns off, and when the machine sleeps | System Settings → Power Management |
| When the screen locks, and the lock screen's wallpaper and clock | System Settings → Screen Locking |
| What the lid and the power button do | System Settings → Power Management, inside a session. A press of the power button shuts down: in a session, at the lock screen, at the login screen and on a console. Open applications are asked to close first, as with Shut Down in the menu: one with unsaved work asks to save it, KWin's notification offers **Cancel Logout**, and after 2 minutes the machine shuts down anyway, discarding the unsaved work. Holding it for a second in a session opens the logout screen instead. With nobody logged in, closing the lid suspends |
| The power profile: power saver, balanced, performance | The battery item in the tray. Each profile runs TLP's tuning for it, so TLP's own settings in `/etc/tlp.d` stay in force |

The lock screen and the login screen are drawn alike, in the accent.

A virtual machine and the live medium never lock by themselves, because KDOS puts a set of defaults
in front of its usual ones there. `Meta+L` and the lock before sleep still work. In a virtual
machine the screen does not dim or turn off either, and the machine does not go to sleep when idle
or when a lid closes.

`kdos toggle stay-awake` holds off sleep and the screen locker until it is switched off again. Use
it for a presentation or a long job. While it is on, the battery item lists it as what is blocking
sleep.

Log out, restart, shut down and sleep are on Kickoff's power buttons, `Ctrl+Alt+Del` and the lock
screen. The login screen offers sleep, restart and shut down. A Hibernate button joins them on a
machine whose disk swap is as large as its memory (see
[Known gaps](../06-reference/known-gaps.md#hibernation-needs-a-disk-swap-as-large-as-memory)). From a
prompt, `kdos-power suspend`, `kdos-power poweroff` and `kdos-power reboot` ask elogind, the login
manager, exactly as the buttons do.

## Displays

This section is for when you connect a second screen or want to change how a screen looks. On a
new machine with one screen there is nothing to set: the screen comes up at its preferred mode.

System Settings → Display & Monitor arranges the screens. It sets each one's resolution, refresh
rate, scale, rotation and colour profile, and which is the primary. `Meta+P` switches between
extending, mirroring and using one screen. Scale is set per screen, and may be a fraction.

From a prompt, `kscreen-doctor -o` lists the outputs, as it calls the screens, and
`kscreen-doctor output.HDMI-A-1.scale.1.5` changes one.

Night Light, which warms the colours in the evening, is on System Settings' Night Light page and
`Meta+Ctrl+Shift+N`.

## Removable media and devices

Plug in a stick, a disk or a phone and the Device Notifier in the tray offers to open it. Opening
it mounts it, as you, at `/run/media/<user>/<label>`. To mount a device is to make its files
appear in a folder. **Safely remove** unmounts it and powers it down.

Mounting, unlocking an encrypted stick and ejecting removable media need no password for the person
at the machine. An internal disk is the administrator's. It also mounts without a password for a
member of `wheel`, the administrators' group, who is at the machine. Anyone else is asked for an
administrator's password.

In a live session the medium the system is running from is not listed. It is in use for the whole
session and cannot be removed, and its files stay at `/mnt/iso`. The RAM root of the live session,
the top-level filesystem the live system runs on, is not listed as a device either.

An NTFS stick that Windows did not shut down cleanly, as Windows' fast startup leaves it, does not
open, not even read-only, until Windows shuts down fully or `sudo ntfsfix -d` clears its mark; see
[Known gaps](../06-reference/known-gaps.md#a-usb-stick-windows-left-in-use-opens-only-after-ntfsfix).

When a stick holds an application set (a `.ktar` file at its top level), a notification offers to
open it in Discover, KDE's software centre, which installs it offline.

Other jobs with disks and devices each have a program:

| Job | Program |
|---|---|
| Partition, format, resize, check | Partition Manager |
| Write a disk image to a stick | ISO Image Writer, the default for `.iso` files |
| A disk's health | Plasma's disk monitor notifies when a disk's SMART health fails, and Info Center shows each disk's report |
| An encrypted folder | Plasma Vaults, in the tray |
| A camera's photos | `camera:/` in Dolphin, or Gwenview's importer |
| A phone's files | KDE Connect over the network, or `mtp:/` in Dolphin over USB |

## Who is using the camera and microphone

The privacy lamps tell you when a program is listening, watching or recording the screen, and let
you stop it. They sit in the tray and light while something is capturing: one for the microphone,
one for the camera, one for the screen. Each names what is capturing and, for a boxed program, its
box: "Firefox in box www". A boxed program is named with its box whether it uses PipeWire directly,
the PulseAudio interface most programs record through, or the desktop portal that hands programs
the camera and the screen. Where two boxes run the same program under the same process number
inside each box, the lamp names the program with no box rather than guess.

- A click mutes every microphone capture, or stops every camera or screen capture that can be
  stopped.
- The middle button lists each capture with its own Mute or Stop.

While nothing captures, the lamps are out of sight.

The `kdos privacy` command does the same from a prompt:

```sh
kdos privacy                  # who has the microphone, the camera and the screen now
kdos privacy --watch --json   # one line now and one at every change
kdos privacy mute <id>        # mute one capture the list names; also unmute, stop
```

**How the lamps know.** PipeWire is the service that carries sound and video between programs and
devices, and the lamps watch it:

- The microphone is seen through PipeWire's streams.
- The screen is seen through PipeWire's streams too, as KWin's screencast streams, whether
  Spectacle or a program sharing the screen asked for them.
- The camera is seen through PipeWire's camera nodes and the holders of `/dev/video*`, the camera
  device files. A program that opens a camera device directly is therefore seen too.

The screen lamp does not light for the task manager's window thumbnails. KWin streams them to the
Plasma shell, and a stream the shell itself reads is not a screen capture. A screen recording, a
Spectacle capture or a portal screen share always lights the lamp. So does a program that merely
calls itself `plasmashell`, since the lamp only excuses a reader that is the system's own
`/usr/bin/plasmashell`, outside any box.

## When the desktop misbehaves

Start with `kdos doctor`. It checks the session's own pieces along with the rest of the machine,
and System Settings' Health page shows the same report. The session's pieces it checks are KWin,
the Plasma shell, the KDE portal, the session manager, the polkit agent, the password store, the
disk service and the update service.

Then find the symptom in this table:

| Symptom | What to do |
|---|---|
| The panel or the desktop is frozen or gone | A shell that stopped comes back by itself within a few seconds. One that is frozen: `kquitapp6 plasmashell; kstart plasmashell` from Konsole or KRunner (`kstart` detaches it, so closing the Konsole leaves it running), or log out and in. The panels are kept in `~/.config/plasma-org.kde.plasma.desktop-appletsrc` |
| The panels are not as you left them | `kdos desk undo` puts back the panels the last desk replaced; older layouts are under `~/.local/share/kdos/desk-backup/` |
| Windows tile when they should float | `kdos tiling off`, or `Meta+Shift+T` |
| A key does nothing | The key card, `Meta+F1`, shows what the key is bound to now; System Settings → Keyboard → Shortcuts changes it |
| The screen is black, or the session will not start | `Ctrl+Alt+F2` for the recovery console. The session's log is `~/.local/share/sddm/wayland-session.log`, the login screen's is `/var/log/sddm.log`, and the system log `/var/log/messages`, read with `sudo` |
| The look is wrong after an accent change | `kdos theme --audit` reports what does not match the palette; `kdos theme <accent>` repairs it |
| Phosphor mode left the screen hard to read | `kdos phosphor off`, from a prompt or KRunner |

When the session itself will not start, the login screen comes back, and the reason is in the
session log and in the system log. The session will not start without its session bus. To see
whether the bus is running, run `service --user status dbus` at the recovery console as the same
user. The pieces of a session and how they start are in
[The session](../03-architecture/session.md).

## See also

- [Theming](theming.md): the accents, Phosphor mode, fonts and the wallpaper
- [Applications](applications.md): Discover, boxes and the default applications
- [Administration](administration.md): networking, printers, users, updates and backups
- [Accessibility](accessibility.md): the screen reader, zoom and the keyboard aids
- [The window model](../03-architecture/window-model.md): placement, snapping, tiles and rules
- [KWin](../04-programs/kwin.md) and [The Plasma shell](../04-programs/plasma-shell.md): how KDOS
  configures them
- [The session](../03-architecture/session.md): what starts after the login

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 7.* Previous: [6. Installation](installation.md) · [Contents](../README.md) · Next: [8. Applications](applications.md)
