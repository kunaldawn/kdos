# Mobile broadband

This page connects the machine through a built-in WWAN card, a USB modem, or a phone that offers dial-up
over [Bluetooth]{.idx}. ModemManager drives the modem and NetworkManager makes the connection.

No step here has been tried with a real modem; see [Known gaps](#known-gaps).

## Installation

Everything is on every image, and ModemManager starts at boot.

| Part | Port |
|---|---|
| The daemon and [`mmcli`]{.idx}, its command | [modemmanager](#port-modemmanager) |
| The modems' protocols | [libmbim](#port-libmbim), [libqmi](#port-libqmi), [libqrtr-glib](#port-libqrtr-glib) |
| The carriers' APNs | [mobile-broadband-provider-info](#port-mobile-broadband-provider-info) |
| Turning a USB stick from a disk into a modem | [usb_modeswitch](#port-usb_modeswitch), [usb-modeswitch-data](#port-usb-modeswitch-data) |
| Modems on a serial line | [ppp](#port-ppp) |

## Configuration

### The service script

[`/etc/init.d/42_modemmanager.sh`]{.idx} starts the service `modemmanager` before NetworkManager, and waits
until it is ready. Nothing else starts it: the D-Bus activation file is removed, because a second copy
started by the bus would keep the supervised one from running
([why](../../kdos/03-architecture/security-model.md#how-polkit-and-modemmanager-are-started)).

Its log is `/run/kdos-svc.ModemManager.log`, and the same lines are in `/var/log/messages`.

### Who may drive the modem

Unlocking a SIM, enabling a modem and reading its messages ask the person at the screen for their own
password. An SSH login is refused, so use `sudo` there.

## Usage

### Finding the modem

```bash
mmcli -L
mmcli -m any
```

The first lists the modems. The second shows the only one, or the first: its state, SIM, signal and
operator.

### Unlocking the SIM

If the state is `locked`, give the PIN:

```bash
mmcli -i any --pin=<PIN>
```

Otherwise the desktop asks for it when you connect.

### Connecting

Create a profile with your carrier's APN, and bring it up:

```bash
nmcli connection add type gsm ifname '*' con-name mobile apn <apn>
nmcli connection up mobile
nmcli connection down mobile
```

Add `gsm.username` and `gsm.password` if the carrier asks for them. `nmtui` makes the same profile under
*Mobile Broadband*. `nm-settings-nmcli(5)` lists every `gsm` setting.

### Connecting through a phone over Bluetooth

[Pair the phone](bluetooth.md#pairing-a-device-from-the-desktop) first, then:

```bash
nmcli connection add type bluetooth bt-type dun con-name phone bluetooth.bdaddr <phone> gsm.apn <apn>
nmcli connection up phone
```

A phone that shares its connection as a network (PAN) needs no modem; use the `panu` kind under
[Other connection types](networkmanager.md#other-connection-types).

### Text messages

Carriers send data-limit warnings this way:

```bash
mmcli -m any --messaging-list-sms
mmcli -s <index>
```

### On the live medium

A profile is lost at power-off unless the medium has a [persistence store](live-persistence.md).

## Tips

- If you do not know the APN, let NetworkManager look it up:
  `nmcli connection modify mobile gsm.auto-config yes`.
- `mmcli -m any --3gpp-scan --timeout=300` lists the operators in range. It can take minutes.
- `mmcli -m any --enable` and `--disable` switch the radio.

## Troubleshooting

**`mmcli -L` lists no modem.** First see whether the kernel found it:

```bash
sudo dmesg | grep -iE 'mbim|qmi|wwan'
```

- A USB stick that shows as a small disk becomes a modem about ten seconds after you plug it in. If it
  stays a disk, set `EnableLogging=1` in [`/etc/usb_modeswitch.conf`]{.idx}, plug it in again and read
  `/var/log/usb_modeswitch_<port>`. With no log, the stick is unknown: `lsusb` prints its ID, and
  `/usr/share/usb_modeswitch/` has a file for each known one.
- If the kernel has the modem, check that the service runs, with `service status modemmanager`.

**`mmcli` is refused.** You are on SSH, or your session is not the one on the screen. Use `sudo`.

**The modem is `registered` and the connection fails.** The APN is usually wrong. Compare it with your
carrier's, or turn on `gsm.auto-config`, and read NetworkManager's reason:

```bash
nmcli -f gsm connection show mobile
sudo grep NetworkManager /var/log/messages
```

**You need more detail.** Raise the log level until the service restarts:

```bash
sudo mmcli -G DEBUG
sudo tail -f /var/log/messages
```

## Known gaps

- [Mobile broadband, PPPoE and tethering have not been connected on hardware](../../kdos/06-reference/known-gaps.md#mobile-broadband-pppoe-and-tethering-have-not-been-connected-on-hardware)

## See also

- [Mobile broadband, DSL and Bluetooth](../../kdos/02-user-guide/administration.md#mobile-broadband-dsl-and-bluetooth):
  the short version
- [NetworkManager](networkmanager.md), [Bluetooth](bluetooth.md), [sudo, PAM and polkit](sudo-pam-polkit.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 422.* Previous: [421. VPN](vpn.md) · [Contents](../README.md) · Next: [423. Access point](access-point.md)
