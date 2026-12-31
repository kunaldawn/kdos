# Bluetooth

[Bluetooth]{.idx} is the short-range radio that links a computer to wireless headsets, speakers,
keyboards, mice and phones. This page shows how to connect such devices to a KDOS machine.

It covers:

- pairing and connecting a device, from the desktop and from a terminal;
- Bluetooth [audio]{.idx};
- the daemon behind it all (a daemon is a program that runs in the background);
- what to check when an adapter or a device does not appear.

Once a headset is connected, [PipeWire]{.idx}, the sound system of the desktop, handles its sound
like any other output. See [Audio](audio.md).

## Installation

Bluetooth is already installed and switched on, both on the live medium and on an installed
system, so most readers have nothing to do here. The rest of this section says which package
provides which part.

A port is KDOS's recipe for building one package. The [bluez](#port-bluez) port provides the
Bluetooth daemon, [`bluetoothd`]{.idx}. The daemon is installed in `/usr/lib/bluetooth` with a
link in `/usr/sbin`. The same port provides two tools, [`bluetoothctl`]{.idx} and `btmon`:

<!-- kfs:include ports/core/hardware/bluez/build.sh lines=30-31 pin=b8a0ba625b0d -->

It also installs `obexd`, the object-exchange daemon that transfers files over Bluetooth. `obexd`
sits beside `bluetoothd` in `/usr/lib/bluetooth` and is not on the `PATH`, the list of directories
the shell searches for commands. No service script runs it. The session bus, which carries
messages between the programs of your desktop session, starts it when a program asks for
`org.bluez.obex` (`/usr/share/dbus-1/services/org.bluez.obex.service`).

The other parts come from these ports:

