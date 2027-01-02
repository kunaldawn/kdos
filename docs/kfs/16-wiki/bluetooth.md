# Bluetooth

This page connects [Bluetooth]{.idx} headsets, keyboards, mice and phones, and says what to check when an
adapter or a device does not appear.

## Installation

Bluetooth is installed and enabled, on the medium and on an installed system.

| Part | Port |
|---|---|
| The daemon [`bluetoothd`]{.idx}, and [`bluetoothctl`]{.idx} and `btmon` | [bluez](#port-bluez) |
| The tray applet, the pairing wizard and file transfer | [bluedevil](#port-bluedevil) |
| Headset [audio]{.idx}, through [PipeWire]{.idx} | [pipewire](#port-pipewire), [wireplumber](#port-wireplumber) |
| Adapter firmware on the medium: Intel, Realtek, MediaTek, Marvell, TI, Qualcomm, Broadcom | [linux-firmware](#port-linux-firmware), [firmware-mediatek](#port-firmware-mediatek), [firmware-qualcomm](#port-firmware-qualcomm), [firmware-broadcom](#port-firmware-broadcom) |

Any other adapter needs its firmware installed once:

```bash
sudo kdos firmware sync
```

The service is `bluetooth`, started by `/etc/init.d/60_bluetooth.sh`. The installer lists it among its service
choices, on by default.

## Configuration

Bluetooth needs no configuration, and every account may use it.

The settings are in `/etc/bluetooth/`: `main.conf`, `input.conf` and `network.conf`. Every line is commented
out at its default, and the comments explain the keys. After an edit:

```bash
sudo service restart bluetooth
```

Headsets can use the codecs SBC, AAC, aptX, LDAC, LC3, Opus and G.722. LE Audio is on.

## Usage

### Pairing a device from the desktop

1. Click the Bluetooth applet in the tray, and turn Bluetooth on if it is off.
2. Put the device into pairing mode, and choose **Pair Device…**.
3. Select the device and press **Next**. If a number appears, confirm that the device shows the same one. For
   a keyboard, type the number on that keyboard and press its `Enter`. Some devices ask you to type a PIN here instead.

The device is now paired, trusted and connected. **Remove**, on the Bluetooth page of System
Settings, forgets it. To be found by other devices, turn on **Make this computer visible** there.

### Connecting a headset

Pair it, click it in the applet to connect, and choose it as the output in the volume applet. System Settings →
**Sound** also has its profile: A2DP for music, or HFP for calls with the microphone.

### Pairing from a terminal

Start `bluetoothctl` and type these at its prompt. `scan on` prints the address to use in place of
`AA:BB:CC:DD:EE:FF`:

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

`devices` lists the known devices, and `info <address>` shows one.

### Turning Bluetooth off

```bash
sudo rfkill block bluetooth          # the radio, until the next boot
sudo service stop bluetooth          # the daemon, until the next boot
sudo service disable bluetooth       # the daemon, at every boot
```

## Tips

- A device that is not trusted asks for your approval each time it uses a service.
- `sudo btmon` shows the traffic with the adapter, and so where a pairing stops.
- On the live medium, pairings are lost at power-off unless there is a
  [persistence store](live-persistence.md).
- If Bluetooth is off after every boot, see whether `DEVICES_TO_DISABLE_ON_STARTUP` in `/etc/tlp.conf` or a file in
  `/etc/tlp.d/` names it, or `RESTORE_DEVICE_STATE_ON_STARTUP=1` is set; see [Power management](power-management.md#tlp).

## Troubleshooting

**The applet shows no adapter.** Check three things in this order:

1. The daemon runs. If it does not, enable and start it:

   ```bash
   service status bluetooth
   sudo service enable bluetooth
   sudo service start bluetooth
   ```

2. The radio is not blocked:

   ```bash
   rfkill list
   sudo rfkill unblock bluetooth
   ```

3. The kernel found the adapter and loaded its firmware. An adapter adds lines that name `hci0`:

   ```bash
   sudo dmesg | grep -i bluetooth
   kdos firmware sync --dry-run
   ```

   If firmware is missing, `sudo kdos firmware sync` installs it.

**The daemon keeps restarting.** Its log says why:

```bash
sudo tail -n 40 /run/kdos-svc.bluetoothd.log
```

**A keyboard does not pair from a console or SSH.** Type `agent on` and `default-agent` in `bluetoothctl` first,
then type the number it shows on the keyboard.

**A keyboard or mouse connects and does nothing.** `ls -l /dev/uhid` must show the device. If it does not, read
`/run/kdos-init.udev.log`.

**A headset is connected and plays nothing.** Sound works only inside a desktop session. There, `wpctl status`
must show the headset as the default output; see [Audio](audio.md).

**An LE Audio headset falls back to classic audio.** The daemon's command line must contain `-E` and
`--kernel=6fbaf188-05e0-496a-9885-d6ddfdb4e03e`, which the service script gives it:

```bash
pgrep -a bluetoothd
```

## Known gaps

- [Broad hardware support is not a goal](../../kdos/06-reference/known-gaps.md#broad-hardware-support-is-not-a-goal):
  pairing and sound have not been tried on KDOS with a real adapter
- [Mobile broadband, PPPoE and tethering have not been connected on hardware](../../kdos/06-reference/known-gaps.md#mobile-broadband-pppoe-and-tethering-have-not-been-connected-on-hardware)

## See also

- [Audio](../../kdos/03-architecture/session.md#audio): how PipeWire, the codecs and LE Audio fit together
- [Audio](audio.md), [Microcode and firmware](microcode-and-firmware.md), [Logs](logs.md),
  [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 428.* Previous: [427. udev and device groups](udev-and-device-groups.md) · [Contents](../README.md) · Next: [429. Printing and scanning](printing-and-scanning.md)
