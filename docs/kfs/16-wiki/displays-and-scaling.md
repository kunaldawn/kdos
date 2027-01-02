# Displays and scaling

[KWin](../../kdos/06-reference/glossary.md#kwin) drives every screen, and System Settings → **Display
Configuration** arranges them: resolution, refresh rate, position, rotation and scale. This page also
covers the size of text, Night Light and brightness.

## Installation

Everything is on the image.

| Port | Provides |
|---|---|
| [kwin](#port-kwin) | Modes, scale, rotation, HDR, colour profiles and Night Light |
| [kscreen](#port-kscreen) | The **Display Configuration** page, the layout switch on `Meta+P`, and `kscreen-doctor` |
| [knighttime](#port-knighttime) | Night Light's schedule |
| [powerdevil](#port-powerdevil), [ddcutil](#port-ddcutil) | The brightness of a laptop's screen and of external monitors |

## Configuration

### Where a layout is kept

KWin keeps one arrangement for each set of connected screens in `~/.config/kwinoutputconfig.json`, and
applies it when that set comes back. The [greeter](../../kdos/06-reference/glossary.md#greeter) has its
own, in `/var/lib/sddm/.config/`. There is no file for the whole machine.

### The size of the desktop's text

- The **scale** of a screen, on Display Configuration, enlarges everything on it, from 50 % to 300 % in
  steps of 5 %.
- The **font size**, on **Text & Fonts** → **Fonts**, enlarges text alone. So does **Force fonts DPI**
  there. A program that draws text at fixed sizes does not follow.

### Night Light

System Settings → **Night Light** sets how warm the screen gets, and when: always, from sunset to
sunrise, or at fixed times. `Meta+Ctrl+Shift+N` runs `kdos toggle night-light`, which knows only two
states. On means warm all day, in place of your schedule, until you turn it off or choose a schedule.

### Access to an external monitor

The desktop changes an external monitor's brightness over DDC/CI, a control channel in the video cable.
One udev rule opens its device, `/dev/i2c-N`, to the `video` group and to whoever is at the machine:

<!-- kfs:include fs/etc/udev/rules.d/70-kdos-i2c.rules lines=39-39 pin=74ce37d36ea2 -->

## Usage

### Arranging the screens

1. Open System Settings → **Display Configuration**. To extend, mirror or use one screen, press `Meta+P`
   instead.
2. Drag the screens into place, and set each one's resolution, refresh rate, rotation and scale. The
   primary screen holds the panel.
3. Press **Apply**. Without an answer, KWin puts the old layout back after 15 seconds.

### Changing the screens from a prompt

Run these in a terminal inside the session, without `sudo`:

```bash
kscreen-doctor --outputs                       # every screen, its modes, scale and position
kscreen-doctor output.HDMI-A-1.mode.1920x1080@60
kscreen-doctor output.eDP-1.scale.1.5
kscreen-doctor output.HDMI-A-1.position.1920,0
kscreen-doctor output.HDMI-A-1.disable
```

### The brightness of an external monitor

Use the slider in the tray's Brightness and Color applet, or the brightness keys. Each monitor that
answers on DDC/CI has a slider. List those that do:

```bash
ddcutil detect
```

A missing monitor has DDC/CI turned off in its own menu, or sits behind a dock that does not pass it on.

## Tips

- **Apply Plasma Settings**, on System Settings → **Login Screen (SDDM)**, copies your layout to the
  login screen.
- On the live medium a layout lasts until power-off, unless the medium has a
  [persistence store](live-persistence.md).

## Troubleshooting

**A screen is black or missing.** Run `kscreen-doctor --outputs`. Turn on one that is listed as disabled
with `kscreen-doctor output.<name>.enable`. If it is not listed, the kernel does not see it: check the
cable and `cat /sys/class/drm/*/status`, then [Graphics drivers](graphics-drivers.md).

**Text is blurry on a scaled screen.** The program runs on X11. On **Display Configuration** → **Legacy
Applications (X11)**, choose **Apply scaling themselves**. See
[Xwayland and X11 applications](xwayland-and-x11-apps.md).

**The external monitor has no slider.** If `sudo ddcutil detect` finds the monitor and `ddcutil detect`
does not, you have no access to it. `ls -l /dev/i2c-*` must show the group `video`, and
`getfacl /dev/i2c-N` an entry for you.

**The layout is wrong after you plug in a dock.** Arrange it once and press **Apply**. KWin keeps it for
that set of screens.

## Known gaps

- [A QXL guest does not follow its window](../../kdos/06-reference/known-gaps.md#a-qxl-guest-does-not-follow-its-window)

## See also

- [KWin](../../kdos/04-programs/kwin.md), [Laptops](laptops.md),
  [Fonts and theming](fonts-and-theming.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 431.* Previous: [430. Audio](audio.md) · [Contents](../README.md) · Next: [432. Graphics drivers](graphics-drivers.md)
