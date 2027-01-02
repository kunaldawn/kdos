# Avahi and mDNS

[Avahi]{.idx} finds [printers]{.idx term="printer"}, [scanners]{.idx term="scanner"} and file servers on the
local network, and lets other machines reach this one as `<hostname>.local`. It uses multicast DNS
([mDNS]{.idx}), so it needs no DNS server. This page shows how to browse, look up a name and publish a
service, and what to do when nothing is found.

## Installation

Both parts are on every image and start at boot:

| Service | Port | Does |
|---|---|---|
| `avahi`, which runs [`avahi-daemon`]{.idx} | [avahi](#port-avahi) | Finds and announces machines and services |
| `mdns`, which runs [`kdos-mdnsd`]{.idx} | [kdos-mdnsd](#port-kdos-mdnsd) | Answers `.local` names for every program |

Dolphin, CUPS, the scanner drivers and Samba use Avahi by themselves. The [firewall]{.idx} lets its traffic,
UDP 5353, through from the start.

## Configuration

### /etc/avahi/avahi-daemon.conf

This is upstream's file, unchanged. `avahi-daemon.conf(5)` describes its keys. Restart the service after an
edit:

```bash
sudo service restart avahi
```

### /etc/avahi/services/

Each `.service` file in [`/etc/avahi/services/`]{.idx term="/etc/avahi/services"} announces one service for
as long as Avahi runs. KDOS ships none, so a machine does not announce an SSH server.

### .local names through DNS

Other distributions resolve `.local` names with the plug-in `nss-mdns`, in `/etc/nsswitch.conf`. KDOS's C
library, [musl](../../kdos/06-reference/glossary.md#musl), does not read that file, so a name takes this path:

1. The program asks `127.0.0.1`, NetworkManager's [resolver](dns.md#networkmanagers-resolver).
2. This line of `/etc/NetworkManager/dnsmasq.d/kdos-mdns.conf` sends the name on:

   ```text
   server=/local/127.0.0.1#5380
   ```

3. `kdos-mdnsd` listens there on UDP, asks Avahi and returns the answer.

On a machine without NetworkManager, no program resolves a `.local` name.
[kdos-mdnsd](../../kdos/04-programs/daemons.md#kdos-mdnsd) has the details.

## Usage

### Seeing what is on the network

```bash
avahi-browse -art                 # everything
avahi-browse -rt _ipp._tcp        # printers
avahi-browse -rt _smb._tcp        # file servers
```

[`avahi-browse`]{.idx} prints the name, address and port of each.

### Resolving a .local name

Use the name in any program: `ping printer.local`, `ssh kdos@pi.local`, or `http://printer.local` in a
browser. To ask Avahi itself:

```bash
avahi-resolve-host-name -4 printer.local
```

Use the address this prints on a machine without NetworkManager. Printing needs no address: CUPS asks
Avahi itself.

### Publishing a service

For as long as a command runs, use [`avahi-publish`]{.idx}:

```bash
avahi-publish -s "My web page" _http._tcp 8080
```

To announce one always, write a file. This one, [`/etc/avahi/services/ssh.service`]{.idx}, announces the SSH
server:

```xml
<?xml version="1.0" standalone="no"?>
<!DOCTYPE service-group SYSTEM "avahi-service.dtd">
<service-group>
  <name replace-wildcards="yes">%h</name>
  <service>
    <type>_ssh._tcp</type>
    <port>22</port>
  </service>
</service-group>
```

Then run `sudo service restart avahi`. Announcing a service does not open the firewall; do that
[by its name](firewall.md#opening-a-named-service).

### Changing the announced name

Other machines see the hostname, which `kdos hostname <name>` changes. A member of `wheel` can set another
name until Avahi restarts:

```bash
avahi-set-host-name <name>
```

### Turning it off

```bash
sudo service disable avahi
sudo service stop avahi
```

Printers and scanners on the network are then not found, and `.local` names do not resolve. Dolphin still
lists Windows machines. UDP 5353 stays open in `/etc/nftables.conf` until you edit it.

## Tips

- A service of this machine appears once for each of its interfaces, libvirt's `virbr0` among them.
- `avahi-browse -p` prints one record to a line, for scripts.
- [`avahi-autoipd`]{.idx}, which picks an address where there is no DHCP server, and `avahi-dnsconfd` are
  installed. Nothing starts them.

## Troubleshooting

**`avahi-browse` says `Daemon not running`.** Turn the service on, and read the log if it stops again:

```bash
sudo service enable avahi
sudo service start avahi
sudo tail -n 40 /run/kdos-svc.avahi-daemon.log
```

If it restarts every five seconds, it usually cannot reach the system bus: check `service status dbus`.

**Others see this machine as `<hostname>-2.local`.** Another machine has the same name. Rename one of them.

**A printer or file server is missing.** mDNS does not cross a router, so use the address of a machine on
another subnet. A machine that is asleep, or whose firewall drops UDP 5353, is missing too.

**`ping name.local` fails.** Follow the path, one step at a time. The first that fails is the fault:

```bash
avahi-resolve-host-name -4 name.local     # the other machine answers Avahi
service status mdns                       # kdos-mdnsd runs
drill -p 5380 name.local @127.0.0.1       # and answers
drill name.local                          # and the resolver asks it
```

If only the last fails, NetworkManager is not running with its [resolver](dns.md#troubleshooting). A machine
whose only address is an IPv6 link-local one never resolves.

## Known gaps

- [`.local` names resolve only through NetworkManager's dnsmasq](../../kdos/06-reference/known-gaps.md#local-names-resolve-only-through-networkmanagers-dnsmasq)
- [The list of Windows shares on the network is whatever answered a broadcast](../../kdos/06-reference/known-gaps.md#the-list-of-windows-shares-on-the-network-is-whatever-answered-a-broadcast)

## See also

- [File sharing](file-sharing.md), [Printing and scanning](printing-and-scanning.md), [DNS](dns.md),
  [Firewall](firewall.md), [SSH server](ssh-server.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 426.* Previous: [425. File sharing](file-sharing.md) · [Contents](../README.md) · Next: [427. udev and device groups](udev-and-device-groups.md)
