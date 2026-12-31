# Applications

This chapter is for anyone who wants software on a KDOS machine: a browser, an office suite, an
image editor, a CAD package. It covers:

- the three ways software arrives, and which to choose;
- **native applications**, which KDOS compiles itself. You can install them prebuilt or build them
  on your machine, one at a time or as a group, and remove them. The applications themselves
  follow, arranged by what you want to do, with which one opens which kind of file;
- **Discover**, the software centre, where you find, install and update all of it;
- **boxed applications**, which KDOS does not compile. KDOS runs them in containers called
  [*boxes*](../06-reference/glossary.md#box). This part covers finding, installing, launching,
  updating and removing them, carrying them to a machine with no network, and managing their
  boxes.

Read [The desktop](desktop.md) first if you have not used Kickoff, the Start menu. The file format
and the machinery underneath boxed software are in [Packs and
boxes](../03-architecture/packs-and-boxes.md) and [kdos-appbox](../04-programs/kdos-appbox.md).

## Where applications come from

Software reaches a KDOS machine in three ways. Two of them are *native*. A native program is a
[port](../06-reference/glossary.md#port): KDOS compiles it from a *recipe*, the build instructions
kept in this repository, and installs it on the *host*, the KDOS system itself, like every other
program. The third way is *boxed*, described below the tables.

| Way | Where it comes from | Discover's label | At a prompt | Choose it when |
|---|---|---|---|---|
| **Native, prebuilt** | The release's signed package host, the *binhost*, which holds every port the release built | *Prebuilt* | `sudo kdos update install <port>` | Almost always: it is one download, checked against the release's signature |
| **Native, built on this computer** | The port's recipe and its sources, compiled on the machine | *Built from source* | `sudo kdos update install --source <port>` | You want the binary built here, or a port has no prebuilt package |
| **Boxed** | A catalogue row naming Debian packages, built by podman into a rootless container of its own | *Box app*, *Box app · Proprietary* for one its vendor licenses, and *Pack* once its pack is in the pack store or on the medium | `kdos app install <id>` | KDOS does not port the program, ports an older version than you need, or you want it kept apart from the system |

The live ISO is the image you boot KDOS from before installing it. It already carries a set of
software called the *base*:

- the Plasma session, which is the desktop;
- the core KDE applications: Konsole, Dolphin, Kate, Okular, Gwenview, Ark, Spectacle, KCalc,
  Elisa, KDE Connect, Partition Manager, Yakuake and ISO Image Writer, with the KIO workers and
  thumbnailers they use;
- Haruna, KolourPaint, Skanpage, Filelight, KFind, KCharSelect, KClock and KWalletManager;
- VLC, which Calligra plays sound through;
- Firefox ESR and Discover;
- the Orca screen reader, and BRLTTY for braille;
- networking, printing and the box stack.

Beside them it carries applications to work and play with:

| For | On the ISO |
|---|---|
| Documents, spreadsheets, presentations | Calligra Words, Sheets and Stage, with Karbon for drawings |
| Images | GIMP; its manual, `gimp-help`, is a download (F1 offers the online one) |
| Video editing | Kdenlive. Its engine, MLT, is built without OpenCV, so it has no Motion Tracker effect |
| Audio editing | Kwave |
| Webcam, torrents | Kamoso, KTorrent |
| Games | KPatience, KMines, KSudoku, KMahjongg, KBlocks, KBreakout, KNetWalk, Kapman, and Luanti |
| Retro games | RetroArch with cores for the NES, SNES, Mega Drive, Game Boy and Game Boy Advance, Stella for the Atari 2600, and DOSBox Staging. None comes with a game, and RetroArch shows its RGUI menu, which needs no artwork |

The ISO carries no compiler, the program that turns source code into a program the machine can
run. A build on the machine starts by installing the `build-tools` group, after which `cc`
compiles against the C library's and the kernel's headers.

The rest of the about 2,400 native ports is one download away. They run from LibreOffice, Krita,
Blender and the rest of KDE Gear to Thunderbird, Chromium, KiCad, FreeCAD, QGIS, Wine and TeX
Live. You can install one port at a time or a whole [group](#native-groups): `everyday` brings
LibreOffice and Thunderbird, and `games` the larger games. Both native routes need a network. A
build needs it for the port's sources and for every dependency it downloads. A dependency is
another package that a program needs before it can work.

**Boxed applications**, also called *alien apps*, are software KDOS does not compile. A
[*catalogue*](../06-reference/glossary.md#catalogue) shipped on the medium, the USB stick or disc
image KDOS boots from, describes each one. When you ask for one, your machine builds it in
containers from Debian packages, which needs a network. The catalogue carries what is not ported
natively and some alternatives to what is.

Discover shows all three side by side, and labels each application by how it installs. A program
available more than one way lists each in its source picker (see [Discover](#discover)).
`kdos app` and `kdos update install --dry-run` print the same labels at a prompt.

Three other pages take this further:

- [Decisions](../01-philosophy/decisions.md#a-base-on-the-medium-every-port-prebuilt-beside-it)
  gives the reasoning.
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#applications) tells how other
  distributions deliver the same software.
- [Status](../06-reference/status.md#applications-and-boxes) records how far along each part is.

## Native applications

A native application is a program KDOS compiles itself and installs as part of the system. Each
one is a *port*: a recipe that the build compiles and packages (see the
[glossary](../06-reference/glossary.md#port)).

Ports are filed by subject. Every upstream port, that is, every port of a program written outside
KDOS, is filed on a subject [*shelf*](../06-reference/glossary.md#shelf),
`ports/core/<shelf>/<name>/`, such as `browsers`, `office`, `graphics`, `video-players` or
`games-board`. The list of shelves is closed, and it is the file `ports/shelves`, which gives each
shelf a line saying what belongs on it. KDOS's own programs, such as `kdos-appbox` and KDOS's
System Settings pages, are ports under `src/<area>/<name>/` instead.

This chapter groups the applications by need instead, in
[Native applications by need](#native-applications-by-need), since one need often spans several
shelves. [The ports catalogue](../06-reference/ports-catalogue.md) lists every port by shelf, with
the phase that builds it, libraries included, and
[How KDOS is built](../05-developer/how-kdos-is-built.md) tells how the build runs.

Because a native application is part of the system, it behaves like any other installed program:

- An application with a window of its own brings its desktop entry in its package. A desktop entry
  is the small file that describes a program to the desktop's menus. So the application has a row
  in Kickoff, it answers [KRunner](../06-reference/glossary.md#krunner), it can be pinned, and it
  opens the file types it claims.
- Its command is on your `PATH`, the list of directories a prompt searches for the commands you
  type.
- It starts at once, with no container to bring up.
- It is updated with the rest of the system (see
  [Keeping it current](administration.md#keeping-it-current)), not with `kdos app`.

### Installing a native port

There are two places to install a port. Discover installs a port from its page. At a prompt,
`kdos update install` does the same. The commands below that install anything start with `sudo`,
which runs a command as the administrator.

A prebuilt install needs the release's signed package index on the machine. The first install
takes it, as `sudo kdos update fetch --binhost-only` does:

```sh
kdos search image editor                          # ports, groups and boxed applications holding both words
sudo kdos update install krita                    # one port, prebuilt, with what it lacks
sudo kdos update install --source bat             # built here; what it lacks downloaded prebuilt
sudo kdos update install --source --build-deps=source bat   # built here, and what it lacks built too
kdos update install --dry-run shotcut             # what would be downloaded or built, changing nothing
```

What each of these does:

- **Searching.** [`kdos search`](../04-programs/kdos-command.md#kdos-search) finds a port by its
  name or its description in the ports tree on the machine, with no network. Beside the ports it
  lists the groups of ports and the boxed applications that match, each under the command that
  installs it.
- **A dry run** needs no root, the administrator's account. It prints one line per package,
  `<pkg> prebuilt <file> <bytes>` or `<pkg> source <version>-<release>`, then a `total` line.
- **A prebuilt install** fetches every package file and checks each against the signed index
  before it installs any. When the index does not cover one of them, the whole install refuses
  and names `kdos update install --source <port>`.
- **A build** takes minutes for a small program and hours for a large one.

Two rules hold for both routes. An install never rebuilds a package that is already installed.
And an install refuses when an installed dependency is older than its recipe: run the system
update first.

Once installed, the port joins `/var/lib/kdos/world`, the set of what was installed on purpose,
so updates keep it. The routes and every flag are in
[The kdos command](../04-programs/kdos-command.md#install-routes-and-groups).

**Every program keeps the way it came.** Each package an install adds records its route in
`/var/lib/kdos/origin`, `prebuilt` or `source`, and everything the image brought is prebuilt. At
an update, a package built here is built again from the new recipe, and a prebuilt one is
downloaded from the new release's binhost. If you install a port again by the other route, that
port alone is replaced, and the new route is recorded.

**The default route.** Two choices in **System Settings › System Versions › Installing software**
set the default route of a terminal install, and whether a build also builds what the program
needs:

| Choice | Options | `/etc/kdos/update.conf` |
|---|---|---|
| Install programs: | Download them prebuilt (the default); Build them on this computer | `install = prebuilt\|source` |
| When building, what a program needs: | Download it prebuilt (the default); Build it too | `build-deps = prebuilt\|source` |

A flag on the command line overrides either choice.

Discover follows the first choice. It offers both origins for every port the binhost holds and
opens the one `install =` names, and its source picker offers the other. Before it asks for a
password it says how many packages the install takes, how much of that it downloads, and how many
it builds here. Building on this computer asks for an administrator's password every time; a
prebuilt install's password is kept for a while.

The live session has no Installing software section, since it keeps no versions; see
[KDOS settings pages](../04-programs/kdos-settings.md#system-versions).

### Native groups

A group installs a whole set of ports in one step, which saves you naming each one. The groups are
defined in `/ports/groups` on a KDOS machine (`ports/groups` in the source tree), and the
installer offers the same ones (see [Installation](installation.md#8-applications)):

| Group | What it installs |
|---|---|
| `kde-games`, `kde-education`, `kde-pim`, `kde-multimedia`, `kde-graphics`, `kde-utilities`, `kde-devtools` | KDE Gear's games, education, mail, calendar and contacts (KMail, Kontact, KOrganizer), audio and video (Kdenlive, K3b, JuK), graphics (KolourPaint, Skanpage), utilities (KClock among them) and development tools: each group is the Gear meta port of its name, such as `kde-gear-pim`. The base already carries KolourPaint, Skanpage and KClock |
| `kde-network` | KTorrent, KRDC, Krfb, Google Drive in Dolphin, the online-account providers, Samba sharing from Dolphin's properties |
| `kde-system` | Filelight, Sweeper, KFind, KSystemLog, KWalletManager, KCharSelect, the Help Center; the base already carries Filelight, KFind, KWalletManager and KCharSelect |
| `kde-artwork` | The KDE wallpaper collection and the Oxygen theme |
| `kde-extras` | Krusader, Kid3, KPhotoAlbum |
| `everyday` | LibreOffice and Thunderbird: the office suite and the mail program the ISO leaves out |
| `office` | LibreOffice, Calibre, TeXstudio, Xournal++ |
| `graphics` | GIMP and its manual, Krita, Inkscape, darktable, Blender |
| `internet` | Thunderbird, Chromium, LibreWolf, the Nextcloud sync client, Fractal |
| `multimedia` | VLC, mpv, OBS Studio, Audacity, Shotcut, HandBrake, Kodi, Easy Effects, qpwgraph, Mixxx, Subtitle Composer |
| `games` | SuperTux, SuperTuxKart, Neverball, Wesnoth, Xonotic, OpenTTD with its free sound and music, Freeciv, Dungeon Crawl Stone Soup, Brogue, NetHack, The Powder Toy, Chocolate Doom with Freedoom, Luanti, ScummVM, and RetroArch with its menu artwork and game database |
| `science` | Octave, QGIS, Stellarium, KStars, FreeCAD, KiCad, OpenSCAD, wxMaxima |
| `development` | Rust, Go, Node.js, Zig, gdb, Valgrind, strace, LLDB, podman-compose, Cutter with Ghidra's decompiler, Godot |
| `windows` | Wine |
| `gaming` | GameMode, the MangoHud overlay, Winetricks, Wine and Moonlight |
| `hardware` | Solaar, for Logitech keyboards and mice |
| `build-tools` | GCC with binutils' assembler and linker, make, CMake, Meson, Ninja, pkgconf, autotools, bison, flex, and fortify-headers, which a build's `_FORTIFY_SOURCE` hardening needs on musl; it also restores the development files of `gcc`, `musl` and `linux`, so `cc` and the C library's and kernel's headers are there |
| `lang-in` | Indic table input methods (Tamil Remington, Malayalam phonetic and the rest) and Sinhala Sayura for fcitx5, and its GTK modules. Hindi, Tamil and the other Indic scripts are typed from the base through the m17n engine, and the base's fonts draw them |
| `lang-zh`, `lang-ja`, `lang-ko` | Chinese, Japanese or Korean input for fcitx5 (the Chinese addons, Anthy, Hangul), its GTK modules and Noto CJK fonts. The base's fonts draw Latin, Greek, Cyrillic, Arabic, Hebrew, Armenian, Georgian, the Indic scripts, Sinhala, Thai, Lao, Khmer, Myanmar and Ethiopic but no CJK face, so Chinese, Japanese and Korean text, a web page's included, shows as boxes until one of these groups is installed |

```sh
kdos update groups                     # every group: installed or not, members missing, download size
sudo kdos update install office        # each member, as the port it is
sudo kdos update install --pending     # the groups the installer recorded because it was offline
```

The first command lists the groups, the second installs one, and the third installs the groups
you chose in the installer while the machine was offline.

Each member the install adds joins the world set by its own name, not the group's. So a port
that is later removed from a group stays installed. A member already installed, such as one the
base image brought, is left as it is and is not offered for removal.

The download size is shown once the binhost index is on the machine, and only for a group whose
every member installs prebuilt. On the live ISO a group goes into the live session's memory, like
anything else installed there.

A native group is installed at a terminal or in the installer, and not in one step from Discover.
Discover shows each group as a page under **Groups**, with its ports beside the same group's
boxed applications ([Groups](#groups)), and installs a port from its own page. Two things on that
page tell the halves apart:

- The resource whose name ends in "set", such as *Office set*, is the group's boxed half. It
  installs boxes, not ports.
- Each application carries its label: *Prebuilt* or *Built from source* for a port, and *Box app*
  for a boxed one.

### Removing a port

You can remove a port you installed yourself, in Discover or at a prompt. The first command below
lists what can go, the second shows what a removal would take, and the third removes the port:

```sh
kdos update removable           # the ports somebody installed that nothing installed needs
sudo kdos update remove --dry-run shotcut    # what the removal takes, changing nothing
sudo kdos update remove shotcut
```

**What can be removed.** `kdos update remove` takes out a port somebody installed on purpose. That
is a port with a line in the *world set*, `/var/lib/kdos/world`, that no installed package depends
on. Discover's **Remove** button for host software runs the same command, and appears only for
such a port. Two kinds of port are refused:

- **A port of the image**, which is part of the system whatever the world set says. Installing a
  port the image already carries writes no world line. A package counts as the image's in either
  of two cases: it has no line in `/var/lib/kdos/origin`, or the record of the image the system
  slot was written from (`/var/lib/kdos/image/MANIFEST`) holds it. A package you installed that a
  newer release then adds to the base keeps its origin line and stays.
- **A port an installed package needs.** The refusal names that package.

**What goes with it.** The removal runs `kpkg remove`, which uninstalls the port and takes it out
of the world set and the origin record, so the next update does not bring it back. The packages
the port brought go with it. Such a package is one that an install added, that is not in the world
set, that is not the image's, and that nothing else installed depends on (packages that depend on
each other in a cycle included). The dry run lists each with a `remove <package>` line, and
Discover's question counts them.

A dependency here is one a prebuilt install would follow. A package that needed boost only to
compile does not stop boost from being removed. Nor does it stop the removal of the numpy and
OpenBLAS an application brought with it. The exact rule is under [`kdos update`](../04-programs/kdos-command.md#kdos-update).

**The download cache.** Afterwards, the package files, signatures, partial downloads and deltas of
every package that is not installed leave the cache in `/var/lib/kdos/binhost`, so their space
comes back. There is one exception. While an update has been downloaded into the other slot but
not yet set for the next boot, only the files of the packages just removed go, since that update's
packages are not installed here.

**Leftovers.** `kdos update removable` lists, under `left by removals:`, packages an install added
that nothing installed needs and no removal took, such as those left by an install that stopped
part way. `kdos update remove <package>` takes each by name. `sudo kpkg remove <port>` removes one
package alone, without the refusals and without touching the cache.

**The other slot.** A machine installed with two system slots holds two copies of the system, and
an update is written into the slot that is not running (see
[Keeping it current](administration.md#keeping-it-current)). Every removal acts on the system that
is running. When an update has already been written into the other system slot, that slot keeps
its own copy of the package and, once the update is set for the next boot, of the world set too.
In that case, run the removal again after restarting into it.

### The data a port carries

Data an application needs is ported too, so it is in the port's package rather than fetched on
first use:

- KiCad's symbol, footprint and template libraries;
- the GIMP manual;
- Celestia's star catalogues and textures;
- the Whisper `base.en` speech model;
- the free data sets of the games (OpenTTD's graphics, sounds and music, Freedoom, Xonotic's and
  SuperTuxKart's data).

The manuals of the TeX packages are not among them; see [Known
gaps](../06-reference/known-gaps.md#texdoc-finds-no-manuals-and-html-and-pdf-manuals-are-not-installed).

### Toolkits, Wayland and X11

This section tells which programs draw through Wayland and which through X11, and whose Open and
Save dialogs each application shows. A *toolkit* is the library a program uses to draw its
windows, buttons and menus. Wayland and X11 are the two protocols a Linux program can use to put
a window on the screen; the KDOS desktop speaks Wayland.

Applications are ported with the toolkit their upstream uses: GTK 3 and GTK 4 with libadwaita,
WebKitGTK (both its GTK 3 and its GTK 4 API), Qt 5 and Qt 6, QtWebEngine, KDE Frameworks 6,
Kirigami, wxWidgets, FLTK and Tk, plus OpenJDK for the Java programs. The desktop itself is Qt 6
and KDE Frameworks 6: Plasma, KWin and KDOS's own settings pages, widgets and installer window
(see [Principles](../01-philosophy/principles.md#the-desktop-is-kde-plasma)).

A toolkit's *backend* is the part of it that speaks one of the two protocols:

- GTK, Qt and FLTK are built with both their Wayland and their X11 backends.
- wxWidgets is built on GTK 3.
- SDL is built with its Wayland backend alone, so an SDL program that asks for X11 opens no
  window.
- Tk and Motif have no Wayland backend, so their programs always run on Xwayland, described below.

The login profile, `/etc/profile.d/10-wayland.sh`, makes Wayland the first choice:

| Toolkit | How it chooses |
|---|---|
| GTK 3 and GTK 4 | `GDK_BACKEND` is left unset, so an application tries Wayland first; one that sets `GDK_BACKEND=x11` for itself gets the X11 backend |
| Qt 5 and Qt 6 | `QT_QPA_PLATFORM="wayland;xcb"`: the X11 (`xcb`) platform is used only when the Wayland plugin cannot start |
| Firefox ESR, Thunderbird | `MOZ_ENABLE_WAYLAND=1` |
| SDL | `SDL_VIDEODRIVER=wayland` |
| Java (AWT and Swing) | OpenJDK's AWT is built for X11 alone, so a Java program always runs on Xwayland |

**Programs that run on Xwayland.** A program with no Wayland path at all, such as Xastir (a Motif
program) or a Tk or Swing program, runs on [*Xwayland*](../06-reference/glossary.md#xwayland).
Xwayland is the X server KWin starts for the session and runs as one of its clients, on the
sockets in `/tmp/.X11-unix` that the boot creates. Two more kinds of program run there:

- VLC 3. Its Qt interface starts on X11 whatever `QT_QPA_PLATFORM` says, and only `cvlc`, run
  with `DISPLAY` unset, opens a Wayland video window.
- Lokalize, KTouch and LabPlot. They set the X11 platform for themselves at start-up, over
  `QT_QPA_PLATFORM`, to step around Wayland bugs of their own.

Xwayland is the only X server on the system:

- It serves native and boxed X11 programs alike.
- It is built with GLX, so an X11 program that draws through OpenGL works.
- The system carries the X core fonts (`misc-fixed`, Adobe's 75 dpi set and the cursor font) that
  Motif and Xt programs ask it for.

There is no Xorg server, and the login screen is SDDM's Wayland greeter, on KWin, with no X
server behind it.

**Open and Save dialogs.** Qt 6 and KDE applications show KDE's dialog, which they draw through
KDE's platform theme. The applications listed below ask the desktop's file-chooser
[portal](../06-reference/glossary.md#portal) for theirs. The portal is `xdg-desktop-portal-kde`,
so they get KDE's dialog too:

- GTK 4 applications;
- GTK 3 applications that use GTK's native chooser (`GtkFileChooserNative`, which the login
  profile's `GTK_USE_PORTAL=1` sends to the portal);
- Firefox ESR and LibreWolf, through their shipped preferences;
- Thunderbird, through `GTK_USE_PORTAL`;
- LibreOffice;
- Qt 5 applications (SMPlayer, VLC), whose platform theme, qt5ct, hands its dialogs to the
  portal.

A GTK 3 application that builds GTK's own dialog widget keeps GTK's: GIMP, Inkscape and AbiWord
do. A boxed application reaches the same portal.

**Colours, fonts and icons.** Qt applications read the palette, fonts and icons of the global
theme in force (`QT_QPA_PLATFORMTHEME=kde`), and GTK applications take the same colours through
Breeze's GTK theme. How each toolkit takes the accent is in [Theming](theming.md).

## Groups

A group is a set of software picked for one job, installed in one step. There is one list of
groups, and a group can have two halves:

- Its native ports are in `/ports/groups` (`ports/groups` in the source tree) and install with
  `sudo kdos update install <group>`.
- Its boxed applications are in the [catalogue](#what-the-catalogue-carries) and install with
  `kdos app install <group>`.

A group that both name is the same group, with the same title in both. A check enforces
this: `script/lib/imageset.py --check` (which preflight runs) refuses two titles for one
group, a group id that is a port's name, a member that does not exist, and a catalogue row named
after a port.

The installer offers both halves, the native groups first
([Installation](installation.md#8-applications)). Discover shows each group as one page under
**Groups**, both halves together. The installer ticks no group.

A boxed application is in a group only where no native program does its job. These boxed
applications have a native counterpart, so each is offered on its own and is in no group:

- Zathura and Sioyek read what Okular reads.
- HexChat and Claws Mail chat and mail where Konversation and Thunderbird do.
- GRASS maps the land where QGIS does.
- The GNOME duplicates (Disk Usage, Document Scanner, PCMan, Xarchiver, Chess, Quadrapassel) have
  a KDE program.

| Group | Title | Native ports: *Prebuilt*, or *Built from source* by choice | Box apps: *Box app* |
|---|---|---|---|
| `everyday` | Everyday apps: the LibreOffice suite and Thunderbird mail | LibreOffice, Thunderbird | — |
| `office` | Office and documents | LibreOffice, Calibre, TeXstudio, Xournal++ | PDF Arranger |
| `graphics` | Graphics, photos and 3D | GIMP, the GIMP manual, Krita, Inkscape, darktable, Blender | Scribus, Hugin, Luminance HDR, G'MIC, MeshLab, F3D, COLMAP |
| `multimedia` | Audio and video: players, recording and editing | VLC, mpv, OBS Studio, Audacity, Shotcut, HandBrake, Kodi, Easy Effects, qpwgraph, Mixxx, Subtitle Composer | Aegisub, the audio plug-ins (LSP, x42, Calf, ZynAddSubFX, DrumGizmo), Sonic Pi |
| `development` | Programming, debugging and electronics | Rust, Go, Node.js, Zig, gdb, Valgrind, strace, LLDB, podman-compose, Cutter with Ghidra's decompiler, Godot | VSCodium, Meld, Okteta, Heaptrack, Arduino IDE, PulseView, NanoVNASaver |
| `science` | Science, maps and engineering | Octave, QGIS, Stellarium, KStars, FreeCAD, KiCad, OpenSCAD, wxMaxima | Scilab, PSPP, Jupyter Notebook, ParaView, Siril, Jmol, PyMOL |
| `internet` | Mail, chat, more browsers and Nextcloud sync | Thunderbird, Chromium, LibreWolf, the Nextcloud sync client, Fractal | — |
| `games` | Games | SuperTux, SuperTuxKart, Neverball, Wesnoth, Xonotic, OpenTTD, Freeciv, Crawl, Brogue, NetHack, The Powder Toy, Chocolate Doom, Luanti, ScummVM, RetroArch's artwork and database | — |
| `windows` | Windows programs | Wine | — |
| `gaming` | Game tools, stores and launchers | GameMode, MangoHud, Winetricks, Wine, Moonlight | Heroic, Lutris, the Prism Launcher |
| `hardware` | Logitech keyboards and mice | Solaar | — |
| `build-tools` | Compilers and build tools | GCC, binutils, make, CMake, Meson, Ninja, pkgconf, autotools, bison, flex, fortify-headers | — |
| `kde-games`, `kde-education`, `kde-pim`, `kde-multimedia`, `kde-graphics`, `kde-utilities`, `kde-devtools` | KDE games; KDE education; KDE mail, calendar and contacts; KDE audio and video; KDE graphics; KDE utilities; KDE development tools | The KDE Gear meta port of each name, such as `kde-gear-pim` | — |
| `kde-network`, `kde-system`, `kde-artwork` | Each names what it installs, as in [Native groups](#native-groups) | KTorrent, KRDC and the rest; Filelight, Sweeper and the rest; the wallpapers and Oxygen | — |
| `kde-extras` | KDE twin-panel file manager, tag editor and photo organiser | Krusader, Kid3, KPhotoAlbum | — |
| `lang-zh`, `lang-ja`, `lang-ko` | Chinese, Japanese or Korean input and fonts | fcitx5's engine for the language, its GTK modules, Noto CJK | — |
| `lang-in` | Indic and Sinhala input | fcitx5's Indic tables and Sinhala Sayura, its GTK modules | — |

No group holds a *Box app · Proprietary* application. What each native group installs is in
[Native groups](#native-groups), and every catalogue row is listed by `kdos app list --all`.

## Native applications by need

Use this section to find a program for a job. Each table names the applications ported for one
kind of work. The names are the applications' own, and the command that starts each is its
upstream name.

**Where each one starts.** Applications with a window of their own have a row in Kickoff. The
rest, such as llama.cpp, Waypipe or ClamAV, run from a prompt. Three more kinds of program have
no row:

- A program that would exit at once from a Start row, with no argument and no setup. It runs from
  a prompt, and its desktop entry is hidden: `tig` outside a repository, `ledger` without a
  journal, `presenterm` without a file, `taskwarrior-tui` before `task` has written `~/.taskrc`,
  `rmpc` while no mpd is running, `newsboat` before `~/.config/newsboat/urls` lists a feed, `iamb`
  and `toot` before an account is set up, `zbarcam` with no camera, `dust`, and the sound-card
  modems `direwolf` and `ardopcf`.
- The viewers `timg`, `fx`, Frotz and Inlyne. They open a file from the file manager's Open With.
- Yamagi Quake II, which is started as `quake2` once its data is in place.

**KDE Gear.** KDE Gear is the KDE project's collection of applications. Every application of KDE
Gear is ported, the core ones in the base and the rest in the binhost, apart from five that
cannot work here:

- KJournald, which reads systemd's journal;
- KMag and KMouseTool, which need X11;
- Plasma Mobile's settings shell;
- colord-kde, whose Colour Management page would list only the devices colord knows, which under
  Wayland are never the displays. A display's ICC profile is chosen in System Settings → Display
  Configuration, and KWin applies it.

The tables name the Gear applications beside the rest; the
[ports catalogue](../06-reference/ports-catalogue.md) lists every one.

### Browsing the web and the small internet

| Application | What it is for |
|---|---|
| Firefox ESR | The default web browser, on GTK 3. Its shipped policies file turns off telemetry and application updates, its default preferences turn off Normandy's remote recipes, the region lookup by IP address and every network location source (Google's service and geoclue), so a page asking for the location gets none. Its connectivity probes are off; Safe Browsing, remote settings (certificate revocations and blocklists), add-on update checks and the push connection for site notifications stay on, and the Welcome tour names each. The Plasma Browser Integration extension is installed beside it, so its media and downloads reach Plasma's applets |
| Chromium | Chromium's browser, on GTK 3 |
| LibreWolf | A Firefox derivative with privacy defaults |
| Falkon | KDE's browser, on QtWebEngine |
| Konqueror, Angelfish | KDE's web browser and file manager in one; a small browser for phone and desktop |
| qutebrowser | A keyboard-driven browser with vim-like keys, on QtWebEngine |
| NetSurf | A small browser with its own layout engine, for old or slow machines |
| Lagrange | Gemini, Gopher, Spartan and Finger |

`w3m`, a text-mode browser, runs in a terminal and on a bare console.

A web page's Chinese, Japanese or Korean text shows as boxes in every browser until
`sudo kdos update install noto-cjk` has put their faces, the fonts that draw them, on the machine.
Those faces alone draw every Han character in its Korean form. If you read Chinese or Japanese,
install `lang-zh` or `lang-ja` instead, which brings the faces and that language's forms; see
[known gaps](../06-reference/known-gaps.md#chinese-japanese-and-korean-text-needs-a-font-that-is-not-on-the-base).

### Mail, chat and calls

| Application | What it is for |
|---|---|
| Thunderbird | Mail, calendar, contacts and feeds; the default handler for `mailto:` links, invitations and contact cards. Its telemetry and update checks are off, as Firefox's are |
| KMail, Kontact, KOrganizer, KAddressBook, Merkuro | KDE's mail, calendar and contacts, over Akonadi with its SQLite store. Akonadi starts the first time one of them is opened, so an account that uses Thunderbird runs none of it; after that, KDE's calendar reminder daemon starts it at each login so that reminders fire. Merkuro's contacts widget is left out of the system tray, because loading it starts Akonadi |
| Dino | XMPP chat with OMEMO encryption, file transfer, and voice and video calls (GTK 4) |
| Tokodon | Mastodon and the fediverse |
| Konversation, Quassel IRC | IRC. Quassel's core can stay connected while the client is closed |
| Mumble | Low-latency group voice chat, with the Mumble server for a LAN |
| KDE Connect | Files, clipboard, notifications and media control between this machine and a phone, and the handler for `tel:` links |

Matrix chat has two graphical clients, and neither is on the installation medium:

- **Fractal** is the native one, a GTK 4 program in the `internet` group: Discover installs it, or
  `sudo kdos update install fractal`. It keeps its session in the desktop's password store. It
  does encrypted and plain rooms, and it has no voice or video calls. After an automatic login the
  password store may not be running, and Fractal then shows "Secret Portal Error" in place of its
  login page: open KWalletManager, unlock the wallet, and start Fractal again.
- **Element** is a [box app](#what-the-catalogue-carries) from its publisher's repository:
  Discover installs it, or `kdos app install app.element`.

Terminal programs do these jobs too:

- `iamb` is a Matrix client;
- `aerc` reads mail over a local `notmuch` index;
- `profanity` is an XMPP client;
- `newsboat` reads feeds once `~/.config/newsboat/urls` lists them.

[Administration](administration.md#mail) sets mail up.

### Sharing files and reaching other machines

| Application | What it is for |
|---|---|
| qBittorrent | The default BitTorrent client, for `magnet:` links and `.torrent` files |
| KTorrent, Transmission, Deluge | Other BitTorrent clients |
| KGet | Queued, resumable downloads |
| FileZilla | FTP, FTPS and SFTP with a two-pane site manager |
| Syncthing Tray | Status and control of a local Syncthing, in the system tray or as a Plasma panel widget, with Syncthing actions in Dolphin's context menu |
| Nextcloud | The Nextcloud sync client: folders kept in step with a Nextcloud server, from the system tray, with each file's sync state on its icon in Dolphin; `nextcloudcmd` syncs from a prompt |
| Remmina | The default remote-desktop client, over RDP, VNC, SPICE and SSH |
| KRDC | KDE's VNC and RDP client |
| krfb, krdp | Share this desktop with another machine, over VNC or RDP. krdp is System Settings → Remote Desktop: its switch starts and stops the server, and its start-at-login option adds an autostart entry. Open the `vnc` or `rdp` name in [the firewall](administration.md#opening-a-service) first |
| FreeRDP | The RDP engine under Remmina, with its own SDL client, `sdl-freerdp` |
| wlvncc | A Wayland-native VNC client |
| Waypipe | Runs a Wayland program on another machine and shows its window here |

### Phones

These programs reach a phone's files or link it to this machine:

- `ifuse`, over `usbmuxd`, mounts an iPhone's or iPad's documents as a directory.
- Android File Transfer shows an Android phone's storage in a window.
  [Administration](administration.md#thunderbolt-phones-smart-cards-and-firmware-updates) covers
  connecting an Android phone over USB.
- KDE Connect, above, links a phone over the network once the `kdeconnect` firewall name is on
  ([Administration](administration.md#opening-a-service)).

### Office, documents and reading

| Application | What it is for |
|---|---|
| LibreOffice | The default for documents, spreadsheets, presentations, drawings and databases, once installed (the `everyday` group). Its help is online, its icons are Breeze and Colibre, and it carries no clip-art gallery and no document templates |
| Calligra | KDE's office suite: Words, Sheets, Stage and Karbon. On the installation medium, and what opens office documents until LibreOffice is installed |
| Gnumeric | A spreadsheet with careful statistics, reading Excel and OpenDocument |
| AbiWord | A word processor that reads and writes Word, OpenDocument and RTF |
| Okular | The default PDF viewer; also PostScript, DjVu, XPS and comics |
| PDF4QT | View and edit PDFs: annotate, redact, sign, compare, split and merge |
| Calibre | E-book library, converter and editor; its viewer is the default for EPUB, MOBI and FB2 |
| Arianna | KDE's EPUB reader and library |
| KOReader | An e-book and document reader with no toolkit, suited to small or old machines |
| GnuCash | Double-entry accounting for a household or a small business |
| HomeBank | Personal finance: accounts, budgets and reports |
| KCalc | The default calculator, on the Calculator key |
| Qalculate!, Kalk | Calculators with units, currencies and symbolic algebra |
| GoldenDict-ng | Dictionary lookup over StarDict, DSL, MDict and other formats |
| Skanpage | Scan a document's pages, recognise the text and save a searchable PDF |

`typst` and `ledger` run from a prompt; `ocrmypdf` adds a searchable text layer to a scanned PDF.

GoldenDict-ng ships with no dictionary and with its online sources turned off. You add them
yourself:

- Dictionary files copied into `/usr/share/stardict/dic` are found at its next rescan.
- A folder elsewhere is added under *Edit > Dictionaries > Sources > Files*.
- dict.org, Wikipedia and Wiktionary are ticked in the same dialog.

See
[GoldenDict-ng ships with no dictionary](../06-reference/known-gaps.md#goldendict-ng-ships-with-no-dictionary).

### Writing text, notes and typesetting

| Application | What it is for |
|---|---|
| Kate | The default text editor: tabs, split views, projects, a terminal panel and language servers |
| Ghostwriter | Distraction-free Markdown with a live preview |
| Geany | A lightweight programmer's editor (GTK) |
| Lite XL | A small editor with no toolkit, drawn through SDL |
| Zim | A desktop wiki of linked notebook pages, with a journal and tasks |
| QOwnNotes | Plain-text Markdown notes with a live preview |
| Xournal++ | Handwritten notes with a pen, a touchscreen or a mouse, and writing over a PDF, which it exports as a new one. Its formulas need TeX Live |
| TeX Live | TeX, LaTeX, pdfTeX, XeTeX, LuaTeX, MetaPost and BibTeX |
| TeXstudio | A LaTeX editor with a live PDF preview |
| LyX | A structure-first document processor that writes LaTeX |

Konsole is the terminal, and `Meta+Return` opens it. Yakuake is a Konsole that drops down from the
top of the screen. Konsole shows pictures in the terminal through the sixel, iTerm2 and kitty
protocols, which the image viewers and file managers of the terminal use. Its KDOS profile
follows the accent (see [Theming](theming.md#konsole-and-the-terminal-programs)).

### Scanning, OCR and printing

| Application | What it is for |
|---|---|
| Skanlite | Scan through SANE: preview, select and save |
| Skanpage | Multi-page document scanning with text recognition |
| gImageReader | OCR through Tesseract, from a scan, an image or a PDF |
| Printers, in System Settings | Add and configure CUPS printers, and watch the queue; system-config-printer does the same |

The printer drivers are ported with them:

- HPLIP, for HP printers and scanners;
- `brlaser`, for Brother monochrome lasers;
- SpliX, for Samsung, Xerox, Dell and Lexmark SPL printers;
- Gutenprint, and the Foomatic database;
- Epson's ESC/P-R driver (`epson-inkjet-printer-escpr`), for Epson inkjets that predate IPP
  Everywhere.

[Administration](administration.md#printing) covers the print service.

### Pictures, drawing and photos

| Application | What it is for |
|---|---|
| GIMP | Raster image editing and photo retouching; its manual is the `gimp-help` port, in the `graphics` group |
| Krita | Digital painting, illustration and frame-by-frame animation. Its welcome page shows "DEV BUILD", which upstream shows on every Qt 6 build; the port is Krita's release |
| Inkscape | Vector drawing in SVG, with PDF import |
| darktable, RawTherapee | RAW photo development |
| digiKam | Photo library: tagging, face recognition and RAW import, with showFoto |
| KPhotoAlbum | Tag pictures and videos with people, places and events, and find them by any mix of tags |
| Gwenview | The default picture viewer, RAW files included |
| Koko | A photo and video gallery by folder, place and date |
| gThumb | Browse, tag and edit photos and videos (GTK 4) |
| KolourPaint | A simple paint program |
| Spectacle | Screenshots and screen recordings, with an annotation editor; on the `Print` keys |
| Flameshot | Screenshots with an annotation editor |
| KColorChooser, KRuler, Kontrast | A colour picker, a screen ruler, and a contrast checker for text and background colours |
| Glaxnimate | Vector animation and motion design |
| Pencil2D | Hand-drawn 2D animation |
| Converseen | Batch image conversion and resizing |
| Font Manager | Browse, compare and enable fonts |
| swayimg | An image viewer with no toolkit |
| GrafX2, Goxel | Pixel art in the Deluxe Paint tradition, and a 3D voxel editor |

ImageMagick, `vips` and `exiftool` work from a prompt.

### Music and audio

| Application | What it is for |
|---|---|
| Elisa | The default music player, over the music collection its own scan of your music folders finds |
| Strawberry | A music player with stronger tag and collection tools |
| JuK, Rhythmbox, Audacious | Other music players |
| Kasts | Podcasts |
| Audacity, Tenacity, Kwave | Recording and audio editing |
| KRecorder | Voice clips |
| Audex | Rip an audio CD to FLAC, Ogg, Opus or MP3 |
| Ardour | A digital audio workstation: multitrack recording, editing and mixing |
| LMMS | Pattern-based music production with synthesizers and samples |
| Hydrogen | A drum machine and sequencer |
| Mixxx | DJ mixing: two or four decks with beat matching, key detection, effects, controller support, recording and internet broadcasting |
| MuseScore Studio | Music notation: write, play back, print and export scores |
| MusicBrainz Picard | Tag and rename music files from the MusicBrainz database |
| Kid3 | Edit the tags of many files at once, names from tags and tags from names, with `kid3-cli` for scripts |
| Easy Effects | Effects on PipeWire's audio: an equaliser, compressor, limiter and noise reduction on every application's sound or on the microphone, with the LSP plug-ins |
| qpwgraph | PipeWire's graph as boxes and wires: connect any program's audio, video or MIDI to any device or program, and save the wiring as a patchbay to restore it |
| Schism Tracker, MilkyTracker, Furnace, ft2-clone, pt2-clone | Trackers, from Impulse Tracker and Fasttracker II to chiptune |

In a terminal, `mpd` with `rmpc`, `termusic` and `cmus` play music; `sox` converts and edits.

### Video

| Application | What it is for |
|---|---|
| Haruna | The default video player, over mpv; on the installation medium |
| mpv | A player with no toolkit, with the `uosc` on-screen controls |
| VLC | VLC 3 with its Qt 5 interface; it runs on Xwayland. It is on the installation medium, as the Phonon back end Calligra plays sound through, and opens video, WebM audio and AC-3 when Haruna is removed. A new account starts VLC with its first-run privacy question already answered: it fetches no album art or track details from the network |
| SMPlayer, Celluloid, Dragon Player | Other players |
| PlasmaTube | YouTube through Invidious or Piped, and PeerTube |
| Kodi | A full-screen media centre for local and network media |
| Kdenlive, Shotcut | Multitrack video editing; Kdenlive is on the installation medium. MLT, the engine under both, is built without OpenCV, so neither has motion tracking |
| OBS Studio | Screen recording and live streaming, and a virtual camera other programs read as a webcam (see [Media, colour and time](administration.md#media-colour-and-time)) |
| HandBrake | Video transcoding, with `HandBrakeCLI` |
| Subtitle Composer | Writes, times and translates subtitles against the video and its waveform. It opens SubRip, SubStation Alpha, WebVTT and other subtitle files |
| Avidemux | Simple cuts, filters and re-encodes |
| MKVToolNix | Create, split and edit Matroska files |
| Kamoso, Camera | Pictures and video from a webcam |

Spectacle records the screen (`Alt+Print`); `ffmpeg` and `mediainfo` work from a prompt.

### Burning discs

K3b writes data, audio and video CDs, DVDs and Blu-ray discs, and copies them. Brasero and Xfburn
are simpler burners, on GTK. Two tools work from a prompt: `cdrdao` writes audio CDs
disc-at-once, and `growisofs` (from `dvd+rw-tools`) writes DVDs and Blu-ray.

### Files, disks and safety

| Application | What it is for |
|---|---|
| Dolphin | The file manager a double-clicked folder opens in |
| Krusader | A twin-panel file manager: copy between two folders side by side, archives as folders, folder compare and synchronise |
| Ark | The default archive manager for zip, tar, 7z and rar, which it opens read-only; comic books packed as 7z or rar open in `kdos-openarchive`, which extracts them |
| Filelight, QDirStat, KDiskFree | What is using the disk |
| KFind | Search for files by name, type, date, size and contents |
| Partition Manager, GParted | Create, resize, move and check partitions; the filesystem tools they drive are ported with them |
| GNOME Disks | Partition, format, encrypt, image and benchmark disks |
| ISO Image Writer | The default for disk images: writes one to a USB stick, checking a known distribution's signature |
| Impression | Write a disk image to a USB stick or memory card, or a Windows installer ISO to a bootable stick |
| Kup, Déjà Dup, KBackup | Scheduled backups; Kup is the one on System Settings' Backups page (see [Backups](administration.md#backups)). Déjà Dup's scheduler is not started at login, so its "Back up automatically" runs only once its monitor is added to the Autostart page |
| KeePassXC | The default password manager for KeePass databases, with one-time codes. Its own Secret Service is off, because KWallet serves that name (see [Passwords and one-time codes](administration.md#passwords-and-one-time-codes)) |
| KWallet Manager, KeepSecret | Browse the passwords the session's secret store keeps. The live medium has no secret store, so on it both report the service missing (see [Known gaps](../06-reference/known-gaps.md#a-login-that-typed-no-password-leaves-the-wallet-locked)) |
| Keysmith | One-time codes for two-factor sign-in |
| VeraCrypt, Plasma Vaults | Encrypted volumes and folders |
| Kleopatra, KGpg | OpenPGP and S/MIME certificates, over GnuPG; Kleopatra is the default for OpenPGP keys, encrypted files and signatures |
| Sweeper | Clear recent documents, histories, cookies, caches and thumbnails |
| ClamAV | Virus scanning. It ships no signature database: run `sudo freshclam` once, with a network, before the first scan |
| ImHex | A hex editor for reverse engineering |
| System Monitor, Resources | System monitors for processors, memory, GPUs, disks and network; System Monitor has the KDOS page of boxes, energy and slots |
| KSystemLog | The system, kernel, authentication and cron logs in tabs, with filters. It runs as you: an administrator (a member of `wheel`) reads the system and authentication logs, and anyone else only the cron log; the kernel tab stays empty (see [Known gaps](../06-reference/known-gaps.md#ksystemlogs-kernel-tab-is-empty)) |

**Solaar** pairs Logitech receivers with keyboards and mice, shows their batteries, and changes the
settings kept in the device, such as pointer speed, wheel mode and swapped function keys. The
user at the desk needs no password for it.

In a terminal, `mc` and `btop` do the same jobs; see [The desktop](desktop.md#files).

### Virtual machines and remote consoles

A virtual machine is a whole computer imitated in software, so that another operating system can
run in a window. Virtual Machine Manager (`virt-manager`) creates and runs virtual machines
through libvirt and QEMU, and shows their consoles over SPICE or VNC. QEMU runs from a prompt as
well. The libvirt services these need, `62_virtlogd` and `63_libvirtd`, are listed in
[Administration](administration.md#services).

### Maps and navigation

| Application | What it is for |
|---|---|
| Organic Maps | Offline maps with search and turn-by-turn routing; the default for `geo:` links |
| Marble | A virtual globe and world atlas |
| KTrip, Itinerary | Public transport journeys and departures; travel bookings and tickets |
| KWeather | Weather forecasts for saved places |
| GPXSee | View and analyse GPS tracks over offline maps |
| QMapShack | Topographic maps, elevation models and GPS tracks |
| Viking | Manage GPS tracks, waypoints and routes on maps |
| JOSM | Edit OpenStreetMap data (Java) |
| OpenCPN | Chart plotting and navigation for boats |
| QGIS | A full geographic information system; see below |

### Reference, learning and offline knowledge

| Application | What it is for |
|---|---|
| Kiwix | Read ZIM libraries, such as Wikipedia, offline; the default for `.zim` files. `kiwix-serve` serves them to other machines |
| Zeal | Offline API documentation sets |
| Kolibri | An offline learning platform of courses and quizzes |
| Stellarium | A planetarium |
| KStars | KDE's planetarium, with planning tools, and Ekos, which runs a telescope, its camera and its focuser through INDI drivers. The drivers are INDI's main set; those for ZWO, QHY and most other makers' cameras are not ports |
| Celestia | A 3D space simulator |
| Kalzium | The periodic table of the elements |
| KAlgebra, KmPlot, Kig, KBruch | Graphing, function plots, interactive geometry and fractions |
| Step, Rocs | A physics simulator; graph theory |
| KTurtle, KGeography, KTouch | Programming, geography and touch typing |
| KWordQuiz, Parley, Kanagram, KHangMan, KLettres, Artikulate, Kiten | Vocabulary, letters, pronunciation and a Japanese reference |
| Minuet, Blinken | Ear training; a memory game |
| Kalm | Breathing exercises |
| GCompris, Tux Paint | Activities and drawing for young children |

KDOS has two books of its own:

- The KDOS book is on every machine. It opens in the browser from the menu's Library, and
  `kdos-doc` opens it from a prompt.
- *KDOS from Scratch*, which tells how the system is built, is installed with
  `sudo kdos update install kdos-kfs`.

Both open in the Help Center, KHelpCenter, beside every KDE application's handbook once it is
installed (`sudo kdos update install khelpcenter`).

### Local AI, speech and translation

These programs run on this machine's processor and send nothing to a remote service. None is on
the installation medium. Each is a port, installed with `sudo kdos update install <port>`:

| Program | What it is for |
|---|---|
| llama.cpp | Local language models, from a prompt, as a local server, and from KRunner as [`ask <question>`](../04-programs/plasma-shell.md#ask) |
| whisper.cpp | Speech to text, the port `whisper.cpp`. The `base.en` model is a port of its own, `whisper-model-base-en`, which puts it in `/usr/share/whisper.cpp/models`; with both installed, Dolphin's **Transcribe** action uses them |
| Piper | Text to speech, the port `piper`; `kdos speech voice get` fetches a voice for it |
| translateLocally | Machine translation |

### Software radio

| Application | What it is for |
|---|---|
| GNU Radio | Signal-processing blocks and GNU Radio Companion, for building receivers and transmitters |
| Gqrx, SDR++, CubicSDR | Receivers with a spectrum and waterfall |
| SDRangel | Receive, transmit and decode many modes |
| SatDump | Receive and decode weather and science satellites |
| Universal Radio Hacker | Record, demodulate and decode wireless protocols |
| Inspectrum | Inspect a recorded signal |

The drivers for RTL-SDR, HackRF, Airspy, LimeSDR, USRP and the FUNcube Dongle, and SoapySDR over
them, are ported with them.

### Amateur radio and mesh networks

| Application | What it is for |
|---|---|
| WSJT-X, JS8Call | FT8, FT4, WSPR and other weak-signal modes; keyboard messaging |
| fldigi, flmsg, flamp, flrig | Sound-card digital modes, message forms, multicast file transfer and rig control |
| FreeDV | HF digital voice |
| QSSTV | Slow-scan television |
| Gpredict | Satellite tracking and pass prediction |
| CHIRP | Program a radio's memory channels |
| KLog | A logbook |
| Pat, ARDOP | Winlink email over radio |
| Xastir | APRS maps and messaging (Motif, on Xwayland) |
| xnec2c | Antenna modelling |
| Nomad Network, Sideband | Messages and pages over a Reticulum mesh |
| Contact | A terminal client for a Meshtastic radio |

The Meshtastic and RNode firmware images are ported as well, to flash a LoRa radio with no network.

### CAD, electronics, 3D printing and 3D

| Application | What it is for |
|---|---|
| FreeCAD | Parametric 3D CAD, with FEM through CalculiX and meshing through Netgen and Gmsh |
| SolveSpace | Parametric 2D and 3D CAD with a constraint solver |
| OpenSCAD | Solid models written as scripts |
| LibreCAD, QCAD | 2D CAD with DXF |
| KiCad | Schematics, PCB layout, Gerber viewing and SPICE simulation, with its official libraries |
| Horizon EDA, LibrePCB | Other schematic and PCB tools |
| Qucs-S | Circuit simulation over ngspice |
| Digital, Logisim-evolution | Digital logic design and simulation for teaching |
| PrusaSlicer, OrcaSlicer, Cura | Slice 3D models into G-code for a printer |
| Blender | 3D modelling, sculpting, animation and rendering. Needs a processor with SSE4.2 ([Known gaps](../06-reference/known-gaps.md#blender-needs-a-processor-with-sse42)) |
| LinuxCNC, bCNC, Candle, CNCjs | Drive a CNC machine or a laser |

### Science, data and development

| Application | What it is for |
|---|---|
| GNU Octave | MATLAB-compatible numerical computing |
| R, RKWard | Statistics, and a KDE front end to R |
| wxMaxima | Computer algebra in a worksheet over Maxima: solve, integrate, differentiate and simplify symbolically, and plot through gnuplot. `maxima` is the same program at a prompt |
| LabPlot, Veusz | Plots and data analysis |
| Cantor | Worksheets over Python, R, Octave, Maxima, Lua, Qalculate and KAlgebra |
| QGIS | Desktop GIS |
| JupyterLab | Notebooks served on this machine |
| Spyder | A scientific Python IDE |
| Qt Creator, KDevelop | IDEs for C, C++ and Qt; KDevelop with PHP and Python support. No Qt API documentation is installed for their Help ([Known gaps](../06-reference/known-gaps.md#qt-creator-and-kdevelop-show-no-qt-documentation)) |
| KDiff3, Kompare, Git Cola | Compare and merge files; view a patch; a Git GUI |
| Umbrello | UML diagrams, with code import and generation |
| KCachegrind, Massif-Visualizer | Valgrind's profiles and heap snapshots |
| Cutter | Reverse engineering over Rizin: disassembly, graphs and a debugger. Ghidra's decompiler for it is the separate `rz-ghidra`, which the group installs with it; without it the Decompiler tab says `No Decompiler available`. `rizin` is the same engine at a prompt |
| Godot | A 2D and 3D game engine and its editor, with the templates that export a game for KDOS (see [Known gaps](../06-reference/known-gaps.md#a-game-exported-from-godot-runs-on-musl-only)) |
| Accessibility Inspector, Kirigami Gallery | The accessibility tree a program publishes; every Kirigami component, for developers |
| DB Browser for SQLite | Create, browse and query SQLite databases |

### Clinic, shop and family

These ports serve a clinic, a shop or a family:

- DCMTK handles medical DICOM images.
- Zint and gLabels make barcodes, labels and business cards, and `ptouch-print` prints on Brother
  P-touch label printers.
- Gramps keeps a family tree.
- The Tryton client and GNU Health run a clinic's records.

### Accessibility

These programs help with accessibility:

- Orca is the screen reader, and reads the whole desktop.
- Dasher enters text by steering a pointer or a switch.
- KMouth speaks typed sentences and phrase books.
- Kontrast checks a pair of colours against the contrast guidelines.

What each does on this desktop is in [Accessibility](accessibility.md).

### Windows programs

Wine runs Windows programs, 64-bit and 32-bit. Wine Mono and Wine Gecko are ported with it, so a
program that asks for .NET or for Wine's HTML engine does not wait for a download.

Before you install Wine, double-click the Windows program anyway. A window names what does the same
job on KDOS and offers to find it in Discover, or to add its site as a [web app](#web-apps). Once
Wine is installed, a double click runs the program instead.

### Web apps

A web app is a site in a window of its own, with its own icon in the menu and the task bar. Open
**Web Apps**, then type the site's address or choose one of the suggestions, such as WhatsApp,
Microsoft Teams or Google Drive. Each web app signs in separately, so two of the same site can hold
two accounts. Removing one deletes its logins and its data. Web apps open in Firefox, which has to
be installed. [Web Apps](../04-programs/plasma-shell.md#web-apps) says how they are kept.

### Games and emulators

The games are native ports, each with its free data set:

- OpenTTD, The Battle for Wesnoth, SuperTux, SuperTuxKart, Luanti, Warzone 2100, Endless Sky,
  Freeciv, Widelands, Xonotic, Cube 2: Sauerbraten, Pioneer, Cataclysm: Dark Days Ahead, Dungeon
  Crawl Stone Soup, Brogue, Neverball, The Powder Toy, Flare and DDraceNetwork;
- Freedoom, with the Chocolate Doom, Crispy Doom and dsda-doom engines;
- every KDE game (KPatience, KMines, Knights against Stockfish, KSudoku, Kolf, Bomber, KSirK and
  the rest) and GNOME's card and puzzle games;
- `chess-tui`, chess in a terminal against Stockfish.

Engines for games you own are ported too: Yamagi Quake II, Ironwail, ioquake3, DevilutionX,
OpenRCT2, fheroes2 and ScummVM.

**Emulators.** RetroArch's cores for Game Boy Advance, Game Boy, SNES, NES, Mega Drive,
PlayStation, Nintendo 64 and Nintendo DS are ports, the first five on the ISO. A core is the part
of RetroArch that imitates one machine. RetroArch's menu is RGUI, which needs no artwork. Two
ports in the `games` group add to it: `retroarch-assets` brings the artwork of the Ozone, XMB and
GLUI menus, and `libretro-database` the database its scanner names games by.

The standalone emulators are mGBA, Mednafen, DOSBox Staging, DOSBox-X, Fuse (ZX Spectrum), VICE
(Commodore), Hatari (Atari ST), Stella (Atari 2600), Mupen64Plus, Amiberry (Amiga), PPSSPP and
openMSX.

**Moonlight** plays a game that runs on another computer, over the network. That computer runs
Sunshine or another GameStream host. Moonlight shows its picture through the graphics card's
video decoder and sends it your keyboard, mouse and controllers.

**Game stores and launchers** are boxed:

- the Heroic Games Launcher (Epic, GOG and Amazon), Lutris and the Prism Launcher for Minecraft,
  in the catalogue's `gaming` group;
- Steam, which is proprietary and so offered on its own (`kdos app install app.steam`).

Each is its publisher's own package or download, built on this computer over the `rt-gaming`
runtime. A [runtime](../06-reference/glossary.md#runtime) is a layer of libraries that several
boxed applications share. This one carries a newer Mesa than Debian's, the Vulkan drivers, and
every GL and Vulkan library in 32-bit as well as 64-bit for the 32-bit Steam client and Windows
games.

Each store or launcher downloads its games, and the Wine or Proton builds that run them, into its
box at run time. MangoHud is in the runtime: a game started with `MANGOHUD=1` in its launch
options draws the overlay. Steam's games run in Valve's own container runtime inside the box;
what that nested sandbox cannot do is in [Known
gaps](../06-reference/known-gaps.md#a-boxed-game-draws-through-the-boxs-mesa-in-a-sandbox-that-cannot-mount-its-own-proc).
See [What the catalogue carries](#what-the-catalogue-carries).

### Services for a LAN

A few ports are servers for a small network rather than applications: Radicale (calendars and
contacts), maddy (mail), ngIRCd (IRC), MiniDLNA (media for televisions) and Network UPS Tools. Two
sections of the Administration chapter cover running them:

- [Administration](administration.md#services) lists the service that starts each one and what it
  needs before it will start.
- [Opening a service](administration.md#opening-a-service) names the firewall rule other machines
  need to reach it.

### Programs for old hardware

These programs use no GTK or Qt, which suits the oldest hardware and software rendering:

- Lite XL, KOReader, GrafX2, Goxel and the trackers;
- the `uosc` controls for mpv;
- Sniffnet (network traffic by host and program);
- Inlyne (a Markdown viewer);
- Surfer (a waveform viewer for simulation traces).

mpv and `swayimg`, listed above, need no toolkit either.

## Default applications

A default application is the one that opens when you double-click a file or follow a link. This
section tells you which application KDOS picks for each kind of file, and how to pick a different
one.

One list decides the defaults: `/usr/share/kdos/xdg/kde-mimeapps.list`. It names the KDE
application for each job, unless an application KDOS ports is clearly better at that job.

Your own choice outranks that list. It is saved in `~/.config/mimeapps.list`, and you can make it
in two places:

- in Dolphin, the file manager, with **Open With**, *Other Application…* and *Set as default app
  to open … files*;
- in System Settings, on the Default Applications page (for a role, such as the web browser) or
  the File Associations page (for one type of file).

The table lists the shipped default for each role, and the other ported applications that can do
the same job.

| Role | Default | Also ported |
|---|---|---|
| Web, `http:` and `https:` links | Firefox ESR | Falkon, Konqueror, Chromium, LibreWolf |
| Mail (`mailto:`), invitations and contact cards | Thunderbird | KMail, Kontact, KOrganizer, KAddressBook, Merkuro |
| Office documents, spreadsheets, presentations, drawings | LibreOffice; until it is installed, Calligra, on the installation medium | |
| Folders | Dolphin | |
| Archives | Ark, which reads rar through libarchive; comic books packed as 7z or rar in `kdos-openarchive` | |
| Text and source code | Kate | |
| Pictures, camera RAW | Gwenview; Canon CR3 and Nikon NRW in darktable; JPEG 2000, DDS, OpenEXR and HDR in Okular; Windows metafiles in Inkscape; GIMP's own `.xcf` in GIMP | KolourPaint, GIMP, Krita, Inkscape, darktable |
| PDF, PostScript, DjVu, XPS, comics | Okular | PDF4QT |
| E-books | Calibre's viewer | Arianna, Okular |
| Video, WebM audio, AC-3 | Haruna | mpv, VLC, SMPlayer, Dragon Player |
| Music | Elisa | Strawberry, JuK |
| Terminal | Konsole | Yakuake |
| Screenshots and screen recording | Spectacle, on the `Print` keys | Flameshot |
| Calculator | KCalc, on the Calculator key | Qalculate!, Kalk |
| Remote desktop, `rdp:`, `vnc:` and `spice:` links | Remmina | KRDC |
| `ssh:` links | A shell in Konsole | |
| Torrents, `magnet:` links | qBittorrent; until it is installed, KTorrent, on the installation medium | |
| Disk images | ISO Image Writer | Impression |
| Offline library, `.zim` | Kiwix | |
| Map locations, `geo:` links, Organic Maps maps (`.mwm`) | Organic Maps | Marble |
| Password databases, `.kdbx` | KeePassXC | KeepSecret |
| OpenPGP keys, encrypted files and signatures | Kleopatra | KGpg |
| Phone numbers, `tel:` links | KDE Connect | |

**Ark and disk images.** When you choose Ark on the Archive manager row of System Settings'
Default Applications page, the page notes that Ark may not open every file type. Its details name
one type, ISO images. Ark can read them, but they stay with ISO Image Writer. *Open All in Ark*
there would make Ark the default for disk images as well.

**When a default is not installed.** A row of the list may name several applications, best first.
The first one that is installed opens the file. The video rows, for example, name Haruna and then
VLC, and both are on the installation medium. So a video plays in Haruna, and in VLC once Haruna
is removed, with nothing else to change.

A default outside the base, such as Thunderbird or LibreOffice, takes effect once its port is
installed. Until then, and after its application is removed, a row falls through to another
installed application that claims the type.

The office rows name Calligra, which the base carries, behind LibreOffice. So a document opens in
Calligra until LibreOffice is installed. Calligra opens Word's `.docx`, Excel's `.xlsx` and
PowerPoint's `.pptx`, and saves back only `.docx`: a spreadsheet or presentation from Office is
saved as OpenDocument (`.ods`, `.odp`), which Office opens. To keep an Office file in its own
format, install LibreOffice. The base carries Carlito and Caladea, whose letters are as wide as
Calibri's and Cambria's, so a document written in those fonts keeps its line and page breaks.

The base carries no mail program and no calendar. Three kinds of file or link behave accordingly
until you install one:

- **Office documents Calligra does not open.** OpenDocument and Office Open XML files are zip
  files underneath, so `/etc/xdg/mimeapps.list` keeps Ark from claiming them. Some of these files
  have no installed application that claims them: a macro-enabled `.docm`, `.xlsm` or `.pptm`, an
  OpenDocument formula, or any office document once Calligra is removed. Opening one of those,
  from Dolphin or from a GTK application, shows a note. The note says that no office program is
  installed and that LibreOffice is in the `office` group, which you install from Discover or
  with `sudo kdos update install office`.
- **Mail links.** A `mailto:` link opens a note that no mail program is installed and that
  Thunderbird is in the `internet` group (`sudo kdos update install internet`). Until then the
  Email client row of the Default Applications page shows that note's entry, *No Mail Program*.
- **Calendar invitations.** Kate and Okular's text viewer both claim `text/calendar`, the type of
  an invitation, as plain text. The same file, `/etc/xdg/mimeapps.list`, keeps them from opening
  invitations. So an invitation shows the Open With chooser, and the Default Applications page
  names no calendar.

Once LibreOffice or Thunderbird is installed, by the `everyday`, `office` or `internet` group or
on its own, the default this table names opens them.

## Discover

Discover is the software centre: the window where you find, install, update and remove software. On KDOS it shows what KDOS has, and only that. There is no Flatpak, no Flathub, no
ratings or reviews from a server, and no "Get New…" downloads anywhere in the desktop.

Opening Discover asks the release server for its signed indexes (the tree, the binary-host index
and the image manifest) at most once an hour. An index is a list of what the release holds, and
the signature lets your machine check that the list is the release's own. Opening Discover
downloads no package and no source. Each source below reaches the network only when you press a
button that says it will.

The table names each source under *Origin*, with what it lists and what installing from it does.

| Origin | Lists | Installing |
|---|---|---|
| `kdos-packs` | Every pack in the pack store, and the catalogue's applications whose pack is there | A box over that pack, offline |
| `medium` | The packs and application sets on the boot medium, and the catalogue's applications whose pack is only there | Offline, verified as each pack mounts |
| `kdos-store` | The catalogue's applications with no pack anywhere, the catalogue's groups, and Debian's desktop applications that the catalogue does not name, from the Debian catalogue shipped on the image, less those that cannot work in a box | Built from Debian packages in a box of its own, over the network, and each says so before it starts; a Debian application's box is `deb.<package>` |
| `kdos-boxes` | Boxes that no application above accounts for, such as one you made with `kdos-box create` | Removal only |
| `kdos-ports`, labelled *Prebuilt* | The host's own software: every installed port, and every port the release's binhost holds | Prebuilt from the binhost, with what it lacks, as an administrator, once `kdos update fetch` has fetched the release's signed index. Discover removes a port installed on request that nothing installed needs; a port of the image, one with no world line or one another installed package needs is part of the system and has no Remove; see [Removing a port](#removing-a-port) |
| `kdos-ports-source`, labelled *Built from source* | Each port the binhost holds, as a second origin of the same application | Built on the machine from its recipe, by `kdos update install --source`, with an administrator's password every time; what it lacks comes prebuilt or is built too, as System Settings › System Versions › Installing software says |
| The system update | The next KDOS release, as an A/B update (see [Keeping it current](administration.md#keeping-it-current)) | Written into the other slot; **Restart** starts it |
| Firmware | Firmware updates fwupd knows for this machine's devices, from the metadata snapshot each release carries | Applied by fwupd; system firmware at the next restart |

Discover labels every application by how it installs. The label appears in three places: in each
list row under the application's name, beside the Install button on its page, and on the pages
under **By how it installs**, one per label.

| Label | Meaning |
|---|---|
| *Prebuilt* | Downloads a ready-made KDOS package, signed by the release |
| *Built from source* | Compiles on this computer; it takes longer and needs the build tools |
| *Box app* | Runs in its own container with a Debian userland; built on this computer the first time |
| *Box app · Proprietary* | The same, and downloaded from its vendor under the vendor's licence, which Discover shows before anything is downloaded |
| *Pack* | Composed from a KDOS pack into a box of its own; nothing is built |

**Choosing how a port installs.** A port offers both of its labels in the source picker. *Prebuilt*
comes first unless System Settings › System Versions › Installing software says to build. Before
it asks for the password, Discover asks a question that repeats the label: "**GIMP** (Prebuilt):
Installs 12 packages; downloads 180 MB", or for a mixed plan "Installs 12 prebuilt and builds 2
from source". The details of each lane, meaning each way of installing, are in
[Discover](../04-programs/discover.md#how-each-application-installs).

**Boxes, sets and packs.** An application in a box carries a *Runs in a box* badge on its page.
The badge opens the box's page in System Settings. Double-clicking a `.ktar` set or a `.kpack`
pack in Dolphin opens it in Discover, which installs it offline. A stick holding a set is offered
in a notification when it is plugged in. A pack is explained under
[What an alien app is](#what-an-alien-app-is), and a set under
[Carrying a set to another machine](#carrying-a-set-to-another-machine).

**When Discover uses the network.** Opening Discover, and **Refresh** on its Updates page, fetch
the newest signed release information at most once an hour. A Refresh after a check that found no
network, or after a USB stick was opened or taken out, asks again at once. On the live medium, and on a computer installed with one system slot,
they fetch the release's signed package index instead, since there is no second slot to update.
Nothing else in Discover touches the network until an install says so.

**The update tray.** The update tray in the panel is Discover's. It says when a system update is
ready, when one is installed and waiting for a restart, and how many known vulnerabilities the
update closes. It never installs anything by itself. On the live medium the tray says nothing
about an available update, which could not be kept there. It still shows a running update job or a
pending restart.

**Groups and the prompt.** `kdos app` is the same catalogue from a prompt; see
[Finding and installing](#finding-and-installing). Discover's **Groups** are the
[groups](#groups), one page each with the group's ports and its boxed applications. A group's
page offers its set, which is the boxed half of the group. Installing the set builds that half
from Debian packages over the network, member by member, as `kdos app install <group>` builds it.
The native half is installed with `sudo kdos update install <group>` or in the installer, or one
port at a time from Discover.

## What an alien app is

Most of what follows in this chapter is about boxed applications, also called alien apps. This
section says what one is, and introduces three words the later sections use: *box*, *store box*
and *pack box*.

An [*alien app*](../06-reference/glossary.md#alien-app) is a graphical application that this
repository does not compile. It runs in a *box*: a rootless Podman container of its own, named
after the application's catalogue id (`app.scribus`, `app.hugin`). A container is a separate
system that runs on the same kernel as the host, with its own files and libraries. Podman is the
program that runs containers, and *rootless* means it runs them as you, without administrator
rights.

A box shares your home directory by default, so the files you work on are the same files inside
and outside it. A box is a packaging boundary, not a security boundary against you; see
[The security model](../03-architecture/security-model.md).

An alien app reaches your machine by one of two routes, and the route decides what kind of box it
gets:

- **Installed from the catalogue**, it is a stack of container images this machine builds: a base
  system, a shared runtime (for example the GTK or Qt libraries), and the application on top. Its
  box, a *store box*, is created over that top image. The container engine keeps the box's
  writable layer, the place where the box's own changes are stored, in its own storage.
- **Imported from an exported set**, it is a [*pack*](../06-reference/glossary.md#pack): a
  read-only filesystem image. The pack daemon `kdos-packd`, a background service, checks the
  pack's hash, and its signature where there is one, before it mounts anything. An exported pack
  holds the application's whole flattened root, base and runtime included. Its box, a *pack box*,
  is that pack with a writable layer composed over it, kept under
  `~/.local/share/kdos/boxes/<name>/`.

Either way the application behaves like a native one. It has a row in Kickoff, it opens the file
types it claims, it can be your default handler for a type, and it has a command you can type at
a prompt. You notice the container only on the first launch of a session, which is slower.

## What the catalogue carries

The catalogue is the list of boxed software KDOS offers. Read this section to learn what is in it
and where each application's files come from.

The catalogue is one file, `/usr/share/kdos/appstore/catalogue` (in the source tree,
`src/system/kdos-appbox/catalogue`). It describes software and does not contain it. Nothing is
baked into the ISO, and Podman builds an application on the machine that asks for it. Discover,
the installer and `kdos app` all read this one file, so a row added to it is offered by all
three.

The file is made of rows, and each kind of row describes one kind of thing. Counted in the
shipped file:

| Row kind | Count |
|---|---|
| Applications (`app`) | 95 |
| Shared runtimes (`runtime`) | 8 |
| Bases (`base`) | 2 |
| Data sets (`data`) | 2 |
| Groups (distinct names on `group` rows) | 6 |
| Commands meant to be typed (`cmd`) | 24, in 15 applications |
| Publishers' downloads (`bin`) | 8 |

A [*runtime*](../06-reference/glossary.md#runtime) is a layer of libraries that many applications
share, and a *base* is the system underneath. The runtimes are `rt-gtk`, `rt-qt`, `rt-kde` (built
on `rt-qt`), `rt-media`, `rt-sci`, `rt-electron`, `rt-gaming` and `rt-wine` (built on
`rt-gaming`). Each application is built on one runtime, or directly on a base. Each runtime is
built on a base or on another runtime. So a runtime is built and stored once, however many
applications use it. The two bases are:

- `base` — Debian 13 (trixie), built from Debian's dated `debian:trixie-20261123-slim` image, with
  what every graphical application needs: fonts, icon themes, the Breeze GTK theme the session
  names, the Mesa GL and VA-API libraries, D-Bus and the XDG utilities;
- `alpine` — the `alpine:3.24.1` image, about 3 MB of busybox and musl, a clean scratch system to
  try something in. It has no packages of its own, and no application is built on it. busybox is
  one program that provides the common command-line tools, and
  [musl](../06-reference/glossary.md#musl) is a small C library.

Most rows are packages from the Debian archive. The applications Debian does not carry come from
their own publishers. Your computer fetches them when you install them, and KDOS never hosts
them. Debian's package manager resolves what they need from the archive as usual. The table says
where each of these applications comes from:

| From | Applications | How |
|---|---|---|
| A `.deb` on the project's GitHub release page | VSCodium, Joplin, Bruno, LocalSend, Vesktop, Bitwarden, Obsidian, Heroic, Lutris | The newest release's package, handed to Debian's package manager |
| The publisher's own `.deb` download | Discord, Zoom, Steam (`repo.steampowered.com`) | The same way |
| The publisher's apt repository, checked against its signing key | Brave, Signal, Element, Google Chrome, Microsoft Edge, Visual Studio Code, Spotify, Slack, 1Password, Sublime Text, Opera | The publisher's packages, from its repository |
| Each publisher's "latest" download | Telegram, Zotero, Postman, JetBrains Toolbox | The archive, unpacked into the box under `/opt` |
| An archive on the project's GitHub release page | Prism Launcher, Anki, Logseq | The newest release's archive, the same way |
| The Tor Project | Tor Browser | The newest release, accepted only when its signature is by the Tor Browser developers' key |

Two details apply to these downloads:

- A GitHub release is the one the page's *latest* link leads to. The fetch asks nothing of
  GitHub's rate-limited API, so it works behind a shared address too.
- An unpacked download ships no Start-menu entry and no command, so both are written for it. It
  belongs to you inside its box, so one that updates itself (Telegram, Tor Browser, the JetBrains
  Toolbox) can.

**Proprietary applications.** Fourteen of these are proprietary: Google Chrome, Microsoft Edge,
Visual Studio Code, Discord, Spotify, Zoom, Slack, Obsidian, 1Password, Sublime Text, Opera,
Steam, Postman and the JetBrains Toolbox. The computer that installs one downloads it from its
vendor, under the vendor's licence. KDOS does not host or redistribute any of them. Each is
labelled *Box app · Proprietary*. Discover's page for one says so before you install it, and
`kdos app install` prints the licence and its terms before it downloads anything. Brave, Signal
and Element are free software from their publishers' repositories and carry no such label.

**Browser engines and saved logins.** The Electron and Chromium applications get the arguments a
browser engine needs in a box on their launchers (see
[kdos-appbox](../04-programs/kdos-appbox.md#browser-engines)). Those that keep logins in the
Secret Service, the desktop's password store, are granted it when their box is made.

How the Debian packages are pinned is described under
[The Debian snapshot](#the-debian-snapshot).

### What the rows cover

The rows are applications KDOS does not build natively, and a few alternatives to ones it does. A
KDE application has a row only when it has no port, as Okteta and Heaptrack do. A boxed
copy of a ported one would be a second Start-menu entry of the same name.

The rows cover:

- document readers and note-taking;
- page layout and panorama stitching;
- mail and chat;
- 3D viewing and reconstruction;
- electronics viewers and logic analysis;
- audio routing and effects;
- development tools;
- a wide range of science: chemistry and materials codes, astronomy, GIS, statistics, biology and
  numerical computing;
- a few utilities and games.

The catalogue's groups are `office`, `graphics`, `multimedia`, `development`, `science` and
`gaming`. They are the boxed halves of the [groups](#groups), and they are how Discover and the
installer offer the catalogue. The installer ticks none. The base and runtime an application needs
come with it; they are never chosen on their own.

Each row is labelled *Box app*, or *Box app · Proprietary* when its `about` row's licence is
`LicenseRef-proprietary`. That value says the vendor's licence governs the application, and it
marks the fourteen proprietary rows above. No group holds one of them. Steam is offered on its
own, beside the `gaming` group of Heroic, Lutris and the Prism Launcher.

## Finding and installing

This section tells you how to look through the catalogue and install a boxed application from it.
`kdos app` is the catalogue at a prompt. Installing needs no `sudo`: the images are kept in your
own image store. Each line below says what its command does:

```sh
kdos app list                        # what is installed here, Debian boxes from Discover too
kdos app list --all                  # every application and data set, with its state and label
kdos app groups                      # the six groups and what is in each
kdos app search image                # match id, name, category and summary
kdos search image                    # the same, and the ports and groups of ports as well
kdos app info app.scribus            # name, category, label, state, what it is built on, a size estimate
kdos app install app.scribus         # one application
kdos app install graphics            # a whole group
kdos app install app.scribus --dry-run # print what would be built, without building it
kdos app install --pending           # the applications chosen during installation
```

`kdos app show` is another name for `info`. Every verb that builds, removes, exports or imports runs
`kdos-appbox` to do the work.

Two limits apply before you start:

- **Installing needs a network and takes minutes**: several for one application, the better part
  of an hour for a large group. An exported set installs offline instead; see
  [Carrying a set to another machine](#carrying-a-set-to-another-machine).
- **On a live session, what you install does not outlast the session.** A live session is KDOS
  running from the boot medium, before it is installed to disk. Installing works there, but the
  result is held in memory. The details are under
  [Installing on a live session](#installing-on-a-live-session).

### What an install builds

Installing builds the application on this machine, one image per layer. Installing Scribus builds
`kdos/base`, then `kdos/rt-qt`, then `kdos/app.scribus`, in that order, and then creates the box.
The next Qt application finds the base and the runtime already built, and needs only one more pass
of Debian's package manager.

`--dry-run` prints the generated container build files instead of building. It counts a shared
runtime once, as a real install would.

Sizes are shown as estimates everywhere, for two reasons: what the package manager resolves
depends on the snapshot, and shared layers are stored once however many applications use them.
For an application that is not installed, `kdos app info` adds the base and runtime this computer
has not built yet, and names them. So before the first install on a base it reads, for example,
`8.6M (an estimate), 595M with rt-gtk and base, which this computer has not built`.

When you install several applications and one fails, the others stay installed and the failure is
named, as `N of M did not install`. Nothing is rolled back.

### Data sets

A data set is a body of files an application reads, kept in a catalogue row of its own. An
application that is useless without a data set can name it with a `needs` row, and installing the
application then builds the data set too. The shipped catalogue has no `needs` row. Both data
sets are installed by name:

- `data.kicad-packages3d`, the KiCad 3D model library. Its `graft` row names
  `/usr/share/kicad/3dmodels`, where the natively built KiCad looks.
- `data.tesseract-langs`, language files for Tesseract OCR: German, French, Spanish, Hindi,
  Simplified Chinese and Japanese, with English. Its `graft` rows link each language file except
  English into `/usr/share/tessdata`, where the natively built Tesseract looks and where its
  English model already is.

A [graft](../06-reference/glossary.md#graft) places a data set's files where the program that
reads them will look. A data set installed this way is built but not grafted into its
application's box; an imported data pack is grafted. See [What does not work](#what-does-not-work).

### Applications chosen during installation

`kdos app install --pending` reads `/var/lib/kdos/apps-pending`, where the installer records the
groups and applications you chose. The installer builds and imports nothing itself. What you
chose waits for the installed machine, its network and its container engine.

After a failure the file is kept, so running the command again does the rest. An application
already installed reports so and counts as done. Once everything has installed, the command
empties the file. It can do that when run as you, because the installer hands the file to the
account it creates. On an OEM install, where the installer creates no account, the file stays
root's, and `sudo rm /var/lib/kdos/apps-pending` clears it. The `sudo` is there because the file
then belongs to root, the administrator account.

While the file names a selection, a notification stays on screen until you dismiss it. It says
that software chosen during install is not installed yet, and how many selections wait. Its
**Open Discover** button lists them under *Selected during install*, and installs them from
there. The notification is withdrawn once the file names none.

### Installing on a live session

Installing works on a live session. The container engine's storage is pinned to `fuse-overlayfs`,
which can stack its layers on the live session's overlay. The overlay is the writable layer the
live session keeps over its read-only medium.

But the images and the box are written under `$HOME`, which on a live session is that overlay.
It is held in memory and lost at power-off, unless the session has a persistence store
(`kdos persist`; see
[Boot and init](../03-architecture/boot-and-init.md#the-live-medium-and-persistence)).

Installing KDOS to disk keeps them only when the installed account keeps the live account's name,
`kdos`, and the install is not an OEM one: every box was made for `/home/kdos`, and Podman refuses
a store moved to another home. Under any other name the installer leaves them on the medium, and
they are installed again after the first login; see
[the alien app library](installation.md#the-alien-app-library) and
[the known gap](../06-reference/known-gaps.md#boxed-applications-installed-in-the-live-session-reach-the-disk-only-under-the-name-kdos).

Two commands report the situation. `kdos doctor` lists a `$HOME` on an overlay as a skipped check,
and `kdos-box profile` prints a `!` line under such a box's `persistence`.

The overlay is memory, which the session shares with everything else it writes. So an install
first compares its estimate with the free space there. When the build would not fit, it refuses
and names both figures.

### In Discover

Discover shows the same catalogue with a window (see [Discover](#discover)). It shows:

- each application with its summary, the runtime it is built on and an estimate of its size;
- each row labelled *Pack* when its pack is in the pack store or on the medium, and *Box app*
  otherwise. The [pack store](../06-reference/glossary.md#pack-store) is the directory where
  `kdos-packd` keeps installed packs;
- the catalogue's groups as pages under **Groups**, with each group's boxed half as its set;
- a page per application with **Install** and **Remove**.

The size estimate counts the base and runtime the application is built on when this computer has
not built them yet, which on a first install is several hundred megabytes.

Discover builds nothing itself. An install, an import or a removal runs `kdos-appbox` and
`kdos-packd` with the same arguments `kdos app` uses, one at a time. So the command line and
Discover cannot disagree about what installing means. An install that has to build from Debian
packages says so, and says that it needs the network, before it starts.

Two kinds of row behave differently:

- A data row is offered only while its pack is in the pack store or on the medium. That is the
  one way its data reaches the program that reads it.
- An application whose box gives you only commands (a `cmd` row and no launcher) has no
  **Launch** button. Its page names the commands to type instead.

## Carrying a set to another machine

You can copy boxed applications that one machine has installed to another machine, with no
network on the receiving side. The first machine *exports* them into one file, a *set* with the
extension `.ktar`, and the second machine *imports* that file:

```sh
kdos app export ~/apps.ktar graphics app.vscodium   # on a machine that has them installed
kdos app import ~/apps.ktar                          # on the other machine: the SELECTION ids
kdos app import ~/apps.ktar app.scribus              # only part of the set
```

No network is needed at any point. Importing needs `kdos-packd` running and an account in `wheel`,
the group of users allowed to administer the machine, because the daemon's socket accepts only
root and `wheel`.

**What export does.** Export flattens each installed application's image, with its base and
runtime, into one pack. It puts the set in one `.ktar` file, together with an index of every
pack's hash. A hash is a short fingerprint computed from a file's contents, so a changed file
gives a different hash. An application named in the selection but not installed here is skipped
with a message.

The index is signed when the variable `KDOS_PACK_KEY` names a readable key file. Without one the
set still exports and imports. The export then states that the index is unsigned and that an
import treats the packs as unsigned.

**What import checks.** Import hands each pack to `kdos-packd`. The daemon checks the payload
against the hash recorded in the pack's own footer, so a pack damaged in transit is refused
rather than run.

Export does not sign the packs themselves. A signed index travels with them instead, and import
puts it beside the packs for the daemon. The daemon then does two things:

- it installs a pack as signed when its hash matches an index signed by a key the receiving
  machine trusts (a `.pub` in `/etc/kdos/keys/packs`);
- it refuses a pack the signed index lists under a different hash.

A set exported without a key, or signed by a key the machine does not trust, arrives unsigned.
Whoever alters a pack can rewrite its footer hash too, so for such a set the check catches
corruption, not tampering. A daemon started with `KDOS_REQUIRE_SIG` set refuses every pack of
such a set. What each lane does and does not prove is in
[How an application is verified](../03-architecture/security-model.md#how-an-application-is-verified).

A pack the daemon refuses is named with its reason and skipped. The rest of the set still
imports, and the command ends with a count of what imported, what was already installed and what
failed.

**The `SELECTION` file.** The archive holds a `SELECTION` file, plain text with one id per line,
so you can read, compare and edit a set by hand. A group named on the export command line is
written as a `group` line, with the ids the group held at export listed under it. Each id appears
once, even when it was also named on its own or is held by two picked groups.

An import with no ids reads the id lines and skips the `group` lines. So in the example above,
`kdos app import ~/apps.ktar` imports the graphics group's boxed applications and VSCodium. An id
in `SELECTION` whose application was not installed on the exporting machine has no pack in the
archive. Import names it as not in this archive and counts it as a failure.

**The installer and the live session.** The installer does not import a set; it records the
groups you tick (see [Installation](installation.md#8-applications)). On a live session a stick
holding a set is offered to Discover when it is plugged in, and an application imported there
runs. But its box's writable layer is held in memory and lost at power-off. To keep a set, carry
the `.ktar` to the installed machine and run `kdos app import` there.

## Launching

A native application starts like any program: from its row in Kickoff, from KRunner, or by typing
its command. The rest of this section is about boxed applications.

Start an installed boxed application from its row in Kickoff, from KRunner, by typing its command,
or by id with `kdos app launch`:

```sh
scribus                      # the command on your PATH
kdos app launch app.scribus  # by id; installs it first if it is not installed
```

**The command is a shim.** Here a *shim* is a symbolic link named after the application that
points at `kdos-appbox`. A symbolic link is a file that points at another file. When you type the
name, `kdos-appbox` reads the name it was started under, looks the application up and starts it
in its box.

- Shims for applications you install go in `~/.local/bin`, which the login profile puts on your
  `PATH`.
- The table that maps each shim to its box is `~/.local/share/kdos/alien-apps`, or
  `$XDG_DATA_HOME/kdos/alien-apps` when that variable is set.

Some applications have no launcher, because they are command-line tools. `kdos app launch` on one
of those says so and names `kdos app info`.

A Debian package Discover installed in a box of its own, `deb.<package>`, is in no catalogue row.
`kdos app launch deb.<package>` runs the launcher the install wrote for it,
`~/.local/share/applications/deb.<package>.desktop`; a box with no such file is reported as not
installed.

**The first launch is slow.** A container has to be created or started, and its first process has
to finish setting the box up before anything runs in it. A cold launch, with no container at all,
takes about 18 seconds. A launch into a box that is already running skips all of that. A
"Starting app" notification shows while a box comes up.

**Launchers and windows.** Each application a box carries gets a launcher of its own in
`~/.local/share/applications`, with its own icon. KWin, the window manager, knows the box's
windows by that launcher's id. So a boxed window shows the application's icon in the task manager,
groups with its launcher, can be pinned, and wears its box's title-bar colour. Installing or
removing an application rewrites the launchers and asks Plasma to read them again at once.

**Warming boxes at login.** To spare you the slow first launch of the applications you use most,
the session runs `kdos-appbox warmup` in the background at login, at `nice` 10, which is a lowered
priority. The warmup reads `~/.config/kdos/favorites`:

- Each line is a desktop id, optionally followed by a launch code such as `code=WW`. A line may
  also name a box directly.
- The warmup starts up to eight boxes, one at a time, in the order the list names them.
- A host application on the list has no box and is skipped. The list a new account starts with
  names the same four applications as the panel, so it warms nothing until you add a boxed one.
- This list is separate from the panel's pinned applications.
- A second warmup while one is running does nothing.

**Timing a launch.** To see where a launch spent its time, read
`$XDG_RUNTIME_DIR/kdos-appbox.trace`, which gets one timestamped line per stage.

### Adding a terminal program to the menu

`kdos app tui` gives a terminal program a Kickoff entry of its own, without editing a desktop file by
hand. The entry opens the program in Konsole. The lines below add two entries, list the entries
and remove one:

```sh
kdos app tui add "Disk usage" ncdu                     # prints the entry's name, kdos-tui-disk-usage
kdos app tui add btop btop --icon utilities-system-monitor --category System
kdos app tui ls                                        # the entries this command made
kdos app tui rm disk-usage                             # remove one
```

`add` takes two options:

| Option | Effect |
|---|---|
| `--icon NAME` | The menu icon (default `system-run`) |
| `--category X` | The menu category (default `Utility`) |

The display name becomes the file name: lower case, with every run of characters other than
letters and digits turned into one dash. Entries are written to
`~/.local/share/applications/kdos-tui-<name>.desktop`. The prefix keeps an entry from shadowing a
shipped one of the same name.

`rm` takes the name with or without the prefix. It removes only an entry this command wrote, which
it recognises by the `X-KDOS-TUI=true` key.

`kdos app tui` needs neither `kdos-packd` nor membership of `wheel`.

## Opening files

This section tells you how KDOS chooses the program that opens a file or a link, and how links
and printing behave inside a box.

Double-clicking a file, or running `kdos-appbox open <path>`, finds the file's type from its name
and then a program to open it. The lookup is the freedesktop one, the standard that Linux desktops
share. It reads, in this order:

1. the file name against the shared MIME database's glob table, where the longest matching suffix
   wins. A MIME type is the standard name for a kind of file, such as `application/pdf`;
2. `mimeapps.list`, default applications first, then added associations;
3. each `mimeinfo.cache`.

Boxed applications are found exactly like host ones, because installing one writes its file types
into the same places.

```sh
kdos-appbox open report.pdf             # open with the default handler
kdos-appbox open --print report.pdf     # print the type, the candidates and the handler, and open nothing
kdos-appbox open --choose report.pdf    # pick a handler
```

**When several programs claim a type.** When more than one program claims the type and none is
set as the default, `kdos-appbox open` asks. It uses the desktop portal's application chooser,
the same "Open With" dialog Dolphin shows, which lists host and boxed applications alike.

- The chooser leaves out the entries hidden from the menu, helpers and settings pages, unless one
  handles the file's type or the request names it. Searching its full list does not find them
  either.
- `--choose` asks whatever the defaults say.
- The chooser's *Remember* choice makes the answer the default for that type.
- A boxed application can be the default handler for a type.

When nothing claims a type, the request goes to the system's `xdg-open` script. One call opens up
to four files, all with the handler chosen for the first.

The shipped defaults send each everyday type to a native application; the table is under
[Default applications](#default-applications).

**Links.** `xdg-open` is the command programs run to open a file or a link with the right
application. On KDOS it is another name for the same program, `kdos-appbox`, so links from any
program go to your chosen handler.

Links clicked *inside* a box open on the host. A boxed application asks the desktop portal to
open them. The portal is a session service that carries requests such as "open this link" out of
a box; see [Portals](../03-architecture/session.md#portals). The portal launches the host's
handler, so a help link in a boxed application opens in your browser.

**Printing.** Printing works from inside a box. The host's print service socket, `/run/cups`, is
shared into a box when the box is created, and the application's own print dialog talks to it
directly. A socket is a file through which two programs talk to each other.

A box's shared directories are fixed at creation. So a box created while the print service was
not running cannot print until it is created again; see
[Profile changes and re-creating a box](#profile-changes-and-re-creating-a-box).

**USB sticks and other disks.** A boxed application opens and saves files on a USB stick or a
second disk as one on the host does. The desktop mounts each under `/run/media/<user>/<label>`,
and that directory is shared into every box with a shared home, sticks plugged in after the box
started included. A pack box or a store box with `home = private` sees none of them, as it sees
none of your home. A development box sees them whatever its home, because distrobox shares the directory
in at every start.

## Commands that live in boxes

Not all boxed software is an application you click. Fifteen catalogue applications carry a
program meant to be typed, twenty-four in all: `gmic`, `solve-field`, `cp2k`, `grib_ls`, `gmx`,
`ghdl`, `rr`, `glxgears` and the rest. The catalogue lists them as `cmd` rows.

They are solvers, converters, toolchains and tools driven from a prompt. They get no menu entry,
because a launcher for `gmx` with no arguments would do nothing. This command prints every `cmd`
row of the catalogue:

```sh
grep '^cmd' /usr/share/kdos/appstore/catalogue
```

Run one in its application's box with `-b`. Everything after `run` is the command and its own
arguments:

```sh
kdos-appbox -b app.gmic run gmic input.png -blur 3 -o output.png
kdos-appbox -b app.gromacs run gmx mdrun -h
```

`-b` (or `--box`) names the box. Without it, `kdos-appbox run` looks the command up in the launcher
tables, `~/.local/share/kdos/alien-apps` (or `$XDG_DATA_HOME/kdos/alien-apps`) and then
`/usr/share/kdos/alien-apps`. It takes the box from the row whose command matches. A command with
no row there fails the lookup, and `kdos-appbox` refuses with `no installed pack carries
'<command>'`.

Where a shim exists, typing the name is shorter. Shims are made for:

- the programs an application's own desktop entries name;
- `wine`, `winecfg` and `winetricks`, wherever the box carries them;
- each `cmd` row of an application built from the catalogue with `kdos app install`. Those
  commands also get a row in the table.

An application imported from a set gets shims only for what its desktop entries name, so its
command-only tools are reached with `kdos-appbox -b`.

A shim is never made under the name of a host tool (`git`, `gnuplot`, `mpv`, `python3`, the shell
and file tools, and KDOS's own commands among them). The reason is that `~/.local/bin` comes ahead
of the system directories on `PATH`, so the shim would take the name over from the host program.

## Updating

Native applications are updated with the system, each by the way it came: one built here is built
again, a prebuilt one is downloaded again; see
[Keeping it current](administration.md#keeping-it-current). This section is about boxed
applications.

A boxed application is rebuilt only when you ask for it. Each image it is built from carries a
digest of what built it. A digest is a short fingerprint of that input, so a changed input gives a
different digest. When a KDOS update brings a catalogue that builds the application differently
(other packages, a later Debian snapshot, another runtime under it), `kdos app list` shows its
state as `update` and Discover lists it with the updates.

Updating builds again the images that changed and makes the application's box again over them. It
keeps the box's settings and the files the application wrote:

```sh
kdos app update app.scribus          # one application
kdos app update --all                # every boxed application that has an update
kdos app update --all --dry-run      # what would be built again
```

A few details:

- A running copy is closed first.
- An application its publisher ships (see
  [What the catalogue carries](#what-the-catalogue-carries)) follows the publisher's newest
  release, which no digest can show. So `kdos app update` fetches it again whenever you run it.
- Installing an application that is already here builds nothing and succeeds: the command prints
  `==> app.scribus is already installed`.
- Installing an application after a KDOS update that changed its base or runtime builds that image
  again first, so the new application does not show `update` straight away. The old image is
  removed then if no installed application uses it; otherwise it stays until you update the
  applications on it.
- A box of the application's name that you made yourself over another base stops the install,
  which names the box; `kdos-box remove` it first.
- The base image `kdos/base` is built again only when a KDOS update ships a catalogue that changes
  it: another Debian image, a later snapshot date or other packages. The next install or update
  then builds it over the Debian image that catalogue names, and every image above it after it.
  Otherwise the rebuild stands on the same base as before.

**Imported sets.** An imported set behaves differently. Each exported pack is stamped with the
time of the export as its version. When a newer one is imported, `kdos-packd` keeps one superseded
version of each pack on disk, so an update can be undone. That is `retain` in
[`/etc/kdos/packd.conf`](../06-reference/configuration.md#etckdospackdconf), which ships set to `1`;
`retain = 0` keeps none.

Importing a set skips an application whose box already exists, and installs nothing for it. The
import prints `<name>: already installed` and counts it apart from what imported and what failed.

To move such a box onto the new pack, remove the box first with `kdos-box remove <name>` (stopping
it first if it is running) and then import. The box's writable layer and settings stay, and the
new box is composed on the newest version of each pack.

A box that cannot be created takes its pack back out. The import prints
`<name>: the pack installed and the box did not: <reason>`, has `kdos-packd` remove the pack it has
just installed, and counts the application as failed.

### The Debian snapshot

A snapshot is a copy of the Debian archive as it stood on one date. Building against one means
the same packages arrive whenever and wherever the build runs.

The Debian packages come from a pinned snapshot of the Debian archive, set by the catalogue's
`snapshot` key. The base is built from Debian's image of the same date, named by the catalogue's
`image base` row. The key takes one of three values:

| Value | Effect |
|---|---|
| a date, such as `20261123T000000Z` (shipped) | Every machine builds against the same snapshot. The shipped catalogue pairs it with `image base debian:trixie-20261123-slim`, the image Debian built from that snapshot, so the packages installed on top match the system under them and every machine builds what the release was tested with |
| `auto` | The date is read from the sources file inside the base image when the build starts. With an undated tag such as `debian:trixie-slim`, which moves as Debian publishes new images, two machines agree on it only when they pulled the same image; if the date cannot be read, the build warns that it is using the live archive and carries on |
| `off` | The live Debian archive; builds are not reproducible |

Every package download is tried three times (`Acquire::Retries=3`), since `snapshot.debian.org` is
one archive with no mirror and drops a busy client's connections.

## Removing

This section is about removing a boxed application, and what happens to its box and its files
when you do. `kdos app remove` takes an application's id or a group's name:

```sh
kdos app remove app.scribus   # one application
kdos app remove graphics      # a whole group
```

For each application it removes, the command does the following:

- It stops the application's box if it is still running, then removes it. A box stays up for a
  while after its application's last window closes. The box's settings in
  `~/.config/kdos/boxes/<name>.conf` stay, so installing it again picks them up. A box that was
  installed and never started has only those settings, and they are removed with it. A box that
  will not stop is not removed, and the removal then stops before any image is deleted.
- It deletes the application's image, and any runtime image no other installed application uses.
- It never deletes the base image, which every application sits on.
- It regenerates the launchers, shims and file-type associations from what remains.

An application that is not installed, with no box, no profile and no image, is reported as
`==> <id> is not installed` and the command still succeeds. So removing a group passes over the
members that were never installed.

**What happens to your work.** Your own files in your home directory are never touched, because
the box shares your home directory. What happens to the work inside the box depends on the kind
of box:

- **A store box.** Its writable layer, meaning anything the application wrote outside your home
  directory, lives in the container and is removed with it.
- **A pack box.** Its writable layer stays in `~/.local/share/kdos/boxes/<name>/`, and its packs
  stay in `kdos-packd`'s store.

**A box that is stuck.** A store box that stays `stopping` after a stop, and is still `stopping`
after it has been killed, is not removed for you. The next launch or `kdos-box start` refuses with
a warning, and the box keeps what it wrote. `kdos-box remove <name> --force` is how you give that
up. A stuck pack box is removed and created again over the same packs, which loses nothing.

## Boxes

Every application gets its own box, named after it. You do not need to manage boxes to use
applications. This section is for when you want to look inside one, make one of your own, change
its settings or get its disk space back. `kdos-box` manages boxes directly:

```sh
kdos-box list                                      # every box: base, state, persistence, disk use, accent
kdos-box enter app.scribus                         # a shell inside one, in a new terminal window
kdos-box create scratch base=image:alpine:3.24.1   # a new box; base= also takes pack:<id>
kdos-box start | stop | restart | remove <name>
kdos-box gc                                        # stop boxes past their autostop now (--dry-run to preview)
```

**What `kdos-box list` shows.** Besides running and stopped boxes, it lists:

- a box that has a profile and no container yet, with the state `not created`. A profile is the
  box's settings file, described under [Profiles](#profiles);
- every container the engine holds, a distrobox you made with `distrobox create` included.
  distrobox is a separate tool that makes containers sharing your home directory.

A distrobox with no profile is never removed for you. When your session is restored at login it
is started again, with everything installed in it.

When the container engine cannot be asked, `list` shows what it did get, ends with a line saying the
list is incomplete, and exits 1. The Boxes settings page does not take that partial list. Before
it has listed the boxes once, it shows that line as its error. After a good listing, it keeps
showing the boxes as they last were, under a banner saying they could not be listed again.

**Stopping and entering.** `kdos-box stop` also ends every application running in the box through
`distrobox enter` or a distrobox application's launcher, and whatever the box's init left behind
when it died. The init is the first process in the box. The command returns once nothing of the
box still holds its storage, so the box can start again at once. Plain `podman stop` refuses a box
with such a session open.

A shell opened with `kdos-box enter` is hung up as a closed terminal would be, so it ends at once
and its terminal window closes. Inside that shell `KDOS_BOX` holds the box's name, which a shell
prompt can show.

The full command set, including `run`, `apps`, `export` and `import`, is in
[kdos-appbox](../04-programs/kdos-appbox.md#kdos-box).

**A box you made, in the Start menu.** `kdos-box export <box> <app>` puts one application of a box
you made in the Start menu, as `<Name> (<box>)`, with the icon and description it has inside the
box, and a command `<command>@<box>`.

`kdos-box create` and `kdos-box remove` write the boxes' title-bar rules again. So a new box's
windows take its colour at once and a removed box's rule goes.

### Getting the space back

A box made from a distribution's image, such as `base=image:registry.fedoraproject.org/fedora:latest`,
costs its image (a few hundred megabytes) and whatever you install in it. `kdos-box list` counts
that in its disk column. `kdos-box remove <name>` keeps the profile and the image, so the box can
be made again without the network. The commands below give both up, and show how to list and
delete what the container engine still holds:

```sh
kdos-box remove fed --force --purge   # the box, its profile, and its image if no other box uses it
podman images                         # the images that are left
podman rmi <image>                    # one of them, such as a box's removed without --purge
podman image prune                    # the untagged layers a pull or a build left behind
```

`--purge` releases the image only when no other box's profile names it and no container still
uses it, and says which it did. `podman rmi` refuses an image a container still uses.

Leave the `kdos/…` images to `kdos app`. A boxed application installed from Discover or with
`kdos app install` is removed with `kdos app remove <id>`, which releases its own images.

The store's base is kept, since every store application is built on it. It is `kdos/base` and the
Debian image it is built on, about 550 MB together. Removing the last store application, a `deb:`
one too, says so and names the `podman rmi kdos/base debian:trixie-20261123-slim` that gives that
space back.

### A pack box's writable layer

A box's writable layer holds what the box has changed over its read-only base. The commands here
let you save that state, go back to it, copy it or capture it.

Five commands work on the writable layer under `~/.local/share/kdos/boxes/<name>/`, and so apply
to pack boxes (imported applications and boxes created with a `pack:` base). A store box keeps its
writable layer in the container engine's storage, where these commands do not reach, and where it
is lost when a stuck box is created again over its image.

```sh
kdos-box snapshot app.scribus before-plugin        # a full copy of the writable layer, tagged
kdos-box snapshots app.scribus                     # list them
kdos-box rollback app.scribus before-plugin        # put one back
kdos-box clone app.scribus scribus-test            # a new box on the same base, with the work copied
kdos-box freeze app.scribus                        # what the box changed, captured as one pack
```

A snapshot and a rollback copy the layer inside the box's own user namespace, where the files the
box's root wrote can be read, so they run `podman unshare`. A snapshot whose copy fails is
removed, and a rollback copies the snapshot beside the layer before it swaps the two, so one that
fails leaves the layer as it was. A rollback refuses a box that is running, and releases the
stopped box's stack first. `kdos-box clone` copies the layer the same way, and fails, leaving the
new box with an empty layer, when the copy does. A directory the box deleted and made again comes
back as an ordinary one; see [Known gaps](../06-reference/known-gaps.md#a-boxs-snapshot-does-not-keep-the-directories-it-replaced).

`kdos-box freeze` packs only what the box has *written* over its base, which on a real working box
is a small fraction of its whole root. A pack box is created over mounted packs rather than a
container image, so there is no image to commit. Freezing is the way to capture its state.

To start a second box from the same software with an empty workspace, read the first box's `base`
with `kdos-box profile <name>` and pass it to `kdos-box create`.

### Profiles

A *profile* is the file that holds one box's settings: what the box may see and use. It lives in
`~/.config/kdos/boxes/<name>.conf`. You can read and change it in two places:

- At a prompt, `kdos-box profile <name>` shows it, and `kdos-box profile <name> key=value`
  changes it.
- The Boxes page of System Settings, under Security & Privacy → Application Permissions, edits the
  same file through the same command. It shows beside each control what enforces it and why a
  value cannot be delivered.

Most keys map onto a container flag or a namespace, and the printed profile shows each of them
beside the flag that enforces it. A namespace is a kernel feature that gives a group of processes
a separate view of one part of the system.

Not every value can be enforced on every kind of box. Where one cannot, the printed profile adds a
line starting with `!` under that key:

- **`wayland` and `audio`.** An application's box, a store box or a pack box, sees a private runtime
  directory of its own as `/run/user/<uid>`. That directory holds only the box's tagged Wayland
  socket, its filtered session bus and its audio sockets. So `wayland = no` and `audio = no` are
  enforced by leaving them out. A development box made from somebody else's image with
  `kdos-box create base=image:<ref>` shares the session's runtime directory, so there both get a
  `!` line.
- **`persistence`.** Enforced on a pack box. On a store box `frozen` is only recorded, and on a
  development box every value but `persistent` is; each of those gets a `!` line.
- **`export` and `display`.** `export` is only recorded, and `display` is kept in the file unread.
- **`devices`.** When `devices` is shared and `audio` or `gpu` is `no`, a `!` line says so, since the
  device nodes then follow `devices`.

[kdos-appbox](../04-programs/kdos-appbox.md#box-profiles) lists every key and what enforces it.

### Profile changes and re-creating a box

Some profile changes take effect only when the box is created again. They are the changes to
namespaces (the kernel namespaces that separate the box's processes, network and users from the
host's) and to shared directories. Both are set when a box is created and cannot be changed on a
running container.

To create a box again, first remove it with `kdos-box remove <name>`; its profile is kept. A
running box is not removed: stop it first with `kdos-box stop <name>`, or pass `--force`. What
brings the box back depends on its kind:

- **An application's pack box.** The next launch creates the box again from the kept profile.
- **A store box.** The next launch creates the box again over the image it was built on, with an
  empty writable layer. `kdos app install <id>` does the same, finding every image already built
  and creating only the box. Once the application is uninstalled its image is gone. Then only
  installing it again, from Discover or with `kdos app install <id>`, makes the box from the kept
  profile: `kdos-box create` refuses, and its page in System Settings offers no Create and no
  Export as Archive.
- **Any other box**, such as one made with `kdos-box create <name> base=image:<ref>`. Nothing
  launches it again. `kdos-box create <name>` makes it again from the kept profile, and so does
  the Create button on its page in System Settings, where the box reads "Removed — settings kept".

`kdos-box start` does not create a removed box: it says the box is not created and that
`kdos-box create <name>` makes it again. A box's page in System Settings also has Open
Terminal, a shell inside the box in a window of its own, the same as `kdos-box enter <name>
--window`.

### Idle boxes

A running box can be stopped for you once it has run for a set time, and boxes follow your login.

Your user services run `kdos-box gc` every ten minutes, for as long as you are logged in. It stops
a running box whose profile sets `autostop` and which has been running for longer than that
`autostop` time. It asks KWin first which boxes have a window open. A box with a window on the
screen is never stopped, and when there is no session to ask, nothing is stopped.

`autostop` is off (`0`) unless you set it, for example with
`kdos-box profile app.scribus autostop=30m` or on the box's page in System Settings.

Boxes that were running when you logged out are started again at your next login. A box is stopped
when your last login ends, unless you linger (`loginctl enable-linger`). In that case your boxes
and user services keep running with no login at all.

## Accessibility inside a box

A boxed application offers whatever accessibility support its own toolkit has. The screen reader
on the host reads it, as it reads the rest of the desktop.

The screen reader and the application talk over the accessibility bus, a message channel of the
session. The box reaches that bus through its bus filter whenever assistive technology is in use,
which means one of these is true:

- the screen reader is switched on in System Settings;
- a reader or other assistive program is attached to the accessibility bus;
- `~/.config/kdos/a11y` exists.

Otherwise the box is told not to look for the bus (`NO_AT_BRIDGE=1` and `GTK_A11Y=none`), so that
a GTK application does not spend its start-up probing for it. `KDOS_A11Y=1` or `0` decides one
launch.

A box takes the choice when it starts. So a screen reader switched on later reaches a running box
from its next start; see [Accessibility](accessibility.md#boxed-applications).

## What does not work

These things do not work with boxed applications:

- **Applications that need raw block devices**: partitioners, SMART tools, disk utilities. A
  block device is the file through which the system reaches a whole disk or partition. A rootless
  container cannot open a disk, so the launchers of these applications are left out even when a
  package carries them. Those jobs belong to the native tools on the host (Partition Manager,
  `parted`, `testdisk`, `ddrescue`, `partclone`), which run as root.
- **Microsoft core fonts for Wine**, and `winetricks` in a box. Both download Windows components
  at run time, which an offline system cannot promise. So a Windows program asking for Arial gets
  a substitute. The native `winetricks`, in the `gaming` group, installs a runtime into a prefix
  when asked, from its vendor, and needs the network to do it. A prefix is the directory where
  Wine keeps one Windows environment.
- **Data sets reaching their applications from the store lane.** The catalogue's `graft` and
  `boxgraft` rows say where a data set should appear. `kdos-appbox import` applies them to an
  imported data pack, but `kdos app install` does not. A data set installed from the catalogue is
  built as an image of its own. So KiCad does not see the 3D model library and Tesseract does not
  see the extra languages until the set has been exported and imported as packs.

## See also

- [Packs and boxes](../03-architecture/packs-and-boxes.md) — the pack format, composition and the
  catalogue's machinery
- [kdos-appbox](../04-programs/kdos-appbox.md) — the launcher, the box manager, and every profile key
- [The desktop](desktop.md) — Kickoff, KRunner, Dolphin and the default applications in use
- [Discover](../04-programs/discover.md) — the KDOS backend, the system update and the firmware
- [Theming](theming.md) — how native and boxed applications get the palette
- [The kdos command](../04-programs/kdos-command.md) — `kdos app` and `kdos doctor` in full
- [The ports catalogue](../06-reference/ports-catalogue.md) — every native port, by shelf and phase
- [Known gaps](../06-reference/known-gaps.md) — what does not exist, across the system

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 8.* Previous: [7. The desktop](desktop.md) · [Contents](../README.md) · Next: [9. Theming](theming.md)
