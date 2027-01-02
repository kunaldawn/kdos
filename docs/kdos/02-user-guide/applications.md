# Applications

This chapter is about getting software: where it comes from, how to install, update and remove it,
which program does which job, and how to look after the boxes some programs run in.

The short version: open **Discover**, search, and press **Install**.

## Where applications come from

| Way | What it is | At a prompt |
|---|---|---|
| **Native, prebuilt** | A program KDOS compiled for the release: a [port](../06-reference/glossary.md#port) | `sudo kdos update install krita` |
| **Native, built here** | The same port, compiled on your computer | `sudo kdos update install --source krita` |
| **Boxed** | A Debian or publisher's program, in a container of its own called a [box](../06-reference/glossary.md#box) | `kdos app install app.scribus` |
| **Flatpak** | A program from Flathub or another remote, once you add one | `flatpak install flathub <id>` |
| **AppImage** | One file from a program's website, put [in a box](#appimages) | `kdos app install appimage:./<file>` |

Choose the prebuilt port when there is one: it is part of the system, and it is updated with it.
Choose a box for a program KDOS does not port, and a Flatpak when neither has it.

**Any other program downloaded from a website** usually does not run on KDOS itself. It needs glibc, the C
library of most Linux systems, and KDOS has musl. Started in a terminal, such a program says so. Run
it in a [box you make](#a-box-of-your-own).

Installing anything needs a network, except from the
[offline media](getting-started.md#for-a-machine-with-no-network) or an
[exported set](#carrying-a-set-to-another-machine).

## Discover

Discover finds, installs, updates and removes all of it. Every application has a label that says how
it installs:

| Label | Meaning |
|---|---|
| *Prebuilt* | A ready-made KDOS package |
| *Built from source* | The same port, compiled on this computer |
| *Box app* | Built into a box from Debian packages, or from the publisher's own |
| *Box app · Proprietary* | The same, under the vendor's licence, which Discover shows first |
| *Pack* | An application from an exported set or the boot medium. Nothing is downloaded |

Where a program comes more than one way, pick one in the source list on its page. The **Groups**
pages hold sets of programs for one job.

Discover says what it will download before it starts, and its tray icon never installs anything by
itself. Opening it asks the release server at most once an hour whether there is something new.

[Discover](../04-programs/discover.md) has the rest.

### Flatpaks

KDOS comes with Flatpak and no remote. Add Flathub in Discover's settings, under Flatpak, or:

```sh
flatpak remote-add --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
flatpak install flathub org.gnome.Mines
```

No password is asked. A Flatpak is installed for you alone, in `~/.local/share/flatpak`, and keeps
its data in `~/.var/app/<id>`. Both are in your home, so an update of KDOS leaves them alone.

System Settings → **Application Permissions** shows and changes what each one may use. A Flatpak that
may play sound [can also record the microphone](../03-architecture/security-model.md#containers).

Once a remote is added, KDOS looks there for updates after you log in and after a long sleep. Discover
installs them when you say so.
[Known gaps](../06-reference/known-gaps.md#a-flatpaks-limits) lists what Flatpaks cannot do here.

### AppImages

Double-click an `.AppImage` file. A window says what it is, and that nobody has checked it. Then choose:

| Button | Does |
|---|---|
| **Try Once** | Runs it in a box with no internet and none of your files, and deletes the box when it closes |
| **Install in a Box** | Gives it a box of its own, a menu entry and a place in Discover. You can delete the file afterwards |
| **Replace** | In place of Install, when an older one is installed. Its settings and files stay. Close the old one first |

An installed AppImage can use the internet, the screen, the speakers and the microphone. It gets a home folder
of its own, so **it cannot open your files**, not even one you pick in its Open dialog. To allow that, turn on
**Let it use my files** before you install. It can then read, change and delete everything in your home
folder. Change it later on the [Boxes](../04-programs/kdos-settings.md#boxes) page.

The first AppImage also downloads the parts all of them share, which needs a network and takes some minutes.
An AppImage does not update itself: download the newer file and open it. KDOS does not run
[every AppImage](../06-reference/known-gaps.md#an-appimages-limits).

[kdos-appbox](../04-programs/kdos-appbox.md#appimages) has the commands.

## Native applications

```sh
kdos search image editor                   # ports, groups and boxed applications with both words
kdos update install --dry-run shotcut      # what it would download or build, changing nothing
sudo kdos update install krita             # install it, with everything it needs
sudo kdos update install --source bat      # build it here; what it needs still comes prebuilt
sudo kdos update install --source --build-deps=source bat    # build that too
```

Every package is checked against the release's signature before anything is installed. A build takes
minutes for a small program and hours for a large one, and needs the `build-tools` group, which it
installs first. An install refuses when something it depends on is out of date: update the system
first. A prebuilt one also refuses when the release has no package for something it needs, and names the
`--source` command to use.

Name one port or group at a time.

A program keeps the way it came. At the next update a prebuilt one is downloaded and one you built is
built again. To change that, install it again the other way.

To build by default, choose it on System Settings → System Versions → **Installing software**, or set
`install = source` and `build-deps = source` in `/etc/kdos/update.conf`. The default for both is
`prebuilt`.

### Removing a port

```sh
kdos update removable                        # what you installed and can remove
sudo kdos update remove --dry-run shotcut    # what would go, changing nothing
sudo kdos update remove shotcut
```

What the port brought with it goes too, when nothing else needs it. Two kinds are refused: a port
that is part of KDOS's image, and one that another installed program needs.

`removable` also lists leftovers under `left by removals:`; remove each by its name. The list of what
you installed on purpose is `/var/lib/kdos/world`.

If an update is already waiting in the other system slot, run the removal again after you restart
into it.

### Toolkits, Wayland and X11

Programs draw through Wayland where they can. `/etc/profile.d/10-wayland.sh` sets this for Qt, SDL and
Firefox; GTK does it by itself. To run one program through X11 instead:

```sh
GDK_BACKEND=x11 <program>          # a GTK program
QT_QPA_PLATFORM=xcb <program>      # a Qt program
```

An SDL program has no X11 to fall back on and opens no window. Programs with no Wayland support run on
[Xwayland](../06-reference/glossary.md#xwayland), which starts by itself: Java and Tk programs,
Xastir, VLC, Lokalize, KTouch and LabPlot among them.

Most programs show KDE's Open and Save dialog. GIMP, Inkscape and AbiWord show GTK's own.

## Groups

<a id="native-groups"></a>

A group installs the programs for one job in one step. Some also have a boxed half, which is a
separate command:

```sh
kdos update groups                    # every native group, installed or not, and its size
sudo kdos update install graphics     # the native half
kdos app groups                       # the boxed groups
kdos app install graphics             # the boxed half
```

| Group | Native | Boxed |
|---|---|---|
| `everyday` | LibreOffice, Thunderbird | |
| `office` | LibreOffice, Calibre, TeXstudio, Xournal++, Calligra Plan, VYM, YACReader, novelWriter | PDF Arranger |
| `graphics` | GIMP and its manual, Krita, Inkscape, darktable, G'MIC-Qt, Blender, F3D, Hugin | Scribus, Entangle, Luminance HDR, MeshLab, COLMAP |
| `internet` | Thunderbird, Chromium, LibreWolf, Nextcloud, Fractal | |
| `multimedia` | VLC, mpv, OBS Studio, Audacity, Shotcut, HandBrake, Kodi, Easy Effects, qpwgraph, Mixxx, Subtitle Composer, Shortwave, Media Downloader, Jellyfin Desktop | Aegisub, audio plug-ins, Sonic Pi |
| `games` | SuperTux, SuperTuxKart, Neverball, Wesnoth, Xonotic, OpenTTD, Freeciv, Crawl, Brogue, NetHack, The Powder Toy, Chocolate Doom, Luanti, ScummVM, RetroArch | |
| `gaming` | GameMode, MangoHud, Winetricks, Wine, Moonlight, AntiMicroX | Heroic, Lutris, Prism Launcher |
| `windows` | Wine | |
| `science` | Octave, QGIS, Stellarium, KStars, Siril, FreeCAD, KiCad, OpenSCAD, wxMaxima, Avogadro 2 | Scilab, PSPP, Jupyter Notebook, ParaView, Jmol, PyMOL |
| `development` | Rust, Go, Node.js, Zig, gdb, Valgrind, Hotspot, Heaptrack, strace, LLDB, podman-compose, Cutter, Godot, Emacs | VSCodium, Meld, Okteta, Arduino IDE, PulseView, NanoVNASaver |
| `build-tools` | GCC, binutils, make, CMake, Meson, Ninja, pkgconf, autotools, bison, flex, and the C library's and kernel's headers | |
| `hardware` | Solaar, for Logitech keyboards and mice | |
| `kde-games`, `kde-education`, `kde-pim`, `kde-multimedia`, `kde-graphics`, `kde-utilities`, `kde-devtools` | KDE's applications of that kind. `kde-pim` is mail, calendar and contacts | |
| `kde-network` | KTorrent, KRDC, Krfb, Google Drive in Dolphin, online accounts, Samba sharing | |
| `kde-system` | Filelight, Sweeper, KFind, KSystemLog, KWalletManager, KCharSelect, the Help Center | |
| `kde-artwork`, `kde-extras` | KDE's wallpapers and the Oxygen theme; Krusader, Kid3 and KPhotoAlbum | |
| `lang-zh`, `lang-ja`, `lang-ko`, `lang-in` | Chinese, Japanese and Korean input with the full Noto fonts; Indic tables and Sinhala input | |

Each program a group installs is then your own: it stays when a later release drops it from the
group.

## Native applications by need

The [ports catalogue](../06-reference/ports-catalogue.md) lists every port. These are the ones to
reach for first. **On the ISO** marks what every KDOS machine has; install any other by its name.

### The web, mail and chat

| For | Programs |
|---|---|
| Browsing | Firefox ESR (on the ISO), Chromium, LibreWolf, Falkon, qutebrowser with vim-like keys, NetSurf for old machines |
| Gemini and Gopher | Lagrange |
| Mail and calendar | Thunderbird; KMail, Kontact, KOrganizer and Merkuro |
| Matrix | Fractal, which has no calls; Element as a box app, which has |
| XMPP, IRC, Mastodon, voice | Dino; Konversation and Quassel; Tokodon; Mumble |
| Your phone | KDE Connect (on the ISO). `ifuse` mounts an iPhone's documents |

Firefox sends no telemetry and never gives a page your location. It still uses Safe Browsing and
checks for add-on updates.

After an automatic login, Fractal can show "Secret Portal Error". Open KWalletManager, unlock the
wallet and start Fractal again.

### Sharing files and reaching other machines

| For | Programs |
|---|---|
| Torrents | KTorrent (on the ISO), qBittorrent, Transmission, Deluge |
| FTP and SFTP | FileZilla, or Dolphin |
| Windows and Samba shares | Dolphin's `smb://`. Smb4K mounts a share under `/run/smb4k/<user>/`, for programs that do not know `smb://` |
| Folders kept in step | Nextcloud, Syncthing Tray |
| Another machine's desktop | Remmina (RDP, VNC, SSH), KRDC |
| Sharing this desktop | System Settings → Remote Desktop, or Krfb |
| One keyboard and mouse for several computers | Deskflow |

Open the firewall before another machine connects to this one (see
[Opening a service](administration.md#opening-a-service)). Deskflow listens on TCP port 24800 on the
machine with the keyboard, and needs a
[rule of your own](administration.md#adding-your-own-rules).

### Office, documents and writing

| For | Programs |
|---|---|
| Office documents | Calligra (on the ISO), LibreOffice, AbiWord, Gnumeric |
| PDF | Okular (on the ISO); PDF4QT to edit, sign and redact |
| E-books and comics | Calibre, Arianna, YACReader, KOReader |
| Money | GnuCash, KMyMoney, HomeBank. The first two fetch bank statements over FinTS or OFX |
| Planning and mind maps | Calligra Plan, VYM |
| Text | Kate (on the ISO), Geany, GNU Emacs, Lite XL |
| Notes | Zim, QOwnNotes, Xournal++ for handwriting |
| Novels and Markdown | novelWriter, Ghostwriter |
| LaTeX | TeX Live, TeXstudio, LyX |
| Calculators | KCalc (on the ISO), Qalculate! |
| Dictionaries and translation | GoldenDict-ng, to which you add the dictionaries; Crow Translate |

YACReader's library can serve its comics to a browser or a tablet on your network. That server is off
until you switch it on, and has no password.

### Scanning, OCR and printing

Skanpage (on the ISO) scans pages and saves a PDF you can search. Skanlite is simpler, and
gImageReader reads text from a picture. `ocrmypdf` adds searchable text to a scanned PDF. Printers are
in System Settings, and [Printing](administration.md#printing) names the drivers.

### Pictures, music and video

| For | Programs |
|---|---|
| Looking at pictures | Gwenview (on the ISO), Koko, gThumb |
| A photo library | digiKam, KPhotoAlbum |
| Editing and painting | GIMP (on the ISO) with G'MIC-Qt's filters, Krita, KolourPaint |
| Camera raw files | darktable, RawTherapee |
| Panoramas | Hugin |
| Vector drawing and animation | Inkscape; Glaxnimate, Pencil2D |
| 3D | Blender, which needs a processor with SSE4.2; F3D to look at a model |
| Screenshots | Spectacle (on the ISO), Flameshot |
| Listening | Elisa (on the ISO), Strawberry, Audacious; Shortwave for radio, Kasts for podcasts |
| Recording and making music | Audacity, Ardour, LMMS, Hydrogen, MuseScore Studio, Mixxx |
| Tags and CDs | Picard, Kid3, Audex |
| Sound effects and wiring | Easy Effects, qpwgraph |
| Watching | Haruna (on the ISO), VLC, mpv, Kodi, Jellyfin Desktop, PlasmaTube |
| Editing and converting video | Kdenlive (on the ISO), Shotcut, HandBrake, MKVToolNix, Subtitle Composer |
| Downloading video | Media Downloader |
| Recording the screen, streaming | Spectacle, OBS Studio |
| Discs | K3b |

### Files, disks and safety

| For | Programs |
|---|---|
| Files | Dolphin (on the ISO), Krusader with two panels, KRename for many names at once |
| Archives | Ark (on the ISO) |
| What fills the disk, and duplicates | Filelight (on the ISO), QDirStat; Krokiet |
| Partitions and disk images | Partition Manager and ISO Image Writer (on the ISO), GParted, Impression |
| Backups | Kup (on the ISO), on System Settings' [Backups](administration.md#backups) page |
| Passwords and one-time codes | KeePassXC, Keysmith |
| Encryption | Plasma Vaults (on the ISO), VeraCrypt, Kleopatra |
| Viruses | ClamAV. Run `sudo freshclam` once before the first scan |
| Logs | KSystemLog |
| Virtual machines | Virtual Machine Manager |

### Maps, learning and science

| For | Programs |
|---|---|
| Offline maps and routes | Organic Maps, Marble |
| GPS tracks, OpenStreetMap, boats | GPXSee, QMapShack, Viking; JOSM; OpenCPN |
| Offline Wikipedia, documentation, courses | Kiwix, Zeal, Kolibri |
| The sky | Stellarium, KStars with Ekos to run a telescope, Siril to stack the pictures |
| School | GCompris and Tux Paint for children, OpenBoard as a whiteboard, KDE's education programs |
| Chemistry | Avogadro 2, Kalzium |
| Mathematics and data | Octave, wxMaxima, R with RKWard, LabPlot, JupyterLab, QGIS |
| Development | KDevelop, Qt Creator, Git Cola, KDiff3, Hotspot, Heaptrack, Cutter, Godot |
| CAD and electronics | FreeCAD, OpenSCAD, LibreCAD, KiCad, Qucs-S |
| 3D printing and CNC | PrusaSlicer, OrcaSlicer, Cura; LinuxCNC, Candle |
| Software radio | GNU Radio, Gqrx, SDR++, SDRangel, SatDump |
| Amateur radio and mesh | WSJT-X, fldigi, CHIRP, Gpredict, Xastir; Sideband and Contact |
| Family, collections, a clinic | Gramps, Tellico, GNU Health |

This book is on every machine: `kdos-doc` opens it. *KDOS from Scratch*, the book of how the system is
built, is `sudo kdos update install kdos-kfs`.

### Local AI, speech and translation

These run on your own computer and send nothing away, with one exception named below. None is on the
ISO:

| Port | What it does |
|---|---|
| `llama.cpp` | Language models. KRunner's [`ask <question>`](../04-programs/plasma-shell.md#ask) uses it |
| `whisper.cpp`, `whisper-model-base-en` | Speech to text. Dolphin's **Transcribe** action uses them |
| `piper` | Text to speech. `kdos speech voice get` fetches a voice |
| `translatelocally` | Machine translation |
| `crow-translate` | Translates typed text, a selection or text on the screen, with a language model, and reads it aloud |

**Crow Translate** needs a model server. It asks the one at `http://localhost:8080`, which
`llama-server -m <model.gguf>` starts; without it a translation ends in a connection error. For KDOS's
[`llama-server` service](../03-architecture/boot-and-init.md#the-local-servers), change the address to
port 8082 in its settings. If you choose Mozhi or an online provider there, your text **is sent to that
service**.

### Games

- **On the ISO:** KPatience, KMines, KSudoku, KMahjongg, KBlocks, KBreakout, KNetWalk, Kapman and
  Luanti.
- **Ported with their free data:** everything in the `games` group, and among others Warzone 2100,
  Endless Sky, Widelands, Cube 2: Sauerbraten and Cataclysm: Dark Days Ahead.
- **Engines for games you own:** ScummVM, Yamagi Quake II, ioquake3, DevilutionX, OpenRCT2, fheroes2.
- **Emulators:** RetroArch, Stella and DOSBox Staging (on the ISO), mGBA, Mednafen, VICE, Hatari,
  PPSSPP, openMSX and others.
- **Stores:** Heroic, Lutris, the Prism Launcher and Steam are box apps. Steam is proprietary, so it
  is in no group: `kdos app install app.steam`. Start a game with `MANGOHUD=1` to see its frame rate.
- **From another computer:** Moonlight plays a game that Sunshine streams.
- **A gamepad as keyboard and mouse:** AntiMicroX.

### Windows programs

Double-click a Windows program. Without Wine, a window names programs that do the same job here. To
run the program itself, install the `windows` group; a double click then runs it. Wine runs 64-bit and
32-bit programs, and .NET ones with no further download.

### Web apps

Open **Web Apps** in the menu, and type a site's address or choose a suggestion. The site gets a
window and an icon of its own, with its own login. Removing the web app deletes its login and data.
It needs Firefox. See [Web apps](../04-programs/plasma-shell.md#web-apps).

## Default applications

To change what opens a file, right-click it and choose **Open With**, *Other Application…*, and *Set
as default app*. System Settings has the pages Default Applications and File Associations. Your
choices are in `~/.config/mimeapps.list`, and outrank KDOS's list,
`/usr/share/kdos/xdg/kde-mimeapps.list`:

| For | Default | Until it is installed |
|---|---|---|
| Web links | Firefox ESR | |
| Mail, invitations, contact cards | Thunderbird | Nothing. A note says what to install |
| Office documents | LibreOffice | Calligra |
| Folders | Dolphin | |
| Archives | Ark | |
| Text and source code | Kate | |
| Pictures | Gwenview. Inkscape opens Windows metafiles, GIMP `.xcf`, darktable Canon CR3 and Nikon NRW | |
| PDF, PostScript, DjVu, comics | Okular | |
| E-books | Calibre's viewer | |
| Video | Haruna, then VLC | |
| Music | Elisa | |
| Remote desktop links | Remmina | |
| Torrents and `magnet:` links | qBittorrent | KTorrent |
| Disk images | ISO Image Writer | |
| `.zim` files | Kiwix | |
| `geo:` links | Organic Maps | |
| `.kdbx` password databases | KeePassXC | |
| OpenPGP keys and encrypted files | Kleopatra | |
| `tel:` links | KDE Connect | |

Calligra opens Word, Excel and PowerPoint files but saves only Word's `.docx`. It saves a spreadsheet
or a presentation as `.ods` or `.odp`. To keep an Excel or PowerPoint file in its own format, install
LibreOffice.

## What an alien app is

An [alien app](../06-reference/glossary.md#alien-app), or box app, is a program KDOS does not
compile. It runs in a *box*: a container that holds another Linux system, made without administrator
rights. It has a menu row, opens files and can be a default application, like any other.

A box shares your home directory, so your files are the same inside and out. **A box keeps software
apart from the system. It does not protect your files from it**, unless you
[change its profile](#profiles).

Some commands work on only one of the two kinds:

- a **store box** is built on your computer from the catalogue;
- a **pack box** comes from a [pack](../06-reference/glossary.md#pack), a single file that
  [another KDOS machine exported](#carrying-a-set-to-another-machine).

## What the catalogue carries

The catalogue is the list of box apps KDOS offers, about 90. `kdos app list --all` prints it. Most are
built from Debian packages of one fixed date, so every machine builds the same thing. Others come
from their publishers, always in the newest version:

- **Free software:** VSCodium, Joplin, Bruno, LocalSend, Vesktop, Bitwarden, Brave, Signal, Element,
  Telegram, Zotero, Anki, Logseq, Tor Browser, Heroic, Lutris and the Prism Launcher.
- **Proprietary:** Google Chrome, Microsoft Edge, Opera, Visual Studio Code, Sublime Text, the
  JetBrains Toolbox, Postman, Discord, Slack, Zoom, Spotify, Obsidian, 1Password and Steam. Your
  computer downloads them from the vendor under the vendor's licence, which `kdos app install` prints
  first.

**Command-line programs** in the catalogue have no menu row. Type the command, or name the box:

```sh
grep '^cmd' /usr/share/kdos/appstore/catalogue            # all of them
kdos-appbox -b app.gromacs run gmx mdrun -h
```

## Installing a box app

No `sudo` is needed: a box app is yours alone.

```sh
kdos app list                            # what is installed
kdos app search image                    # look through the catalogue
kdos app info app.scribus                # what it is, and a size estimate
kdos app install app.scribus --dry-run   # what would be built
kdos app install app.scribus
kdos app install --pending               # what you chose in the installer
```

The first install also builds the Debian base and a runtime that later ones share, so it takes
several minutes and several hundred megabytes. If one of several fails, the others stay installed.

**On the live medium** box apps are kept in memory and lost at power-off, unless you have a
[persistence store](getting-started.md#keep-what-you-change). An install that would not fit is
refused. Installing KDOS to disk [brings them along](installation.md#the-alien-app-library) only when
your account there is named `kdos` too.

Programs that work on whole disks, such as partition editors, do not run in a box. Use the native
ones.

Two data sets, `data.kicad-packages3d` and `data.tesseract-langs`,
[reach no program](../06-reference/known-gaps.md#a-data-row-installed-with-kdos-app-install-without-its-pack-reaches-no-program)
when installed this way.

### Launching

Start a box app from the menu, from KRunner, or by its command:

```sh
scribus
kdos app launch app.scribus    # by its id; installs it first if needed
```

The commands are links in `~/.local/bin`. A box app never takes the name of a program KDOS already has,
such as `python3`. The first launch in a session is slow, because the box has
to start. To start your favourites' boxes at login, add each one's desktop id to
`~/.config/kdos/favorites`, one to a line; up to eight are started.

Printing works, and so do USB sticks and other disks. A box made while the print service was off
cannot print until it is [made again](#profile-changes-and-re-creating-a-box).

To give a terminal program a menu entry:

```sh
kdos app tui add "Disk usage" ncdu --icon utilities-system-monitor --category System
kdos app tui ls
kdos app tui rm disk-usage
```

### Updating

Native programs are updated [with the system](administration.md#keeping-it-current). Box apps are
updated only when you ask:

```sh
kdos app update --all --dry-run      # what would be built again
kdos app update --all
kdos app update app.scribus
```

An update closes the program, builds it again and keeps your settings and files. `kdos app list`
shows `update` beside one that has changed. It cannot know about a new version of a publisher's own
program, such as Signal: `kdos app update app.signal` always fetches the newest.

To update a pack box, import the newer set after `kdos-box remove <name>`. What the program wrote
stays.

### Removing

```sh
kdos app remove app.scribus
kdos app remove graphics      # the boxed half of a group
```

This closes the program and removes its box. Files in your home directory are never touched.
**Anything a store box's program wrote outside your home directory is deleted with the box.** A pack
box's writes stay in `~/.local/share/kdos/boxes/<name>/`. The settings of the box stay as well, in
`~/.config/kdos/boxes/<name>.conf`.

The shared Debian base stays, about 550 MB. When you remove the last box app, the command says how to
delete it.

## Carrying a set to another machine

Copy box apps to a machine with no network:

```sh
kdos app export ~/apps.ktar graphics app.vscodium    # where they are installed
kdos app import ~/apps.ktar                          # on the other machine
kdos app import ~/apps.ktar app.scribus              # only one of them
```

Only applications of KDOS's catalogue can be exported, not an AppImage or one installed as `deb:<package>`.

Importing needs an account in `wheel`. Double-clicking the `.ktar` file opens it in Discover, which
does the same.

An import refuses a damaged file. It proves who made the set only if the set was signed: export with
`KDOS_PACK_KEY` naming your key file, and put the matching `.pub` in `/etc/kdos/keys/packs` on the
other machine. An unsigned set still imports, so take one only from someone you trust (see
[How an application is verified](../03-architecture/security-model.md#how-an-application-is-verified)).

An application that is already installed is skipped, not updated. Each one that fails is named, and the
rest still import.

## Boxes

Every box app has its own box, and you need not think about it. To look inside, or to make one of
your own, open **Boxes** from the menu, or use `kdos-box`:

```sh
kdos-box list                       # every box, its state and its disk use
kdos-box enter app.scribus          # a shell inside it
kdos-box stop app.scribus           # also start and restart
```

[The Boxes application](../04-programs/kdos-settings.md#the-boxes-application) makes boxes and looks after them.
What each box may reach is on [the Boxes page](../04-programs/kdos-settings.md#boxes) of System Settings, under
Security & Privacy → Application Permissions.

### A box of your own

A box of your own is the place for another distribution's programs, a glibc program you downloaded, or
a project's tools. Press **New Box…** in Boxes, or type:

```sh
kdos-box bases                                                   # what you can start from
kdos-box create work base=image:quay.io/fedora/fedora-toolbox:44 --wait
kdos-box install work gcc gdb                                    # with the box's own package manager
kdos-box enter work
kdos-box apps work                                               # the applications in it
kdos-box export work <app>                                       # put one in the menu
```

`kdos-box bases` offers Debian, Ubuntu, Fedora, Arch, openSUSE and Alpine, with the size of each
download. KDOS does not sign these images. On the live medium such a box is kept in memory, unless you
have a [persistence store](getting-started.md#keep-what-you-change).

For one program, `kdos-fetch-app` does all of it: it makes a box, installs the program in it and puts
it in the menu. `kdos-fetch-app --remove` takes it out.

```sh
kdos-fetch-app --box arch --image quay.io/toolbx/arch-toolbox:latest neovim
```

### Copies and snapshots

```sh
kdos-box clone work work2                       # a second box with the same settings
kdos-box snapshot app.scribus before-plugin     # pack boxes only, like the next four
kdos-box snapshots app.scribus
kdos-box rollback app.scribus before-plugin     # stop the box first
kdos-box snapshot-remove app.scribus before-plugin
kdos-box freeze app.scribus                     # everything the box changed, as one pack
```

A clone of a pack box has the files written in it. A clone of any other box has its settings and its
base alone, and a private home is never copied.

### Getting the space back

```sh
kdos-box remove work                          # keeps its settings and its image
kdos-box remove work --force --purge          # running or not, with its settings and its image
kdos-box remove work --force --purge --data   # and everything it wrote, its private home and snapshots
podman images                                 # what is left
podman rmi <image>
podman image prune                            # layers nothing uses
```

`--purge` keeps an image that another box uses. Do not delete the `kdos/…` images yourself; `kdos app
remove` does that.

### Profiles

A *profile* holds what a box may use. Read and change it here, or on the box's page in System
Settings:

```sh
kdos-box profile app.scribus                  # every setting, and what enforces it
kdos-box profile app.scribus network=none     # no network
kdos-box profile app.scribus home=private     # a home of its own instead of yours
```

A line starting with `!` names a setting that this kind of box cannot enforce. In a box of your own
`wayland` and `audio` are two of them.
[Box profiles](../04-programs/kdos-appbox.md#box-profiles) lists every setting.

### Profile changes and re-creating a box

A change to the network, the home directory or another shared directory applies only when the box is
made again. Remove it, which keeps the settings:

```sh
kdos-box stop app.scribus
kdos-box remove app.scribus
```

A box app's box is made again at its next launch. **A store box starts empty**, apart from your home
directory. Make a box of your own again with `kdos-box create <name>`.

If a store box stays `stopping` and will not start, `kdos-box remove <name> --force` frees it, and
deletes what it wrote outside your home directory.

### Idle boxes

A box keeps running after you close its last window. To have it stop after it has run for a set time:

```sh
kdos-box profile app.scribus autostop=30m
```

KDOS checks every ten minutes, and never stops a box with a window open. `autostop` is off by
default. `kdos-box gc` checks at once.

Boxes stop when you log out, and the ones that were running start again at your next login. To keep
them running, use `loginctl enable-linger`.

### Opening files and links

A link clicked in a box opens in your browser outside it. When several programs can open a file and
none is the default, KDOS asks. From a prompt:

```sh
kdos-appbox open report.pdf
kdos-appbox open --choose report.pdf    # pick the program
kdos-appbox open --print report.pdf     # say which one, and open nothing
```

The screen reader and boxes are covered in
[Accessibility](accessibility.md#boxed-applications).

## See also

- [Discover](../04-programs/discover.md): system updates and firmware in the same window
- [kdos-appbox](../04-programs/kdos-appbox.md): every box command and profile key
- [Packs and boxes](../03-architecture/packs-and-boxes.md): how a box is put together
- [The kdos command](../04-programs/kdos-command.md#install-routes-and-groups): every install option
- [Theming](theming.md): how applications take the colours
- [Known gaps](../06-reference/known-gaps.md): what does not exist

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 8.* Previous: [7. The desktop](desktop.md) · [Contents](../README.md) · Next: [9. Theming](theming.md)
