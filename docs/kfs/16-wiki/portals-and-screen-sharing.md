# Portals and screen sharing

An application that may not do something itself asks a [portal]{.idx}: open a file, show the screen,
take a screenshot. You answer in a KDE dialog. This page covers screenshots, sharing the screen, and
what the portals remember. How they work is in [Portals](../../kdos/03-architecture/session.md#portals).

## Installation

| Port | Provides |
|---|---|
| [xdg-desktop-portal](#port-xdg-desktop-portal), [xdg-desktop-portal-kde](#port-xdg-desktop-portal-kde) | The service every request goes to, and KDE's dialogs |
| [flatpak-kcm](#port-flatpak-kcm) | System Settings → **Application Permissions** |
| [spectacle](#port-spectacle) | Screenshots and recordings |
| [krdp](#port-krdp), [krfb](#port-krfb) | The whole desktop over RDP and VNC |
| [plasmoid-kdos-privacy](#port-plasmoid-kdos-privacy) | The privacy lamps |

All are on the image except krfb. The session bus starts the portals at the first request.

## Configuration

### Which backend answers

`/usr/share/xdg-desktop-portal/kde-portals.conf` names the KDE backend for nearly everything. A file of
your own in `~/.config/xdg-desktop-portal/` changes that for one kind of request; `portals.conf(5)` has
the format.

### What is remembered

System Settings → **Application Permissions** shows and changes the answers each application got. For a
[Flatpak](../../kdos/02-user-guide/applications.md#flatpaks) it also sets what its sandbox may reach,
from the next start.

**A Flatpak that may play sound may also record the microphone, and no portal asks you.** To prevent
it, switch off its access to the sound system on that page. It is then silent too.

Most host programs and boxes have no name there. Their dialogs say "an unidentifiable application", and
**one remembered answer covers all of them**. To be asked again, delete the portal's file under
`~/.local/share/flatpak/db/`.

## Usage

### Taking a screenshot or a recording

| Key | Does |
|:--|:--|
| `Print` | The whole screen |
| `Shift+Print`, `Meta+Shift+S` | A rectangle |
| `Alt+Print`, `Meta+R`, `Meta+Shift+R` | Records a rectangle |

Spectacle then lets you draw on the result, copy it, save it or drag it elsewhere. From a terminal:

```bash
spectacle -b -n -f -o ~/shot.png      # the whole screen; -a the active window, -r a rectangle
```

### Sharing a screen or a window

When a browser, a video call or OBS Studio asks, pick a screen or a window and choose **Share**. The
privacy lamp in the tray stays lit while the share runs, and a click on it stops every screen capture
that can be stopped.

### Sharing the whole desktop

1. For RDP, turn on System Settings → **Remote Desktop** and set a password. For VNC, install
   Krfb, start it and set a password there:

   ```bash
   sudo kdos update install krfb
   ```

2. Open the port in the firewall:

   ```bash
   kdos-power firewall rdp on      # or: vnc on
   ```

3. Connect from the other machine, to port 3389 for RDP or 5900 for VNC. KWin asks you before it lets
   the first connection in.
4. Close the port afterwards with `kdos-power firewall rdp off`, or `vnc off`.

### Opening files from a boxed application

A box gets the real path of the file you pick, so it can open only what it shares:

- Your home and `/run/media`, in a box with a shared home.
- With `home = private`, neither, apart from a development box, which always has `/run/media`.

## Tips

- `kdos privacy` lists what is using the microphone, the camera or the screen, and in which box.
- A few GTK 3 programs, such as GIMP, Inkscape and AbiWord, keep GTK's own file dialog.

## Troubleshooting

**A request hangs or fails with no dialog.** Ask both halves from Konsole. Each lists its objects when
it runs:

```bash
qdbus6 org.freedesktop.portal.Desktop
qdbus6 org.freedesktop.impl.portal.desktop.kde
```

Their messages are in `$XDG_RUNTIME_DIR/ksvc/kdos-svc.dbus.log`.
`PipeWire remote error: -2 target not found` there is harmless.

**A screen share shows a black picture.** The window was minimised, or KWin is on software rendering.
Share the screen instead of the window, and see [Graphics drivers](graphics-drivers.md).

## Known gaps

- [Host applications and boxes reach the portals unidentified](../../kdos/06-reference/known-gaps.md#host-applications-and-boxes-reach-the-portals-unidentified)
- [A Flatpak's limits](../../kdos/06-reference/known-gaps.md#a-flatpaks-limits)
- [Screen capture has been tried in virtual machines only](../../kdos/06-reference/known-gaps.md#screen-capture-has-been-tried-in-virtual-machines-only)

## See also

- [Boxes](boxes.md), [Firewall](firewall.md#opening-a-named-service), [Audio](audio.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 450.* Previous: [449. Accessibility](accessibility.md) · [Contents](../README.md) · Next: [451. Diagnostics](diagnostics.md)
