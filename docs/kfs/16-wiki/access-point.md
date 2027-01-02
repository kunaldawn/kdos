# Access point

This page turns the machine's Wi-Fi card into an [access point]{.idx} that other devices join. Use the
**[hotspot]{.idx}** to share your connection for a while. Use **[`hostapd`]{.idx}** when the machine is the
network and the access point must be there after every boot.

## Installation

The hotspot is on every image: [networkmanager](#port-networkmanager), [dnsmasq](#port-dnsmasq),
[nftables](#port-nftables) and the applet's **Hotspot** button from [plasma-nm](#port-plasma-nm).
Install [hostapd](#port-hostapd) yourself:

```bash
sudo kdos update install hostapd
```

Check first that the card can do it. [iw](#port-iw) must list `* AP` under `Supported interface modes`:

```bash
iw list
```

## Configuration

### The hotspot

| Setting | Where |
|---|---|
| Name and passphrase | System Settings → **Wi-Fi & Internet** → **Wi-Fi & Networking**, the **Configuration** button, under *Hotspot* |
| Options for its [DHCP]{.idx} and [DNS]{.idx} server | A file in [`/etc/NetworkManager/dnsmasq-shared.d/`]{.idx term="/etc/NetworkManager/dnsmasq-shared.d"} |

The name is `<user>-hotspot` and the passphrase is random until you change them. A passphrase has at least 8
characters; **with an empty one the network is open to everybody**.

The [firewall]{.idx} already lets in the clients of a hotspot, which have addresses in `10.42.0.0/16`.

### hostapd

The settings are in [`/etc/hostapd/hostapd.conf`]{.idx}, which you write. The package puts an example beside it
that explains every key, [`/etc/hostapd/hostapd.conf.example`]{.idx}.
[`/etc/init.d/46_hostapd.sh`]{.idx} starts the service `hostapd` at each boot once the file exists.

## Usage

### Sharing the connection from the desktop

Click the network applet in the tray, then **Hotspot**. It shows the name and passphrase to type on the
other device. Click it again to stop.

### Sharing the connection from a terminal

```bash
nmcli device wifi hotspot ifname <interface> ssid <name> password <passphrase>
nmcli connection down Hotspot
```

`iw dev` prints the interface's name. `band` and `channel` can be given too. The command saves a profile named
*Hotspot* that never starts by itself. Do not stop it with `nmcli device disconnect`: the card then does not
rejoin its usual network.

Neither command asks a member of `wheel` at the screen for a password.

### Serving a network with hostapd

1. Copy the example and edit it. Set `interface`, `ssid`, `hw_mode`, `channel`, `country_code`
   ([your country](wireless-regulatory-domain.md)), and `wpa` and `wpa_passphrase`:

   ```bash
   sudo cp /etc/hostapd/hostapd.conf.example /etc/hostapd/hostapd.conf
   sudoedit /etc/hostapd/hostapd.conf
   ```

2. Make NetworkManager leave the card alone, or both drive it at once. Write
   [`/etc/NetworkManager/conf.d/50-hostapd.conf`]{.idx}:

   ```ini
   [keyfile]
   unmanaged-devices=interface-name:<interface>
   ```

   ```bash
   sudo service restart networkmanager
   nmcli device status                       # the card is now `unmanaged`
   sudo ip addr flush dev <interface>        # remove the address it had
   ```

3. Write a [service of your own](writing-a-service.md) that gives the card an address and runs a
   [`dnsmasq`]{.idx} for the clients. Its configuration needs these lines:

   ```text
   interface=<interface>
   bind-interfaces
   dhcp-range=<first>,<last>
   ```

   Start it with `--keep-in-foreground`, so that it can be supervised. Without `bind-interfaces` it fails,
   because NetworkManager's `dnsmasq` already uses port 53.

4. Let the clients in, with a file such as `/etc/nftables.d/60-ap.nft`. Leave the `forward` chain out if they
   should reach only this machine:

   ```text
   table inet filter {
       chain input {
           iifname "<interface>" udp dport { 53, 67 } accept
           iifname "<interface>" tcp dport 53 accept
       }
       chain forward {
           iifname "<interface>" accept
       }
   }
   ```

   [Check and load it](firewall.md#adding-a-rule-of-your-own). To reach the internet, the clients also need
   routing and address translation, which KDOS does not set up for you.

5. Start your own service, then `hostapd` with `sudo service start hostapd`.

On the live medium, all of this is lost at power-off unless there is a
[persistence store](live-persistence.md).

## Tips

- `sudo hostapd_cli all_sta` lists the clients of `hostapd`. It needs the example's `ctrl_interface` line.
- A hotspot's clients are in `/var/lib/NetworkManager/dnsmasq-<interface>.leases`, which root can read.

## Troubleshooting

**The Hotspot button is missing or grey.** Wi-Fi is off, the card cannot be an access point (`iw list`), or
the card is in use. Disconnect from the current network first.

**A client joins and gets no address.** The firewall dropped its request. See whether the rules are loaded:

```bash
sudo nft list chain inet filter input
```

For a hotspot, look for `10.42.0.0/16`. If it is not there, read `/run/kdos-init.nftables.log`. For `hostapd`,
look for your own rules, and check that your `dnsmasq` runs.

**A client reaches nothing beyond this machine.** For a hotspot, check that this machine is online, and that
`sudo nft list tables` shows `nm-shared-<interface>`. For `hostapd`, routing and address translation are yours
to add.

**`hostapd` keeps restarting.** It refuses a line of its configuration. Run it by hand to see which:

```bash
sudo service stop hostapd
sudo hostapd -d /etc/hostapd/hostapd.conf
```

**`hostapd` says the interface is busy.** NetworkManager still has the card; see step 2.

**5 GHz channels are refused.** No country is set; see
[Wireless regulatory domain](wireless-regulatory-domain.md).

## Known gaps

- No access point has been started on real hardware running KDOS

## See also

- [An access point with hostapd](../../kdos/02-user-guide/administration.md#an-access-point-with-hostapd): the
  short version
- [NetworkManager](networkmanager.md), [DNS](dns.md), [Firewall](firewall.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 423.* Previous: [422. Mobile broadband](mobile-broadband.md) · [Contents](../README.md) · Next: [424. Wireless regulatory domain](wireless-regulatory-domain.md)
