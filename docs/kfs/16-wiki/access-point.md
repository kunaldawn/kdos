# Access point

An [access point]{.idx} is a Wi-Fi network that phones, laptops and other devices can join. This
page shows how to turn the wireless card of a KDOS machine into one. There are two ways to do it:

- The **[hotspot]{.idx}** shares the machine's own internet connection. You start it from the
  network applet, System Settings or `nmcli`, NetworkManager's command for the terminal.
  NetworkManager is the program that manages network connections, and it sets up everything the
  hotspot needs. This is the way most people want.
- **hostapd**, a program that runs an access point, makes the machine itself the network. You
  configure it by hand, and the access point then stays up across reboots, with or without an
  internet connection.

## Installation

This table lists the ports an access point uses and what each provides. A port is KDOS's name for
one packaged piece of software.

| Port | Provides |
|---|---|
| [networkmanager](#port-networkmanager), [wpa_supplicant](#port-wpa_supplicant) | The hotspot: `ipv4.method = shared` on an access-point profile |
| [dnsmasq](#port-dnsmasq) | The [DHCP]{.idx} and [DNS]{.idx} server, for the hotspot and for a [`hostapd`]{.idx} network |
| [nftables](#port-nftables) | The [firewall]{.idx}, and the address translation NetworkManager installs for a hotspot |
| [hostapd](#port-hostapd) | `hostapd` and `hostapd_cli` |
| [iw](#port-iw) | `iw`, which shows what a card can do |
| [plasma-nm](#port-plasma-nm) | The network applet's **Hotspot** button, and the hotspot's name and passphrase in System Settings → **Wi-Fi & Networking** |

Three terms in the table come up again on this page:

- A DHCP server gives each device that joins a network its address.
- A DNS server turns names such as `kdos.dev` into addresses.
- Address translation lets the devices behind the machine reach other networks through the
  machine's own address.

All but hostapd are in the base the ISO carries. To add hostapd, run
`sudo kdos update install hostapd` (see [Installing software](updating.md#installing-software)).

The hotspot needs no service of its own beyond NetworkManager.

hostapd has a service script, [`/etc/init.d/46_hostapd.sh`]{.idx}, which is the script that starts
it at boot. The script is part of the base filesystem and is enabled, but it starts nothing in two
cases:

- While the program is missing, it prints `[SKIP] hostapd: /usr/sbin/hostapd not found`.
- Until [`/etc/hostapd/hostapd.conf`]{.idx} exists, it writes
  `[SKIP] hostapd: no /etc/hostapd/hostapd.conf` to `/run/kdos-init.hostapd.log` at boot, and
  `service status hostapd` reports `[DOWN] hostapd`.

Before you try either way, check that the card can be an access point. This command lists what
each wireless card in the machine can do:

```bash
iw list
```

Under `Supported interface modes`, the list must include `* AP`. On a machine with no wireless
card:

- `iw list` prints nothing.
- `nmcli device wifi hotspot` answers *Error: No Wi-Fi device found.*

The network applet offers its Hotspot button only for a radio that reports the capability.

## Configuration

### The firewall's hotspot rules

A firewall decides which network traffic a machine accepts. The firewall KDOS ships drops incoming
traffic by default. It also drops forwarded traffic, which is traffic that passes through the
machine on its way somewhere else. A hotspot's clients send both kinds, so the firewall's
configuration file makes an exception for each.

These lines of [`/etc/nftables.conf`]{.idx}, from `fs/`, let a hotspot's clients get an address
and a resolver, the server that answers their DNS questions:

<!-- kfs:include fs/etc/nftables.conf lines=105-118 pin=de6e257bf90b -->

These lines let their traffic through the machine:

<!-- kfs:include fs/etc/nftables.conf lines=132-146 pin=648bdf43390b -->

Both apply only to `10.42.0.0/16`, the range of addresses NetworkManager gives shared connections.
A network of your own made with `hostapd` gets none of this; see
[Serving a network with hostapd](#serving-a-network-with-hostapd).

[/etc/nftables.conf](../../kdos/06-reference/configuration.md#etcnftablesconf) explains how the
file is loaded and why NetworkManager's own tables survive a reload.

### The hotspot profile

NetworkManager keeps the settings of each connection in a profile. A hotspot has one too, and
there are two ways to create it:

- The network applet creates a profile named *Hotspot*. Its name and passphrase are the ones set
  under System Settings → **Wi-Fi & Networking** → **Wi-Fi Hotspot**. The passphrase must be eight
  characters or more.
- `nmcli device wifi hotspot` creates a profile named *Hotspot* as well.

Both profiles have `autoconnect` off, so a hotspot never takes the radio at the next boot. Both
are kept in `/etc/NetworkManager/system-connections/`.

NetworkManager starts a separate [`dnsmasq`]{.idx} for each shared connection. That `dnsmasq`
reads any files in
[`/etc/NetworkManager/dnsmasq-shared.d/`]{.idx term="/etc/NetworkManager/dnsmasq-shared.d"}, and
keeps its leases in `/var/lib/NetworkManager/dnsmasq-<interface>.leases`. A lease is the record of
an address handed to one client.

### hostapd

This is the service script that starts `hostapd`:

<!-- kfs:include fs/etc/init.d/46_hostapd.sh -->

The service script starts `hostapd` only when `/etc/hostapd/hostapd.conf` exists. It runs the
program in the foreground with `-s`, so `hostapd` logs to the system log.

The package does not install that file. It installs upstream's annotated example beside that
path, from its `build.sh`:

<!-- kfs:include ports/core/network/hostapd/build.sh lines=64-68 pin=989c47c3d1b0 -->

Every key is described in [`/etc/hostapd/hostapd.conf.example`]{.idx} itself. The manual pages
`hostapd(8)` and `hostapd_cli(1)` cover the two commands.

## Usage

### Sharing the connection from the desktop

1. Set the hotspot's name and a passphrase of at least eight characters once, on System Settings →
   **Wi-Fi & Networking** → **Wi-Fi Hotspot**.
2. Click the network applet in the tray, then **Hotspot**. The applet shows the network's name
   and passphrase while it runs.
3. On the other device, join that network with that passphrase.
4. Click **Hotspot** again to stop. The radio then goes back to the saved network it is normally
   on.

### Sharing the connection from a terminal

1. Start a hotspot with a name and a passphrase of your choice:

   ```bash
   nmcli device wifi hotspot ifname <interface> ssid <name> password <passphrase>
   ```

   `ifname` is a wireless interface from `iw dev`, a command that lists the machine's wireless
   interfaces by name. `nmcli device wifi hotspot` also takes `band` and `channel`.

2. Stop it by taking the *Hotspot* profile down:

   ```bash
   nmcli connection down Hotspot
   ```

   Stop it this way rather than with `nmcli device disconnect`, which also keeps the radio from
   rejoining its usual network on its own.

A member of the `wheel` group, the accounts allowed to use `sudo`, who is logged in at the machine
needs neither `sudo` nor a password for either command. Two rules allow this, both in polkit, the
service that decides who may carry out an administrative action:

- NetworkManager's own polkit policy allows sharing a connection to the active local session.
- KDOS's rule lets `wheel` save the *Hotspot* profile, which every user shares.

Anyone else is asked for an administrator's password (see
[NetworkManager](networkmanager.md#who-may-change-the-network)).

### Serving a network with hostapd

This is the long way, for a machine that is the network. The procedure follows
[An access point with hostapd](../../kdos/02-user-guide/administration.md#an-access-point-with-hostapd).
In the steps below, `<interface>` stands for the name of the wireless interface, as `iw dev`
shows it. Most of the commands change the system's configuration, so they run as root through
`sudo`.

1. Write the access point's configuration, starting from the example. The first command copies
   the example to the path the service script looks for, and the second opens the copy in an
   editor:

   ```bash
   sudo cp /etc/hostapd/hostapd.conf.example /etc/hostapd/hostapd.conf
   sudoedit /etc/hostapd/hostapd.conf
   ```

   Set at least `interface`, `ssid`, `hw_mode` and `channel`, and the `wpa` and `wpa_passphrase`
   keys for a protected network. Set `country_code` to the country the machine is in; see
   [Wireless regulatory domain](wireless-regulatory-domain.md).

2. Tell NetworkManager to leave the card alone. Without this step, NetworkManager and `hostapd`
   both drive the card at once. Create [`/etc/NetworkManager/conf.d/50-hostapd.conf`]{.idx}
   holding:

   ```ini
   [keyfile]
   unmanaged-devices=interface-name:<interface>
   ```

   Then restart NetworkManager with `sudo service restart networkmanager`
   ([Restarting the daemon](networkmanager.md#restarting-the-daemon)). You can check the result
   in two ways:

   - `NetworkManager --print-config` shows the `[keyfile]` line.
   - `nmcli device status` lists the card as `unmanaged`.

   NetworkManager leaves an address and a route the card already had in place;
   `sudo ip addr flush dev <interface>` removes them.

3. Give the interface an address, and run a `dnsmasq` of your own on it for DHCP and DNS. Start
   both from an init script of your own in `/etc/init.d`
   ([Writing a service](writing-a-service.md)). `46_hostapd.sh` is a model for one. The `dnsmasq`
   your script runs needs:

   - `interface=<interface>`, `bind-interfaces` and a `dhcp-range=` line. Without
     `bind-interfaces` it collides with NetworkManager's resolver on port 53 and serves no
     clients.
   - `--keep-in-foreground` on the command line, so the supervisor watches it. The supervisor is
     [ksvc](../../kdos/06-reference/glossary.md#ksvc), the program that starts a service again
     when it stops.

4. Let the clients through the firewall. Write a file of your own in [`/etc/nftables.d`]{.idx},
   with a name ending in `.nft` (the only files `/etc/nftables.conf` includes). The file needs to:

   - accept `udp dport { 53, 67 }` and `tcp dport 53` with `iifname "<interface>"` in the `input`
     chain;
   - accept forwarding from that interface, if the clients should reach anything beyond this
     machine.

   See [Adding a rule of your own](firewall.md#adding-a-rule-of-your-own) for the file's shape and
   how to load it.

5. Start it, or reboot:

   ```bash
   sudo service start hostapd
   ```

KDOS ships no example of the address, the `dnsmasq` script or the firewall file for this route,
and no procedure for routing the clients' traffic to an uplink.

### On the live medium and on an installed system

Both ways are available on the live medium, which is KDOS started from the ISO without being
installed. A `hostapd` network made there lasts until the next reboot unless the medium has a
[persistence store](live-persistence.md). On an installed system `46_hostapd` starts it at every
boot.

## Tips

- `sudo hostapd_cli all_sta` lists the clients associated with a `hostapd` access point. It
  talks to `hostapd` through the `ctrl_interface` the example configuration sets, so keep that
  line.
- A hotspot's clients and their addresses are in its lease file,
  `/var/lib/NetworkManager/dnsmasq-<interface>.leases`, which root may read.
- `sudo nft list tables` lists every table of packet-filtering rules that is loaded, whichever
  program loaded it. While a hotspot is up, it shows a `nm-shared-<interface>` table: that is the
  address translation NetworkManager installed.
  A change made with `kdos-firewall` leaves it in place. Without a hotspot the firewall's own
  table is `inet filter`; any other table in the list belongs to another program, such as libvirt
  while one of its virtual networks runs.

## Troubleshooting

**The network applet offers no Hotspot button.**
No wireless device reported the access-point capability. `iw list` shows whether the card lists
`AP` among its interface modes; if it does not, the card or its driver cannot serve.

**A client joins and never gets an address.**
The firewall dropped its DHCP request. What to check depends on the way you chose:

- For a hotspot, `sudo nft list ruleset | grep 10.42` should show the shipped lines above. They
  are missing only when `/etc/nftables.conf` did not load at boot even without the files in
  `/etc/nftables.d`, and the boot fell back to its minimal policy, which has no hotspot lines.
- For `hostapd`, check that your own `.nft` file in `/etc/nftables.d` is in
  `sudo nft list ruleset` and that your `dnsmasq` is running.

In both cases `/run/kdos-init.nftables.log` holds the firewall's boot output.

**A client has an address and reaches nothing beyond this machine.**
For a hotspot, check that the machine itself is online and that `nm-shared-<interface>` is among
`sudo nft list tables`. For `hostapd`, forwarding and address translation are yours to add.

**`hostapd` keeps restarting.**
It exits on an error in its configuration and the supervisor starts it again five seconds later.
`sudo grep hostapd /var/log/messages` shows the line it refused. To see the same reason on the
terminal, stop the service with `sudo service stop hostapd`, then run the program once in the
foreground with debugging: `sudo hostapd -d /etc/hostapd/hostapd.conf`.

**`hostapd` reports that the interface is busy or cannot be put in AP mode.**
NetworkManager still manages the card. `nmcli device status` must list it as `unmanaged`; see step
2 of [Serving a network with hostapd](#serving-a-network-with-hostapd).

**5 GHz channels are refused.**
The radio is still in the world regulatory domain, where channels that need radar detection are
closed. See [Wireless regulatory domain](wireless-regulatory-domain.md).

## Known gaps

No access point has yet been started on real hardware running KDOS. The hotspot, `hostapd` and
the lease files are described from KDOS's configuration and the upstream programs.

Some things have been checked, in a virtual machine with no wireless card:

- the answer each tool gives when there is no card;
- the shipped firewall lines;
- the service script's skip;
- the `unmanaged-devices` setting.

If something here does not match what your machine does, the [Troubleshooting](#troubleshooting)
steps still apply.

The KDOS book lists no gap specific to access points. The one that bears on them is
[kdos doctor cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have).

## See also

- [An access point with hostapd](../../kdos/02-user-guide/administration.md#an-access-point-with-hostapd)
- [Firewall](../../kdos/04-programs/kdos-settings.md#firewall): the named services the access point
  needs open
- [The firewall](../../kdos/02-user-guide/administration.md#the-firewall)
- [NetworkManager](networkmanager.md), [DNS](dns.md),
  [Wireless regulatory domain](wireless-regulatory-domain.md)
- [Firewall](firewall.md), [Writing a service](writing-a-service.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 417.* Previous: [416. Mobile broadband](mobile-broadband.md) · [Contents](../README.md) · Next: [418. Wireless regulatory domain](wireless-regulatory-domain.md)
