# Laptops

This page covers what only a laptop has: the [battery]{.idx}, the [lid]{.idx}, the screen's and
keyboard's [backlight]{.idx}, the touchpad, and [Thunderbolt]{.idx} docks. Suspend, the power profiles
and TLP are on [Power management](power-management.md).

## Installation

Everything is on the image except thermald, Intel's heat control:

```bash
sudo kdos update install thermald
```

| Port | Provides here |
|:--|:--|
| [powerdevil](#port-powerdevil) | In a session: the lid and keys, brightness, the low-battery actions, and the **Power Management** page |
| [elogind](#port-elogind) | The lid and the power button at the login screen and on a console |
| [upower](#port-upower), [kinfocenter](#port-kinfocenter) | The battery's readings, and the **Energy** page |
| [iio-sensor-proxy](#port-iio-sensor-proxy) | Screen rotation and the light sensor |
| [bolt](#port-bolt), [plasma-thunderbolt](#port-plasma-thunderbolt) | [`boltctl`]{.idx}, and the **Thunderbolt** page |
| [tlp](#port-tlp), [fprintd](#port-fprintd) | Battery charge limits, and fingerprint readers |

`43_boltd` wakes [`boltd`]{.idx} at boot only where there is a Thunderbolt controller.

## Configuration

### The lid and the keys

In a session, System Settings → **Power Management** decides, separately for mains, battery and low
battery: the lid, the power button, the sleep key and the idle timers.

At the login screen and on a console, elogind decides, from `/etc/elogind/logind.conf.d/50-kdos.conf`:

<!-- kfs:include fs/etc/elogind/logind.conf.d/50-kdos.conf lines=37-43 pin=021330c2ec8d -->

To change that, write a file of your own beside it, such as `60-local.conf`, and restart elogind. This
ends every session, so save your work first:

```bash
sudo service restart elogind
```

### The battery

The Power Management page also sets two charge levels. At the low one you get a notification. At the
critical one the machine suspends, powers off or does nothing, as you choose.

### Charge thresholds

TLP can stop charging short of 100 %, where the laptop's firmware allows it. None is set by default. Put
yours in a file under [`/etc/tlp.d/`]{.idx term="/etc/tlp.d"}, such as `50-battery.conf`:

```ini
START_CHARGE_THRESH_BAT0=75
STOP_CHARGE_THRESH_BAT0=80
```

Then run `sudo tlp start`. `/usr/share/tlp/bat.d/` shows the makers TLP supports. The limit on Plasma's
own battery page is refused, because TLP would overwrite it.

## Usage

### Reading the battery

The tray applet shows the charge and the time left. The **Energy** page shows the health, the cycle
count and graphs. From a prompt:

```bash
upower -i "$(upower -e | grep BAT)"
```

### Brightness

Use the brightness keys or the applet's slider. From a prompt in the session, this prints the
brightness, and `setBrightness <value>` in place of the last word sets it:

```bash
qdbus6 org.kde.Solid.PowerManagement /org/kde/Solid/PowerManagement/Actions/BrightnessControl \
    org.kde.Solid.PowerManagement.Actions.BrightnessControl.brightness
```

### The power button

A press shuts the machine down. Open programs are asked to close first, and after 10 seconds a
notification names those still open. **After 2 minutes the machine shuts down anyway, and unsaved work
is lost.** Only **Cancel Logout** in that notification, or closing it, stops this; a program's own
Cancel does not. Held for a second, the button opens the logout screen instead. Change it under **When
power button pressed** on the Power Management page.

### The touchpad and rotation

System Settings → **Touchpad** sets tap to click, scrolling, speed and disable while typing, for each
device. On a convertible with a sensor, **Display Configuration** offers **Automatic** orientation.

### Authorising a Thunderbolt dock

A new dock can stay dead until you allow it, once. Answer the notification, use System Settings →
**Thunderbolt**, or type:

```bash
boltctl list
boltctl enroll <uuid>
```

An administrator's password is asked for. `boltd` then allows the dock each time it appears.

### Enrolling a fingerprint

Open System Settings → **Users** → your account → **Configure Fingerprint Authentication**, or run
`fprintd-enroll`. The lock screen and `sudo` then take the finger. See
[Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md).

## Tips

- On battery, `kdos phosphor off` saves the power Phosphor mode uses.
- A battery held at its charge limit says *Not charging* on mains.
- **Manually block sleep and screen locking**, in the applet, holds off the idle actions. It does not
  change what the lid does.
- On the live medium these settings last until power-off, unless the medium has a
  [persistence store](live-persistence.md).

## Troubleshooting

**The brightness keys do nothing.** If `ls /sys/class/backlight` is empty, the graphics driver made no
backlight; read `sudo dmesg | grep -i backlight`. If it is not, install `wev` and see what the keys
send, then bind that on the Shortcuts page. An external monitor's brightness is on
[Displays and scaling](displays-and-scaling.md#the-brightness-of-an-external-monitor).

**Closing the lid does nothing.** The setting is **Do nothing**, a program is holding off sleep, or a
second screen is attached. The Power Management page has the option for the second screen.

**The machine did not suspend at the critical level.** That works only inside a desktop session. At the
login screen and on a console nothing watches the battery.

**A dock's ports are dead.** Enrol it as above. If `boltctl` cannot reach the daemon, run
`sudo service start boltd`. A machine with no Thunderbolt controller says
`[SKIP] boltd: no thunderbolt controller` in `/run/kdos-init.boltd.log`.

**`fprintd-enroll` finds no reader.** `fprintd-list <user>` says `No devices available` when the library
knows no reader here. `lsusb` shows whether there is one.

## Known gaps

- [Broad hardware support is not a goal](../../kdos/06-reference/known-gaps.md#broad-hardware-support-is-not-a-goal)
- [32-bit UEFI is built and has never been booted](../../kdos/06-reference/known-gaps.md#32-bit-uefi-is-built-and-has-never-been-booted),
  which early Atom tablets need

## See also

- [Locking, idle and power](../../kdos/02-user-guide/desktop.md#locking-idle-and-power)
- [Screen lock](screen-lock.md), [Wireless regulatory domain](wireless-regulatory-domain.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 434.* Previous: [433. Power management](power-management.md) · [Contents](../README.md) · Next: [435. Firmware updates](firmware-updates.md)
