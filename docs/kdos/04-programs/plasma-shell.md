# The Plasma shell

`plasmashell` is the program that draws everything on a KDOS screen that is not a window: the
wallpaper, the panels, the Start menu, the system tray, the notifications and the on-screen
displays. Several other programs run beside it in your session, and this chapter covers them too:
KRunner, kded6 with KDOS's module, System Monitor's sensor daemon, and the Welcome Center. All of
these programs are KDE's. KRunner is the search box, and
[kded6](../06-reference/glossary.md#kded) is a background program that hosts small modules for the
session. A daemon is a program that runs in the background with no window of its own.

KDOS adds a small set of parts to them. Each one is a [port](../06-reference/glossary.md#port) (a
piece of software with its own build recipe) under `src/desktop/`:

- the three desks a person chooses between;
- two tray applets (an applet is a small widget on a panel, in the tray or on the desktop);
- a KRunner runner;
- a notifier;
- a kded module;
- a System Monitor plugin and page;
- the `library:/` folder;
- a file-manager action;
- the welcome tour.

This chapter is the reference for those additions. For each one it says what it shows, where it
reads from, what it runs and where its state is kept. Read it when you want to know where a part of
the KDOS desktop comes from, or when you are changing one. Other pages cover the neighbouring
subjects:

- Using the desktop is in [The desktop](../02-user-guide/desktop.md).
- The colours and fonts are in [Theming](../02-user-guide/theming.md).
- The session these programs run in, from the login to the logout, is in
  [The session](../03-architecture/session.md).

Three rules hold for every component here:

- **None of them is a second desktop.** Each is a plugin, package or program of the kind Plasma
  already loads, in the place Plasma looks for it.
- **None runs a shell.** Every command is an argument vector: a list of separate words handed
  straight to the program, with no command interpreter in between to split or expand them. A box
  name, a file name or a search therefore reaches the program it is meant for as one argument.
- **None reaches the network unasked.** What a component shows comes from files and programs on
  the machine.

## The desks

A [desk](../06-reference/glossary.md#desk) is the arrangement of panels on every screen. The desk
you choose decides which panels each screen has and what sits on them. KDOS ships three. Each is
a Plasma layout template (a package holding a script that lays out panels) under
`/usr/share/plasma/layout-templates/`, and all three come from the `kdos-plasma-look` port:

| Desk | Template | Panels on each screen |
|---|---|---|
| KDOS, the default | `org.kdos.desk.kdos` | One opaque bottom panel, not floating: Start (the KDOS mark and the word Start), the virtual desktops, the pinned applications, three meters (processor, memory, network), the system tray, the clock and Show Desktop |
| Dock | `org.kdos.desk.dock` | A top bar with Start (the mark alone), the focused window's application menu, the tray and the clock; and a floating dock, centred, as long as its contents, that moves out of a window's way, with the pinned applications and Show Desktop |
| Tiling | `org.kdos.desk.tiling` | One thin top bar: Start (the mark alone), the desktops by name without window outlines, which would cover the names, the window list, the processor and memory as text, the tray and the clock; and automatic tiling turned on |

**The pinned applications** are Konsole, Dolphin, Firefox ESR and Kate. Each desk's layout script
names them itself.

A second list names the same four. A new account's `~/.config/kdos/favorites` is the list of
[boxes](../06-reference/glossary.md#box) (the containers that boxed applications run in) started
ahead of time ("warmed") at login, and the first words of its lines are those four applications.
A pinned application that runs in a box therefore opens quickly on a fresh account.
`testing/lnfcheck.py` keeps the two lists in step. They stay separate afterwards: pinning or
unpinning in the panel changes no line of `favorites`, and editing `favorites` changes no pin.

**The clock's font.** No desk sets the clock's font. The Digital Clock applet's own font fits the
panel's height and the font in force, so the clock grows with the display scale and with a larger
font size. A fixed font would be sized against the screen's pixel density and stay the same size at
200%.

**The system tray.** Every desk configures the system tray the same way:

- It hides plasma-pa's microphone item, because the [privacy lamps](#privacy-lamps) show the
  microphone and also name the box.
- It keeps Plasma's camera indicator off, because the privacy lamps show the camera and name the
  box too.
- It hides Plasma's Input Method item, because fcitx5's own status item is the tray's one entry
  for input methods.
- It leaves out Merkuro's contacts widget, a tray applet that is on by default and whose loading
  starts the Akonadi PIM service and its agents in every session.

The tray turns on any default-on applet it has not seen before. The layout script therefore takes
both kept-off applets, the camera indicator and Merkuro's widget, out of the tray's `extraItems`
and writes them into `knownItems`, where the tray never turns them on later. You can still turn
any of them on from the tray's settings. The KDOS desk also adds the input-method panel when the
session's language is one of those KDE adds it for.

**How the KDOS desk fits a narrow screen.** A Plasma panel neither wraps nor scrolls. It gives
every applet its preferred width first, and then shares the room left over among the applets that
stretch to fill it.

A KDOS Meters strip prefers its width without sparklines (the small history graphs) and stretches
to its full width with them. The task manager's launchers are therefore whole before any meter
draws a sparkline. When room runs short, the panel gives things up in this order:

1. The sparklines go first.
2. Then the task manager's launchers narrow, while every figure stays whole.
3. Whatever still does not fit is cut off at the screen's edge, the clock and Show Desktop first.

Widths are measured in *grid units*, Plasma's unit of layout, about 18 logical pixels at the
default font. Everything on the KDOS desk except the task manager is about 64 grid units wide. The
network meter is 11 of them. Each task takes about 3, so the four pinned applications bring the
desk to about 76.

The layout script reads the screen's logical width when it lays the panel out, and drops parts of
the desk to fit:

| Screen width when the desk is laid out | What the KDOS desk leaves out |
|---|---|
| 78 grid units or more (about 1,400 logical pixels) | Nothing |
| Under 78 | Start's label and the network meter |
| Under 64 (about 1,150 logical pixels) | The pager (virtual desktops) as well |
| Under 50 (about 900 logical pixels) | Nothing more gives way; the Dock or Tiling desk is the one that fits |

A later change of scale, resolution or font size does not lay the panel out again. Run
`kdos desk kdos` to lay it out for the new width.

The network meter is the one part that also adjusts while the session runs:

- The script sets the meter's face's `stepOutBelow` to 82 grid units. That is the desk's width
  with six tasks (about 1,480 logical pixels).
- The face draws the meter one pixel wide whenever the panel is narrower than that.
- The face reads the setting again from the applet's configuration at every resize, a change of
  display scale included. A desk laid out in the running session therefore steps the meter out at
  the next change of panel width.
- On a screen between 78 and 82 grid units wide the meter is laid out and stays stepped out, so up
  to six tasks keep their full size.

### How a desk is laid out

This section explains which script draws your panels and how KDOS remembers the desk you chose. It
matters when you change a desk template or want to know why a desk came back after a theme change.

Every KDOS [global theme](../06-reference/glossary.md#global-theme) (a Plasma package that applies
a colour scheme, a style, a wallpaper and more together) carries one layout script,
`contents/layouts/org.kde.plasma.desktop-layout.js`. Plasma runs it at a new account's first login
and whenever the Global Theme page is told to apply "Desktop and window layout".

The script lays out the desk named by `[Desk] Layout` in `kdosrc` (`kdos`, `dock` or `tiling`;
anything else is the KDOS desk) and never a fixed one. Applying any accent's global theme
therefore gives back the same panels. If the desk's template is missing, the script lays out
Plasma's default panel, so a screen is never left without one. Each desk template records the time
it ran in `[Desk] LaidOut`.

Which desk is wanted is kept in two places:

- The installer writes the machine's choice into `/etc/xdg/kdosrc`.
- `kdos desk` writes the person's own choice into `~/.config/kdosrc`, which wins.

**Changing the desk in a running session.** `kdos desk kdos|dock|tiling` lays a desk out through
plasmashell's own scripting. Laying a desk out removes every panel, so the command first copies
the applets file, `~/.config/plasma-org.kde.plasma.desktop-appletsrc`, to two places:

- the undo set, which `kdos desk undo` puts back;
- a dated backup under `~/.local/share/kdos/desk-backup/`, which nothing ever removes. The
  backup's path is the last line the command prints.

The command is described in [The kdos command](kdos-command.md).

**Knowing whether a person changed the panels.** The welcome tour warns before it lays a desk over
a person's own arrangement. It can do that because `kdos desk` keeps a digest, a short fingerprint
computed from how the panels are set up.

After laying a desk out, `kdos desk` asks plasmashell, read-only, for three things:

- each panel's location and alignment;
- the plugins of its applets, in order;
- the settings every desk writes into them (Start's icon and label, the task manager's launchers
  and each meter's face).

It records a digest of that in `[Desk] LaidOutPanels`. `kdos desk status --json` asks again and
compares. These count as changed by hand:

- a panel added, moved or removed;
- an applet added, removed or reordered;
- one of those settings changed.

The state Plasma saves into the applets file for itself, such as a popup's size, does not count.

The digest is taken straight after the template runs, before the applets load and store their
settings again. It may therefore include only values an applet writes back unchanged:

- the task manager's launcher list, serialised from its URLs (an `applications:` URL is kept
  whether its desktop file exists or not);
- the meter's face id.

A key that an applet rewrites in another form would make every untouched desk read as edited.

A desk that the first login laid out has no digest yet. The first `status` in a session records
the panels as they are. The exception is a desk that has already lost its settings. A Start
without its icon, a task manager without launchers or a meter without a face is no applet a desk
laid out, so that desk is not recorded and reads as edited until a desk is laid out again.

plasma-workspace's `migrate-calendar-plugins` upgrade step would cause exactly that loss. Run at a
first login, it empties and rewrites the applets file in the same second as the first layout. A
plasmashell that reads the emptied file and saves over it keeps the panels but loses those
settings for good. `/usr/share/kdos/xdg/kconf_updaterc` therefore records the step as done for
every account (see [How the KDOS chords reach a person](kwin.md#how-the-kdos-chords-reach-a-person)).

**Desks and tiling.** [KWin](../06-reference/glossary.md#kwin) is the program that places and
draws the windows, and its auto-tiler arranges them without being asked. The tiling desk turns
KWin's auto-tiler on and the other two turn it off, so a desk is a whole arrangement and not half
of one (see [Tiling](kwin.md#tiling)). The tiling template writes the KWin key itself, which KWin
reads at its next start. `kdos desk tiling` also turns auto-tiling on at once, as `kdos tiling on`
does.

**Two requirements on a desk template.** A desk template must be in the `panel` containment
category, because Plasma finds templates only through it. It must also carry `"NoDisplay": true`,
or Add Panel would list it. The build refuses a desk missing either.

## The Start menu

Start is the button that opens the application menu. On KDOS it is Plasma's Kickoff.

The desks set its icon to `start-here-kdos` and, on the KDOS desk, its label to Start. They give
it five favourites: the web browser, Konsole, Dolphin, System Settings and Discover.

A setup script in every global theme, `plasmoidsetupscripts/org.kde.plasma.kickoff.js`, gives any
Kickoff added later the same mark and label. One added by hand from Add Widgets therefore does not
show KDE's logo instead.

Boxed applications are in the menu like any other. `kdos-appbox` writes a launcher for each,
`app.<id>.desktop`, and runs `kbuildsycoca6`, the KDE tool that rebuilds the cache of installed
launchers (see [kdos-appbox](kdos-appbox.md)). The menu's Library category lists the offline
library's items ([below](#the-library-as-a-folder)).

## The system tray

The system tray is the row of small status icons on a panel. The tray is Plasma's, with KDE's
applets for networks, Bluetooth, audio, batteries, removable devices, the clipboard, notifications
and updates. KDOS adds two applets and configures one.

### Privacy lamps

The privacy lamps tell you when something is using your microphone, your camera or your screen,
and which program it is.

`plasmoid-kdos-privacy`, the applet `org.kdos.privacy`, shows three lamps (microphone, camera and
screen). Each lamp shows only while something is capturing it, and names what is: "Firefox in box
www".

| Action | Does |
|---|---|
| Click a lamp | Mutes every microphone capture, or unmutes them when all already are; stops every camera or screen capture that can be stopped |
| Middle click, or Show What Is Capturing in its menu | Opens the list, with a Mute or Stop button for each capture |
| Hover | A tooltip naming every capture, while the list is closed |

While nothing is capturing, the applet is passive and the tray hides it. It is enabled by default
in its notification-area category, which puts it in every tray without a layout having to name
it. In the tray the popup's own header carries the title. The list draws a title of its own only
when the applet sits on a panel or the desktop.

**Where the lamps get their facts.** The applet runs `kdos privacy --watch --json` and keeps it
running, starting it again if it exits. It never polls, which means it never asks again on a
timer. The watcher prints one line of JSON (a plain-text data format) at once and another each
time a capture starts, stops or is muted. It looks at:

| Lamp | Source |
|---|---|
| Microphone | PipeWire's audio capture streams |
| Camera | The processes holding a `/dev/video*` node open, and PipeWire's camera nodes |
| Screen | KWin's screencast streams in PipeWire, whether Spectacle or the desktop portal asked for them |

PipeWire is the server that carries audio and video between programs.

A capturing process is found by its pid on the host. In a box with a PID namespace of its own, the
pid a client gives PipeWire is its pid inside the box, so the watcher takes the pid the server read
from the client's socket where that pid is the client's own. It is not for a PulseAudio client,
which reaches PipeWire through `pipewire-pulse` and so carries that pid, nor for a camera or screen
client the desktop portal opened, which carries the portal's, nor where the process it names cannot
be inspected. For those the client's own pid is translated out of the box's namespace. A capture
that matches no process, or two, is listed with no box. The rule is in
[kdos privacy: Who is named](kdos-command.md#kdos-privacy).

Each capturing process is matched to its box in one of two ways:

- by an `app-kdos-<box>-<n>.scope` in its cgroup path (a cgroup is a named set of processes that
  the kernel accounts for together; a scope is the cgroup made for one running box, and `<n>` is
  the time it was made, in seconds);
- where it has none, by the `KDOS_BOX=<box>` in its environment, when it runs in a mount namespace
  other than the session's. A mount namespace is a process's own view of the mounted filesystems.
  A Chromium or Electron process, which writes its process title over its environment, takes the
  box of another process in its mount namespace that carries the variable.

`kdos-appbox` sets that variable in every box's container and podman, the container engine,
passes it to every launch, so a store box and a pack box are named alike. The namespace test keeps
a host program that merely inherited the variable from a `kdos-box enter` shell from being counted
as the box's.

**What is not a capture.** The task manager's window thumbnails are KWin screencast streams too,
read by plasmashell. They are left out, so hovering a task lights no lamp.

A reader counts as the shell only by what the PipeWire server itself records, never by a name a
client gives itself. Its PipeWire client must carry a `pipewire.sec.pid` (which the server takes
from the socket's peer credentials) whose running executable is the same file as
`/usr/bin/plasmashell`, in no box. All of these are listed as captures:

- a reader that only calls itself plasmashell;
- a box's own plasmashell;
- a reader whose process cannot be inspected.

Every other video source with an active link, KWin's own screencast source among them, is listed
whoever reads it.

**Acting on a capture.** Mute and Stop run `kdos privacy mute|unmute|stop <id>` for a capture the
watcher listed, and offer only what the watcher says can be done.

**Limits.** A line of a format version the applet does not know is ignored, so a newer watcher
leaves the lamps dark rather than wrong. A camera that is captured without PipeWire and without
opening a `/dev/video*` node is not seen.

### Getting Started

Getting Started is a short list of things to set up on a new machine, with a button beside each
that opens the right place.

`plasmoid-kdos-checklist` is that first-run checklist. It is a tray entry, and also the QML module
`org.kdos.checklist` that the welcome tour's Getting Started page shows. (QML is the language Qt
programs describe their interfaces in.) Its items, and what each item's button opens:

| Item | Opens |
|---|---|
| Set up a backup | System Settings' Backups page |
| Pair your phone (optional) | KDE Connect |
| Add a language | System Settings' Region & Language page |
| Create your first box | System Settings' [Boxes](kdos-settings.md#boxes) page |
| Check firmware | Discover's updates |
| Confirm disk encryption | The security chapter of this book, in the browser |

Which items apply to this machine, and whether each is done or dismissed, comes from
`kdos checklist --json`, called the probe below. The probe leaves out an item whose part of the
system is not installed or that cannot be done here, such as disk encryption on the live medium,
whose root is no disk. The live medium is KDOS started from the installation medium, without
being installed.

Each item's words and the program its button opens are kept in the module, keyed by the item's
id. They are never taken from the probe's output, so nothing the probe prints is ever run.

- The probe runs every five seconds while an item is still to do, so creating a box ticks its row
  within that time. Once every item is done or dismissed it stops, and the tray entry hides itself.
- Not Now runs `kdos checklist dismiss <id>`; Show Dismissed Items runs `kdos checklist restore`.
- Above the rows a line reads "4 of 5 left to do.", or "Everything on the list is done."

The list is built to work with the keyboard and a screen reader. Each row's mark is a read-only
check box named after the item, and it takes the keyboard first in its row. A screen reader
therefore says the item and whether it is done before its buttons, and a done row, which has no
buttons, can still be reached.

In the tray the popup's own header carries the applet's title. The applet draws its own heading
only on a panel or the desktop. In its popup the list sits a large spacing in from the frame on
every side, and a list taller than the popup scrolls with a scroll bar, and narrows so no row runs
under it.

### Updates

Discover's notifier is the tray's update icon. KDOS's plugin for it reports a system update, the
known vulnerabilities it closes and a slot waiting for a restart. A slot here is one of the two
copies of the system that an installed machine with A/B slots can start from. The plugin never
applies anything. It is described in [Discover](discover.md#the-update-notifier).

## KRunner and the KDOS runner

KRunner is Plasma's search box. You type a few letters and it lists what matches. It is the search
Alt+Space, Meta+Space, Alt+F2 and the Search key open, and the search field of Kickoff and
Overview. Each source of answers is called a runner.

`kdos-runner` adds two runners to it. Some facts about how it is built:

- It is KDOS's own C, linked to basu and SQLite and to nothing from Qt. basu is the library KDOS
  programs use to talk on D-Bus, the message bus that programs on one machine use to call each
  other.
- It speaks KRunner's D-Bus runner interface, `org.kde.krunner1`, under the bus name
  `io.kdos.Runner`.
- Two files in `/usr/share/krunner/dbusplugins/` declare it to KRunner.
- `io.kdos.Runner.service` lets the session bus (the D-Bus bus of one login session) start it at
  the first query. It exits after ten minutes without a call.

### The palette

The palette is where you type KDOS commands without opening a terminal. It is the runner `kdos`
(object `/runner`), the KDOS command palette. It offers:

| Type | Example | Runs |
|---|---|---|
| A `kdos` verb, with its arguments filled in | `accent amber`, `accent next`, `accent prev`, `phosphor on`, `tiling off`, `desk dock`, `night light`, `reduced motion`, `update check`, `doctor`, `box stop www`, `why /etc/fstab` | `kdos …` (`night light` is `kdos toggle night-light`) or `kdos-box …` |
| A search in Discover | `install gimp` offers "Find “gimp” in Discover" | `plasma-discover --search <words>` |
| A favourite, by its two letters | `FF` | the line of `~/.config/kdos/favorites` that carries `code=FF` |
| A route of `/etc/kdos/menu.conf` | the words of its name, or `route:<name>` exactly; the row reads *Set up network* over `route:setup.network` | the route's program |
| A pack or `.ktar` set on the boot medium | `install gimp` offers `app.gimp (on medium)` | Discover with `--local-filename`, under the `medium` origin |
| The library alone | `lib photosynthesis` | nothing; KRunner opens again on the words with `kdos-library` alone (see [The library](#the-library)) |
| The current shortcuts | `keys <words>` | nothing; the rows show the chords as KGlobalAccel holds them now |
| A question for the local model | `ask what does a box grant?` | nothing; Enter copies the answer (see [Ask](#ask)) |
| A KDOS settings page, by its whole title | `KDOS Look`, `kdos look`; not `kdos lo` | `systemsettings kcm_kdos_look` |

Some of these words have glossary entries: a [route](../06-reference/glossary.md#route) is a
stable name for a place in the system, and a [pack](../06-reference/glossary.md#pack) is one
application, runtime, base or dataset as a single signed file.

**How a verb's values are listed.** A verb with a value lists its values in their own order. Each
row ranks a little below the one before it, and never into the tier below its own. The tiers are
an exact value, a prefix, and a value not typed yet.

KRunner shows a runner's first eight rows. Bare `accent` therefore shows the next and the previous
accent, then the first six accents in the boot menu's order: Phosphor, Amber, Ice, Bone, Norton
and Borland. Perfect and Paper appear once a letter narrows the list (`accent p`). `desk` lists
the KDOS, Dock and Tiling desks ("Lay the desktop out as the Dock desk").

**`install` on the live medium.** On the live medium, where
`/usr/share/applications/kdos-installer.desktop` is installed, `install` followed by one word that
is a prefix of `kdos` (`install kdos`, `install KD`) answers nothing. The Applications entry
Install KDOS is then first, and Enter starts the installer. Such a word offers no Discover search
there until it stops being a prefix of `kdos`. On an installed system `install
kdos` searches Discover like any other words.

**The palette ranks first.** KRunner sorts its favourite runners' categories above every other
category, whatever a row's relevance. `/usr/share/kdos/xdg/krunnerrc` names `kdos` first in
`[Plugins][Favorites] plugins`, ahead of KRunner's own sessions, power, applications and System
Settings runners. Two rules follow from that:

- A pack on the boot medium answers only after `install`. A bare `gimp` would otherwise put the
  medium's pack above the installed GIMP.
- A KDOS settings page is a palette row only for its whole title, matched in any letter case
  against the `Name` of each installed `/usr/share/applications/kcm_kdos_*.desktop`. Without that
  row, `KDOS Look` + Enter would open The KDOS Book, because the Applications runner, ranked above
  System Settings, accepts each word of a name with one letter wrong. The same page then shows
  again under System Settings. Anything less than the whole title is left to System Settings' own
  runner, which finds the pages by their names and the `X-KDE-Keywords` of their metadata
  (`previous version` finds [System Versions](kdos-settings.md#system-versions)).

**How a row runs.**

- A verb that prints its answer (`update check`, `doctor`, `why`) opens in Konsole with `--hold`,
  so the window stays open to be read.
- `box enter` runs `kdos-box enter <box> --window`, the box's own Konsole window in its accent
  profile.
- A verb run in the background is watched by a detached process. If the verb fails, it posts a
  notification titled "Failed: " and the row's text ("Failed: Phosphor mode on"), with the end of
  the verb's error output, or "It stopped with status N.", as its body. A refused `kdos theme` is
  therefore never silent and never looks as if it worked.

The programs a row may start are `kdos`, `kdos-box`, `kstart`, `systemsettings`,
`plasma-discover`, `konsole`, `man`, `zeal` and `xdg-open`. None is a dependency of the runner,
and a missing one fails only the rows that need it.

### The library

The library runner searches the reading material stored on the machine, so you can look something
up with no network. It is the runner `kdos-library` (object `/library`), and these are the parts
of the offline library it searches:

| Source | Opened by |
|---|---|
| The headings of this book under `/usr/share/doc`, and of *KDOS from Scratch* once `sudo kdos update install kdos-kfs` has put it there; each subtitled with its chapter and book (*Administration · KDOS book*; a chapter's own title reads *KDOS book* alone) | The browser, at the heading's anchor |
| The `kdos*` manual pages | `man` in Konsole |
| The entries of every Zeal docset | Zeal |
| A typed coordinate, such as `51.5, -0.12` ("Show 51.50000, -0.12000 on the map") | `xdg-open` on a `geo:` link, which opens the map program registered for it |
| Title suggestions from every ZIM archive `kiwix-serve` serves on `127.0.0.1:8080` | The browser |
| Resources from Kolibri on `127.0.0.1:8081` | The browser |

`127.0.0.1` is the loopback address, which reaches only programs on the same machine. A ZIM
archive is a website packed into one file for reading offline, a docset is a set of programming
documentation that Zeal browses offline, and Kolibri is a server of offline learning material.

Place names are not searched, because neither Organic Maps nor Marble has an offline index another
program can query.

**Where the library's rows rank.** The library's rows rank below everything else, except a typed
coordinate, whose one row is placed in a high category. `kdos-library` is not among krunnerrc's
favourites. For the whole title of a KDOS settings page its rows rank at most 0.42, below the
palette's row for that page.

**Telling like-named rows apart.** KRunner shows a row's subtitle only on the selected row, so
titles that would look alike are made distinct in the title itself:

- A library row that reads a settings page's name is always titled `<name> in <source>`, the
  source being its subtitle up to the ` · `, such as *KDOS Look in KDOS book*.
- A row whose title another row of the same answer shares is titled the same way. A heading such
  as *The firewall* recurs across chapters, so it reads *The firewall in Administration* and *The
  firewall in The security model*. A title no other row shares stays bare.
- Two headings of one name in one chapter both read `<title> in <chapter>`, the chapter being the
  finest source a row carries; each still opens its own place at its anchor.

**Searching the library alone.** The palette's `lib <words>` asks the library alone. Its row calls
KRunner's `querySingleRunner` with `kdos-library` and the words, so KRunner opens again showing
only the library's rows.

**The book index.** The book index is built in a child process once per install of `kdos-doc` or
`kdos-kfs` and kept in `~/.cache/kdos/runner-books`. Until it is written the library answers
without the books.

### Ask

`ask <question>` in the palette asks the language model this machine serves. Nothing is sent to
another computer.

`llama-server` listens on `127.0.0.1:8082` once a language-model pack has put a `.gguf` model
under `/usr/share/llama.cpp/models` (see
[The local servers](../03-architecture/boot-and-init.md#the-local-servers)). The runner talks to
it there and nowhere else: the address is loopback in the runner's code and only the port can
change.

A question takes two requests:

1. The runner asks `/v1/models` for the model to name: one already loaded, or else the first
   offered. It has to name one, since the server runs in router mode and refuses a request that
   names none.
2. It sends the question to `/v1/chat/completions` with a short instruction to answer in at most
   three sentences and a cap of 256 tokens. A token is the unit a language model counts text in.

The question is sent once the typing stops: 600 ms after the last keystroke with no newer
question. A newer question drops the one in flight.

What the row shows:

- The answer is one row at the top, on several lines, with the model's name under it. Enter or its
  **Copy the answer** action puts it on the clipboard through Klipper, Plasma's clipboard manager.
- A reasoning model's `<think>` block is left out.
- A server that is not listening gives the row "No local model: install a language-model pack", on
  as many lines as it needs and with nothing under it, so KRunner never elides the advice.
- An error gives the server's own message.

The exchange has 30 seconds. KRunner stops waiting for a runner's answer after 25, so by 20 the row
reads "Still answering" and the exchange runs on. Enter on that row opens KRunner on the same
question, and an answer that arrived in the meantime, kept for ten minutes, is shown at once. A
timed-out or failed question is asked again the same way.

### Timing

KRunner sends a match request on every keystroke, so the runner must answer fast:

- The palette answers from memory, parsing each file again only when its identity (device, inode,
  size, modification time) changes. The tests hold every palette match under 50 ms.
- The library's two servers (Kiwix and Kolibri) are asked over loopback without blocking, and the
  library's match is answered when both have answered or 250 ms have passed, whichever is first.
  A slow server delays the library's rows and never the palette's.
- An `ask` holds only its own match, the same way.

A match stays valid for ten seconds after KRunner's teardown, the message that says a search is
over. On Wayland, the display protocol the KDOS desktop runs on, KRunner sends the run request
only once KWin has given it an activation token, which lets the program it starts take the focus.
The teardown, which KRunner sends without waiting, can therefore arrive first.

The runner ids `kdos` and `kdos-library` are an interface: `kdos menu` and the tests query one
runner by id, and renaming either breaks every caller.

## Notifications

A notification is the small message that pops up in a corner of the screen. Plasma draws every
notification, keeps their history and honours Do Not Disturb. `org.freedesktop.Notifications`,
the D-Bus name programs post notifications to, is plasmashell's; `kdos notify` posts through it
(see [The kdos command](kdos-command.md)).

KDOS's own notifications carry the hint `x-kde-appname=kdos`. They are:

- `kdos notify`;
- every caller of `libkbase`'s `kb_notify()` (`kdos remind`, the toggles, `kdos verify --notify`,
  `kdos speech`, `kdos-shot`, `kdos-share`);
- every kdos-notice notice;
- the runner's failure notice.

The hint names `/usr/share/knotifications6/kdos.notifyrc`, which `kdos-tools` installs. Because of
it these notifications show the `start-here-kdos` mark and a Configure button, are listed as "KDOS
Tools" on the Notifications page, and stay in the history. A notification that names no notifyrc
and no shown application entry falls under plasma-workspace's "other applications", which its
`/etc/xdg/plasmanotifyrc` keeps out of the history.

### kdos-notice

`kdos-notice` tells the person at the session what the system knows and they do not: that programs
were updated, that an update did not start, that firmware is missing.

It is KDOS's own C, a client of `org.freedesktop.Notifications` linked to basu.
`/usr/share/kdos/xdg/autostart/kdos-notice.desktop` starts it in every Plasma session.

| Notice | From | Stays until dismissed |
|---|---|---|
| "Firefox ESR and Konsole were updated", or "The desktop was updated" with Log Out | `kdos restarts --json` | yes |
| "3 known vulnerabilities in installed packages", on an installed system only | `kdos cve --json` | yes |
| "Running KDOS 0.3.1 on trial" | `kdos-bootctl status --json` | no |
| "Your last update didn't start" | `kdos-bootctl status --json` | no |
| "firefox-esr in the box www was closed to free memory" | `status` on `/run/kdos-oomd.sock` | no |
| "Software chosen during install is not installed yet", with the command that installs it (described after this table) | `/var/lib/kdos/apps-pending` and `/var/lib/kdos/groups-pending`, which the installer writes, and `/ports/groups` for the titles and to tell a group from a port | yes |
| "This computer's hardware needs firmware-nvidia", with the device in the body and Install | `kdos firmware sync --dry-run --json` | yes |
| "Put the holiday look away?", with Put Away, which runs `kdos season off`; asked once a year, on 7 January or a later day before December, and only while the look is on | `kdos season status --json` | yes |

**The software-still-to-install notice.** The installer records two kinds of choice it did not
install:

- boxed applications, which Discover lists under "Selected during install" and installs from
  there;
- native groups of programs, and single programs (ports an answer file named alone), which wait
  for a binary host (a server of prebuilt packages) to answer.

The notice covers both:

- Each native group is named by its title in `/ports/groups`, or by its id, quoted, when the tree
  gives it no title: "KDE wallpapers and the Oxygen theme was chosen during the install and is not
  installed yet. Once a binary host answers, run:", followed by
  `sudo kdos update install --pending` alone on the next line, so no line wrap splits the command.
  An account outside `wheel`, which cannot use sudo, is shown
  `su -c 'kdos update install --pending'` instead. The line before the command is kept short
  enough not to wrap.
- A group named by its id is quoted with its hyphens made non-breaking, so the popup does not
  break the id across lines: "The KDOS application group “my‑tools” was chosen during the install
  and is not installed yet."
- A name `/ports/groups` has no `group` line for is a port, which `kdos update install --pending`
  installs as one. It is called a program, never a group, and named by its id, quoted the same
  way: "The program “gimp” was chosen during the install and is not installed yet." A count says
  "2 programs wait.", or "3 application groups and programs" when both wait. With no
  `/ports/groups` at all nothing tells the two apart, and every name is read as a group.
- Several groups alone read as a count ("2 KDOS application groups wait."), the command, "They
  are:" and each title on a line of its own, since a title may itself hold a comma or an "and".
- Boxed selections alone are counted ("3 selections are waiting: Discover lists them under
  Selected during install, and installs them from there.").
- With both waiting, the groups and the command come first and the boxed applications follow as
  the last line ("1 boxed app also waits in Discover.", or "2 boxed apps also wait in
  Discover."). Several groups then take the header "2 KDOS application groups:" with one title
  on each line.

The wording is true whether the medium named no binary host and only recorded the groups, or the
install tried and the binary host did not answer.

The body is laid out so that the command stays visible without scrolling:

- Plasma's popup shows the first eight lines of a body and scrolls the rest.
- The notice counts each line at 38 characters, the narrow end of the 38 to 41 that the popup's
  font holds on a 1920x1080 session, and measures each piece of text by the lines it takes once
  wrapped.
- The command (and, with both kinds waiting, the boxed-application line) is kept above the
  scroll. When the titles would push them down, as many titles as fit are listed and then "and 3
  more", or only the count if not even one fits.
- Groups alone always list every title, because this notice is the one place on the desktop that
  names them.

The notice offers Open Discover, and carries Discover's icon, only when a boxed selection waits.
When only groups wait it carries the software-install icon.

**When a notice is posted.** A notice is posted once per change of what it is about. Each kind
reduces its facts to a key, and posts only when the key differs from the last one posted:

| Notice | Its key |
|---|---|
| Updated programs | The set of processes running replaced code (a process still running a program that was removed, not replaced, is left out) |
| Vulnerabilities | The set of findings: each port, its version and its whole CVE list |
| Trial | The boot and its slot |
| Failed update | The failed slot |
| Software still to install | The installer's pending selections and groups |
| Firmware | The firmware ports named |

`$XDG_STATE_HOME/kdos/notice` keeps the keys across logins (`$XDG_STATE_HOME` is `~/.local/state`
unless the variable is set to another directory), with these results:

- The same vulnerability list is not announced at every login, and a changed one replaces the old
  notification.
- A notice whose state ends is withdrawn.
- A command that does not answer changes nothing.
- The file is read when kdos-notice starts, so deleting it announces everything once more at the
  next login.

**No vulnerability notice on the live medium.** The live medium's findings are the image's, an
update installed there lasts until the machine restarts, and every boot would open with the same
notice. kdos-notice therefore does not ask `kdos cve` when `/` is an overlay, the test
`kdos-bootctl`, Discover and the session's `kdos_session_live` make of `/proc/mounts`, and
withdraws a vulnerability notice that is still up. Every other notice is posted there as on an
installed system, which keeps the vulnerability notice. `kdos cve` itself still answers on the live
medium.

**When it looks.** Nothing polls a command. kdos-notice waits to be told that something changed.
For files it uses inotify, the kernel facility that tells a program when a file or directory
changes. These are the moments it looks:

- An inotify watch on `/var/lib/kpkg/db` (which sees a package entry written, truncated, created,
  moved in or deleted) and on `/var/lib/kdos/update.json` asks `kdos restarts`, `kdos cve` (not on the live
  medium) and `kdos firmware sync --dry-run`, and re-reads the installer's `apps-pending` and `groups-pending`,
  ten seconds after the last change. The firmware and pending-software notices are therefore
  withdrawn once what they name is installed.
- A watch on `/run/kdos/bootstate.json` asks `kdos-bootctl`.
- A watch on `apps-pending` and `groups-pending` re-reads them a second after either changes, so
  the pending-software notice is withdrawn once `kdos app install --pending` empties the file,
  which touches neither the package database nor `update.json`, or once the file is removed by
  hand. Emptying counts however it is done: the command truncates the file in place, which opens
  nothing, so the watch takes a change to a file's length as a change as well as a closed write.
- kdos-oomd's kill count is the one thing read on a timer: one line every ten seconds.
- Everything is looked at twenty seconds after login, every six hours, and two seconds after a new
  owner takes `org.freedesktop.Notifications`. At that last point the notices still waiting for a
  person are posted again, because a restarted plasmashell has lost them.

**What the buttons do.** Each action is a fixed argument vector:

| Notice | Button | Runs |
|---|---|---|
| Vulnerabilities | Details | Konsole on `kdos cve` |
| Trial, failed update | Details | System Settings at System Versions |
| Updated programs | Show Programs | Konsole on `kdos restarts` |
| The desktop was updated | Log Out | Plasma's logout prompt, over D-Bus |
| Software still to install | Open Discover | Discover at "Selected during install" |
| Firmware | Install | Konsole on `sudo kdos firmware sync`, or for an account outside `wheel`, which sudo refuses, `su -c 'kdos firmware sync'`, which asks for root's password there |
| The holiday look | Put Away | `kdos season off` |

A click on a notice's text does what its Details, Show Programs, Open Discover or Install button
does, with one exception: the holiday look's question offers no default action, because Put Away
changes the wallpaper, the sounds and the boot screen, and a click meant to read the notice would
answer it. A click on that notice's text does nothing; Put Away is the only way it runs
`kdos season off`, and its close button dismisses it.

The firmware and software notices' bodies give such an account the same `su -c` form.

The dry run behind the firmware notice runs as the person logged in, who cannot read the kernel
log. It therefore names only what the devices' drivers declare. A failed firmware load that only
the log records is found by `sudo kdos firmware sync --dry-run` (see
[kdos firmware](kdos-command.md#kdos-firmware)).

A signal that claims to come from the notification server is acted on only when its sender owns
`org.freedesktop.Notifications` at that moment, so another program on the bus cannot press a
button.

**Confirming a boot.** The same binary has a second job. Run as `kdos-notice --bless` from
`/etc/xdg/autostart/kdos-session-good.desktop`, it is the session's half of a confirmed boot: once
`org.kde.plasmashell` has answered on the session bus for a minute with no gap or restart, it
calls `io.kdos.Slots1.Bless()` once and exits. How that confirms a new system version is in
[Discover](discover.md#restart-trial-and-confirmation).

### Sounds

Plasma plays a sound at login and logout only when the event names one, and nothing in Plasma
ships those events. `/usr/share/kdos/xdg/plasma_workspace.notifyrc` therefore names
`desktop-login` and `desktop-logout`. They are looked up in the sound theme `kdos`, which inherits
Plasma's Ocean and then the freedesktop theme. The Notifications page writes a person's choice to
`~/.config/plasma_workspace.notifyrc`.

## kded-kdos

kded6 is KDE's session daemon: one background program that hosts small modules for the session.
`kded-kdos` is KDOS's module for it, installed as `kf6/kded/kdos.so`. It has four jobs.

**It keeps the accent in step with Plasma.** An
[accent](../06-reference/glossary.md#accent) is one of KDOS's colour palettes. An accent chosen
inside Plasma (a KDOS global theme on the Global Theme page, a KDOS colour scheme on the Colours
page, Quick Settings' light and dark switch) changes only Plasma's colour scheme. The module
carries the choice to the rest of the system:

- It watches `kdeglobals [General] ColorScheme`.
- When that names a scheme KDOS ships (`KDOS<Title>` under `/usr/share/color-schemes`) that
  differs from the accent in `~/.config/kdos/accent`, it runs
  `kdos theme --from-plasma <accent>`.
- That carries the choice to the terminal profiles, the Qt 5 palette, the wallpaper, the lock and
  login screens, the boot menu and the console.
- `--from-plasma` skips applying the global theme, so the run cannot set off another.
- A scheme that is not KDOS's changes nothing.

An account's first login brings only that account into step. The first time the module looks at
the scheme in an account with no `$XDG_STATE_HOME/kdos/accent-synced` marker, it runs
`kdos theme --from-plasma --account <accent>`. The boot menu, splash and login screen keep the
accent chosen for the machine, because a new account's default scheme is nobody's choice.

The accent file cannot mark a first login, since `/etc/skel` puts one into every new home. The
module therefore writes the marker at that first look, whatever it finds. Repaint Everything on
the KDOS Look page, and any scheme picked after the first look, run the whole switch.

A run that has not finished after a minute is stopped. A run that fails raises one notification
per accent and reason in a session, with the last line the command printed.

**It offers the application sets on a stick.** When a removable volume is mounted, its top
directory is listed once for `*.ktar` files, the sets `kdos app export` writes. Up to three are
offered in one notification whose buttons open each in Discover, which imports it offline and
verifies every pack. The module imports nothing itself. It is careful about what it reads from
the stick:

- Only a regular, non-hidden, non-empty file ending in `.ktar` in lower case is offered.
- Every name is escaped before it reaches the notification's text.
- The listing stops after 4096 entries.

**It starts Samba for a login that can share folders.** The Samba server, `smbd`, must be running
before Dolphin's Share tab can make the first share, because `net usershare add` asks it to turn
the share's user names into Windows security identifiers. The boot starts `smbd` once the
`sambashare` group has a member, but an account just added to the group is a member only from its
next login. So in a session that can write into `/var/lib/samba/usershares`, which only a
member's can, the module calls `StartFileSharing()` on `kdos-powerd`'s `io.kdos.Power1` once when
it loads, and that starts Samba if it is not running; see
[Starting Samba for a shared folder](daemons.md#starting-samba-for-a-shared-folder).

**It starts plasmashell again when it stops**, as
[How plasmashell is kept running](#how-plasmashell-is-kept-running) describes.

**Its D-Bus interface.** Other programs can ask the module for its state. It is on the session bus
at `org.kde.kded6`, object `/modules/kdos`, interface `io.kdos.Kded1`: `accent()`, `syncState()`
(`idle`, `running` or `failed`), `lastError()` and `resync()`, with the signals `accentSynced` and
`accentSyncFailed`. The [KDOS Look](kdos-settings.md#kdos-look) page reads it.

Its four notifications are events in `kded_kdos.notifyrc`, so the Notifications page lists them
under KDOS and each can be silenced there:

- `importOffer` ("Application set on a removable drive");
- `syncFailed` ("Accent not applied everywhere");
- `shareStartFailed` ("Folder sharing unavailable");
- `shellRespawnLimit` ("Desktop shell keeps stopping"), sent only where `kdialog` is missing
  (see [How plasmashell is kept running](#how-plasmashell-is-kept-running)).

The module id is the bare word `kdos`, not a dotted id, because kded registers each module at
`/modules/<id>` and a dot is not allowed in an object path. `kdos theme` is described in
[The kdos command](kdos-command.md#kdos-theme).

### How plasmashell is kept running

If plasmashell stops, the panels and the wallpaper disappear. This section explains what brings
them back.

plasma_session starts plasmashell once, from its autostart entry, and the session has no service
manager to start it again. KCrash, KDE's crash handler library, restarts it after a crash signal,
but that does not cover the other ways it stops:

- plasmashell turns Qt's Wayland reconnection off for itself, so when KWin crashes or is replaced,
  plasmashell exits normally rather than crashing.
- A `kill -9` or `kquitapp6 plasmashell` leaves nothing to restart it either.

kded6 does reconnect to a new compositor (the program that draws the screen, here KWin) and
outlives the old one, so the module watches the name
`org.kde.plasmashell` on the session bus:

1. When the name has been gone for three seconds (long enough for `plasmashell --replace` or
   KCrash's own restart to take it back), the module asks ksmserver's `isShuttingDown()`.
   ksmserver is KDE's session manager.
2. If the session is not ending, it starts `plasmashell`, and looks again twenty seconds later in
   case the new one exited before taking the name. A logout, and a ksmserver that does not
   answer, start nothing.
3. It starts plasmashell at most five times in a minute. Past that it leaves the desktop to the
   person and says so once in a window, "Desktop shell keeps stopping", drawn by `kdialog`. A
   notification would not be seen: the notification server is plasmashell, so one sent then waits
   until the shell is back. The window's **Start Again** button starts plasmashell, and a later
   run of stops says so again. The other ways back are `kstart plasmashell`, or logging out and
   in. Without `kdialog` the module sends the notification `shellRespawnLimit` instead, which
   appears once the shell is back.

A second copy started while one is coming up is harmless: plasmashell is a unique D-Bus service and
the later one exits.

## The welcome tour

The welcome tour is the set of pages that introduces a new account to the system and lets it make
its first choices. The Welcome Center opens at a new account's first login. `kdos-welcome` adds
two things to it:

- KDOS's pages, QML files in `/usr/share/plasma/plasma-welcome/extra-pages/`;
- `intro-customization.desktop`, which puts the KDOS mark and the "Plasma by KDE" credit on its
  first page.

An installed machine's tour shows nine of these pages, ten in December. The live medium adds
This Computer and Keep Your Changes.

| Page | Offers |
|---|---|
| Accessibility | Switches for the screen reader, reduced motion (through [`kdos toggle reduced-motion`](kdos-command.md#kdos-toggle), so off restores the shipped animation speed and either way shows the toggle's notification), sticky, slow and bounce keys, mouse keys and dwell click; the Fonts page for text size, the two high-contrast accents and the zoom chords; shown straight after the welcome page (and the live page on the live medium), before anything else is asked |
| This Computer | Only on the live medium, straight after Accessibility: [`kdos hardware`](kdos-command.md#kdos-hardware), a row per device with whether it works, what needs attention first, and how to get missing firmware. Its buttons check again, and run the command with `sudo` in Konsole, where it reads the kernel log too |
| Holiday Look | Only in December, by the machine's date: one switch for the holiday look, [`kdos season`](kdos-command.md#kdos-season), with falling snow (offered only on GPU rendering) and the snow at the boot and the login screen as options. It only offers; nothing turns the look on by date |
| Look | The accents, light and dark, Phosphor mode, Night Light, reduced motion (the same `kdos toggle reduced-motion` as the Accessibility page) |
| Desk | The three [desks](#the-desks), with undo and the backup's path |
| Your System | The two system slots and the version each holds; on a one-slot install, that `sudo kdos update fetch` downloads an update and `sudo kdos update apply` writes it over the running system, used from the next restart, and there is no previous version; on the live medium, that it has no slots |
| Keep Your Changes | Only on the live medium: keeping the session's changes in the free space on the stick, or on another USB stick |
| Keys | The KDOS chords and the key card: for each action the chord KDOS teaches while it is bound, otherwise the first bound chord with a modifier |
| Privacy and Network | The privacy lamps, the firewall and what reaches the network, with a switch for NetworkManager's captive-portal check, off until turned on, and on in the live session |
| Help and Library | Searching the offline library, with the `lib` palette verb for the library alone; the search point names KRunner's chord by the Keys page's rule (Meta+Space while it is bound, else the first bound chord with a modifier). This book and *KDOS from Scratch* in the browser; the *KDOS from Scratch* button is greyed, with `sudo kdos update install kdos-kfs` beside it, while `kdos-kfs` is not installed, which the page looks at when it loads. `kdos help`, `man kdos` and `kdos doctor`; launchers for the library applications installed (Kiwix, Help Center, Organic Maps, Zeal, Marble), under an "On this machine" heading shown only when one of them is |
| Getting Started | The [checklist](#getting-started), and buttons that open [Move from Windows](#move-from-windows) and [Web Apps](#web-apps) |
| Make It Yours | The groups of programs of `/ports/groups`, from `kdos update groups --json`: each one installed or not, and what installing it downloads; ticked ones are installed prebuilt, one at a time, with a line saying which and how far. Under them, Discover for everything else, with its ports, packs and boxes, what a box may touch, and the Boxes settings page. The last KDOS page; Plasma's own Enjoy It! page follows it and ends the tour. See [Make It Yours](#make-it-yours) |
| What's New | Not part of the tour; described after this table |

**What's New.** This page tells a person what changed since the version their account last ran. It
opens in two ways:

- From the Release Notes entry in the application menu (`io.kdos.releasenotes.desktop`, found by
  typing `release notes`). It opens alone, with Finish as its one button, or, while the tour is
  open, over the tour in the raised window, where Back returns to the tour. A second start of
  Welcome Center hands its `--pages` to the running window, which shows them as layers.
- From `kdos-notice`, as `plasma-welcome --pages 90-WhatsNew.qml`, once a login is confirmed and
  the running version differs from the one this account last recorded in
  `$XDG_STATE_HOME/kdos/whatsnew`: after an update, or after going back by hand from a newer
  version this account used.

Two cases open nothing:

- An account's first login, a fresh install's included, records the version and opens nothing.
- A rollback from a new version that never confirmed opens nothing either, since the running
  version is the one already recorded.

The page reads `kdos update notes --json` and says:

| After | It says |
|---|---|
| An update | The version the machine came from |
| A fallback | Which version the machine went back to, and that the later one did not start or was not kept |
| Nothing, on the live medium (`"live": true`, no slots) | Only the running version, with no System Versions button |
| Nothing, on a fresh install | Only the running version, claiming no update |

**Patches to Welcome Center.** KDOS carries patches to plasma-welcome, KDE's Welcome Center. The
Accessibility page is numbered `00-`, and a patch to plasma-welcome shows pages numbered `00-` to
`09-` straight after the welcome page, before Plasma's own. Other patches:

- A page's description is its first Tab stop, so a screen reader reads it, and it is framed in the
  theme's focus colour when Tab or Backtab reaches it; a click, which focuses it too, draws no
  frame.
- The Keyboard Shortcuts card of Plasma's Powerful When Needed page lists the Meta chords
  kglobalaccel holds for each action it teaches, sorted so a row reads the same every session,
  and leaves out actions that have none. The Activities card is taken off that page, since KDOS
  ships no interface for activities.

**How a page changes a setting.** Every switch on a page runs the command that owns the setting
(`kdos theme`, `kdos phosphor`, `kdos desk`, `kdos tiling`, `kdos persist`, `kwriteconfig6 --notify`
for KDE keys Plasma watches, `dbus-send` for the screen reader and KWin's effects) through one
shared runner, `kdos/Run.qml`. Welcome Center splits a command on spaces, so the runner refuses an
argument that is empty or holds a space.

- A command that changes a setting greys the page's controls until it exits. A program that stays
  open, such as a settings page, Discover or the browser, is started without that, so the page
  stays usable while it is open.
- A command that fails shows Welcome Center's failure sentence, cut to the sentence and the
  command's last line of output.
- The Accessibility, Look and Keys pages read their settings again whenever they are shown and
  whenever the window comes back to the front. The Accessibility page also reads them every 1.5
  seconds while it is shown, because a chord such as `Meta+Alt+S` changes a setting without moving
  the window.
- [Phosphor mode](../06-reference/glossary.md#phosphor-mode), KDOS's optional look of an old CRT
  monitor, is offered only while neither a screen reader nor a magnifier is on, and under
  software rendering its switch is disabled with the page's own sentence giving the reason.

**On the live medium** `/usr/share/kdos/xdg-live/plasma-welcomerc` sets `LiveEnvironment=true` and
`LiveInstaller=kdos-installer`, so the tour opens at every login on its live page, whose big icon
starts the installer ([kinstall](kinstall.md)).

### Make It Yours

This page offers groups of programs to install ready-made in one step. `95-MakeItYours.qml` reads
`kdos update groups --json` when it is made and after every install, and shows one row a group:
its title and, under it, "Installed", or how many packages installing it adds and their download
size.

**Which groups are offered.** A group is offered only when it is not installed and has a size. The
command gives a null size in two cases, and a prebuilt install would refuse both:

- the release's signed binhost index (the list of packages the release's binary host serves) is
  not in `/var/lib/kdos/binhost`;
- some package of the group is not prebuilt.

What the page shows then depends on why:

- **No group has a size, and a refresh can fetch the index.** The page fetches it once as it
  opens, saying "Fetching the list of ready-made packages…" meanwhile. The steps:
  - It calls kdos-sysupdated's `CheckNew` on the system bus (`dbus-send --system` to
    `org.freedesktop.sysupdate1`, `/org/freedesktop/sysupdate1/target/host`, with a five-minute
    reply timeout). This is the call Discover's Refresh makes. polkit, the service that decides
    who may do a privileged action, allows it to the active session without a password.
  - The call fetches the release's binhost index, on a machine with one system slot as on one with
    two (see [kdos-sysupdated](daemons.md#kdos-sysupdated)), before it answers.
  - The groups are read again when it answers.
  - When there is still no index, the page says the list could not be fetched and asks for a
    network connection, with **Connect to a Network…** (System Settings' network page) and
    **Look Again**, which calls `CheckNew` again.
  - The daemon fetches at most once an hour, except after a fetch that found no network or once a
    stick was mounted or taken out, so a Look Again after either fetches.
- **Nothing names a binary host for this tree** (every row's `binhost` is false). There is no
  `binhost =` in `update.conf`, no `$KDOS_UPDATE_BINHOST` and no release-named `TREE`, and no
  refresh can supply one: the last binhost step found none named, the last fetch refused the
  published tree as older than this machine's, or the machine has no second slot, whose refresh
  fetches the index alone and never a tree that names its release. The page says instead that this
  release names no package server, that no group can be installed ready-made, and that Discover can
  build programs on this computer, with **Open Discover**. Its header then drops "downloaded ready
  to run" and says only that Discover has every program and can build them here.
- **The index is in place but a group has no size.** One of its packages is not prebuilt, and the
  group is left to Discover, which can build it here.

**How the groups are installed.** The install button names the number of ticked groups and their
total size.

- Each group is installed by
  `pkexec /usr/libexec/kdos-discover/kdos-ports-helper install <id>`, Discover's prebuilt helper
  (`kdos update install --prebuilt <id>`, which installs each member of a group as the port it is;
  see [Install routes and groups](kdos-command.md#install-routes-and-groups)). `pkexec` is
  polkit's command for running a program as the administrator.
- The helper runs under the polkit action `io.kdos.ports.install`, whose grant is kept, so one
  password covers the queue.
- The groups go one at a time, with "Installing *title* (*n* of *m*)…" and a progress bar.
- At the end the page lists what went in and, for each group that did not, the helper's last line.
- Closing Welcome Center mid-install closes the helper's standard input, which stops the group
  being installed (see [Discover's cancel](discover.md#host-software)); the groups before it, and
  that group's packages already in, stay installed.

The rules (which rows are offered, the size, the queue) are `kdos/groups.js`, tested by
`tests/tst_groups.qml.in` under `qmltestrunner`. On the live medium the page adds that an install
runs from memory and is gone at the next start.

Under the groups the page points to Discover for everything else: what ports, packs and boxes
are, what a box may touch (the Confined, Tagged and Not confined badges a boxed window carries),
and **Boxes…**, which opens the Boxes settings page; a failure to open it is shown at the top of
the page.

## System Monitor

System Monitor is KDE's program for watching the processor, memory, disks and network. KDOS adds
its own figures to it: what each box uses, the energy each application costs, and the state of the
system slots.

System Monitor and the meters on the KDOS desk read sensors from ksystemstats, KDE's sensor
daemon. `ksystemstats-kdos` adds:

- a sensor plugin, `ksystemstats/ksystemstats_plugin_kdos.so`;
- a sensor face called KDOS Meters;
- two System Monitor pages, Overview and KDOS.

`/usr/share/kdos/xdg/systemmonitorrc` opens System Monitor on that Overview, puts the KDOS page
second and the stock Applications page third, and hides the stock Overview.

The stock Overview is hidden because of the sensors it names. The stock page asks for per-disk,
per-interface and GPU sensors, which the live medium (its root is a RAM overlay with no block
device), a virtual machine and a graphics card ksystemstats cannot read do not have, and a page
that names a missing sensor opens under a "missing some sensors" banner. KDOS's Overview reads the
disk and network totals instead and follows `gpu/gpu<n>/usage`, so it shows each card that reports
its use and nothing where none does.

### The sensors

A sensor is one named figure that ksystemstats publishes, such as a processor's load. The plugin
publishes one container, `kdos`:

| Sensors | What they read |
|---|---|
| `kdos/box/<box>/{name,icon,cpu,memory,memoryLimit,ioRead,ioWrite,processes,energy}` | Each box's cgroup scope, `app-kdos-<box>-<n>.scope`, a stopped box's too while its scope is kept, or, for a box with none, its processes: those of the session's user, in a mount namespace other than the plugin's, whose environment carries `KDOS_BOX=<box>`; the name and icon of the launcher whose `X-KDOS-Box` names the box |
| `kdos/box/all/{boxes,cpu,memory,ioRead,ioWrite,processes}` | The same, summed over every box; `boxes`, titled Running Boxes, counts only the boxes with a process in them, so a stopped box listed above is not among them |
| `kdos/energy/<app>[@<box>]/{name,app,box,impact,cpuTime,gpu}` and `kdos/energy/all/…` | `report-json` on `/run/kdos-energyd.sock`, from [kdos-energyd](daemons.md#kdos-energyd) |
| `kdos/slot/{status,running,runningVersion,runningState,other,otherVersion,otherState,next,trial,attempts}` | `/run/kdos/bootstate.json`, the copy of `kdos-bootctl status --json` every user may read. With no boot state, or one whose second slot is `empty` (a one-root install), the machine is the live medium (`/` an overlay in `/proc/mounts`, `kdos-bootctl`'s test) or one root, and `status` and `running` say which ("This is the live medium; it has no A/B slots", "Live medium"; "This machine boots one system; it has no A/B slots", "One root"), with `runningVersion` the `VERSION_ID` of `/etc/os-release` |
| `kdos/look/phosphor` | `kwinrc [Plugins] kdos_crtEnabled`: 1 while Phosphor mode is on, else 0 |
| `kdos/look/phosphorState` | The same, as the text "On" or "Off": the one the KDOS page's System card shows |

**A box with a scope.** A box's figures are its scope's own `cpu.stat`, `memory.current`,
`io.stat` and `pids.current`. cgroup v2 sums these over every descendant, so podman's container
and conmon are inside the totals. A limit is not summed: podman puts the profile's `memory=` on
the container's `libpod-<id>` child and leaves the scope at `max`, so `memoryLimit` is the
tightest finite `memory.max` of the scope and its `libpod-*` children, 0 when all are `max`. Only
scopes the session's own user owns are read.

A box with more than one scope is read from those that hold a process, the ones whose
`cgroup.events` does not say `populated 0`; that file speaks for the scope's whole subtree. A
scope left empty beside a box made again sits at `max`, and merged in it would read the box as
unlimited. A box whose every scope is empty is a stopped box, and its newest scope is read, the
one with the largest `<n>`, which kdos-appbox names by the time it made it; its processor and
disk counters then carry on from the running box's, so stopping it shows no jump in either. A
stopped box holds no limit while nothing runs, because podman removes the `libpod-<id>` child that
carries it, so its `memory`, `memoryLimit` and `processes` read 0 until it runs again.
`kdos-box remove`, the start that makes a pack box again and the end of an ephemeral box remove
the old scope once it is empty (see
[What remove keeps and deletes](kdos-appbox.md#what-remove-keeps-and-deletes)).

**A box without a scope.** Only a pack box created in a login the user owns has a scope. A store
box, and a pack box created anywhere else, runs in a cgroup `crun` names by the container's ID, or
in its caller's (see the known gap below). Such a box's figures are its processes' sums instead:

- CPU from each one's `utime`, `stime` and reaped children's time in `/proc/<pid>/stat`;
- memory from its proportional set size (`Pss` in `smaps_rollup`);
- disk from `read_bytes` and `write_bytes` in `/proc/<pid>/io`;
- `memoryLimit` 0, because a limit is read only from a scope.

A process that exits takes its CPU time out of the sum, and that sample shows no CPU or disk rate.
See
[Boxes are measured by their processes, and their limits hold only in a login the user owns](../06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns).

**Energy.** kdos-energyd is asked every ten seconds while an energy sensor is watched, and every
minute while none is. The energy ledger is root's and `wheel`'s alone; for anyone else the status
sensor says so and no application sensors exist.

**Rebuilding.** The plugin is built against libksysguard's sensor interface, which is not stable,
so it is rebuilt and tested again at every Plasma minor release.

### KDOS Meters and the KDOS page

KDOS Meters is a sensor face: a way of drawing a set of sensors, usable on a System Monitor page,
in a desktop widget or in a panel. It draws one row per sensor: the sensor's name, a sparkline (a
small history graph) in the accent, and its figure in the fixed-width font, over a faint scanline
background while `kdos/look/phosphor` reads 1.

**In a page or a desktop widget.**

- A figure is as wide as the widest value its unit formats to, so it neither clips nor shifts as
  it changes. A text sensor has no sparkline, and its text wraps after the name.
- The name is at most eight grid units wide and the same width in every row, so the sparklines of
  a stacked list start and end together; the sparkline takes the rest of the row.
- A narrow row, such as a third-width card on the KDOS page, narrows the sparkline to two grid
  units first and then the name, which is shortened with an ellipsis; the figure stays whole.
- The face asks for the height of its rows, so the page row or widget holding it is tall enough
  for every row. The KDOS page's rows take their faces' height, and the page scrolls.

**Opened from a panel**, the face is a popup chart 24 grid units wide, each sparkline four grid
units high, with the name and figure at the top of its row. The sparklines share whatever height
the popup has, so a popup resized larger (Plasma remembers its size) draws larger lines.

**In a horizontal panel** the face drops the names and puts a meter's sensors side by side, one
sparkline and figure each, with ↓ and ↑ before a download and upload (or read and write) figure.

- Its preferred and least width is the width without the sparklines, and it stretches up to its
  full width with them. A panel therefore gives the sparklines only the room its other applets
  leave, and a sparkline narrower than a grid unit is not drawn, so the figures stay whole and the
  task manager's launchers keep their size.
- With its `stepOutBelow` setting above 0 (it is 0 by default), the strip is one pixel wide and
  draws nothing while the panel is narrower than that many grid units of logical width. The setting
  is read again from the applet's configuration whenever the panel is resized.

**Following sensors as they come and go.** The face's `sensorPattern` setting follows every sensor
whose id matches a regular expression (a text pattern), so a box started after the face loaded
gets a row. A stock face resolves its sensor list once, when it loads.

**The KDOS page** has four sections, every card a KDOS Meters face:

| Section | Shows |
|---|---|
| Overview | This machine, all boxes, the system |
| Boxes | Processor, memory and disk per box |
| Energy | Impact per application, and the ledger |
| Slots | The running system slot and the other one |

**The meters on the KDOS desk** are KDE's processor, memory and network applets drawn with the
KDOS Meters face; the network meter shows download and upload side by side. The desk names each
meter's total sensor (processor usage, used memory, download rate; the Tiling desk's two meters
the same). That sensor is what the applet's tooltip shows and what a screen reader speaks on the
panel button: "Open" followed by the sensor's name and value. An applet with no total sensor, as
the stock network applet has none, speaks "Open" alone.

**Acting on a process.** Acting on a process (ending it, changing its priority) is System
Monitor's own Processes page, whose helper asks polkit for an administrator's password before it
touches another user's process.

### Boxes on the Applications page

This section explains why System Monitor's Applications page is empty on KDOS, and what KDOS
patches so that it could list boxes.

The stock Applications page, and the Applications table on the Overview page, group processes by
the cgroup scope each application runs in. Upstream they read only
`/user.slice/user-<uid>.slice/user@<uid>.service`, the cgroup of a systemd user manager, which a
KDOS login does not have: elogind runs the login in `/<session>/session` and gives the user
`/<session>/delegated`.

libksysguard carries two patches:

- One roots the page at `/<session>`, the parent of the cgroup System Monitor itself runs in,
  whenever a `delegated` directory sits beside it.
- The other counts the processes of a scope's descendant cgroups with the scope's own, which is
  where podman puts a box's container and conmon.

With them, a box in an `app-kdos-<box>-<n>.scope` under `delegated` is one row under its
launcher's name and icon.

Only a pack box created in a login the user owns is in such a scope. Every program started on the
host runs in the login's `session` cgroup, and every other box in a cgroup named by its container's
ID, neither of which is an application, so those processes are on the Processes page only. See
[Host applications and boxes reach the portals unidentified](../06-reference/known-gaps.md#host-applications-and-boxes-reach-the-portals-unidentified)
and [System Monitor's Applications page lists nothing](../06-reference/known-gaps.md#system-monitors-applications-page-lists-nothing).

## The library as a folder

The offline library also appears as a folder, so you can browse the books, maps and models on the
machine in the file manager.

`kio-library` serves `library:/`, a KIO folder whose five shelves list what is on this machine.
[KIO](../06-reference/glossary.md#kio) is the KDE layer that lets a program open locations such as
`trash:/` as if they were folders; a separate process called a worker fetches each one.

| Shelf | Holds | Found in |
|---|---|---|
| Books | ZIM archives, this book, and *KDOS from Scratch* once `sudo kdos update install kdos-kfs` has installed it | `/var/lib/kiwix/library.xml`, Kiwix Desktop's library, `/usr/share/kiwix`, `~/.local/share/kiwix` |
| Maps | Organic Maps' `.mwm` files | `/usr/share/organicmaps/data`, `~/.local/share/OMaps` |
| Models | llama.cpp's `.gguf` models, whisper.cpp's `ggml-*.bin`, Piper's voices | `/usr/share/{llama.cpp,whisper.cpp,piper}/…` and the same under `~/.local/share` |
| Docsets | Zeal's `.docset` directories | `~/.local/share/Zeal/Zeal/docsets`, `/usr/share/zeal/docsets` |
| Courses | Kolibri's channels | `/var/lib/kolibri/content/databases` |

Each item shows its size; opening it opens the file with the program the menu would choose. The
worker writes nothing.

**Which pack an item came from.** The data pack or package an item came from is the worker's one
extra field, `Pack` (`ExtraNames` in its metadata); Dolphin shows a worker's extra fields only for
`trash:/`, so no Dolphin column carries it. Which package owns an item is read once from the
database of [kpkg](../06-reference/glossary.md#kpkg), the host package manager, and kept in
`~/.cache/kdos/library-owners` until the database changes.

**How a data pack names its items.** A data pack names its own items with a launcher carrying
`Categories=X-KDOS-Library;`, `X-KDOS-Library-Kind=`, `X-KDOS-Library-Path=` and `X-KDOS-Pack=`;
that launcher is also the item's entry in the menu's Library category, which
`/etc/xdg/menus/applications-merged/kdos-library.menu` adds.

**Library in the Places panel.** `kdos-library-place`, run once per login from
`/etc/xdg/autostart`, adds Library to the Places panel of Dolphin and every file dialog the first
time, and records that in `~/.config/kdos/library-place`, so a person who removes the entry has it
stay removed.

## Transcribe

Transcribe writes down what is said in a recording. `kdos-transcribe` adds Transcribe to the
context menu of Dolphin and every KDE file dialog for audio and video files.

It runs `kdos speech transcribe --notify -- <files>`, which writes what is said into a `.txt` file
beside each one with whisper.cpp, offline, and posts a notification when it is done.

The entry is a file-item action plugin rather than a service menu, so it can decide each time the
menu opens. It appears only while all of these hold:

- `whisper-cli` is on the `PATH`;
- `kdos` is installed;
- every selected item is a local audio or video file;
- a speech model is where `kdos speech` looks for one.

Neither whisper.cpp nor a model is on the image: they are the ports `whisper.cpp` and
`whisper-model-base-en`, installed with `sudo kdos update install whisper.cpp` and then
`sudo kdos update install whisper-model-base-en`, and until both are there the entry does not
appear.

## Move from Windows

Move from Windows copies your files and browser data out of a Windows disk. `kdos-migrate` is the
application; it has four pages: the volume, what to bring, the copy, and what was brought.

**The volume.** The list comes from udev's database. It leaves out Windows' recovery and reserved
partitions. Opening one runs `kdos-migrate-helper` as root, after an administrator's password.
udisks, which Dolphin uses, does not open a volume that Windows left in use, and Windows' fast
startup leaves it so at every shutdown; the helper mounts it read-only, which the kernel allows. The
helper puts a read-only loop device over the partition first, so nothing can be written through that
mount, and claims the partition, so nothing else can mount it meanwhile. It holds the volume only
while the application holds the helper's standard input, so the volume closes when the copy ends, or
if the application dies.

A volume that is mounted already, by Dolphin for example, is read where it is mounted, without the
helper and without a password. The application writes nothing there either, but that mount is
Dolphin's, and may be a writable one.

A BitLocker volume opens with its recovery key, however it is spaced, or with a password if it has
one. `cryptsetup` unlocks it. The key goes to the helper on standard input and is kept nowhere.

**What to bring.** One Windows account's folders are listed with their sizes. A folder that OneDrive
took over is found in OneDrive's own directory. Downloads starts unticked. Copy is greyed until what
is ticked fits with 512 MiB to spare.

| Item | Where it goes |
|---|---|
| Documents, Pictures, Music, Videos, Desktop, Downloads | Your folder of the same name |
| Bookmarks of Chrome, Edge, Brave and other Chromium browsers | `Bookmarks from <browser> on Windows.html` in Documents, which every browser imports |
| Firefox's profile | A new profile named From Windows: bookmarks, history, passwords, cookies and form entries. It is the one Firefox opens if you had none |

**The copy.** Nothing of yours is replaced. A file that is already there with the same contents is
left as it is, so running the assistant again brings only the rest. A different file of the same
name is put beside yours with "(from Windows)" in its name. Each file is written under a temporary
name and renamed when it is whole.

**What stays behind.** The last page lists by name every file that was not copied, and why: kept
online only by OneDrive, encrypted by Windows, or unreadable. A folder OneDrive keeps partly online
is listed too, and what is on the disk in it is copied.
[Known gaps](../06-reference/known-gaps.md#move-from-windows-leaves-passwords-and-wi-fi-keys-behind)
says why passwords and Wi-Fi keys cannot come.

### A double-clicked Windows program

`kdos-windows-program` is what a `.exe`, `.msi`, `.msix` or `.appx` file opens while Wine is not
installed. It looks up the file's name, not its contents, in
`/usr/share/kdos/windows-programs.tsv`, and never runs the file by itself. The answer is one of
these:

- a program from Discover, or the same program already installed, with a button that opens it;
- a site to add as a web app;
- that the file is not needed here, as for a graphics driver or an antivirus program;
- Discover, for a file it does not know.

Below it is Wine: a button that finds it in Discover, or runs the file once it is installed.
`kde-mimeapps.list` names `wine.desktop` before this window for programs and `.msi` files.

## Web Apps

Web Apps makes a web site an application, with a window, an icon and a menu entry of its own.
`kdos-webapps` is the window: a site's address and name, the web apps there are, and suggestions
from `/usr/share/kdos/webapps.tsv`. Every change is a run of
[`kdos webapp`](kdos-command.md#kdos-webapp), which does the work.

A web app opens in Firefox's Taskbar Tabs mode, a Firefox window without tabs. Each has a Firefox
profile to itself, so its logins and cookies are not Firefox's, and two web apps of one site are two
accounts. The window's application id is the id of the menu entry, `io.kdos.webapp.<id>`, which is
how the task manager gives it its own button and icon.

## Add-ons

Add-ons are extra wallpapers, colour schemes, scripts and widgets you can choose from.

KDE's online "Get New…" store is switched off on every machine by
`[KDE Action Restrictions][$i] ghns=false` in the distribution's `kdeglobals`. As a result:

- the settings pages show no Get New button;
- the wallpaper dialog's Get New Plugins is greyed;
- Add Widgets' Get New menu holds only Install Widget From Local File.

In its place `kdos-addons` installs a curated set where Plasma already looks:

- four wallpapers;
- eight colour schemes with matching Konsole schemes;
- two KWin scripts (one that keeps a picture-in-picture video above every window, one that opens
  each new window on the screen under the pointer);
- two widgets (a clock in the fixed-width face, and a focus timer).

Nothing in it is switched on until a person picks it. Discover lists the set as an add-on of the
Plasma shell.

## See also

- [The desktop](../02-user-guide/desktop.md): the panels, the menu, KRunner and the tray in use
- [KWin](kwin.md): windows, shortcuts, the key card and Phosphor mode
- [KDOS settings pages](kdos-settings.md): the settings pages these components open
- [Discover](discover.md): software, the update notifier and the confirmed boot
- [The session](../03-architecture/session.md): what starts these programs, and their environment
- [The kdos command](kdos-command.md): the verbs the runner, the tour and the applets run
- [Theming](../02-user-guide/theming.md): the global themes, the Plasma style and the accents
- [Writing desktop software](../05-developer/writing-desktop-software.md): writing a plasmoid, a
  runner or a kded module

<!-- book-nav -->
---

*Part IV — Programs, chapter 22.* Previous: [21. KWin](kwin.md) · [Contents](../README.md) · Next: [23. KDOS settings pages](kdos-settings.md)
