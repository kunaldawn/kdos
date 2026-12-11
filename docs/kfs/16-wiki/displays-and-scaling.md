# Displays and scaling

This page is for setting up your screens: arranging several monitors, making text larger, warming
the colours at night and changing brightness.

Two programs do the work. [KWin](../../kdos/06-reference/glossary.md#kwin) is the compositor, the
program that puts every window on the screen, and it drives every screen. KScreen is how you
arrange them: resolution, refresh rate, position, rotation, scale and which screen is primary.

The page covers:

- arranging the screens from System Settings and from a prompt (a terminal);
- the size of the desktop's text;
- Night Light, which warms the screen's colours;
- the brightness of a laptop panel and of an external monitor;
- what to check when a screen is missing or blurry.

How KWin draws the screens is in [KWin](../../kdos/04-programs/kwin.md).

## Installation

These ports provide everything on this page. A port is a piece of software that KDOS builds from
its own recipe.

| Port | Provides |
|---|---|
| [kwin](#port-kwin) | Output management: modes, scale, rotation, HDR and colour profiles, and Night Light |
| [kscreen](#port-kscreen) | The **Display Configuration** page, the screen-layout OSD on `Meta+P`, the KDE daemon module that applies a saved layout when screens change, and `kscreen-doctor` |
| [knighttime](#port-knighttime) | The day and night schedule Night Light follows |
| [powerdevil](#port-powerdevil) | Screen brightness, a laptop screen's own and an external monitor's over DDC/CI |
| [ddcutil](#port-ddcutil) | The DDC/CI library PowerDevil uses for an external monitor |
| [kdos-tools](#port-kdos-tools) | `kdos toggle night-light` |

The table uses four terms. An output is a connected screen under the name KWin gives it, such as
`HDMI-A-1`, and a mode is one resolution and refresh rate a screen can show. An OSD is an
on-screen display, a small panel that appears over the desktop. `Meta` is the key that most
keyboards mark with a Windows logo. DDC/CI is explained under
[the DDC/CI line](#the-ddcci-line-of-an-external-monitor) below.

There is nothing to enable. KWin finds every connected screen at login. The login screen runs its
own KWin, which does the same before it.

## Configuration

### Where a layout is kept

KWin keeps every screen arrangement it has seen in `~/.config/kwinoutputconfig.json`. Each
arrangement is keyed by the set of connected screens, and KWin applies the matching one when that
set comes back. That is how a layout returns when you plug the same screens in again.

The [greeter](../../kdos/06-reference/glossary.md#greeter) (the login screen) has a KWin of its
own, which keeps its arrangements in `/var/lib/sddm/.config/`. There is no system-wide layout
file.

### The size of the desktop's text

Two settings make text larger:

- The **scale** of a screen, on Display Configuration, scales everything on it, in steps of 5 %
  from 50 % to 300 %. Programs that support a fractional scale draw at it directly; KWin scales
  the rest.
- The **font size**, on System Settings → **Text and Fonts** → **Fonts**, makes text alone larger
  and leaves the rest of each window as it was.

### Night light

Night Light warms the screen's colours. System Settings → **Night Light** sets when the screen
warms and how much. You can choose one of three schedules:

- always on;
- from sunset to sunrise at the machine's location;
- at fixed times.

KNightTime works the schedule out and KWin follows it.

KDOS also adds a shortcut, `Meta+Ctrl+Shift+N` (see
[Shortcuts and window rules](shortcuts-and-window-rules.md)). It runs `kdos toggle night-light`.
That command writes `Active` under `[NightColor]` in `~/.config/kwinrc`. When it turns Night Light
on, it also writes `Mode=Constant`. The screen then warms at once and stays warm all day, in place
of the schedule, until you turn it off or choose a schedule on the page again.

### The DDC/CI line of an external monitor

This section explains how the desktop is allowed to change an external monitor's brightness. It
is the background to the missing brightness slider under [Troubleshooting](#troubleshooting).

DDC/CI is the control channel in the video cable. PowerDevil, Plasma's power manager, changes an
external monitor's brightness over it. PowerDevil does so through libddcutil, a library that opens
the monitor's `/dev/i2c-N` node, the device file that stands for that channel.

KDOS grants that node to the `video` group and to the user of the active session, and to nothing
else. The grant is a udev rule, an instruction to the service that sets the owner and permissions
of device files, and it comes from `fs/etc/udev/rules.d/70-kdos-i2c.rules`:

<!-- kfs:include fs/etc/udev/rules.d/70-kdos-i2c.rules lines=39-39 pin=74ce37d36ea2 -->

The comment above the rule in that file explains the class match and the `uaccess` tag.
[elogind](../../kdos/06-reference/glossary.md#elogind), which keeps track of who is logged in,
turns the tag into an access-control entry, a permission on the node for one named user, for
whoever's session is in front.

## Usage

### Arranging the screens

1. Open System Settings → **Display Configuration**. For the quick layouts (extend, mirror, only
   one screen), press `Meta+P` instead.
2. Drag the screens into place. Pick each one's resolution, refresh rate, rotation and scale. Set
   the primary screen, which holds the panel.
3. Press **Apply**. KWin asks whether to keep the change and reverts it after 15 seconds without
   an answer, so a mode the screen cannot show undoes itself.

### Listing and changing the screens from a prompt

`kscreen-doctor` lists and changes the screens from a terminal. It needs no `sudo`, because it
changes your own session.

```bash
kscreen-doctor --outputs                       # every output, its modes, scale and position
kscreen-doctor output.HDMI-A-1.mode.1920x1080@60
kscreen-doctor output.eDP-1.scale.1.5
kscreen-doctor output.HDMI-A-1.position.1920,0
kscreen-doctor output.HDMI-A-1.disable
```

The first command lists the screens. The other four set one output's mode, scale and position, and
turn an output off.

Run it in a terminal inside the session: it talks to the running KWin over Wayland, the protocol
programs use to reach the compositor. The output names are KWin's, as `--outputs` prints them.

### Larger text on a high-density screen without scaling

A high-density screen packs many pixels into a small area, so text at 100 % can be small. To
enlarge the text and nothing else, leave the scale at 100 % and raise the font size under **Text
and Fonts**, or set **Force fonts DPI** there.

Windows keep their pixel sizes and only the text grows. A program that draws its own text at fixed
sizes is not affected.

### Night light

Turn it on and choose the schedule on System Settings → **Night Light**.

From a prompt, or with `Meta+Ctrl+Shift+N`, there are only two states: on and warm all day, or
off. This is the command the shortcut runs:

```bash
kdos toggle night-light
```

### The brightness of an external monitor

Use the brightness slider in the system tray's Brightness and Color applet, or the keyboard's
brightness keys. Each screen that answers on DDC/CI has its own slider.

A monitor that does not answer has DDC/CI turned off in its own menu, or is connected through a
dock or adapter that does not pass it on. This command lists the monitors that do answer:

```bash
ddcutil detect          # which monitors answer on DDC/CI
```

### The live medium and an installed system

The live [medium](../../kdos/06-reference/glossary.md#medium) is the USB stick or disc image KDOS
boots from. It finds the screens the same way an installed system does.

The live medium starts every screen at its preferred mode and the scale KWin chooses for its size.
An arrangement made there lasts until power-off unless the medium has a persistence store, which
keeps a live session's changes across a power-off.

## Tips

- You can resize a virtual machine's screen from the viewer when the guest has the virtio or QXL
  display: KWin follows the new size. See [Virtual machines](virtual-machines.md).
- `qdbus6 org.kde.KWin /KWin supportInformation` prints, among much else, every output with its
  mode, scale and the renderer KWin uses.
- The login screen has its own arrangement. **Apply Plasma Settings** on System Settings →
  **Login Screen (SDDM)** copies yours to it.

## Troubleshooting

**A screen is black or missing.** Check that KWin sees it: `kscreen-doctor --outputs`.

- A connected output listed as disabled is turned on with `kscreen-doctor output.<name>.enable`.
- An output that is not listed is not seen by the kernel either. Check
  `cat /sys/class/drm/*/status`, which prints what the kernel reports for each connector, and
  check the cable. Then see [Graphics drivers](graphics-drivers.md).

**Text is blurry on a scaled screen.** The program is an X11 one running under Xwayland, the X
server KWin starts for programs that have no Wayland path. Such a program draws at 100 % and is
scaled up. System Settings → **Display Configuration** → **Legacy Applications (X11)** → **Apply
scaling themselves** lets such programs draw at the real size; see
[Xwayland and X11 applications](xwayland-and-x11-apps.md).

**The external monitor has no brightness slider.** Run `ddcutil detect` as your own user. If it
says "No monitor detected" while `sudo ddcutil detect` finds one, the node's permission is wrong.
`sudo` runs the command as the administrator, who may open any device, so the monitor itself
answers and only your access is missing. Two commands show that access:

- `ls -l /dev/i2c-*` must show group `video`;
- `getfacl /dev/i2c-N` must show an access entry for the active user.

**The layout is wrong after plugging a dock in.** KWin applies the last layout it saw for that set
of screens. Arrange it once and press **Apply**; it is kept for that set.

## Known gaps

- [Known gaps](../../kdos/06-reference/known-gaps.md): the desktop's open items

## See also

- [KWin](../../kdos/04-programs/kwin.md): outputs, scaling and the renderer
- [Graphics drivers](graphics-drivers.md), [Laptops](laptops.md),
  [Power management](power-management.md), [Fonts and theming](fonts-and-theming.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 426.* Previous: [425. Audio](audio.md) · [Contents](../README.md) · Next: [427. Graphics drivers](graphics-drivers.md)
