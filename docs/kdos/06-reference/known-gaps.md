# Known gaps

This page lists what KDOS does not do, and what is built but has never been tried on real hardware
or against a real server. Please report anything that misbehaves and is not
here.

## Desktop

### The login screen runs on a Wayland greeter upstream calls experimental

[SDDM](glossary.md#sddm) draws the login screen on its own `kwin_wayland`, as
`/etc/sddm.conf.d/00-kdos.conf` asks. SDDM calls its Wayland support experimental, and KDOS has no X
server to fall back to. Nobody has shown on real hardware that the login screen starts, logs in
and out, switches user, locks and survives a suspend.

### The screen is black with the pointer before KSplash

Between the boot splash and Plasma's loading screen you see only the pointer: for about 1.5 seconds
on a live boot, and up to 3.6 seconds at the first login after a boot. The machine has not hung. A
busy or slow machine takes longer.

KSplash cannot draw until KWin runs.

### A greeter that keeps failing is not seen by `kdos-dm`

`kdos-dm` puts a password prompt on `tty1` when SDDM is missing or exits three times in a minute. A
greeter that crashes does not make SDDM exit, so `tty1` can stay black. Press
`Ctrl+Alt+F2`, log in on `tty2` and read `/var/log/sddm.log`.

### The overview is silent under the screen reader, and the lock screen only partly read

KWin's overview (`Meta+W`) publishes nothing, so Orca only echoes the keys you press
there. On the lock screen Orca reads the password field and the Show Password
and user buttons. `Tab` also stops on one control that Orca announces with nothing, and never
reaches the Sleep and Switch User buttons. See
[The screen reader](../02-user-guide/accessibility.md#the-screen-reader).

### The lock screen's and the polkit dialog's password fields have no accessible name

Both carry the description "Password" and an empty name. Orca speaks the description, but a tool that
finds controls by name misses them. KDOS's login screen does
name its field.

### Screen capture has been tried in virtual machines only

Spectacle, a program using the ScreenCast portal and Firefox ESR have each recorded or shared the
screen in a virtual machine. Nobody has tried a real graphics card, OBS Studio, a share from a boxed
browser, a recording with sound, or any format but WebM.

`PipeWire remote error: -2 target not found` in the session's log does not mean the recording
failed. It appears whenever the portal's chooser replaces its previews.

### Orca reads a panel's description twice

The installer's console is one such panel. Nothing is left out.

### Phosphor mode needs hardware OpenGL

[Phosphor mode](glossary.md#phosphor-mode) redraws the whole screen every frame, so its effect
refuses to load on software rendering. A virtual machine with plain graphics cannot turn it on, and
`kdos phosphor on` says so before it changes anything. It works under `make run-hw`, with a passed
through GPU and on VirtualBox's VMSVGA adapter with 3D acceleration.

An HDR output gets the plain picture. With several outputs and a full-screen window on one, the
pointer may appear unprocessed on the others. Neither case has been photographed. See
[Phosphor mode](../04-programs/kwin.md#phosphor-mode).

### A login that typed no password leaves the wallet locked

The password you type at the login screen also opens the wallet that keeps saved passwords. An
automatic login types none, so the first program that asks for a saved secret makes the wallet ask
for its password once.

The live medium turns the wallet off in `/usr/share/kdos/xdg-live/kwalletrc`. There, `secret-tool`,
KeepSecret and other programs that use the Secret Service report that it is missing.

### System Monitor's Applications page lists nothing

System Monitor finds applications by the cgroup scope each launch runs in. Only a systemd user
manager gives a launch on the host one, and KDOS has none. The page therefore lists no host program,
no Flatpak, and no box without a scope. Look on the Processes page, or on
[the KDOS page](../04-programs/plasma-shell.md#boxes-on-the-applications-page) for boxes.

### The energy sensors are empty for an account outside `wheel`

`kdos-energyd` answers only root and the `wheel` group, because the processor's energy counter can
reveal what other programs are doing.

### A crashed program shows no crash dialog

DrKonqi, KDE's crash dialog, is not a port. Nothing offers a backtrace, and no core file is kept,
because the core-file limit is zero. A crash leaves a `potentially unexpected fatal signal` line in
`/var/log/messages`. To keep a core, run this in a shell and start the program from it:

```sh
ulimit -c unlimited
```

The core is written to the program's working directory.

### Session restore reopens applications, not their documents

At the next login Plasma starts each application that had a window open, with no arguments. No
document, tab or window position comes back, an application with several windows gets one, and a
window Plasma cannot match to a desktop entry is not restored. Boxed applications come back through KDOS's own record. See
[Ending a session](../03-architecture/session.md#ending-a-session).

### Non-KDE programs draw Breeze's icons in Breeze's blue

Breeze's symbolic icons follow the colour scheme only in programs that use KDE's icon loader. GTK,
libadwaita and plain Qt programs draw them in the blue stored in the files.

### Celluloid draws three of its buttons as missing icons

In a Plasma session, Celluloid draws its seek-back, seek-forward and sidebar buttons as a
missing-icon page. The buttons still work. Other GTK 4 programs may do the same.
The icon files are present, and the cause is not known. `GTK_DEBUG=icontheme,iconfallback celluloid`
prints what GTK looks for.

### A program started with `pkexec` reads none of KDOS's defaults

`pkexec` clears the environment, so a KDE program run as root that way reads `/etc/xdg` and not
`/usr/share/kdos/xdg`. It looks like stock KDE.

### Qt 5 programs look like Qt 5, not like Breeze

KDE's platform theme and the Breeze style exist for Qt 6 only. A Qt 5 program uses qt5ct with the
Fusion style: it takes the accent, icons and fonts, which `kdos theme` keeps in step, but not
Breeze's shapes. Its Open and Save dialogs are KDE's.

<a id="tk-fltk-and-java-programs-keep-their-own-colours"></a>

### Java programs keep their own colours

Java programs drawn with Swing or AWT, such as Digital, show Java's light-grey defaults in every
accent. Tk and FLTK programs take the accent from `~/.Xdefaults`, which `kdos theme` writes, when
they next start.

### *Get New…* downloads nothing

KDE's add-on downloads are off for the whole system, locked by `ghns=false` in `kdeglobals`. The
buttons are missing or greyed. Use the [add-ons](../04-programs/plasma-shell.md#add-ons) on the image
instead.

### There is no KDOS widget style

The widget style is Breeze in KDOS's colours.

### Read Aloud appears in the clipboard's actions only after `kdos speech sync`

`kdos speech sync` adds the action to Klipper while a voice is installed. It runs at each login and
whenever a voice is fetched or removed, but Klipper reads its actions only when it starts. A voice
fetched during a session reaches the clipboard at the next login.

### Emoji draw everywhere except the text console on `tty1`

The Linux text console's font holds 512 glyphs in one colour, so an emoji on `tty1` or `tty2` is a
blank cell.

### A fingerprint unlocks `sudo` and the lock screen, and nothing else

Enrol a finger on System Settings' Users page or with `fprintd-enroll`. The login screen and the
console still ask for the password. With a finger enrolled, `sudo` over SSH waits on the machine's
reader before it asks for the password. No reader has been used on this system.

### A security key unlocks nothing until you add it to a PAM stack

The `pam_u2f` port changes no login by itself. Add its line to `/etc/pam.d/sudo` as
[Administration](../02-user-guide/administration.md#a-security-key-for-sudo) shows. The `sudo`
package owns that file, so an update of `sudo` can take the line out again. The lock screen cannot
use a security key at all. No key has been used with this system.

### X11 programs other than GTK ones get no input method

fcitx5 is built without the front end X11 programs use. Under [Xwayland](glossary.md#xwayland), only
GTK 3 and GTK 4 programs on the host reach it, and no X11 program in a box does. Qt 6 and GTK
programs on Wayland reach it through KWin. Qt 5 programs on Wayland use an older protocol that KWin
also serves, and that has not been tried. See
[input methods](../03-architecture/session.md#input-methods).

### AbiWord's candidate window opens at the window's corner

AbiWord does not tell the input method where the cursor is, so the candidate list covers its menu
bar. The text is typed correctly.

### Rime runs without its plug-ins, and Rime and Chewing have not been typed with

`librime` has no plug-ins, `librime-lua` among them. A community schema that calls a Lua filter loads
without that step, and Rime has no grammar model and no prediction. The schemas of `rime-data` need
none of them. Nobody has typed with `fcitx5-rime` or `fcitx5-chewing` on a booted system.

### A GTK program that builds its own file dialog keeps GTK's

A GTK 4 program, and a GTK 3 program that uses GTK's native chooser, show KDE's Open and Save
dialogs through the file-chooser [portal](glossary.md#portal). GIMP, Inkscape and AbiWord build
GTK's own dialog, and only a change to the program would move them.

### Nerd Font icons are blank on `tty1`, and the shipped configurations turn them off everywhere

The console font cannot hold these icons, so KDOS turns them off in `yazi`, `starship`, `eza` and
`lazygit`. The font itself is installed and Konsole can draw it. To use the icons, change each
program's own configuration, and expect holes on `tty1`.

### The on-screen keyboard does not vibrate

`plasma-keyboard` gives touch feedback through feedbackd, which is not a port.

### A running session does not reliably follow a keymap change

`kdos keymap <map>` changes the console and the system's graphical layout. The session you are in may
keep its old layout until the next login. To change it now, use System Settings → Keyboard.

### Meta+A walks through activities from an account's second login

KDOS offers no activity switcher, but Plasma gives **Walk through activities** its keys back,
`Meta+A` and `Meta+Shift+A`, after an account's first login. With one activity they only show the
switcher. Clear them in System Settings → Shortcuts → plasmashell. Whether that
holds across later logins has not been measured.

### Plasma Keyboard's Enter does not unlock the lock screen

If you chose Plasma Keyboard as the on-screen keyboard, its Enter key left the lock screen locked in
two tries of two, and the arrow button beside the field worked in one of two. A physical keyboard
always worked. fcitx5, the default, draws no keyboard and is not affected. The cause is not known.

### `wall` messages do not reach the desktop

kwrited, which should show them as notices, runs and receives nothing. KDE's terminal library
records its logins through musl, which keeps none.

### `perldoc:/` pages show an error

Dolphin's `perldoc:/` needs Perl's `Pod::Parser`, which no port installs. Read the same pages in a
terminal, such as `man perlfunc`.

### Info Center has no X Server and no GLX page

They show the output of `xdpyinfo` and `glxinfo`, and neither program ships.

### KSystemLog's kernel tab is empty

The tab runs `dmesg`, which only root may use. The kernel's lines are in the system tab too. An
account in `wheel` can read `/var/log/messages`, `/var/log/kern.log` and `/var/log/auth.log`. Any
other account sees only the cron tab. `sudo dmesg` prints the kernel's own buffer.

### The Help Center cannot search manual pages

Its search runs `whatis`, and mandoc's `whatis -w` does not match words, so the search finds nothing.

### Kup keeps no versioned backups with `bup`

`bup` is not a port. Use Kup's `restic` type, which keeps versions, or its `rsync` type.

### There is no Colour Management page and no colour-management daemon

colord is not a port, so printers and scanners get no colour profile beyond their driver's own.
Choose a display's ICC profile in System Settings → Display Configuration, and KWin applies it.

## Applications and boxes

### A running GTK 4 or libadwaita program takes a new accent only at its next start

GTK 3 programs repaint at once. GTK 4 re-reads its colours only when you switch between dark and
light, and then shows those of the switch before. Restart the program.

### Boxes are measured by their processes, and their limits hold only in a login the user owns

A [box](glossary.md#box)'s `memory`, `cpus` and `pids` limits need a cgroup that you own. You own one
in the graphical session and in the session that runs your user services. You do not in an ssh login
or a cron job, nor after `su -` from root's console.

- **Start a box that has a limit from the Plasma session.** From one of those other logins it does
  not start. The message is `start it from the login session that made it`, or crun's
  `cannot set limits without cgroups`.
- A box without a limit starts there and runs in the caller's cgroup.
- A program you launch into a running box from another login is not held by the box's limits.
  `podman stop` then refuses the box with `has active exec sessions`.
  [`kdos-box stop <name>`](../04-programs/kdos-appbox.md#how-stop-ends-a-box) ends it.
- A stopped pack box that you start from another login is made again there. Nothing is lost, because
  a pack box keeps nothing in its container.

Only a pack box created in a login you own has a scope, which is what System Monitor reads a limit
from. For every other box System Monitor adds up the box's running processes. It then shows
`memoryLimit` as 0.

### A PulseAudio or portal capture in a box is named by the pid it claims

A program that records through PulseAudio or a portal reports its own pid and name to the privacy
lamps, and it can give any it likes. Treat the box named for such a capture as the program's word. If
two programs match, or none, the capture is listed with no box. See
[kdos privacy](../04-programs/kdos-command.md#kdos-privacy).

### A GTK 4.18 program outside a box crashes as it opens its display

GTK 4.18, which Debian 13 ships, crashes on the version of a graphics protocol KWin offers to ordinary
programs. Boxes get an older version, and the host's own GTK is newer. What crashes is a program in a
distrobox you entered with `distrobox enter`. Run it under Xwayland:

```sh
GDK_BACKEND=x11 <program>
```

### Some boxed Qt 5 programs stay light

Sioyek, Sonic Pi, SuperCollider, Engauge Digitizer and Qt 5 programs installed as `deb:<package>` may draw
light windows under a dark colour scheme. With `home = private`, the ones that do follow the scheme stay in
KDOS's default, `KDOS-Bone`. The drawing areas of COLMAP and PyMOL are always light.

### Boxed applications know their file types by name only

A [type a boxed application brought](../04-programs/kdos-appbox.md#file-types) is recognised by the file's
extension, not its contents. For a type with no default, Plasma takes the first application by file name,
which can be a boxed or exported one. Choose a default with Open With.

### An AppImage's limits

- Type 1 AppImages, a format given up in 2017, and ones for other processors are refused.
- With a home of its own, it cannot read a file you pick in its Open dialog or open with it from Dolphin.
- One with the same menu entry name as an installed one is offered as its replacement.
- KDOS checks no signature in it, looks for no newer version, and adds none of its file types.

### A running boxed GTK program takes a new accent only at its next start

That includes a switch between dark and light. Restart the program.

### A box can be granted only the nine named groups of Wayland globals

KWin keeps desktop-wide services from a boxed program. Its `grant =` line can give back only
[these](../04-programs/kdos-appbox.md#memory-and-grants), and `input-method` opens nothing.

### A boxed application is given your location without being asked

The location portal asks only for sandboxes it recognises, such as Flatpak. It takes a KDOS box for
an ordinary host program, and GeoClue, the location service, answers any program on the system bus.
See [The session](../03-architecture/session.md#access-and-what-it-unlocks).

### Host applications and boxes reach the portals unidentified

A [portal](glossary.md#portal) dialog for a host program says "an unidentifiable application". So does one
for a box of your own, for an application whose box has several launchers, and for any box started outside a
login you own. "Without asking next time" is ticked in KDE's screen, camera and remote
control dialogs, and the answer then covers every such program. Any other application's box is named, and
so is a Flatpak.

System Settings' Application Permissions page shows the answers stored for a named application, not
these. To be asked again, delete the portal's file under `~/.local/share/flatpak/db/`.

### A catalogue change reaches an installed application only when it is updated

When the row of an installed application in the
[catalogue](../04-programs/kdos-appbox.md#the-catalogue-file) changes, `kdos app list` shows `update`
and Discover offers it, but nothing builds it on its own:

```sh
kdos app update <id>
```

`update` does not show a publisher's newer version, as for VSCodium, and Discover
shows none for a Debian application. Run the command when you want the newest version.

### A boxed game draws through the box's Mesa, in a sandbox that cannot mount its own /proc

A game in a box uses the Mesa of `rt-gaming`, from Debian's backports, not the host's. A new graphics
card works only as far as that Mesa does. A game whose own sandbox asks for a separate process
namespace fails with `Can't mount proc`.

### A boxed Chromium or Electron tray icon shows only from a box's tray pids

These programs register their tray icon under their process number, and a box may own only four such
names. [The tray pids](../04-programs/kdos-appbox.md#the-tray-pids) says when the icon does not show. Icons
of Qt 6 and libayatana-appindicator programs show from any box.

LocalSend's icon is blank, though its menu works.

### A live session cannot create a persistent box

On the live [medium](glossary.md#medium) your home directory is an overlay, which cannot hold a pack box's
writable layer. A box on a pack works, but what it writes is lost at logout. A box on an image is in
memory until you set up a `kdos persist` store.

### A live session cannot build VSCodium or another large boxed application

A live session's storage is half the machine's memory. The install checks for twice the size it has
to build, so VSCodium is refused on any machine with less than 8 GB. Install KDOS, or give the medium
a store first with [`kdos persist create`](../04-programs/kdos-command.md#kdos-persist).

### Creating a box shows no percentage, and a cancelled one keeps its download

podman tells other programs nothing about how far a download is, so creating a box shows stages
only. If you cancel, the layers already downloaded stay in podman's store.

### A box's snapshot does not keep the directories it replaced

Suppose a pack box deleted a directory and made it again. After `kdos-box rollback`, or in a
`kdos-box clone`, the pack's original files appear in it beside the box's own. Deleted files stay
deleted, and nothing else in the copy is affected.

### Logging out with a boxed window open can wait out Plasma's timeout

Once, with PDF Arranger open in a box, logging out waited the two minutes Plasma allows a program to
close, and then finished. Close boxed windows first to avoid it.

### Boxed applications installed in the live session reach the disk only under the name `kdos`

Every box of the live session was made for `/home/kdos`, and Podman does not open its store from
another home. If you name the account anything else, or make an OEM install, the installer leaves the
boxes out and its Summary says so. Install the applications again after the first login.

### A boxed X11 window finds its launcher only when its class is known

Plasma matches an X11 window to its launcher by the window's class name. KDOS knows the class of
ImageJ, Jmol, PyMOL and Surf and of any program whose own desktop entry states it. Another Java, Tk
or Xt program in a box shows a generic icon, its pin does not light, and it has no
[box colour](glossary.md#box-colour).

### A catalogue application's size is apt's, not its built layer's

The size shown leaves out what packages generate when they are installed, so an application can take
up to twice as much, a Java or Python one most of all. Discord's figure leaves out the client it
downloads at its first start.

### Launching a boxed program from Discover says nothing when it exits at once

To see why it stopped, run it in a terminal:

```sh
kdos-appbox -b <box> run <program>
```

### A data row installed with `kdos app install` without its pack reaches no program

A data row is a dataset such as KiCad's 3D models or Tesseract's languages. Installing one builds an
image, but the data reaches a program only through a [data pack](glossary.md#data-pack). Export the
row as a pack and import it:

```sh
kdos-appbox install data.tesseract-langs
kdos-appbox export tesseract.ktar data.tesseract-langs
kdos-appbox import tesseract.ktar
```

Discover offers a data row only when its pack is already in the pack store or on the medium.

### Discover cannot tell a cancelled password from a refused account

Both end as Cancelled, with one message naming both causes. If no password dialog appeared, your
account may not change the system: an administrator must be in the `wheel` group.

### The *Containers* menu entries have not been opened on a built image

`podman-tui` and `lazydocker` have not been seen to connect to a real podman service, and no pod has
been started.

### The applications from their publishers have been opened, not used

The catalogue has 31 applications that come from their publishers. Each has been installed and
started in a virtual machine with an automatic login. None has been signed in to or used past its
first window, and none has run on a graphics card. Most drew their window. These did not:

| Application | What happened |
|---|---|
| Bruno | No window within 45 seconds. The cause is not known |
| Element | No window within 120 seconds, only its tray icon. The cause is not known |
| Logseq | No window on Wayland. It opens when started with `--ozone-platform=x11` |
| Signal, Slack | They wait while the wallet asks to be created. Slack opens once you cancel that dialog |
| Steam | Started its first download, with no window within 45 seconds |

Bitwarden's install can stop with `no release tagged desktop-v`, when its ten newest releases hold no
desktop one. It can also pick a pre-release.

### Three publishers' repository keys expire before July 2027

| Application | Its repository key expires |
|---|---|
| Spotify | 14 February 2027 |
| Element | 15 March 2027 |
| Opera | 19 May 2027 |

An installed application keeps running. After the date, `kdos app install` or `kdos app update` may
stop, if the publisher signs with a key the catalogue does not name. It then needs a KDOS update that
carries the new key. Spotify and Opera are the two expected to need one.

### A box is not a security boundary against you

A [box](glossary.md#box) limits what an application gets from the desktop. It does not protect your
data from the application. By default a box shares your home directory in full, the disks under
`/run/media`, your network, `/dev`, `/sys` and `/tmp`. `home = private` in its profile gives it a home
of its own and, except in a development box, takes `/run/media` away.

A development box, made over somebody else's image, also shares your processes and the session's own
sockets, and can reach KWin as an ordinary program. See
[What is not protected](../03-architecture/security-model.md#what-is-not-protected).

### A Flatpak's limits

- No limit per application applies to a [Flatpak](../02-user-guide/applications.md#where-applications-come-from),
  because it runs in the login's own cgroup.
- If a Flatpak and a native port share a desktop entry's name, the Flatpak's entry hides the native
  one in the menu.
- One that may play sound can
  [record the microphone without asking](../03-architecture/security-model.md#containers).
- Discover cannot use a remote that asks you to sign in on a web page.
- An NVIDIA card needs Flathub's graphics extension for exactly the loaded driver's version. This has
  not been tried.

### A glibc program does not run on the host

KDOS uses [musl](glossary.md#musl), and most downloaded Linux programs need glibc. A 64-bit one
started in a terminal says so and exits with 127. Run it in a box. A 32-bit one gives only the
shell's "not found" message, and one started from the file manager shows nothing.

### Eleven applications run on Qt 5, which has no 2026 security fixes

Candle, GNU Radio, LibreCAD, LMMS, Mumble, QSSTV, Quassel, SMPlayer, DB Browser for SQLite, VLC and
WSJT-X have no release that builds with Qt 6. Nobody publishes patches for Qt 5's 2026
vulnerabilities. Their encryption uses OpenSSL 3.5, which does still receive fixes.

### A PyQt5 program that also uses Python's `ssl` or `hashlib` can crash

PyQt5's network, QML, multimedia and WebSockets modules load OpenSSL 3, and Python's own `ssl` and
`hashlib` load OpenSSL 4. One process cannot hold both on musl. `from PyQt5 import Qt`, which GNU
Radio runs, loads all the affected modules. Write a program that needs both with PyQt6.

### No KDE Matrix client is a port

NeoChat and Nheko need libolm, which is unmaintained and has three advisories that will not be fixed
(CVE-2024-45191, CVE-2024-45192 and CVE-2024-45193). Itinerary cannot share a trip to a Matrix room
for the same reason. Use one of these:

- Fractal: `sudo kdos update install fractal`. It has no voice or video calls.
- Element, in a box: `kdos app install app.element`.
- `iamb`, in a terminal.

### Copying from `iamb` or `atuin` has not been confirmed to reach the clipboard manager

If a copy does not appear in Klipper's history, please report it.

### KOrganizer opened after another PIM program shows its calendars unticked

After Merkuro, KAddressBook or KMail, KOrganizer's first window lists your calendars unticked and
hides new events. Tick them once, and KOrganizer keeps the choice.

### A video call has never been placed

`baresip` is the SIP phone. To send your own picture, enable `v4l2.so` in its configuration, which
leaves it commented out. Neither a `baresip` video call nor a GStreamer `webrtcbin` connection has
been made here.

### `mbsync` has XOAUTH2 but not OAUTHBEARER, and no synchroniser has met a server

A mail server that offers only OAUTHBEARER cannot be mirrored with `mbsync`, and so not searched
offline with `notmuch`. `aerc` reads such an account and `msmtp` sends through it. Neither `mbsync`
nor `vdirsyncer` has been run against a real server, and no provider has been shown to accept the
token `pizauth` makes.

### The list of Windows shares on the network is whatever answered a broadcast

Dolphin's `smb:/` lists the machines that answered just now. One that is asleep or on another subnet
is missing, and you can still open it by typing `smb://host`. GTK programs' `network://` list is
shorter, because `gvfs` lacks the Windows discovery part.

### `.local` names resolve only through NetworkManager's dnsmasq

musl has no plug-ins for name lookup, so [kdos-mdnsd](../04-programs/daemons.md#kdos-mdnsd) answers
`.local` names through NetworkManager's dnsmasq. On a machine whose network `30_network`'s dhcpcd
runs, use:

```sh
avahi-resolve-host-name -4 <host>.local
```

Printing and Dolphin's `smb://` and `sftp://` ask Avahi themselves and work either way. A lookup
returns one address per family and never an IPv6 link-local one. A name that nobody answers fails
after three seconds.

### A job for a busy network printer waits in five-second steps

`cups-browsed` sends a job on only while the printer is idle and looks again every five seconds.
Nothing is lost. `LoadBalancing QueueOnServers` in `/etc/cups/cups-browsed.conf` sends jobs at once,
but you then lose the jobs queued on a printer that leaves the network.

### A printer shared from Windows or Samba cannot be added

CUPS has no `smb` backend, because no port links Samba's `smbspool` into it. Add the printer by its
own network address if it has one.

### Plugging in a printer shows no notice

Nothing tells the desktop about a new USB printer. One that speaks IPP is often on the Printers page
already. Add any other there.

### HP printers and scanners that need HP's closed plug-in

KDOS does not carry HP's plug-in for hplip. When CUPS lists several drivers for your printer, choose
the "Foomatic/foo2…" one, from the `foo2zjs` port: a driver marked "requires proprietary plugin" does
not print. Those drivers' output has been checked in a file, never on a printer.

- **No driver prints to** the Color LaserJet Pro MFP M176n, LaserJet Pro MFP M127fw, LaserJet
  Professional M1217nfw, or LaserJet 6500, 6501, X602 and X603.
- **These cannot scan:** LaserJet M1005, M1120, M1319f, M1522, M2727, M127fw and M1217nfw; Color
  LaserJet CM1015, CM1017, CM1312, CM2320 and M176n; and 22 ScanJet and Digital Sender models
  (ScanJet 7500, Pro 2000 to 4500, Flow 5000 to 9000, N4000 to N9120 and 8500 fn2).
- **These print with less quality or speed:** Color LaserJet 3500, 3550 and 3600, and the DeskJet
  2800, 2900, 4200, 4300, 4900, 5100 and 5800 series.
- **These need HP's firmware at every power-on:** LaserJet 1000, 1005, 1018, 1020, P1005 to P1008,
  P1505 and P1505n. Put a converted copy at `/usr/lib/firmware/hp/sihp<model>.dl`, and again after an
  update that writes the other slot.

### An NFSv3 mount needs `-o nolock`

There is no `rpcbind` port, so an NFS version 3 mount that wants locking is refused. Mounting with
`-o nolock` works and keeps locks local to this machine. NFSv4 works.

### Kerberos is built and has never been given a ticket

`kinit` and `mount -t cifs -o sec=krb5` are there, but no share has been mounted with a ticket. The
server half is not installed, and neither is `cifs.idmap`.

### The graphical passphrase prompt has not been exercised

`gpg` should ask for a passphrase in a window in the desktop, and in the terminal otherwise. No
signature or decryption has been made through the window.

### `rga` does not search `.htm` files

It reports *Unknown input format 'htm'*. `rga --rga-adapters=-pandoc` searches them as plain text.
`.html` files are not affected.

### Transcription has been read back from synthesised speech only

`kdos speech transcribe` has written back a sentence that `kdos speech say` spoke. No recording of a
human voice has been transcribed. Neither the program nor a model is on the image:

```sh
sudo kdos update install whisper.cpp
kdos speech get base.en
```

### Live transcription is a terminal program, not a desktop action

`whisper-stream`, in the `whisper.cpp` package, transcribes a microphone. Dolphin's *Transcribe*
works on a file you already have.

### Calligra Sheets draws part of a cell in the colour the file names

On a dark colour scheme, black text that covers only part of a cell stays black and is hard to read.
A whole cell of black text is drawn in the scheme's text colour, unless it has its own background.

### The native applications have been opened, not used

Nearly every graphical application in the menu has been started on the ISO and drew its window. Opening
a document, playing media, saving and printing have not been checked.

### Discover cannot install a native group

Install one with `sudo kdos update install <group>`, on Welcome Center's Make It Yours page or in the
installer. Discover installs each port from its own page. See
[Native groups](../02-user-guide/applications.md#native-groups).

### A Debian application's summary can be in another language

Discover shows the text Debian's catalogue holds. MystiQ Video Converter's is Spanish.

### Krita's welcome page says "DEV BUILD"

Krita marks every Qt 6 build as a development build. The port is Krita's release.

### Five applications have no port

- **Anki** needs about seventeen Python ports that do not exist, and Rust and JavaScript bundles.
- **Ghidra** builds with Gradle, which needs several hundred prebuilt parts. Its decompiler is the
  `rz-ghidra` port, for `rizin` and Cutter.
- **LanguageTool** needs well over a hundred Java libraries compiled from source.
- **Weasis** needs Java image codecs that have no public source. The host has `dcmtk`.
- **YAAC** ships 58 prebuilt Java archives, some with glibc libraries.

### Chromium checks no spelling and reaches no Google service

Chromium downloads its own dictionaries and cannot use the system's, and its spelling service is off.
It is built with no Google API keys, so sync, sign-in, Safe Browsing, translation and location do
nothing.

### GoldenDict-ng ships with no dictionary

Put StarDict, DSL, MDict, Babylon or ZIM files in `/usr/share/stardict/dic`, or add a folder under
*Edit > Dictionaries > Sources > Files*. The online sources are turned off, and you can tick them in
the same dialog.

### Quassel shows no link previews

They need Qt 5's WebEngine, which is not a port.

### A Quassel core cannot sign users in through LDAP

`quasselcore` keeps its accounts in its own database only.

### An Android screen cannot be mirrored

`scrcpy` is not a port, because its Android half cannot be built here. `adb` and `fastboot` are on the
host.

### A phone driving the pointer or keyboard through KDE Connect has not been tried

No phone has been paired with an image, so KDE Connect's other plug-ins (notifications, clipboard,
file transfer) are untried too.

### OBS Studio's virtual camera has not been used

Starting it loads the `v4l2loopback` module and asks for an administrator's password. Neither that
step nor a program reading the camera has been tried.

### The local model and translation programs ship without models or pages

`llama-server` serves its API and no web page. Give it a page you have with `--path`. Translate
Locally has no language model. It fetches its list of models only when you ask, and it imports a
model from a file.

### Hatari ships no TOS

Hatari, the Atari ST emulator, needs a TOS or EmuTOS image that you supply.

### Cantor has no Sage or Scilab backend

A worksheet offers both and can start neither, because those programs are not ports. Python, R,
Octave, Maxima, Lua, Qalculate and KAlgebra work.

### A game exported from Godot runs on musl only

For other Linux distributions, Windows, the web or Android, download upstream's templates in Godot's
*Manage Export Templates* window. Godot is built without C# and without screen-reader support.

### Any program of the user at the desk can create a keyboard

KDE Connect's udev rule lets the person at the desk open `/dev/uinput`. Any program you run can use
it to type into any window, a password prompt included. To close it, mask the rule and restart. You
then lose KDE Connect's tablet pen and Solaar's rules that press keys, and AntiMicroX does not start.

```sh
sudo ln -s /dev/null /etc/udev/rules.d/40-kdeconnect-uinput.rules
```

### Some applications do less on Wayland

- OpenBoard cannot capture the screen, and its on-screen keyboard types only into X11 windows.
- Jellyfin Desktop does not match the screen's refresh rate to a film.
- AntiMicroX does not switch profiles with the active window.
- G'MIC's interactive filters and F3D open an X11 window.
- Krokiet draws its own dark look and ignores Plasma's colours.

### Siril and Avogadro 2 fetch parts of themselves when they start

Siril asks gitlab.com for its scripts, its colour data and a newer version at each start with a network.
You can turn these off in its Preferences. Avogadro 2 offers to fetch Python parts for its input
generators at the first start. Without them both open, and lack only what those parts do.

### Qt Creator and KDevelop show no Qt documentation

No port installs it, so their Help is empty and Qt Creator lists no examples. Add a `.qch` file you
have under Qt Creator's *Preferences > Help > Documentation*.

### Warzone 2100's campaign has no videos

The briefing videos are a separate download of several hundred megabytes. The campaigns play without
them.

### SolveSpace takes no 3D mouse

Its Qt version has no support for one. FreeCAD and OpenSCAD do.

### Audacity reports a recording error on a machine with no microphone

Each time a project opens it shows "Error opening recording device. Error code: -9997 Invalid sample
rate". Dismiss it. Playback, editing and export work.

### Every program speaks English

Translations are removed from every package, so setting `LANG` changes no program's text. Some counts
read "(s)" where a plural belongs. You can still type, show and edit text in any language. The rule
is in [Writing ports](../05-developer/writing-ports.md#size-and-language-policy).

### A command-line program's dates follow seventeen regions, and its numbers none

KDE programs format dates, numbers and money for any region. `date`, `ls -l` and other programs that
use the C library name days and months in the seventeen regions `locale -a` lists, and in English
otherwise. They always write numbers the C way, whatever `LC_NUMERIC` or `LC_MONETARY` says.

<a id="chinese-japanese-and-korean-text-needs-a-font-that-is-not-on-the-base"></a>

### Chinese, Japanese and Korean text has one weight and one form on the base

The base draws these scripts with one small font. It shows the same shape where the three languages
differ, and rare characters still show as boxes. For the right forms and real bold, install your
language's group, which adds its input method too:

```sh
sudo kdos update install lang-zh        # or lang-ja, lang-ko
```

`noto-cjk` alone installs only the fonts, with the Korean forms. `noto-cjk-prefer-zh`, `-ja` or `-ko`
chooses the forms without the input method.

### `texdoc` finds no manuals, and HTML and PDF manuals are not installed

A package's HTML and PDF manuals are removed when it is made, and its manual and info pages stay.
Installing `texlive-doc` does not help, because its manuals are removed too. Read TeX manuals on
CTAN. HTML that a program opens itself stays, such as R's help and the Help menus of Wireshark and
TeXstudio, and so does this book, in `/usr/share/doc/kdos`.

## Hardware and platform

### x86-64 only

KDOS is built for 64-bit Intel and AMD processors only.

### Blender needs a processor with SSE4.2

Other packages run on every 64-bit Intel and AMD processor. Blender does not run on Intel's before
2008 (Nehalem), AMD's before 2011 (Bulldozer), or the `qemu64` processor QEMU gives a machine started
without `-cpu`, and it does not say why. Translate Locally needs SSE4.1.

### Secure Boot is not supported

KDOS's boot loader is not signed, so a machine with Secure Boot on refuses the
[medium](glossary.md#medium) with a message such as `Access Denied`, `Secure Boot Violation` or
`Invalid signature`. Turn Secure Boot off in the firmware's setup.

If the installer shows a `Secure Boot on` line, something like Ventoy started KDOS past that check.
The installed machine still does not start until you turn it off.

### The boot menu is small on a 4K screen

On a firmware that gives the menu a true 3840x2160 screen, each character is only 8 pixels wide and
32 tall. No physical 4K machine has been tried.

### 32-bit UEFI is built and has never been booted

Early Atom tablets need `BOOTIA32.EFI`. It is on the medium and on installed machines, but no such
machine has started from it.

### Hibernation needs a disk swap as large as memory

KDOS offers Hibernate only where the next start can wake the session.

- The installer's default swap is 4096 MiB, too small for most machines. Choose a larger one on the
  Disk page, because no KDOS tool enlarges it later.
- It is not offered with software RAID, an LVM RAID, mirror, thin pool, cache or snapshot, or a
  virtio-gpu display.
- Suspend-then-hibernate and hybrid sleep are off.
- It has woken a session in QEMU only, never on a physical machine.
- **Do not start another system while a session is saved.** If that system writes to KDOS's
  filesystems, they are damaged when the session wakes. Only the installer's Repair drops the saved
  session first.

`sudo kdos-bootctl hibernate` says what this machine lacks. See
[Hibernation](../03-architecture/boot-and-init.md#hibernation).

### Broad hardware support is not a goal

KDOS ships the firmware an x86 driver can load. It is not tested on a wide range of devices.

### `linux-firmware` leaves out what an x86 kernel cannot load

It leaves out the firmware of Qualcomm's phone and arm64 laptop chips, old Mellanox Spectrum switch
revisions, and Marvell Prestera v2.0 and v3.0. A kernel that asks for a Spectrum revision the package
lacks leaves the switch on the firmware in its flash.

### The installation medium leaves RTX 50 and the less common firmware out

The medium carries Intel, AMD, MediaTek and Realtek firmware, the Wi-Fi and Bluetooth firmware of
Marvell, Texas Instruments, Qualcomm, Atheros, Broadcom and Cypress, and NVIDIA's for the GeForce GTX
950 to 1080, GTX 16, RTX 20, RTX 30 and RTX 40. Until you fetch the rest, a live session has:

- software rendering on an RTX 50;
- silent speakers on a laptop with a Cirrus Logic or Texas Instruments amplifier, though headphones
  work;
- no use of less common devices, such as a server network card or a TV tuner.

Connect to a network by cable, USB-tethered phone or a working Wi-Fi card, and run:

```sh
sudo kdos firmware sync
```

The installer does the same for the new disk when it has a network. On any NVIDIA card the live
session's notice names `firmware-nvidia`, even where the medium's part is enough. Some chips, such as
a Bluetooth adapter behind `btusb`, are not in the notice: `sudo kdos firmware sync --dry-run` finds
them. None of this has been run on an NVIDIA card.

### `btop`'s GPU panel is empty on Intel graphics unless btop runs as root

Only root may read the counters. System Monitor's Intel GPU sensors are empty for the same reason.

### LVM volume groups are activated only at boot

A disk with LVM that you plug in later shows no volumes until you run:

```sh
sudo vgchange -aay
```

### A root filesystem on LVM has been booted only in a virtual machine

Plain and encrypted installs with two [root slots](glossary.md#root-slot) have booted both slots
there, and so have a cached and a thin root volume made by hand afterwards. None has booted on
physical hardware. A root on LVM RAID, or on an `mdadm` array, has not booted anywhere.

The installer makes one volume group on the target disk. Make any other arrangement afterwards with
the LVM tools. See
[Activating volume groups](../03-architecture/boot-and-init.md#activating-volume-groups).

### `lsblk` shows a filesystem's type, label and UUID to root only

Use `sudo lsblk -f`, or `blkid` as root.

### Mobile broadband, PPPoE and tethering have not been connected on hardware

Built-in and USB modems, sticks that first show up as a disk, PPPoE, and tethering over Bluetooth or
USB from Android and iPhone are all built. No connection has been made with a real device. A stick
that `usb-modeswitch-data` does not list stays a disk.

### Broadcom's BCM4360, BCM4352 and BCM43142 run on a closed driver of 2015

These Wi-Fi chips are in many MacBooks from 2013 on and in some Dell, HP and Lenovo laptops. KDOS
drives them with `wl`, Broadcom's own.

- Part of it is a binary without source, last released in 2015. Nobody fixes faults in it, and the
  kernel's defences against speculative-execution attacks do not cover it. The kernel logs
  `Unpatched return thunk in use` once when it loads.
- It has loaded in a virtual machine, and has never joined a network on a real laptop.
- It has no WPA3, so it cannot join a network that accepts only WPA3.
- It does not load on a processor that enforces indirect branch tracking (Intel's 11th generation and
  later). The kernel log then says `wl: not loaded`. `ibt=off` on the kernel command line lets it
  load, and turns that defence off for the whole kernel. This has not been tried.

It loads only where one of these chips is present. To keep it from loading there too:

```sh
sudo touch /etc/udev/rules.d/70-kdos-broadcom-wl.rules
```

### Broadcom's older PCI Wi-Fi cards have no firmware

Cards from before the BCM4360 that use the `b43` or `b43legacy` driver, such as the BCM4311, BCM4322
and BCM4331, find no network. The BCM4313, BCM43224 and BCM43225 use another driver and do have their
firmware.

### A UEFI firmware (capsule) update has not been applied

`fwupd` can stage a firmware update for the next start. That has not been tried:
the virtual machine's firmware offers nothing to update.

### A phone has not been reached over MTP

Dolphin, `aft-mtp-mount ~/Phone` and the Android File Transfer window should each open a phone's
storage. No phone has been tried.

### Smart cards, drawing tablets and software radios have not met hardware

None of their drivers, and none of the radio applications, has been used with a device. SDRplay
receivers have no driver, because their library is closed, and XTRX is not supported. SDRangel's four
remote plug-ins are not built, because they need a newer processor than KDOS requires.

### Packet radio has no kernel network interface

The kernel carries no AX.25, NET/ROM or ROSE, so there is no `ax0` interface and no `kissattach`.
Use `direwolf` as the modem, and Pat (`ax25+agwpe`) or Xastir (KISS) with it. `ax25-tools`, a NET/ROM
node and LinFBB have nothing to talk to.

### Intel Quick Sync reaches GStreamer alone

ffmpeg, OBS Studio and VLC reach the same hardware through VA-API and `intel-media-driver`. HandBrake
encodes on the processor. Quick Sync has not been run on Intel graphics here, and neither driver is
on the medium.

### Encrypted Blu-ray discs do not play

`libaacs` is not a port, so only an unencrypted Blu-ray or a backup plays, and without its Java menus.
Encrypted DVDs open through `libdvdcss`. An audio CD shows numbered tracks with no titles. No disc of
any kind has been read on a real drive.

### A disk behind a network storage adapter or a firmware-loading SCSI card installs and never boots

The installer gives no warning, and the installed machine stops in the rescue shell. Install to a disk on another controller. This affects:

- Fibre Channel, FCoE and iSCSI adapters: `lpfc`, `qla2xxx`, `qla4xxx`, `bfa`, `csiostor`,
  `be2iscsi`, `qedf`, `qedi`, `fnic`, `snic`, `efct` and `mptfc`;
- old SCSI cards: AdvanSys (`advansys`), Adaptec AIC-94xx (`aic94xx`), QLogic ISP1x80 and 1x160
  (`qla1280`), and Western Digital WD7193, WD7197 and WD7296 (`wd719x`).

A disk on an AMD Am53C974 controller, such as the Tekram DC-390, is not seen at all.
`/etc/modprobe.d/kdos-am53c974.conf` blocks its driver, which can crash the kernel as it starts.
Loading it by hand risks that crash.

### Hyper-V's and I2C laptop keyboards have not typed a disk passphrase

The drivers are there. A USB keyboard works at the prompt on any machine.

### The console keymap `es` is the OLPC laptop's

For a Spanish PC keyboard, use `es-cp850` in the text installer's list and in `/etc/keymap`. The
graphical installer and the desktop's Spanish layout already do. It types every ASCII character where
the keyboard shows it, except `^` and the backquote.

### Move from Windows leaves passwords and Wi-Fi keys behind

Only a running Windows can open the passwords saved in Chrome, Edge and Brave and its Wi-Fi keys.
Export or synchronise the passwords before you move, and type each Wi-Fi key once: Move from Windows
names the networks. Firefox's passwords do come across, and Firefox asks for its primary password if
you set one. Files that OneDrive keeps online only, or that Windows encrypted with EFS, are listed
and not copied. No disk written by a real Windows has been opened with it.

### A web app plays nothing protected by DRM

Web apps open in Firefox, which KDOS builds without DRM playback. Netflix, Disney+ and Spotify's web
player do not play. The [catalogue](../02-user-guide/applications.md#what-the-catalogue-carries) has
Spotify and Google Chrome.

<a id="a-usb-stick-windows-left-in-use-opens-only-after-ntfsfix"></a>

### A disk Windows left in use opens read-only

An NTFS disk that Windows did not shut down cleanly, or a stick pulled out without ejecting, opens
read-only, so you can copy files off it. A hibernated Windows opens read-only too. Shut Windows down
fully, with fast startup off or by holding Shift while you choose Shut Down. Without Windows at hand,
clear the mark with the disk unmounted, where `sdb1` is its partition:

```sh
sudo ntfsfix -d /dev/sdb1
```

It repairs only simple faults. Leave the rest to Windows' `chkdsk`. This was tested with disks made on
Linux, none written by a real Windows.

`sudo mount` does not apply this protection. Give it `-o ro` for such a disk, or it mounts the disk
for writing.

### Burning a disc and writing an image are unproved on hardware

K3b has never burnt a disc here. ISO Image Writer has written only to an emulated stick.

### A Ventoy stick boots in normal mode only, and holds no persistence store

Ventoy's normal mode starts KDOS under UEFI and BIOS. Its grub2 and memdisk modes do not reach the
desktop, and its Secure Boot mode has not been tried. A Ventoy stick cannot keep your changes:
`kdos persist create` refuses it, and every live session starts fresh. An install from a BIOS session
has not been run.

### Two copies of one medium cannot be told apart

If two copies of one image are attached, KDOS starts from whichever answers first. The installer
refuses to install onto either, so unplug the one you want to overwrite.

### A virtio-gpu machine is offered no suspend

KDOS shows no Sleep in a virtual machine with a virtio-gpu display, because a suspend there can leave
the machine stuck until it is reset. `/run/elogind/sleep.conf.d/60-kdos-virtio-gpu.conf` holds the
setting. Waking from sleep has therefore not been tested in a virtual machine. See
[Power management](../../kfs/16-wiki/power-management.md#elogind).

### No guest has been made in Virtual Machine Manager

Its emulated TPM, its shared folders and the password it asks for have not been tried on KDOS either. See
[Virtual machines](../../kfs/16-wiki/virtual-machines.md#managing-guests-with-virtual-machine-manager).

### VirtualBox's VBoxVGA and VBoxSVGA adapters reach no desktop

With 16 MB or less of video memory the screen stays black or on the loading picture. Choose VMSVGA,
VirtualBox's default for its Linux types, or give the adapter 128 MB. See
[Running KDOS on VirtualBox](../../kfs/16-wiki/virtual-machines.md#running-kdos-on-virtualbox).

### A QXL guest does not follow its window

Set the size in System Settings → Display Configuration, or with `kscreen-doctor`. `kscreen-doctor -o`
names the output. QEMU's virtio display does follow the window.

```sh
kscreen-doctor output.<name>.mode.1920x1080@60
```

### A copy in a SPICE guest reaches the host only from an X11 window

Text copied on the host pastes into the guest. Text copied in a Wayland program in the guest does not
reach the host until an X11 window has the focus.

### A VirtualBox guest has no drag and drop or seamless mode

VirtualBox serves both to X11 sessions only. The shared clipboard, shared folders, clock and
automatic resize are built, and have not been tried in a VirtualBox guest.

### `-cpu host` has been soaked on one AMD processor only

It ran for hours without a fault on an AMD Ryzen 7 5700G. It has not been tried on an Intel host, with
the 3D display or for more than an hour at a stretch. If a guest crashes, try a named processor such
as `-cpu EPYC-v4`, and add `-serial file:kdos-serial.log` to keep the kernel's last messages. The kernel prints
`x86 CPU feature dependency check failure` once at boot there, which did no harm.

### A machine under the memory minimum has been measured only in a virtual machine

KDOS needs 4 GB of memory. Below 2.75 GiB the boot splash shows a failed `MEMORY` stage and the
installers say so, and both carry on. In a virtual machine a browser and four programs ran with 2 GB.
With 1.5 GB, `kdos-oomd` ended the browser. Its choice between several large programs has been tested
on recorded figures only. Installing with less than 4 GB, and running with 1 GB or less, have not been
tried.

## Boot and updates

A [root slot](glossary.md#root-slot) is one of the two systems, A and B, on an installed disk.
Updates are supported from KDOS 0.4 on.

### An encrypted root has been booted only on the two-slot layout in a virtual machine

There, both slots opened with the passphrase under UEFI and BIOS. An encrypted install with one root,
or on physical hardware, has not been booted. Keep the live medium at hand the first time yours
starts. See [Encrypting the root](../02-user-guide/installation.md#encrypting-the-root).

### The disk passphrase prompt is silent

No speech and no braille run before the disk is open, and nothing says when the prompt is waiting.
Give the machine time to start, type the passphrase and press Enter. You have three attempts.

### A disk-encryption key is typed, not sealed in the TPM

The `tpm2_*` tools ship, but nothing in the boot path takes a key from the chip.

### The installer never shrinks another system's partition

Shrink Windows in its own Disk Management, and another Linux with its own tools or Partition Manager.
The installer uses the largest free space, and refuses this on an MBR disk and on a machine started
in legacy BIOS mode. See [Installation](../02-user-guide/installation.md#beside-another-system). No
disk with a real Windows on it has been tried.

On UEFI, the boot menu lists Windows and the usual loaders of other Linux systems, on GPT disks only.
The list changes when you install, at the first confirmed start of each slot, and when you run
`kdos-bootctl loaders`. On legacy BIOS the other system does not start from that disk.

### Beside Windows, the clock is off by the time zone until network time sets it

Windows keeps the hardware clock in local time and KDOS keeps it in UTC, so each finds it wrong after
the other has run. Nothing in KDOS gives the kernel a time zone, so it has no setting for local time. Tell
Windows to use UTC: set the `DWORD` value
`RealTimeIsUniversal` to `1` under
`HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Control\TimeZoneInformation`.

<a id="a-v02-machine-with-small-slots-may-have-no-room-for-the-update-after-03"></a>

### Only an LVM erase install gets a second root slot

You get two slots when the installer erases the disk, uses LVM and finds enough room: about 30.5 GiB
with the default 4 GiB swap, and 26.5 GiB with none. Each slot is at least 11 GiB. A smaller disk and
every manual layout get one. To add a second by hand, follow
[Installation](../02-user-guide/installation.md#ab-root-slots), which ends with
`kdos-bootctl set-slot b <uuid> [<luks-uuid>]`. A second slot in an encrypted container of its own has
never been booted.

### An in-place update does not add a release's new base packages

An update of a machine with one slot takes what the machine holds, what those packages need and its
world set. Packages that are new to the release's base image are not added. Install the ones you want
with `sudo kdos update install <name>`.

### An update with --root compiles against the running system

`kdos update apply --root DIR` installs into `DIR`, but a package built from source is compiled with
the running system's libraries. If one run upgrades a library and a program that uses it, the program
is built against the old one. An ordinary update of the other slot is not affected.

### A source install from Discover shows only `kpkg`'s lines as progress

A port built on your machine can compile for hours. Discover cannot show the time left or how many
packages remain, so a long build and a stuck one look the same.

### An update already in the cache shows its size as Unknown

Nothing is left to download, and the update installs normally.

### A Discover opened during an update shows the update on every page but Updates

Every other page shows the running job as "System update" at the foot of the side panel. Pressing
Update All on the Updates page fails with "an update is already running".

<a id="kdos-02s-discover-reports-a-failed-update-when-the-second-password-prompt-stays-open"></a>

### `Acquire` on a slot left incomplete can answer after D-Bus's default timeout

This concerns programs that call `kdos-sysupdated` themselves. The answer can take longer than the
25 seconds a D-Bus caller waits. The job goes on and succeeds. Use `busctl --timeout=300`, or wait
for the `JobRemoved` signal. Discover is not affected.

<a id="data-under-varlib-stays-in-the-slot-it-was-written-in"></a>

### Going back does not take shared data back

On a machine with two slots, both use one copy of `/home`, `/opt`, `/srv` and the server data listed
in `/usr/share/kdos/shared-data`. Starting the previous version does not undo what the newer one wrote
there. Three things follow:

- Firefox and LibreWolf refuse a profile that a newer version opened, unless you start them with
  `--allow-downgrade`.
- A PostgreSQL cluster opens only under its own major version. Dump it into your home folder before
  you cross one.
- Data of kiwix, clamav and minidlna is not shared. Each slot downloads or rebuilds its own.

Accounts and passwords are not shared. A password you change on one version is still the old one on
the other. See [Going back](../02-user-guide/installation.md#going-back-to-the-other-slot).

### The first start after an update may not bring every file at once

KDOS copies the other slot's data into the shared place at the first start after an update. Notes
about it are in `kdos update notes`, and no desktop notice appears.

- The start first lists every file there, so millions of files on a slow disk make it longer.
- A directory nested past about 1,000 levels, or with paths over 4,000 bytes, stays in its slot. The next
  update then needs `--drop-data`.
- If the other slot is in a closed encrypted container, its data cannot be read and the start says
  so. Open the container and run `sudo kdos-bootctl carry-data --rescue`.
- On a slot that was updated in place, a directory holding more than 4 GiB of its own waits until the
  first start of the next version.
- If you start 0.4 again and change files there, the next update refuses to erase them. Run that
  command to keep them, or pass `--drop-data` to `kdos update apply` to lose them.

<a id="the-update-path-has-not-been-run-against-a-published-tree"></a>

### No published release's update has been applied to an installed machine

Updates have been applied in virtual machines from a local medium. No installed machine has yet been
updated from a published release, so how long that takes is not known. An image built without a
release key cannot update at all: `kdos update fetch` stops with `no-key`.

### Without automatic login, a desktop that breaks only after a login is not rolled back

A new version is kept once its [trial boot](glossary.md#trial-boot) reaches the login screen for a
minute, or a Plasma session with automatic login. If the desktop fails only after you log in, go back
yourself from System Versions, or with `sudo kdos-bootctl try <slot>`.

### Why a wired card once missed its cable is not known

Once, in a virtual machine, NetworkManager showed a connected card as `unavailable` for a whole boot. It
looks again six seconds after it brings a card up. If a card stays `unavailable`, plug the cable in
again, or run `sudo service restart networkmanager`.

### Encrypted DNS does not work with a clock that is years wrong

With a dead clock battery no certificate is valid, and network time cannot be found by name either.
Set the clock on System Settings' Date & Time page, or turn
[encrypted DNS](../02-user-guide/administration.md#encrypted-dns) off until the clock is right.

### Per-slot kernels have been booted on virtual firmware only

Trial starts of a slot's own kernel have worked in virtual machines under UEFI and BIOS. No physical
machine has run one.

On BIOS, if the new kernel dies at once, the menu keeps offering it. Pick
`/KDOS <version> (slot <X>)` of the confirmed slot by hand. A trial that fails has not been run on
BIOS. See [One boot through BootNext](../03-architecture/boot-and-init.md#one-boot-through-bootnext).

### `kdos restarts` tells replaced code from removed code by its path

When an update moves a program to a new path, such as a new Python version, its old process counts as
removed and not as replaced. You then get no restart notice for it.

### A package built here is not counted against the root before its build

`kdos update install` refuses an install whose prebuilt packages do not fit. For a package built on
your machine it can only estimate the room the build needs.

### The binary host cache is emptied only when asked

Downloaded packages stay in `/var/lib/kdos/binhost` until the next release's index. To remove the ones
already installed:

```sh
sudo kdos update prune
```

### The installer's copy time left strays on an A/B install, and its overall bar weighs Slot B by the live system

While it copies, the time left can be wrong by half a minute or more, and can stand at one second for
a while. The count of bytes copied is right.

## Security

[What is not protected](../03-architecture/security-model.md#what-is-not-protected) is the full
statement. In brief:

- There is no mandatory access control, no verified boot and no measured boot.
- Kernel modules are signed, but root can load an unsigned one. The kernel only marks itself tainted.
- On the live medium, `root` and `kdos` both have the password `kdos`, `kdos` is logged in
  automatically and the serial console logs `root` in without asking. Opening `ssh` in the firewall
  starts `sshd` with those accounts as they are.
- Disk encryption protects your data only while the machine is off.
- A [box](glossary.md#box) shares your home directory by default, so it can edit its own profile and
  widen its own grants.
- Membership of `wheel` is effectively root.
- An image pulled from a container registry is not signed by KDOS.
- An unsigned [pack](glossary.md#pack) mounts unless `KDOS_REQUIRE_SIG` is set. A pack whose signature
  fails does not mount.
- Nothing installs updates on its own. A nightly check
  (`/etc/kdos/timers.d/10-update-check.timer`) only reads what the last `kdos update fetch` left.

## Ports built without a feature

[The ports catalogue](ports-catalogue.md) lists every port.

### Go has no race detector and no BoringCrypto

`go build -race`, `go test -race` and `GOEXPERIMENT=boringcrypto` fail to link, because their parts
come precompiled. `go test std` fails too, because its test data is not installed.

### GHC has no profiling libraries

`ghc -prof` and `cabal --enable-profiling` fail. GHC's User's Guide and library pages are not
installed, so `cabal haddock` writes no links into them.

### SpatiaLite cannot load a WFS layer from a URL

Fetch the document first and load the file:

```sh
curl -o layer.xml '<GetFeature URL>'
```

### nmap has no `jdwp-exec` and no `jdwp-info` script

They need precompiled Java classes. `jdwp-inject` and `jdwp-version` work.

### qemu carries firmware only for its three targets' default machines

It starts x86_64 PCs, aarch64 and riscv64 `virt`, and microvm. The Nuvoton and ASPEED boards stop with
*Could not find ROM image* unless you give `-bios`. There is no UEFI for 32-bit Arm, 32-bit x86 or
microvm.

### A qemu guest cannot join a host bridge as an ordinary user

`-netdev bridge` works only as root, after root writes `allow <bridge>` to `/etc/qemu/bridge.conf`.
Use `passt` networking, which needs no privilege.

### PROJ has no transformation grids, and no port carries them

A conversion that needs a grid (NAD27 to NAD83, OSGB36, a national geoid) is approximate or fails,
and names the grid. PROJ does not download grids.

### presenterm's seven stock syntax themes are not compiled here

They come prebuilt inside one of its Rust libraries.

### `ping` and `tracepath` take no internationalised host name

Give such a name in its `xn--` form.

### Strawberry has no tag fetcher

It would send a song's fingerprint to online services.

### LinuxCNC is the simulator only

It runs without real-time priority and cannot drive a machine.

### GTK 4 converts half-float pixels without F16C

musl cannot choose processor-specific code at run time. HDR pictures cost more processor time and look
the same.

### A SPICE viewer redirects only the USB devices you can already open

virt-manager passes a USB device to a guest only if a udev rule already lets you open it.

### Hotspot shows no frequencies and no decoded Rust names

Its Frequency tab needs QCustomPlot, and Rust's newer symbol names need `rustc-demangle`. Neither is a
port.

### Some helper scripts import a module their package does not carry

Install the module to make the program run. A dash marks one that is not a port.

| Port | Program | Install |
|---|---|---|
| `bcftools` | `plot-vcfstats`, `guess-ploidy.py` | `matplotlib` |
| `bcftools` | `gff2gff.py` | — (gffutils) |
| `libinput` | `libinput analyze`, `measure`, `replay` | — (python-libevdev) |
| `libvirt` | `virt-qemu-qmp-proxy`, `virt-qemu-sev-validate` | `python3-libvirt`, `python3-cryptography` |
| `llvm` | `opt-viewer`, `opt-diff`, `opt-stats` | `python3-pygments`, `python3-yaml` |
| `texlive` | Asymptote's `xasy` | — (cson) |
| `texlive` | `convbkmk`, `match_parens` | `ruby` |
| `gettext` | `spit` | `python3-requests` |
| `libisoburn` | `xorriso-tcltk` | `tk` |

### Features whose library has no port

Each line names a port, what it lacks, and the missing library where the name does not say so. Smaller
ones are in the port's own note. Run from the repository, `python3 testing/optdeps.py --claims` lists
every missing library the notes name, and `python3 testing/optdeps.py` lists features that are off
although a port provides them.

- `abiword`: Grammar check (link-grammar), thesaurus (aiksaurus), MathML (gtkmathview), summaries (ots), databases (libgda), Psion and WMF import (psiconv, libwmf), calendar and address-book fields (Evolution Data Server), RDF (Redland), maps (libchamplain)
- `aircrack-ng`, `net-snmp`, `slang`: Regular-expression features that need PCRE 1
- `alsa-utils`, `pipewire`: FireWire audio (libffado)
- `aqbanking`: EBICS, for business bank accounts (xmlsec)
- `ark`: RAR, ARJ and `unar` formats beyond what libarchive reads
- `audex`: AAC encoding (faac)
- `avidemux`: AV1, FAAC, Aften, DCA, Xvid and AMR encoding, VapourSynth input
- `avogadrolibs`, `avogadroapp`: Space groups (Spglib), symmetry (libmsym), plots of spectra (JKQTPlotter)
- `baresip`: AMR, G.722 and G.722.1, packet-loss concealment (spandsp), ZRTP
- `blender`: VR (OpenXR), USD, MaterialX, Hydra, OSL shaders, OpenPGL path guiding, KTX2 textures, OpenTimelineIO
- `btrfs-progs`: Converting ReiserFS
- `calligra`: EPS import (pstoedit), the Matlab and Octave formula tool, `slidecompare`
- `calligraplan`: Microsoft Project import (MPXJ), the report designer (KReport)
- `cantor`: The Julia back end
- `clamav`: The mail filter (libmilter)
- `crun`: Container checkpoint and restore (CRIU)
- `darktable`: Progress in the launcher (libunity)
- `dasher`, `gparted`: The help pages (yelp-tools)
- `deja-dup`: Restoring a Duplicity backup; new ones use restic
- `dnsmasq`, `iptables`: Connection-tracking marks and labels (libnetfilter_conntrack)
- `dolphin-plugins`: Subversion, Mercurial, Bazaar and Dropbox
- `elisa`, `libnice`: UPnP (UPnPQt, gupnp-igd)
- `emacs`: Native compilation of Lisp (libgccjit)
- `enchant`, `sonnet`: Finnish and Hebrew spelling (Voikko, Hspell); `enchant`'s nuspell
- `f3d`: USD and IFC files, OpenVDB volumes, point clouds
- `ffmpeg`: VDPAU, sndio, CUDA, NVENC, AMF
- `freecad`: Point clouds (PCL)
- `gdb`: CTF traces (babeltrace), Intel Processor Trace (libipt), AMD GPU debugging, debuginfod
- `ghostwriter`: The MultiMarkdown exporter
- `gimp`: MNG, WMF and ILBM files, JavaScript and Lua plug-ins
- `git`: `git svn`, `git cvsserver`
- `glabels`: GNU Barcode and IEC 16022 symbols, the Evolution address book
- `gmsh`: CGNS, Mmg, PETSc
- `gnucash`: SQL files (libdbi), online prices (Finance::Quote)
- `gnumeric`: Psion and Paradox import, databases (libgda)
- `goldendict-ng`: EPWING dictionaries (libeb)
- `gthumb`, `darktable`, `gtk3`, `gtk4`: The display's and printers' colour profiles (colord); KWin applies the display's
- `gvfs`: Accepting a WebDAV server's untrusted certificate (gcr), Windows network discovery (wsdd)
- `ifcopenshell`: COLLADA and USD output, the RocksDB cache
- `imagemagick`: Liquid rescale (liblqr), Ultra HDR, MagickCache, the fonts `Helvetica`, `Times-Roman` and their set
- `itinerary`: The map of a trip (maplibre-native-qt)
- `k3b`, `scummvm`, `vlc`: Musepack audio (libmpcdec)
- `kdepim-runtime`: EteSync (libetebase)
- `kimageformats`: JPEG XR (jxrlib)
- `kmymoney`: The Woob bank plug-in, SQLCipher files; files encrypted with GnuPG work
- `konsole`: Kapsule container profiles
- `kosmindoormap`: Routing inside a building (recastnavigation)
- `kpty`: A login record for each terminal (libutempter)
- `kstars`: "View in XPlanet"
- `kstars`, `libindi`: XISF pictures. `libxisf` is a port, and neither recipe uses it; pictures are written as FITS
- `ktexteditor`: `.editorconfig` files
- `ldns`: A default DNSSEC trust anchor, so `drill -S` needs `-k`
- `libbluray`: Encrypted discs (libaacs), Java menus (Apache Ant)
- `libheif`: The rav1e, kvazaar, uvg266, VVC and OpenJPH codecs
- `libiscsi`: iSER transport (rdma-core)
- `libisofs`, `libisoburn`: Jigdo templates (libjte)
- `libsigrok`: VISA, GPIB and IEEE 1284 instruments
- `libvips`: cgif, Ultra HDR, NIfTI, OpenSlide, quantizr
- `libvirt`: The `iscsiadm` storage back end; `iscsi-direct` works
- `libxfce4ui`: Startup notification, the system information pane (libgtop)
- `lmms`: Carla, sndio
- `lokalize`: Translating an ODF document (translate-toolkit)
- `ltrace`, `lvm2`, `gettext`, `nbdkit`: SELinux and Smack labels
- `luanti`: The Redis map database; SQLite works
- `mpv`: Colour ASCII output (libcaca), VapourSynth, JavaScript scripts (mujs), CUDA; Lua scripts run
- `mumble`: Remote control over Ice
- `nbdkit`: libblkio, libguestfs and VDDK plug-ins, USDT probes (systemtap)
- `obs-studio`: The browser source (CEF), `obs-websocket`, WebRTC output, AJA, DeckLink, NVENC, sndio
- `openimageio`: Ptex, Ultra HDR, OpenJPH, RED R3D, Nuke
- `opensc`: The German eID's PACE channel and `npa-tool` (OpenPACE)
- `orca`: Mouse review (libwnck, X11 only)
- `perf`: libpfm4 event names, CTF output from `perf data` (babeltrace2), USDT probes
- `picard`: Installing plug-ins from git (pygit2)
- `pipewire`: ROC streaming, LC3plus, LDAC decoding, spandsp
- `powerman`: Genders node lists, TCP wrappers
- `printrun`: `pronterface` and `plater` (pyglet, puremagic); `printcore` and `pronsole` run
- `profanity`: OTR encryption (libotr); OMEMO works
- `python3-meshtastic`: `mesh-analysis` (dash, plotly, pyarrow)
- `python3-nbconvert`: The web-PDF exporter (Playwright); the LaTeX one works
- `python3-pyqt5`: The Bluetooth, NFC, Location, Positioning, Sensors, WebChannel, RemoteObjects, TextToSpeech, XmlPatterns, Quick3D and WebKit modules
- `qemu`: The manual pages, gfxstream 3D; virgl 3D works
- `qgis`: GRASS, Oracle, SAP HANA
- `qt6-qtquick3d`: Timeline animations in `balsam` imports
- `qt6-qtspeech`, `webkitgtk`, `webkitgtk6`: Flite and Spiel speech; gamepads in WebKit (libmanette)
- `qutebrowser`: The Brave ad blocker (python-adblock); the host-list one works
- `recoll`: CHM files (libchm)
- `rmpc`: The visualiser (cava)
- `samba`: Snapper snapshots, GlusterFS, CephFS, FAM, DMAPI, LTTng, `winexe`
- `satdump`, `sdrangel`, `urh`: SDRplay, Aaronia and XTRX radios
- `skopeo`: Sequoia signatures; GnuPG ones work
- `smplayer`: The MPlayer back end; it uses mpv
- `subtitlecomposer`: Speech recognition (PocketSphinx)
- `tellico`: Library catalogues over Z39.50 (YAZ)
- `texlive`: `xindy` (clisp)
- `texstudio`: The embedded terminal (QTermWidget)
- `thunderbird`: The RLBox sandbox (wasi-sdk)
- `tor`: An offline master key encrypted with `tor --keygen` (libscrypt)
- `viking`: Mapnik maps
- `vlc`: RTSP (live555), FireWire, SMB shares, Icecast output, teletext, ARIB, Kate and Tiger subtitles, visualisations, UPnP and mDNS discovery, CDDB, AV1 encoding, and the shine, DCA, Tremor, Daala, OpenAPV, BPG, x262 and FluidLite codecs
- `wcslib`: PGPLOT plotting
- `weechat`: PHP and JavaScript scripts
- `wireshark`: AMR, G.729, iLBC and spandsp sound in RTP calls
- `xastir`: Speech (festival)
- `yosys`: `show` without `-viewer` (xdot)
- `brltty`: Libbraille. `ceres-solver`: METIS. `codec2`: FreeDV 2020. `coin`: simage textures.
  `iperf3`: SCTP. `opensubdiv`: Ptex, CUDA, OpenCL. `vorbis-tools`: Kate streams. `w3m`: X-Face headers
- `zint`: The GS1 Syntax Engine; zint checks GS1 data with its own rules

## Building

<a id="no-boot-is-timed-per-codec"></a>

### The base ISO is close to its size limit

The base ISO must be at most 2,040 MiB. The KDOS 0.5 ISO is 1,980 MiB, 60 MiB under. If yours is too
large, look in the ledger the build writes for the largest packages, or build with
`KDOS_ISO_COMP=xz-bcj`, which saves about 100 MiB. How much slower that image starts has not been
measured. `KDOS_ISO_GATE=0` builds a larger developer image.

### An image update has not installed a whole package into a slot

If a machine keeps a package with its development files and documentation (see
[Facets](../03-architecture/packaging.md#facets)), an update should install it whole again in the new
slot. Only a dry run has shown that.

### Build times and snapshot sizes are measured for part of the build only

`build/snapshots/timings.json` holds every port's build time on one machine. Use it to compare ports,
and not to predict your own times (see [Build times](../../kfs/17-appendices/sbu.md)). How much disk a
full set of snapshots takes has not been measured.

### Some command-line programs build after Qt

`podman`, `distrobox`, `qemu`, `libvirt` and `sane-backends` build in `43_toolkits`, because
something they depend on uses GTK or Qt. `kdos-tools` builds in `42_graphics`. A build that stops
earlier has none of them.

### The bootstrap installer is compiled once per tree

After you change the installer's source, the image gets the new `kinstall`, but the trees before
`41_system` keep the old one. Give `--steps 10_bootstrap:130_kinstall.sh` to build it again there.

### The package store keys only what a port declares

With `KDOS_PKG_STORE=1` a stored package can be reused wrongly after a change to something its recipe
does not declare: a tool, header, static library or plug-in its build found by itself, a file under
`fs/`, or a cache in the build's `$HOME`. Anything a `build.sh` writes outside `$PKG` does not happen
at all. Build a release with `KDOS_PKG_STORE=0`, or with `check`, which rebuilds each match and
reports differences in `build/logs/pkgstore-check.log`.

### Built packages still carry debug information

No port should ship it, and a few megabytes remain. In the 0.3 tree that was about 2.3 MB in 41 base
packages and 15.4 MB in 105 others, `rust` the largest. The image build prints the list and does not
stop. `make debuginfo` prints it and exits 1.

### The kernel package differs between two builds of the same tree

Every package except `linux`, `python3` and `libcamera` is byte-identical when you rebuild it. Each
kernel module is signed with a fresh random number, so `kpkg verify --repro linux` reports them all.

### `python3` differs between two builds of the same tree

Python is optimised from a training run that is never twice the same. `kpkg verify --repro python3`
fails. Under `KDOS_PKG_STORE=1`, rebuilding `python3` also rebuilds most of the tree, because most
ports depend on it through `meson`, `ninja` or `cmake`.

### `libcamera` differs between two builds of the same tree

Its build makes a new key each time to sign its plug-ins, and has no option to take one.

### Kernel headers are not a package of their own

They are in the `linux` package. The first build from source on a machine therefore downloads the
whole kernel package again, about 190 MiB.

## Sources and publishing

### The source archive has one public location

The upstream sources are release files of `kunaldawn/kdos` on GitHub. If that is out of reach,
`make fetch` uses each upstream's own address, which may not serve the exact file any more. Set
`KDOS_SOURCES_BASE` to use a copy of your own. Nobody publishes one.

### Joining the offline ISO is untested on Windows and macOS

The commands for the [full offline ISO](../03-architecture/packaging.md#the-offline-media) have been
run on Linux only. You can avoid joining: the application volumes hold the same packages and go onto
a stick as they are.

### Some packages may not go on sold media

Eight packages are under terms that forbid selling them. Leave them out of an image or a medium you
sell:

- `libretro-snes9x`: the Snes9x licence forbids commercial distribution.
- `libretro-genesis-plus-gx`: its licence forbids selling it or using it in a commercial product.
- `7zip`: its RAR decoder is under the unRAR licence, which forbids charging for it.
- `devilutionx`: the Sustainable Use License allows distribution only free of charge and for
  non-commercial purposes.
- `sideband`: under CC BY-NC-SA 4.0 and CC BY-NC-ND 4.0.
- `celestia-content`: part of its textures is under CC BY-NC-SA 3.0 and CC BY-NC 3.0 IGO.
- `openboard`: its *Papier* graph-paper widget is under CC BY-NC-SA.
- `sauerbraten`: three of its interface images are under CC BY-NC-SA.

The first three are on the installation medium, so a copy you sell must be built without them. All
eight are on the [offline media](../03-architecture/packaging.md#the-offline-media), whose
`LICENCES.txt` names them. No switch builds those media without them. The authors of `mafft`'s
ViennaRNA extensions ask you to contact them before you put them in a commercial product.

### Firefox ESR and Thunderbird carry Mozilla's names without its permission

Mozilla's trademark policy asks for permission to distribute a changed build under those names, and
KDOS has none. Build the two ports without `--enable-official-branding` to get the unbranded names.

### A clone does not check what it pushes unless you enable the hook

```sh
git config core.hooksPath script/hooks
```

The hook then refuses a push that breaks the ports layout, adds a patch without a `Subject:` line,
fails the book checks, leaves `README.md` out of date, or names a source or SDK file that is not
published. Without it, only GitHub's checks run, after the push, and they cannot see a missing source.
The setting replaces `.git/hooks`, so git-lfs's hooks stop in that clone.

The hook checks the layout of the commit you push, and the books of your working copy. Offline, it
refuses a push that adds a source hash. [Sources](filesystem-and-ipc.md#sources)
lists the variables that skip one check.

### An offline `kdos rebuild` from the medium has not been run to the end

A medium built with `KDOS_ISO_SOURCES=1` carries the sources, and the command's checks and set-up
work. Nobody has run such a rebuild through every phase. See
[kdos rebuild](../04-programs/kdos-command.md#kdos-rebuild).

## Testing

### KDOS's Qt components are not compiled by the self-test on a bare host

Run `make plasmatest` in the development image (`testing/devdeps-image.sh`). On a host without sd-bus
headers, the self-test also skips its D-Bus daemon blocks and says so.

### No test builds the distribution

The tests run the build tools on small made-up trees and ports. Only a full build tests the real
recipes. No test rebuilds a [pack](glossary.md#pack) from a `kdos-pack delta`.

### No harness exercises the source archive end to end

No test publishes to an archive and fetches back from it. `KDOS_GITHUB_API`, `KDOS_GITHUB_UPLOADS` and
`KDOS_SOURCES_BASE` would allow one with a stand-in.

### `kdos doctor` cannot check hardware a machine does not have

It reports *skip* and a reason when a device is absent, such as a wireless card, a camera or an
NVIDIA card. A skip means the check could not answer, not that it passed.

### The rig cannot show a live microphone level on its own

The [rig](glossary.md#rig)'s sound card gives no recording signal, even with `--audio`. Load
`snd-aloop` in the guest. See
[Testing](../05-developer/testing.md#a-real-capture-device-with-no-emulator-flag).

## Documentation

### Some measurements in this book are quoted rather than re-taken

Each was taken once, under the conditions stated beside it. Your machine will give other figures.

## See also

- [Decisions](../01-philosophy/decisions.md) — what is absent on purpose, and why
- [Status](status.md) — how mature each subsystem is
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#what-you-give-up) — what the design gives up
- [The ports catalogue](ports-catalogue.md) — every port
- [The security model](../03-architecture/security-model.md) — what is and is not protected

<!-- book-nav -->
---

*Part VI — Reference, chapter 43.* Previous: [42. Repository layout](repository-layout.md) · [Contents](../README.md) · Next: [44. Status](status.md)
