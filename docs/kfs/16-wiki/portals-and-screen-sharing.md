# Portals and screen sharing

A [portal]{.idx} is how an application asks the desktop to do something the application cannot
be trusted to do itself. Examples are opening a file it was not given, showing the screen, taking
a screenshot, reading the colour scheme and opening a link.

On KDOS the work is split between two programs:

- The front end, `xdg-desktop-portal`, receives every request and passes it to the backend.
- The KDE backend asks you in a KDE dialog. For a capture it has
  [KWin](../../kdos/06-reference/glossary.md#kwin), the program that draws the desktop, capture
  the screen into PipeWire. PipeWire is the server that carries audio and video streams between
  programs.

This page covers:

- the portal configuration;
- screenshots and recordings;
- sharing the screen with another application;
- sharing the whole desktop over VNC or RDP, two protocols for using a desktop from another
  machine;
- what a boxed application reaches through the portals. A
  [box](../../kdos/06-reference/glossary.md#box) is the container KDOS runs an application in.

How the portals fit into the session is in
[Portals](../../kdos/03-architecture/session.md#portals).

## Installation

| Port | Provides |
|---|---|
| [xdg-desktop-portal](#port-xdg-desktop-portal) | The front end, `org.freedesktop.portal.Desktop`, and the permission store |
| [xdg-desktop-portal-kde](#port-xdg-desktop-portal-kde) | The backend: the file chooser, screen cast, screenshot, remote desktop, settings, app chooser, notification, print, inhibit, global shortcuts and access dialogs |
| [kwin](#port-kwin) | The screen and window capture the screen cast and screenshot draw on |
| [kpipewire](#port-kpipewire) | Puts KWin's capture into PipeWire streams |
| [spectacle](#port-spectacle) | Screenshots and screen recordings |
| [krfb](#port-krfb), [krdp](#port-krdp) | Sharing the whole desktop over VNC and RDP |
| [plasmoid-kdos-privacy](#port-plasmoid-kdos-privacy) | The privacy lamps, which show and stop every capture |

Neither portal is a service, a program that is started for you and kept running. The session bus
starts both on the first request. The session bus is the message channel that the programs of one
login use to call each other.

## Configuration

### Which backend answers

The front end reads a configuration file to learn which backend handles each kind of request
(each *interface*). On KDOS that file is `kde-portals.conf`, which
[plasma-workspace](#port-plasma-workspace) installs. The front end reads it because the session's
`XDG_CURRENT_DESKTOP` is `KDE`. The file names the KDE backend for every interface.

To change the backend for one interface, put a file of your own in
`~/.config/xdg-desktop-portal/`. It overrides `kde-portals.conf` per interface. The format is
described in `portals.conf(5)`.

### Which application is asking

A portal dialog is meant to name the application that is asking, and to remember your answer for
that application. On KDOS it cannot tell callers apart. This section explains why, and what that
means for the answers it remembers.

The front end is built without systemd. Built that way, it names a caller's application from the
cgroup its process is in. A cgroup is a named group of processes that the kernel keeps. The
front end looks for the scope that systemd's naming would give the process,
`app-<launcher>-<id>-<n>.scope`. Almost no caller is in one:

- A program that Plasma or a terminal starts runs in the login's own cgroup.
- A box's `app-kdos-<box>-<n>.scope` exists only for a pack box created in a login the user owns,
  one whose cgroup [elogind](../../kdos/06-reference/glossary.md#elogind) hands the user. Every
  other box has none.

The result:

- Every other caller has the empty id.
- KDE's dialogs ask for "an unidentifiable application".
- The permission store keeps one answer for all of them. A choice remembered for one program is
  the choice for every program and every box without a scope.

Deleting the portal's file under `~/.local/share/flatpak/db/` makes it ask again.

### The capture keys

These keys start a capture. All of them open Spectacle, the screenshot and recording program.

- `Print` takes the whole screen.
- `Shift+Print` takes a rectangle, and `Meta+Shift+S` a rectangle too.
- `Alt+Print`, `Meta+R` or `Meta+Shift+R` record a rectangle.

The shortcuts KDOS sets are listed in
[Shortcuts and window rules](shortcuts-and-window-rules.md#the-kdos-shortcuts).

## Usage

### Taking a screenshot or a recording

1. Press one of the capture keys, or start **Spectacle** from Kickoff, Plasma's application menu.
2. Choose what to capture: the whole screen, the current screen, the active window or a
   rectangle; or switch to **Recording**.
3. Spectacle shows the result. You can annotate it, copy it, save it or drag it into another
   application.

You can also take a screenshot from a terminal. `spectacle -b -n -f -o ~/shot.png` takes the
whole screen with no window. Use `-a` in place of `-f` for the active window, or `-r` for a
rectangle.

### Sharing a screen or a window with an application

A browser, a video-call program or OBS Studio asks the ScreenCast portal when it wants to show
your screen. KDE's dialog lists the screens and windows. Pick one and choose **Share**.

While the share runs, the privacy lamp for the screen is lit in the system tray. A click on it
stops every screen capture that can be stopped. The program receives a PipeWire stream and no
access to the rest of the screen.

### Sharing the whole desktop over VNC or RDP

Use this when you want to see and control this desktop from another machine.

1. Start **Krfb** (VNC) or turn on System Settings → **Remote Desktop** (RDP, krdp), and set a
   password. krdp is in the base the ISO carries. Krfb is not, and
   `sudo kdos update install krfb` adds it. `sudo` runs the command as the administrator, which
   installing a package needs.
2. Open the port in the firewall, so that the other machine can connect:

   ```bash
   kdos-power firewall vnc on      # or: rdp on
   ```

3. Connect from the other machine to port 5900 (VNC) or 3389 (RDP).
4. Close the port again with `kdos-power firewall vnc off` when you have finished.

Both serve the session through the RemoteDesktop and ScreenCast portals, so KWin asks before the
first connection is let in.

### Opening files from a boxed application

A boxed application's **Open** and **Save** dialogs are the KDE file dialog, drawn outside the
box.

A box is no Flatpak, which is another format for packaging an application in a sandbox. The
portal therefore hands the box the real path of the file you pick, and the box opens that path
through what it shares. A file in your home is reached through the home the box shares. A file on
a USB stick or a second disk is under `/run/media/<user>/<label>`, which a box with a shared home
has bound in at its own path; a stick mounted after the box started reaches it too. A pack box or
a store box with `home = private` has neither, so it cannot reach a file the dialog picks outside
its own home. A development box has `/run/media` whatever its home, because distrobox binds it in
at every start.

The document portal's own mount is not in a box. The portal mounts it for your user alone. A
box's root is a subordinate uid, one of the extra user ids allotted to your account for
containers. That user could not even stat the mount, which is to read its basic details such as
its owner and size.

## Tips

- `kdos privacy` lists what is capturing the microphone, the camera or the screen right now, and
  in which box.
- GTK 4 applications use the portal file chooser by themselves. GTK 3 applications that use GTK's
  native chooser use it too, because every login shell exports `GTK_USE_PORTAL=1`. A GTK 3
  application that builds GTK's own dialog, such as GIMP, Inkscape or AbiWord, keeps it.

## Troubleshooting

**A request hangs or fails with no dialog.** The backend did not start. Check from Konsole, the
terminal, by asking the session bus for each portal by name:

```bash
qdbus6 org.freedesktop.portal.Desktop
qdbus6 org.freedesktop.impl.portal.desktop.kde
```

Each lists its objects when it runs. Their output goes to the session bus's log,
`$XDG_RUNTIME_DIR/ksvc/kdos-svc.dbus.log`. A dialog whose QML import is missing does not open and
the request fails. The log names the module. QML is the Qt language for describing an
interface, and an import is a module that a QML file loads.

**The log says `PipeWire remote error: -2 target not found`.** This is not a failure by itself.
The audio and video session manager, WirePlumber, sends it to a program whose stream KWin has
already closed, and the portal's dialog closes and reopens its previews as it opens. Judge a
recording by playing the file.

**A screen share shows a black picture.** The program asked for a format KWin cannot give on
software rendering, which is drawing on the processor instead of the graphics card, or it asked
for a window that was minimised. Share the screen instead of the window, or check
`qdbus6 org.kde.KWin /KWin supportInformation` for the renderer.

**A dialog names no application.** `cat /proc/<pid>/cgroup` for the program shows which cgroup it
is in. Put the program's process id in place of `<pid>`. A result of `0::/<session>/session` is
the login's own cgroup, from which the portal reads no id. The reason is in
[Which application is asking](#which-application-is-asking).

## Known gaps

- [Host applications and boxes reach the portals unidentified](../../kdos/06-reference/known-gaps.md#host-applications-and-boxes-reach-the-portals-unidentified)
- [Known gaps](../../kdos/06-reference/known-gaps.md): the desktop's open items

## See also

- [Portals](../../kdos/03-architecture/session.md#portals): how the session starts and routes them
- [Boxes](boxes.md): what a box is given, and its launchers
- [Firewall](firewall.md): the named services `vnc` and `rdp`
- [Audio](audio.md): PipeWire, which carries every capture

<!-- book-nav -->
---

*Part XVI. System administration, chapter 448.* Previous: [447. Accessibility](accessibility.md) · [Contents](../README.md) · Next: [449. Diagnostics](diagnostics.md)