- **The desktop.** [bluedevil](#port-bluedevil) provides the Bluetooth applet in the system tray
  and the **Bluetooth** page of System Settings with its pairing wizard. It also sends and
  receives files, and it provides the pairing agent that the session registers with the daemon. An
  agent is a program that answers the daemon's questions during pairing.
- **Audio.** The Bluetooth plugin and its codecs belong to [pipewire](#port-pipewire). A codec is
  a way of compressing sound for the radio link. [wireplumber](#port-wireplumber) chooses the
  profile a headset uses, which is the mode it works in: one for music, another for calls.
- **Adapter firmware.** Firmware is the code a Bluetooth adapter needs loaded before it works. It
  comes from the vendor's port of [linux-firmware](#port-linux-firmware). Intel's, Realtek's,
  MediaTek's, Marvell's and TI's (both in [firmware-mediatek](#port-firmware-mediatek)), Qualcomm's (`qca/`, in [firmware-qualcomm](#port-firmware-qualcomm)) and Broadcom's
  (in [firmware-broadcom](#port-firmware-broadcom)) are on the installation medium. For any other
  adapter, `sudo kdos firmware sync` installs the firmware it asks for. The command needs `sudo`
  because it installs packages.

The service script, which starts and stops the daemon, is part of the base filesystem:
`fs/etc/init.d/60_bluetooth.sh`. The service is named `bluetooth`, and its supervised process
`bluetoothd`. It is on by default on both the live medium and an installed system. The installer
lists it among its service choices, on unless you turn it off:

<!-- kfs:include src/system/kinstall-core/conf.c lines=69-75 pin=09936ab49b18 -->

## Configuration

Bluetooth works without any configuration. This section describes the settings that exist, for
the reader who wants to change one or to understand how the parts fit together.

### The service script

KDOS has no configuration file of its own for `bluetoothd`. The service script starts the daemon
with flags instead:

- `-n` keeps the daemon in the foreground, so that the supervisor, the program that restarts a
  service when it stops, can watch it.
- `-E` and the `--kernel=` feature turn on the experimental interfaces and the kernel's ISO
  sockets. LE Audio, the newer low-energy way of sending sound over Bluetooth, needs both.

<!-- kfs:include fs/etc/init.d/60_bluetooth.sh -->

Why LE Audio needs both is in [Audio](../../kdos/03-architecture/session.md#audio) in the KDOS
book.

### /etc/bluetooth/

This directory holds the daemon's own settings files: `main.conf`, `input.conf` and
`network.conf`. They are upstream's files as the bluez package installs them, with every setting
commented out. Only the section headers, `[General]`, `[Policy]` and the rest, are live lines, so
the daemon runs on its built-in defaults.

The comments in each file describe its keys. To change a setting, edit the file as root, then
restart the service so the daemon reads it again:

```bash
sudo service restart bluetooth
```

### Who may use Bluetooth

Every account may use Bluetooth. No group is needed. bluez's D-Bus policy,
`/usr/share/dbus-1/system.d/bluetooth.conf`, lets any account send to `org.bluez`, the name the
daemon answers to on D-Bus, the system's message bus. Only root may own the name, so no other
program can pose as the daemon.

### /dev/uhid

A Bluetooth keyboard or mouse reaches the kernel's input layer through `/dev/uhid`. This is a
device node, a special file under `/dev` through which programs reach a driver. The driver behind
it loads only when the node is opened, so the node has to exist first. The boot script `01_udev`
creates it, with the other on-demand nodes, before `udevd` starts. (`udevd` is the daemon that
sets up device nodes as hardware appears.)

<!-- kfs:include fs/etc/init.d/01_udev.sh lines=16-32 pin=33f7d1ca34ae -->

### Audio codecs

A headset and the computer agree on one codec that both support, so this list sets what a headset
can choose from. PipeWire's Bluetooth plugin is built with these codecs:

<!-- kfs:include ports/core/audio-io/pipewire/build.sh lines=30-39 pin=c7adc7c9c594 -->

LC3plus, LDAC decoding and spandsp's packet-loss concealment are off because their libraries are
not ports; see
[Features whose library has no port](../../kdos/06-reference/known-gaps.md#features-whose-library-has-no-port).

## Usage

Pairing introduces a device to the computer once. After that, the two recognise each other and
you only connect and disconnect.

### Pairing a device from the desktop

1. Click the Bluetooth applet in the system tray and turn Bluetooth on if it is off.
2. Put the device into pairing mode; its manual says how. Then choose **Pair Device…** (or System
   Settings → **Bluetooth** → **Pair a New Device**). Devices appear as they are found.
3. Select the device and choose **Next**. What happens next depends on the device:
   - When the device asks for a passkey to be confirmed, the wizard shows it: confirm it.
   - A keyboard, which has no screen to show a passkey on, gets a number instead: type it on that
     keyboard and press its `Enter`.
   - A device that wants a PIN typed on this machine asks for one in the wizard.
4. The device is paired, trusted and connected.

To make the computer forget a device, choose **Remove** on the device's row in the Bluetooth
page. **Make this computer visible** is the page's switch for being found by others.

### Connecting a headset

1. Pair it once, as above.
2. Click it in the Bluetooth applet to connect or disconnect.
3. Choose it as the output in the volume applet, or on System Settings → **Sound**. The Sound
   page is also where you choose its profile: A2DP for music or HFP for a call.

### Pairing from a terminal

`bluetoothctl` does the same job from a terminal. It speaks to the same daemon and registers a
pairing agent of its own. Start it:

```bash
bluetoothctl
```

Then, at its prompt, type these commands one at a time. `AA:BB:CC:DD:EE:FF` stands for the
address of your device, which the scan prints when it finds it:

```text
power on
agent on
default-agent
scan on
pair AA:BB:CC:DD:EE:FF
trust AA:BB:CC:DD:EE:FF
connect AA:BB:CC:DD:EE:FF
scan off
quit
```

In order, they turn the adapter on, register the pairing agent, make it the default agent, search
for devices, pair with the device, trust it, connect to it, stop the search and leave the program.

`devices` lists what the adapter knows, and `info <address>` shows one device's state. Each
command can also be given on the command line, as `bluetoothctl connect AA:BB:CC:DD:EE:FF`.

### Turning Bluetooth off

To turn it off for this boot only, block the radio or stop the daemon. Both commands need `sudo`
because they change the state of the whole system:

```bash
sudo rfkill block bluetooth
sudo service stop bluetooth
```

To keep the daemon from starting at boot, run `sudo service disable bluetooth`. On an installed
system the installer has already done this if Bluetooth was turned off there.

## Tips

- Trust decides whether a device's requests need your approval. An untrusted device that asks to
  use a service is put to you in a notification; a trusted one is allowed without asking. The
  wizard trusts a device it pairs.
- WirePlumber chooses which profile a headset uses, A2DP for music or HFP for a call, unless you
  pick one on the Sound page. `wpctl status` lists the headset's nodes once it is connected.
- `sudo btmon` prints every packet between the daemon and the adapter, which shows where a pairing
  stops.
- TLP, the power-saving tool, runs at every boot, from `55_tlp`, and it can block the Bluetooth
  radio. It does so when `DEVICES_TO_DISABLE_ON_STARTUP` names `bluetooth`, in `/etc/tlp.conf` or
  a file under `/etc/tlp.d/`. It also does so with `RESTORE_DEVICE_STATE_ON_STARTUP=1` when the
  radio was off at the last shutdown. As shipped neither is set. See
  [Power management](power-management.md#tlp).
- Pairing keys are kept under `/var/lib/bluetooth`. On the live medium they are lost at power-off
  unless a persistence store exists ([Live persistence](live-persistence.md)), so you would have
  to pair again.

## Troubleshooting

**The Bluetooth applet shows no adapter.** `bluetoothctl show` then says
`No default controller available`. Three things have to be true for an adapter to appear, so
check them in this order:

1. Is the daemon running?

   ```bash
   service status bluetooth
   ls /etc/service.disabled
   ```

   The first command asks the service for its state, and the second lists the services that are
   switched off. A running daemon reports `[ OK ] bluetoothd  (pid N)`. A file named `bluetooth`
   in `/etc/service.disabled` keeps it from starting at boot. In that case, run
   `sudo service enable bluetooth` and `sudo service start bluetooth`.

2. Is the radio blocked?

   ```bash
   rfkill list
   sudo rfkill unblock bluetooth
   ```

   `rfkill list` shows each radio and whether it is blocked, and the second command removes a
   block. `rfkill list` prints nothing at all when the kernel has no radio of any kind, which is
   the case in a virtual machine.

3. Did the kernel find the adapter and load its firmware?

   ```bash
   sudo dmesg | grep -i bluetooth
   ```

   This prints the lines of the kernel's log that mention Bluetooth. The kernel's log is root's
   to read, so `dmesg` without `sudo` prints only an error.

   The `Bluetooth: Core ver …`, `HCI` and `BNEP` lines are the protocol stack loading and appear
   with no adapter too; an adapter adds lines naming `hci0`. A line naming a firmware file that
   could not be loaded means the adapter's firmware is missing: `kdos firmware sync --dry-run`
   names the port that ships it, and `sudo kdos firmware sync` installs it.

**The daemon keeps restarting.** `service status bluetooth` then reports a
`[FAIL] bluetoothd` line with the daemon's last exit code. To find out why, read the daemon's own
messages. They are in the supervisor's log and in syslog's `/var/log/messages`, both of which
only root can read:

```bash
sudo tail -n 40 /run/kdos-svc.bluetoothd.log
```

This shows the last 40 lines of the supervisor's log. A clean start logs
`Bluetooth daemon <version>`, `Starting SDP server` and
`Bluetooth management interface <version> initialized`.

**A keyboard will not pair.** Pairing a keyboard needs an agent, a program that answers the
daemon's passkey questions, and the daemon refuses the pairing when none answers. In a desktop
session the agent is bluedevil's kded module, a part of the desktop that runs in the background.
From a console or SSH, pair from `bluetoothctl` after `agent on` and `default-agent`, which give
it an agent of its own. The wizard shows a number: type it on the keyboard itself.

**A keyboard or mouse pairs and connects, and does nothing.** Check that the HID node exists. HID
stands for human interface device, and the node is the `/dev/uhid` described under
[/dev/uhid](#devuhid):

```bash
ls -l /dev/uhid
```

If it is missing, `01_udev` did not create it at boot; read `/run/kdos-init.udev.log` to see why.

**A headset is connected and plays nothing.** PipeWire runs only inside a desktop session, so a
headset is a sound device only there. In the session, check that its sink (PipeWire's word for an
output) exists and is the default (`wpctl status`), and see [Audio](audio.md).

**An LE Audio headset or hearing aid falls back to classic audio, or does not connect.** Check that
the daemon has both LE Audio flags. This command prints the command line the running daemon was
started with:

```bash
tr '\0' ' ' < /proc/$(pgrep -x bluetoothd)/cmdline; echo
```

The line must carry `-E` and `--kernel=6fbaf188-05e0-496a-9885-d6ddfdb4e03e`.

## Known gaps

- [Broad hardware support is not a goal](../../kdos/06-reference/known-gaps.md#broad-hardware-support-is-not-a-goal):
  no range of adapters and devices has been tested. The procedures for pairing, connecting and
  playing to a headset are upstream's and have not been run on KDOS with a real adapter; only the
  daemon with no adapter, in a virtual machine, has been checked
- [Mobile broadband, PPPoE and tethering have not been connected on hardware](../../kdos/06-reference/known-gaps.md#mobile-broadband-pppoe-and-tethering-have-not-been-connected-on-hardware):
  Bluetooth tethering is built and has not been connected on hardware

## See also

- [Bluetooth](../../kdos/02-user-guide/administration.md#bluetooth): the user guide's section
- [The system tray](../../kdos/04-programs/plasma-shell.md#the-system-tray): the tray's Bluetooth and
  audio applets
- [Audio](../../kdos/03-architecture/session.md#audio): PipeWire, the codecs and LE Audio
- [Audio](audio.md), [udev and device groups](udev-and-device-groups.md),
  [Power management](power-management.md), [Microcode and firmware](microcode-and-firmware.md),
  [Logs](logs.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 426.* Previous: [425. udev and device groups](udev-and-device-groups.md) · [Contents](../README.md) · Next: [427. Printing and scanning](printing-and-scanning.md)
