# NetworkManager

[NetworkManager]{.idx} is the program that connects a KDOS machine to its networks and keeps it
connected. It handles every kind of link: Ethernet, Wi-Fi, mobile broadband, PPPoE (the DSL login
protocol), [Bluetooth]{.idx} tethering, VPNs and a shared [hotspot]{.idx}.

Read this page when you want to join a network, give a machine a fixed address, or work out why it
is offline. The page covers NetworkManager's daemon, the background program that does the work:

- how it is started;
- the files it reads;
- the tools that drive it: the network applet, System Settings → **Wi-Fi & Networking**, `nmtui`
  and `nmcli`;
- how to hand the network back to [`dhcpcd`]{.idx} on a machine that should not run
  NetworkManager.

Name resolution, VPNs, modems, access points and the Wi-Fi country each have a page of their own,
listed under [See also](#see-also).

## Installation

Nothing has to be installed: NetworkManager and everything it needs are part of every image.

The [networkmanager](#port-networkmanager) [port](../17-appendices/glossary.md#port) builds four
things: the daemon, the command-line tool `nmcli`, the text-menu tool `nmtui`, and the client
library `libnm`. Its `depends` line brings in the programs NetworkManager runs or talks to:

- [wpa_supplicant](#port-wpa_supplicant) for wireless authentication;
- [modemmanager](#port-modemmanager) for modems;
- [ppp](#port-ppp) for PPPoE and serial modems;
- [dnsmasq](#port-dnsmasq) for the local resolver and the hotspot;
- [openresolv](#port-openresolv) for [`/etc/resolv.conf`]{.idx};
- [nftables](#port-nftables) for a hotspot's address translation.

All of them are in the `network` [shelf](../17-appendices/glossary.md#shelf)'s list of
`41_system`, which is why every image has them.

The desktop's front end is [plasma-nm](#port-plasma-nm). It provides three parts:

- the network applet in the system tray;
- the connection editor in System Settings;
- the [kded](../../kdos/06-reference/glossary.md#kded) module that is the session's secret agent,
  the program that asks you for a passphrase NetworkManager needs.

plasma-nm talks to the daemon over the [system bus]{.idx} through `libnm`. The system bus is the
D-Bus message bus that programs use to call the system's services.

To confirm the package and its files on a running machine, ask `kpkg`, the package manager:

```bash
kpkg info networkmanager
sudo kpkg check networkmanager
```

### How it is started at boot

NetworkManager is started at boot by [`/etc/init.d/42_networkmanager.sh`]{.idx}. That script comes
from the tree's `fs/` and not from the package.

The boot runs the numbered scripts in `/etc/init.d` in the order of their names. This one sorts
after `40_dbus`, `41_polkitd` and `42_modemmanager`. Each of those three returns only once its
daemon holds its bus name, the name under which other programs reach it on the bus. So the system
bus, polkit and ModemManager are already answering when NetworkManager starts. The comment in
`42_modemmanager.sh`, shown on [Mobile broadband](mobile-broadband.md#the-service-script), says
why ModemManager must come first.

The service is enabled on the live medium. The installer's *Services* page has it ticked by
default. If you untick it, the installed system gets the marker
[`/etc/service.disabled/networkmanager`]{.idx} (see
[Services](../../kdos/02-user-guide/installation.md#services)).

A second script, [`/etc/init.d/30_network.sh`]{.idx}, starts `dhcpcd`. That is the fallback
[DHCP client]{.idx} from the [dhcpcd](#port-dhcpcd) port: a program that asks the network for an
address using DHCP, the protocol by which a network gives a machine its address automatically.
This script stands down whenever NetworkManager is installed and not disabled, so only one of the
two runs.

Nothing else starts NetworkManager. The image ships no [D-Bus activation]{.idx} file for its bus
name, the kind of file that lets the bus start a service by itself (see
[D-Bus activation](#d-bus-activation)).

## Configuration

### The service script

This is the whole script that starts NetworkManager at boot:

<!-- kfs:include fs/etc/init.d/42_networkmanager.sh -->

The script hands NetworkManager to [`ksvc`](../../kdos/06-reference/glossary.md#ksvc), the
supervisor that keeps a service running. The two options on its `supervise` line do this:

- `--no-daemon` keeps NetworkManager in the foreground. That way `ksvc` supervises the daemon
  itself, and restarts it five seconds after it exits.
- `--restart-with dbus` ties it to the system bus. NetworkManager does not exit when its bus
  connection closes. So whenever the bus's daemon is restarted, the supervisor stops
  NetworkManager and starts it again a second after the bus is back, so that it takes its name on
  the new bus.

The `service` command knows this service as [`networkmanager`]{.idx}, which is the file name
without its number and `.sh`. Its boot output goes to `/run/kdos-init.networkmanager.log`.

### Which DHCP client runs

Two programs on KDOS can ask the network for an address: NetworkManager and `dhcpcd`. This part of
`30_network.sh` decides which one does:

<!-- kfs:include fs/etc/init.d/30_network.sh lines=15-28 pin=1a8efb9edf93 -->

The test reads the marker, not the binary alone. So when you disable NetworkManager, [DHCP]{.idx}
passes to `dhcpcd`, and the machine is not left with no client. Why two clients on one link cannot
work is in
[One DHCP client on the link](../../kdos/03-architecture/boot-and-init.md#one-dhcp-client-on-the-link).

### The daemon's configuration

Change the daemon's settings by adding a small file of your own to a directory it reads. Such a
file is called a drop-in.

KDOS ships no [`/etc/NetworkManager/NetworkManager.conf`]{.idx}. NetworkManager reads its drop-in
directories instead:

- [`/usr/lib/NetworkManager/conf.d`]{.idx} holds files a package owns;
- [`/etc/NetworkManager/conf.d`]{.idx} holds yours.

A file in `/etc/NetworkManager/conf.d` with the same name as one in
`/usr/lib/NetworkManager/conf.d` replaces it. The port installs two such files, written by its
`build.sh`:

<!-- kfs:include ports/core/network/networkmanager/build.sh lines=67-81 pin=74bbfcda84d7 -->

The two files set these things:

- `dns=dnsmasq` is the resolver. What it does is on the [DNS](dns.md) page.
- `[connectivity]` names the captive-portal check, `http://networkcheck.kde.org/`, which answers
  `OK`, and leaves the check off. On the live medium `04_live-root` turns it on, in
  `/run/NetworkManager/conf.d/30-kdos-live.conf`, which no installation carries over. A captive
  portal is a network that shows a sign-in page before it lets you through.

On an installed system nothing is fetched until a person turns the check on, on the Welcome tour's
Privacy page. That page sets NetworkManager's `ConnectivityCheckEnabled`. NetworkManager keeps
this choice in `/var/lib/NetworkManager/NetworkManager-intern.conf`, and it wins over both files.
With the check on, a network that answers with a sign-in page is reported as a captive portal and
the network applet offers it.

The keys a drop-in may set are in `NetworkManager.conf(5)`, a manual page the port installs.
`NetworkManager --print-config` prints the configuration the files add up to. A changed drop-in
takes effect when the daemon restarts; see [Restarting the daemon](#restarting-the-daemon).

### Restarting the daemon

Restart NetworkManager after you change its configuration:

```bash
sudo service restart networkmanager
```

The restart works the same in a desktop session as outside one. The session's secret agent
registers again when the name gains an owner. While the name has no owner, the bus refuses calls
to it, because nothing lets the bus start NetworkManager itself (see
[D-Bus activation](#d-bus-activation)).

`pgrep -a NetworkManager` then shows one process, `/usr/sbin/NetworkManager --no-daemon`.

### Connection profiles

Every network you join is saved as a **profile**. A profile is a file in
`/etc/NetworkManager/system-connections/`, named after the profile with `.nmconnection` added.

The files hold passphrases in plain text. They are owned by root with mode 600, which lets only
the owner read and write them, and NetworkManager ignores a file there that any other user can
read or write.

The network applet, System Settings → **Wi-Fi & Networking** and `nmcli` write the files for you.
`nm-settings-keyfile(5)` documents the format. NetworkManager does not notice a file edited by
hand until it is told to read the directory again:

```bash
sudo nmcli connection reload
```

A profile belongs either to the whole machine or to one user. Its `connection.permissions` list
says which:

- A profile with no owner in the list is a system profile, which every user of the machine joins.
- A profile that names an owner is that user's, and connects only while that user has a session.

NetworkManager is built with [elogind](../../kdos/06-reference/glossary.md#elogind) as its session
tracker, so it knows who is logged in.

The network applet creates a system profile when **All users may connect to this network** is
ticked. Every profile the installer or `nmcli` writes is a system profile. Why the administrator
may edit a system profile without a password is in
[Why settings.modify.system is granted](../../kdos/03-architecture/security-model.md#why-settingsmodifysystem-is-granted).

### Who may change the network

polkit is the service that decides whether a user may carry out a privileged action, and whether a
password is needed first.

NetworkManager's everyday actions are scanning, joining a network, the Wi-Fi switch, a hotspot and
a profile of one's own. Upstream marks these `allow_active`: the person in the active session at
the machine does them with no password.

The polkit rule `/etc/polkit-1/rules.d/50-kdos.rules`, from `fs/`, adds one answer. It is for the
administrator at the machine, so that a profile every user shares can be created and edited
without a password:

<!-- kfs:include fs/etc/polkit-1/rules.d/50-kdos.rules lines=92-101 pin=5b503706a10d -->

Everything else is polkit's default, and where it asks for a password, Plasma's agent asks. The
full list is in
[What 50-kdos.rules changes](../../kdos/03-architecture/security-model.md#what-50-kdosrules-changes).

### D-Bus activation

D-Bus activation is the bus starting a service by itself when a program calls the service's name.
It needs a `.service` file that names the service, and NetworkManager has none on KDOS.

There is no `/usr/share/dbus-1/system-services/org.freedesktop.NetworkManager.service`.
NetworkManager's build installs none when systemd is off, and the image adds none. So the system
bus never starts NetworkManager; only `42_networkmanager.sh` does.

A call to `org.freedesktop.NetworkManager` while the name has no owner fails at once with
*org.freedesktop.DBus.Error.ServiceUnknown*, and the network applet and `nmcli` report
NetworkManager as not running.

With such a file, any call made while the name has no owner would start a second NetworkManager
outside the supervisor. That would happen:

- at every login on a machine where the service is disabled;
- in the gap of every restart, after which the supervised one would exit with *NetworkManager is
  already running* every five seconds.

The same holds for ModemManager and polkit, whose ports delete the activation file their builds
install; see
[How polkit and ModemManager are started](../../kdos/03-architecture/security-model.md#how-polkit-and-modemmanager-are-started).

NetworkManager itself starts two services on the bus: its dispatcher
(`org.freedesktop.nm_dispatcher`) and its privileged helper (`org.freedesktop.nm_priv_helper`).
These keep their activation files, because nothing supervises them and the bus is what starts
them.

### The menu entry

`nmtui` is a terminal program. This part of the port's `build.sh` writes a menu entry for it:

<!-- kfs:include ports/core/network/networkmanager/build.sh lines=83-96 pin=1eb9017530c9 -->

With this entry, `nmtui` appears in the menu as *nmtui*, described as *Network connections in a
terminal*. It sits among the network applications rather than beside System Settings' own network
pages, and it opens in a terminal.

## Usage

### Checking that it runs

1. Ask the supervisor whether the service is running:

   ```bash
   service status networkmanager
   ```

2. Ask the daemon for its overall state and its devices:

   ```bash
   nmcli general status
   nmcli device status
   ```

   A device listed as `unmanaged` is one NetworkManager has been told to leave alone, such as the
   card of an [access point](access-point.md) run by `hostapd`. The kernel's `dummy0` is listed
   so on every machine.

   `virbr0`, the bridge of libvirt's default network while it is started, and `lo` are
   `connected (externally)`. NetworkManager reports them and leaves their configuration to
   whoever made them.

   The service's own output is in `/run/kdos-init.networkmanager.log`, and the daemon's in the
   system log.

### Joining a wireless network from the desktop

1. Click the network applet in the system tray.
2. Click the network, then **Connect**.
3. Type the passphrase and press `Enter`. It is written into the new profile.

The applet also turns the Wi-Fi radio and airplane mode on and off, and starts a
[hotspot](access-point.md).

A profile is created for you alone unless **All users may connect to this network** is ticked in
its settings. Every later question for a secret, such as a changed passphrase, comes from the
session's secret agent in a dialog of its own.

### Joining a wireless network from a terminal

1. List the networks in range:

   ```bash
   nmcli device wifi list
   ```

2. Join one, putting the network's name in place of `<SSID>`. `--ask` makes `nmcli` ask for the
   passphrase on the terminal itself, so this works on a text console where no secret agent runs:

   ```bash
   nmcli --ask device wifi connect "<SSID>"
   ```

   Add `hidden yes` for a network that does not broadcast its name, and `name <profile>` to choose
   the profile's name. Leave out `private yes`: it writes an owner into the profile, which on
   KDOS makes it a profile NetworkManager never connects on its own.

`nmcli device wifi connect` creates profiles for open, WEP and WPA-PSK networks only. An 802.1X
(enterprise) network needs a profile made with `nmcli connection add` or with `nmtui`'s *Edit a
connection*. The settings it takes are in `nm-settings-nmcli(5)`.

### A wired connection

A cable needs no setup. NetworkManager brings up an Ethernet cable on its own with DHCP: for a
managed Ethernet device that has no profile, it creates one in memory, *Wired connection 1*.

To give the machine a static address instead, one that you choose and that stays the same, save
that profile with the address in it:

1. Find the profile's name:

   ```bash
   nmcli connection show
   ```

2. Set the address, gateway and DNS server, and bring the profile up again:

   ```bash
   nmcli connection modify "Wired connection 1" ipv4.method manual \
       ipv4.addresses 192.0.2.10/24 ipv4.gateway 192.0.2.1 ipv4.dns 192.0.2.1
   nmcli connection up "Wired connection 1"
   ```

### Saved networks

These commands list, show and forget the networks you have saved, and switch the Wi-Fi radio. The
note after each `#` says what the command does:

```bash
nmcli connection show                    # every profile, the active ones first
nmcli device wifi show-password          # the active Wi-Fi network, with its passphrase
nmcli connection delete "<profile>"      # forget one
nmcli radio wifi off                     # the radio; `on` turns it back on
```

### Other connection types

The other kinds of connection are each made with one `nmcli` command, or have a page of their own:

| Connection | Command |
|---|---|
| PPPoE (DSL), carried by `pppd` | `nmcli connection add type pppoe ifname ppp0 pppoe.parent <ethernet> username <user> password <password>` |
| A phone's Bluetooth tethering, after pairing it in the Bluetooth applet | `nmcli connection add type bluetooth bt-type panu bluetooth.bdaddr <phone>` |
| A modem, or a phone that offers only dial-up over Bluetooth | See [Mobile broadband](mobile-broadband.md) |
| A VPN | See [VPN](vpn.md) |

`nmcli` accepts both commands and saves the profile.
[Mobile broadband, PPPoE and Bluetooth tethering](../../kdos/06-reference/known-gaps.md#mobile-broadband-pppoe-and-tethering-have-not-been-connected-on-hardware)
are built and have not been connected on hardware.

### Turning NetworkManager off

On a machine that should use plain DHCP, such as a server, turn NetworkManager off and let
`dhcpcd` take the network:

1. Disable the service, so it does not start at the next boot, and stop it.

   ```bash
   sudo service disable networkmanager
   sudo service stop networkmanager
   ```

   `pgrep -a NetworkManager` then prints nothing.

   Disabling the service creates the marker `/etc/service.disabled/networkmanager`. The marker is
   the whole of it: nothing but `42_networkmanager.sh` starts NetworkManager (see
   [D-Bus activation](#d-bus-activation)). The configuration reference's entry for
   [the service.disabled markers](../../kdos/06-reference/configuration.md#etcservicedisabledname)
   says what else the marker changes.

2. Start `dhcpcd`, which `30_network` starts once the marker exists:

   ```bash
   sudo service start network
   ```

3. Reboot. A stopped NetworkManager leaves its address, its default route, its `dnsmasq` and its
   `resolvconf` entry in place. So until the next boot `ip route` shows two `default` routes, one
   NetworkManager's and one `dhcpcd`'s.

To bring NetworkManager back, run `sudo service enable networkmanager` and reboot.

### On the live medium and on an installed system

The live medium starts NetworkManager like an installed system does, and saves profiles the same
way. The difference is where they are kept. The live medium's `/etc` is in the
[overlay](../../kdos/06-reference/glossary.md#overlay)'s upper layer, so without a
[persistence]{.idx term="persistence store"} store a network you joined is forgotten at reboot
(see
[The live medium and persistence](../../kdos/03-architecture/boot-and-init.md#the-live-medium-and-persistence)).

The installer copies the running live tree to the disk, and leaves out neither
[`/etc/NetworkManager`]{.idx} nor `/etc/resolv.conf`. So a network joined in the live session
before installing is joined on the installed system too.

## Tips

- `nmcli general permissions` lists each action NetworkManager may be asked for and whether your
  account may ask. `auth` is a password prompt, which Plasma's authentication agent shows in a
  session; from an SSH login it is a refusal.
- `nmcli connection down "<profile>"` leaves the device free to join its other saved networks.
  `nmcli device disconnect <interface>` also stops the device from connecting again on its own
  until you next bring a profile up on it.
- `nmcli monitor` prints a line for every change of state as it happens, which shows where a
  connection attempt stops.
- Give a profile a short name with `nmcli connection modify "<profile>" connection.id <name>`;
  every later `nmcli connection` command takes it.
- `kdos why /usr/sbin/NetworkManager` names the package that owns a file and the recipe it was
  built from. A file `fs/` provides, such as the service script, is reported as owned by none.

## Troubleshooting

**The network applet says NetworkManager is not running.**
Check `service status networkmanager`. Then read three places:

- `/run/kdos-init.networkmanager.log`;
- the supervisor's `/run/kdos-svc.NetworkManager.log`;
- the lines NetworkManager wrote to the system log, with
  `sudo grep NetworkManager /var/log/messages`.

Start it with `sudo service start networkmanager`, the command the message names.

**A network you joined does not come back after a reboot.**
On the live medium with no persistence store, that is expected; see
[above](#on-the-live-medium-and-on-an-installed-system). Otherwise the profile may name an owner
and connect only while that user has a session. Check with
`nmcli -f connection.id,connection.permissions connection show "<profile>"`; anything after
`connection.permissions:` is an owner. To make it every user's, clear it with
`sudo nmcli connection modify "<profile>" connection.permissions ""`.

**The machine holds two leases, or `ip route` shows two `default` routes.**
A lease is an address a DHCP server has lent to the machine for a set time. Two of them mean
NetworkManager and `dhcpcd` both ran since the last boot. Either `dhcpcd` was started by hand
while NetworkManager was enabled, or NetworkManager was stopped and `dhcpcd` started without the
reboot that ends [Turning NetworkManager off](#turning-networkmanager-off).

`pgrep -a dhcpcd` and `service status network` show `dhcpcd`, and `service status networkmanager`
shows NetworkManager. Finish turning NetworkManager off in its order, or run
`sudo service stop network`, and reboot: neither program withdraws the route the other left.

**A saved wired profile does not connect: *mismatching interface name*.**
The profile is tied to an interface by name (`connection.interface-name`), and no interface has
that name. NetworkManager then brings the cable up with an automatic *Wired connection 1* instead.
`ip -br link` lists the names the interfaces have now. A name changes when the card moves to
another slot or port, or when the kernel command line changes how udev names interfaces; see
[Network interface names](../../kdos/02-user-guide/administration.md#network-interface-names). Tie
the profile to the current name, or to no name, so that it takes any wired interface:

```bash
sudo nmcli connection modify "<profile>" connection.interface-name ""
```

**The Wi-Fi list is empty.**
Work through these checks:

- On a machine with no wireless device, `nmcli device wifi list` prints nothing, `nmcli general
  status` reports `WIFI-HW missing`, and the other `nmcli device wifi` commands answer *Error: No
  Wi-Fi device found.*
- Run `nmcli radio wifi`; if it says `disabled`, run `nmcli radio wifi on`.
- `rfkill list` shows a radio blocked by a switch or a key (`Hard blocked: yes` is the switch).
- `iw dev` lists the wireless interfaces the kernel has. With none, the driver or its firmware did
  not load, and `sudo dmesg` says which.
- If the networks are there but no 5 GHz ones are, see
  [Wireless regulatory domain](wireless-regulatory-domain.md).

**A connection fails at once with no question asked.**
NetworkManager never prompts for a missing secret. It asks the registered agents and gives up when
none answers. In a desktop session the agent is plasma-nm's kded module, and it answers requests
made as the desktop user. A request made as root, from a root shell or through `sudo`, reaches no
agent and fails with *Error: Connection activation failed: No valid secrets*. On a text console,
or as root, use `nmcli --ask connection up "<profile>"`.

**More detail is needed.**
Raise NetworkManager's log level until the next restart, retry, and read the system log. The first
command raises the level, and the second shows new log lines as they arrive:

```bash
sudo nmcli general logging level DEBUG domains ALL
sudo tail -f /var/log/messages
```

`kdos doctor` checks two things that matter here. One is the wireless regulatory database, the
list of radio channels each country allows. The other is `dbus-daemon-launch-helper`, through
which the system bus starts the root services NetworkManager asks for: `wpa_supplicant`, the
dispatcher and the privileged helper. See
[kdos doctor](../../kdos/04-programs/kdos-command.md#kdos-doctor).

## Known gaps

- [Mobile broadband, PPPoE and tethering have not been connected on hardware](../../kdos/06-reference/known-gaps.md#mobile-broadband-pppoe-and-tethering-have-not-been-connected-on-hardware)
- [kdos doctor cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have)
- [Features whose library has no port](../../kdos/06-reference/known-gaps.md#features-whose-library-has-no-port):
  the `dnsmasq` and `glib-networking`/`openconnect` rows

## See also

- [Networking](../../kdos/02-user-guide/administration.md#networking): the user guide's account of
  the same tools
- [The system tray](../../kdos/04-programs/plasma-shell.md#the-system-tray): the networks applet,
  the desktop's front end
- [polkit and the authentication agent](../../kdos/03-architecture/security-model.md#polkit-and-the-authentication-agent)
- [One DHCP client on the link](../../kdos/03-architecture/boot-and-init.md#one-dhcp-client-on-the-link)
- [Services](../../kdos/02-user-guide/administration.md#services): `service` and the boot logs
- [DNS](dns.md), [VPN](vpn.md), [Mobile broadband](mobile-broadband.md),
  [Access point](access-point.md), [Wireless regulatory domain](wireless-regulatory-domain.md)
- [Services](services.md), [Firewall](firewall.md), [Bluetooth](bluetooth.md),
  [sudo, PAM and polkit](sudo-pam-polkit.md), [Logs](logs.md), [Live persistence](live-persistence.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 417.* Previous: [416. Signing keys and trust](signing-keys-and-trust.md) · [Contents](../README.md) · Next: [418. DNS](dns.md)
