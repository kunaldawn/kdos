# Laptops

A laptop has parts a desktop machine does not: a [battery]{.idx}, a lid, a built-in screen whose
brightness you can change, a keyboard [backlight]{.idx}, a touchpad, and often a dock. This page
is for setting those up and for finding out why one of them does not work. It covers:

- the battery, and what happens as it runs down;
- the lid, the power button and the sleep key;
- the screen's brightness and the keyboard backlight;
- the touchpad and screen rotation;
- docks connected over [Thunderbolt]{.idx};
- the power settings that matter on battery.

Some neighbouring subjects have their own pages. Suspend itself, the power profiles, TLP and
thermald are on [Power management](power-management.md). External monitors are on
[Displays and scaling](displays-and-scaling.md), and locking is on [Screen lock](screen-lock.md).

Which program reacts to these depends on where you are. Inside a Plasma session it is PowerDevil,
Plasma's power management service, and it acts on the lid, the keys and the battery. At the
[greeter](../../kdos/06-reference/glossary.md#greeter) (the login screen) and on a console login it is [elogind](../../kdos/06-reference/glossary.md#elogind), the service that
keeps track of who is logged in, and it acts on the lid and the power key alone.

## Installation

Each of these ports provides one piece of laptop support:

| Port | Provides here |
|:--|:--|
| [powerdevil](#port-powerdevil) | The [lid]{.idx} and key policy, the low-battery actions, the screen and keyboard brightness, and the **Power Management** page |
| [plasma-workspace](#port-plasma-workspace) | The battery and brightness applet in the system tray, and the on-screen display for the brightness and volume keys |
| [elogind](#port-elogind) | The lid and power key outside a session, and the brightness call PowerDevil's helper uses |
| [upower](#port-upower) | The battery readings PowerDevil and the applet show |
| [libinput](#port-libinput), [plasma-desktop](#port-plasma-desktop) | Touchpad handling inside KWin, and the **Touchpad** page |
| [iio-sensor-proxy](#port-iio-sensor-proxy) | The accelerometer and light sensor, for automatic screen rotation and brightness |
| [kinfocenter](#port-kinfocenter) | The **Energy** page: charge, health, cycles and draw over time |
| [tlp](#port-tlp), [tlp-pd](#port-tlp-pd), [thermald](#port-thermald) | Power settings, the power profiles and Intel thermal control; see [Power management](power-management.md) |
| [bolt](#port-bolt), [plasma-thunderbolt](#port-plasma-thunderbolt) | [`boltd`]{.idx} and [`boltctl`]{.idx}, which authorise Thunderbolt docks, and the **Thunderbolt** page |
| [fprintd](#port-fprintd) | Fingerprint readers, for the lock screen and `sudo` |

All of them are in the [base](../17-appendices/glossary.md#base) the ISO carries except thermald.
To add thermald, run `sudo kdos update install thermald` (see
[Installing software](updating.md#installing-software)).

Two service scripts are specific to laptops: `43_boltd`, which the `bolt` recipe writes, and
`48_iio-sensor-proxy`. A service script is a file the system runs at boot to start a background
program.

`43_boltd` starts `boltd`, the program that authorises Thunderbolt devices. At boot the script
checks whether the machine has a Thunderbolt controller. If it has one, the script wakes `boltd`
by sending it a message through the system bus, the channel programs use to talk to system
services. If a Thunderbolt device appears later, a udev rule from the same recipe wakes `boltd`
then. A udev rule is an instruction the system follows when a piece of hardware appears. This is
the part of the recipe that writes the rule and the script:

<!-- kfs:include ports/core/hardware/bolt/build.sh lines=21-63 pin=6ca3544e5101 -->

## Configuration

### The lid and the keys

Inside a session you choose what the lid and the keys do in System Settings → **Power
Management**. The page has separate settings for AC power, battery and low battery. For each of
the three it sets:

- what closing the lid does: suspend, lock, turn off the screen or nothing, and whether an
  external monitor changes that;
- what the power button and the sleep key do;
- the idle timers.

While the session runs, PowerDevil holds elogind's lid and key inhibitors. An inhibitor is a
request that tells elogind to leave an event alone, so PowerDevil's settings decide and elogind
does not act a second time.

Outside a session, elogind acts on the lid and the keys itself. It takes its settings from
`fs/etc/elogind/logind.conf.d/50-kdos.conf`:

<!-- kfs:include fs/etc/elogind/logind.conf.d/50-kdos.conf lines=37-43 pin=021330c2ec8d -->

So a laptop at the greeter suspends when its lid closes, unless it is docked, and the power button
powers it off.

### Brightness

Three things change the screen's brightness: the brightness keys, the slider in the battery and
brightness applet, and the Power Management timers. All three go through PowerDevil. PowerDevil
changes `/sys/class/backlight/*/brightness`, the file through which the kernel exposes the
backlight, by making elogind's `SetBrightness` call for the active session. It changes the
keyboard backlight under `/sys/class/leds/*kbd_backlight*` the same way.

No group or udev rule is involved.

### The battery

UPower is the service that reports batteries and other power supplies. PowerDevil reads every
supply UPower reports and leaves out any that belongs to a peripheral.

It then acts at two charge levels, both of which you set on the Power Management page:

- at the low level, it shows a notification;
- at the critical level, it carries out the critical action: suspend, power off or nothing.

The applet shows the charge and, while charging or discharging, the time left.

### Charge thresholds

A charge threshold stops the battery charging short of 100 per cent. TLP can set one on laptops
whose firmware (the software built into the machine) supports it.

Two settings control the thresholds: `START_CHARGE_THRESH_BAT0` and `STOP_CHARGE_THRESH_BAT0`.
Put them in a drop-in under [`/etc/tlp.d/`]{.idx term="/etc/tlp.d"}. A drop-in is a small
configuration file of your own that is read alongside the main one. No file ships with the
thresholds set.

Which vendors TLP supports is upstream's list, in `/usr/share/tlp/bat.d/`.

The battery page has a limit setting of its own, but polkit refuses it. Polkit is the service
that decides whether a program may carry out an administrative action. It refuses this one
because TLP would set its own limit over it at the next profile change.

## Usage

### Reading the battery

There are three places to read the battery:

1. The battery and brightness applet in the tray shows the charge and the time left.
2. System Settings → **Energy** (Info Center) shows the charge, the health (full-charge energy
   as a share of the design energy), the cycle count and graphs of the charge and the draw.
3. From a prompt: `upower -i "$(upower -e | grep BAT)"`, or
   `cat /sys/class/power_supply/BAT0/capacity /sys/class/power_supply/BAT0/status`. The first
   asks UPower for everything it knows about the battery. The second prints the charge and the
   charging state from the kernel's own files. The battery's name may differ;
   `ls /sys/class/power_supply` lists them.

### Choosing what the lid does

Inside a session, open System Settings → **Power Management**, then set each power profile's
**When laptop lid closed**. The change applies at once.

The greeter and console logins take their setting from elogind instead. To change it:

1. Write a drop-in of your own beside `50-kdos.conf`, for example
   `/etc/elogind/logind.conf.d/60-local.conf`, and change `HandleLidSwitch` in it.
2. Restart elogind with `sudo service restart elogind`. This ends every session, so save your
   work first.

### Brightness

Use the brightness keys or the applet's slider. You can also read and set the brightness from a
prompt in the session. This command asks PowerDevil over the session's bus:

```bash
qdbus6 org.kde.Solid.PowerManagement /org/kde/Solid/PowerManagement/Actions/BrightnessControl \
    org.kde.Solid.PowerManagement.Actions.BrightnessControl.brightness
```

It prints the screen's brightness; `setBrightness <value>` on the same object sets it.

### The power button and the sleep key

Inside a session, Power Management's **When power button pressed** offers the logout screen, shut
down, suspend, lock or nothing. KDOS sets it to shut down, from
`fs/usr/share/kdos/xdg/powerdevilrc`:

<!-- kfs:include fs/usr/share/kdos/xdg/powerdevilrc lines=35-42 pin=5733d80a7d6c -->

Plasma's own choice, the logout screen, waits for a click with no countdown and is not shown over
a locked screen, so a press from someone who walked away, or a virtual machine's host asking its
guest to shut down, would leave the machine running. The shut down is the Start menu's Shut Down:
KWin asks each open window to close, and an application with unsaved work asks to save it. After
10 seconds KWin's notification names the applications still open and offers **Cancel Logout**;
after 2 minutes the machine shuts down anyway, and the unsaved work is lost. The application's own
Cancel does not stop the shutdown; only Cancel Logout, or closing that notification, does. Holding
the button for a second opens the logout screen. The sleep key suspends.

Outside a session, the power button powers the machine off.

### Changing the touchpad

Open System Settings → **Touchpad**. For each device, the page sets:

- tap to click;
- two-finger and edge scrolling;
- natural scrolling;
- pointer speed and acceleration;
- disable while typing.

KWin applies them at once.

### Screen rotation

A convertible is a laptop that can also be used as a tablet. On a convertible with an
accelerometer, the sensor that tells which way up the machine is held, System Settings →
**Display Configuration** offers **Automatic** orientation for the built-in screen. That setting
follows iio-sensor-proxy, the service that reads the sensor. The panel turns with the screen.

### Authorising a Thunderbolt dock

Thunderbolt has a security setting in the laptop's firmware. When the firmware sets it to `user`
or `secure`, a new dock is detected but its ports stay dead until you enrol it. Enrolling a dock
records it as one you trust. You can do it from the desktop or from a prompt:

1. Plug in the dock. A notification asks whether to authorise it; or open System Settings →
   **Thunderbolt** and **Authorize** it there.
2. From a prompt: `boltctl list` shows it as not authorised, with its UUID (the
   identifier `boltd` knows it by), and `boltctl enroll <uuid>` enrols it; polkit asks for an administrator's password. From then on
   `boltd` authorises it each time it appears.

### Enrolling a fingerprint

Enrolling a fingerprint stores a scan of your finger for the reader to match later.

1. System Settings → **Users**, select your account, **Configure Fingerprint Authentication**,
   and follow the reader's prompts; or `fprintd-enroll` from a prompt.
2. The lock screen and `sudo` then accept the finger. See
   [Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md).

### Live medium and installed system

Where your settings are kept depends on how you are running KDOS.

On the live medium (KDOS started from the ISO without installing it), the Power Management and
Touchpad settings are in the in-memory home directory. They are gone at power-off unless a
persistence store exists ([kdos persist](../../kdos/04-programs/kdos-command.md#kdos-persist)).
The `/etc/tlp.d` drop-ins and Thunderbolt enrolments are in memory too.

On an installed system all of them are on disk.

In a virtual machine the screen is never dimmed or blanked on a timer.

## Tips

- Phosphor mode adds a shader pass, an extra drawing step on the graphics card, over every change
  on screen. On battery, `kdos phosphor off` saves that.
- A battery held at its charge threshold reports *Not charging* on mains.
- The applet's **Manually block sleep and screen locking** holds off the idle actions for a
  presentation. It does not change what the lid does.
- The Wi-Fi country comes from the time zone; see
  [Wireless regulatory domain](wireless-regulatory-domain.md).

## Troubleshooting

**The brightness keys do nothing.** There are three things to check:

1. Check that the kernel made a backlight device: `ls /sys/class/backlight`. An empty directory
   on a laptop means the graphics driver made none; `dmesg | grep -i backlight` searches the
   kernel's log and shows its message.
2. On an external monitor the brightness is a DDC/CI setting, one the computer changes in the
   monitor itself over the video cable; see
   [Displays and scaling](displays-and-scaling.md#the-brightness-of-an-external-monitor).
3. If the device exists, `wev` (`sudo kdos update install wev`) shows what the keys send. What
   a key sends is a keysym, the code that names the key. A laptop whose keys send other
   keysyms is fixed with a key binding on the Shortcuts page.

**Closing the lid does nothing.** Something holds the lid inhibitor (the request that tells
elogind to leave the lid alone), or the setting is **Do nothing**. With a second screen attached,
PowerDevil by default keeps running; see the Power Management page's external-monitor option.

**The machine did not suspend at the critical level.** The critical action runs in PowerDevil,
inside a session. At a text console or at the greeter, nothing acts on the battery.

**A dock's ports are dead.** Run `boltctl list`, then enrol the dock as in
[Authorising a Thunderbolt dock](#authorising-a-thunderbolt-dock). If `boltctl` cannot reach the
daemon (`boltd`, the background program it talks to), `service start boltd` wakes it.

A machine with no Thunderbolt controller shows it in three places:

- `service status boltd` says `boltd is not running`;
- the boot log `/run/kdos-init.boltd.log` says `[SKIP] boltd: no thunderbolt controller`;
- `boltctl list` prints nothing.

**`fprintd-enroll` finds no reader.** `fprintd-list <user>` says `No devices available` when
libfprint, the library that drives fingerprint readers, drives no reader on this machine. `lsusb`
lists the USB devices, which shows whether a reader is plugged in at all.

## Known gaps

- [Broad hardware support is not a goal](../../kdos/06-reference/known-gaps.md#broad-hardware-support-is-not-a-goal)
- [32-bit UEFI is built and has never been booted](../../kdos/06-reference/known-gaps.md#32-bit-uefi-is-built-and-has-never-been-booted),
  which is what the early Atom tablets need

## See also

- [Power management](power-management.md): suspend, the profiles, TLP and thermald
- [Locking, idle and power](../../kdos/02-user-guide/desktop.md#locking-idle-and-power): the desktop's side
- [Displays and scaling](displays-and-scaling.md), [Screen lock](screen-lock.md),
  [Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 430.* Previous: [429. Power management](power-management.md) · [Contents](../README.md) · Next: [431. Firmware updates](firmware-updates.md)
