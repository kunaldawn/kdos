# NetworkManager

[NetworkManager]{.idx} connects the machine to Ethernet, Wi-Fi, mobile broadband, PPPoE (DSL),
[Bluetooth]{.idx} tethering and VPNs, and can share a connection as a [hotspot]{.idx}. This page shows
how to join a network, set a fixed address, and find out why a machine is offline.

## Installation

NetworkManager is on every image and starts at boot.

| Part | Port |
|---|---|
| The daemon, [`nmcli`]{.idx} and the text menu [`nmtui`]{.idx} | [networkmanager](#port-networkmanager) |
| The network applet and the pages in System Settings | [plasma-nm](#port-plasma-nm) |
| Wi-Fi sign-in | [wpa_supplicant](#port-wpa_supplicant) |
| Modems and PPPoE | [modemmanager](#port-modemmanager), [ppp](#port-ppp) |
| Name lookups, and a hotspot's addresses | [dnsmasq](#port-dnsmasq), [openresolv](#port-openresolv) |
| DHCP on a machine without NetworkManager | [dhcpcd](#port-dhcpcd) |

The service is [`networkmanager`]{.idx}, started by [`/etc/init.d/42_networkmanager.sh`]{.idx}. The
installer's *Services* page lets you leave it off.
[`/etc/init.d/30_network.sh`]{.idx} starts [`dhcpcd`]{.idx} in its place when it is off. Only one of the
two [runs on a machine](../../kdos/03-architecture/boot-and-init.md#one-dhcp-client-on-the-link).

## Configuration

### The daemon's configuration

Put your settings in a file of your own in [`/etc/NetworkManager/conf.d`]{.idx}. KDOS ships no
`/etc/NetworkManager/NetworkManager.conf`. A file there replaces one of the same name in
[`/usr/lib/NetworkManager/conf.d`]{.idx}, where the package has two:

<!-- kfs:include ports/core/network/networkmanager/build.sh lines=67-81 pin=74bbfcda84d7 -->

The first runs a local resolver; see [DNS](dns.md). The second names the check that finds a network's
sign-in page, and leaves it off. The live medium turns the check on. On an installed system you turn it
on in the Welcome tour.

`NetworkManager.conf(5)` lists the keys, and `NetworkManager --print-config` prints the result.

### Restarting the daemon

A changed configuration file takes effect when the daemon restarts:

```bash
sudo service restart networkmanager
```

### Connection profiles

Each network you join is saved as a **profile**, a file in `/etc/NetworkManager/system-connections/`. It
can hold a passphrase in plain text, so it must belong to root with mode 600; NetworkManager ignores it
otherwise. The format is in `nm-settings-keyfile(5)`. After you edit one by hand, load it:

```bash
sudo nmcli connection reload
```

A profile belongs to the whole machine, or to the user named in its `connection.permissions`, and then it
connects only while that user is logged in. `nmcli` and the installer make profiles for the machine. The
applet makes them for you alone, unless you tick **All users may connect to this network**.

### Who may change the network

The person at the screen may scan, join a network, switch Wi-Fi and start a hotspot with no password. A
member of `wheel` there may also edit the machine's profiles. Anything else asks for an administrator's
password, and an SSH login is refused; use `sudo` there.
[What 50-kdos.rules changes](../../kdos/03-architecture/security-model.md#what-50-kdosrules-changes) has
the full list.

## Usage

### Joining a wireless network

On the desktop, click the network applet, then the network, then **Connect**, and type the passphrase.

In a terminal:

```bash
nmcli device wifi list
nmcli --ask device wifi connect "<SSID>"
```

`--ask` asks for the passphrase in the terminal. Add `hidden yes` for a network that hides its name. Do
not add `private yes`: NetworkManager never connects such a profile by itself.

`nmcli` joins open, WEP and WPA-PSK networks this way. For a company network (802.1X), make the profile
with `nmtui`, under *Edit a connection*, or with `nmcli connection add`. `nm-settings-nmcli(5)` lists the
settings.

### Setting a fixed address

A cable connects by itself with DHCP. To choose the address yourself, change its profile:

```bash
nmcli connection show
nmcli connection modify "Wired connection 1" ipv4.method manual \
    ipv4.addresses 192.0.2.10/24 ipv4.gateway 192.0.2.1 ipv4.dns 192.0.2.1
nmcli connection up "Wired connection 1"
```

### Saved networks

```bash
nmcli connection show                    # every profile, the active ones first
nmcli device wifi show-password          # the active Wi-Fi network, with its passphrase
nmcli connection delete "<profile>"      # forget one
nmcli radio wifi off                     # `on` turns the radio back on
```

### Other connection types

| Connection | How |
|---|---|
| PPPoE (DSL) | `nmcli connection add type pppoe ifname ppp0 pppoe.parent <ethernet> username <user> password <password>` |
| A phone's Bluetooth tethering, once [paired](bluetooth.md#pairing-a-device-from-the-desktop) | `nmcli connection add type bluetooth bt-type panu bluetooth.bdaddr <phone>` |
| A modem, or a phone with dial-up only | [Mobile broadband](mobile-broadband.md) |
| A VPN | [VPN](vpn.md) |

### Turning NetworkManager off

On a server that needs only DHCP, hand the network to `dhcpcd`, then reboot:

```bash
sudo service disable networkmanager
sudo reboot
```

Do not leave the reboot out. A stopped NetworkManager leaves its address and route behind, and the machine
then has two default routes. `.local` names stop resolving without NetworkManager. To go back, run
`sudo service enable networkmanager` and reboot.

### On the live medium

A network you join is forgotten at power-off unless the medium has a
[persistence store](live-persistence.md). The installer copies the live session's networks to the disk.

## Tips

- `nmcli device disconnect <interface>` also stops the device from reconnecting by itself. Use
  `nmcli connection down "<profile>"` to leave one network only.
- `nmcli monitor` prints each change as it happens.
- `nmcli general permissions` shows what your account may do. `auth` means a password is asked for.
- `nmcli device status` shows `unmanaged` for a card NetworkManager leaves alone, and
  `connected (externally)` for one that another program set up, such as libvirt's `virbr0`.

## Troubleshooting

**The applet says NetworkManager is not running.** Start it, and read its log if it stops again:

```bash
sudo service start networkmanager
service status networkmanager
sudo cat /run/kdos-svc.NetworkManager.log
```

**A network does not come back after a reboot.** The profile may belong to one user. Look, and clear the
owner:

```bash
nmcli -f connection.id,connection.permissions connection show "<profile>"
sudo nmcli connection modify "<profile>" connection.permissions ""
```

**`ip route` shows two `default` routes.** NetworkManager and `dhcpcd` have both run since the last boot.
Reboot, and only the enabled one starts. Do not start `network` by hand while NetworkManager is enabled.

**A wired profile fails with *mismatching interface name*.** The card's
[name](../../kdos/02-user-guide/administration.md#network-interface-names) has changed. Let the profile
use any card:

```bash
sudo nmcli connection modify "<profile>" connection.interface-name ""
```

**The Wi-Fi list is empty.** Check in this order:

1. `nmcli radio wifi`: if it says `disabled`, run `nmcli radio wifi on`.
2. `rfkill list`: `Hard blocked: yes` means a switch on the machine is off.
3. `iw dev`: if it lists nothing, the driver or its firmware did not load. `sudo dmesg` says which, and
   `sudo kdos firmware sync` installs missing firmware.
4. If only 5 GHz networks are missing, see [Wireless regulatory domain](wireless-regulatory-domain.md).

**A connection fails at once with *No valid secrets*.** NetworkManager asks the desktop for a missing
passphrase. On a text console, or as root, nothing answers, so let `nmcli` ask:

```bash
nmcli --ask connection up "<profile>"
```

**You need more detail.** Raise the log level, which lasts until the next restart, and try again:

```bash
sudo nmcli general logging level DEBUG domains ALL
sudo tail -f /var/log/messages
```

## Known gaps

- [Mobile broadband, PPPoE and tethering have not been connected on hardware](../../kdos/06-reference/known-gaps.md#mobile-broadband-pppoe-and-tethering-have-not-been-connected-on-hardware)

## See also

- [Networking](../../kdos/02-user-guide/administration.md#networking): the short version, with phones and
  sign-in pages
- [How polkit and ModemManager are started](../../kdos/03-architecture/security-model.md#how-polkit-and-modemmanager-are-started):
  why the bus starts neither them nor NetworkManager
- [DNS](dns.md), [VPN](vpn.md), [Access point](access-point.md), [Firewall](firewall.md),
  [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 419.* Previous: [418. Signing keys and trust](signing-keys-and-trust.md) · [Contents](../README.md) · Next: [420. DNS](dns.md)
