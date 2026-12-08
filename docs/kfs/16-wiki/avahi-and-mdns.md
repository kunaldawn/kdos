# Avahi and mDNS

This page is about finding things on your local network, and being found by them, without a DNS
server. DNS is the system that turns a name into a network address. Read this page when you want
to:

- find [printers]{.idx term="printer"}, [scanners]{.idx term="scanner"} and file servers that
  announce themselves on the network;
- let other machines reach this one as `<hostname>.local`.

The page covers the daemon that does this work (a daemon is a program that runs in the
background), its configuration, the commands that browse, resolve and publish, and what to check
when nothing is found.

The daemon is [Avahi]{.idx}. It speaks two protocols:

- Multicast [DNS]{.idx} ([mDNS]{.idx}) resolves `.local` names, which means it finds the address
  that belongs to a name.
- DNS service discovery (DNS-SD) lists the services on the network.

On most Linux distributions a program resolves a `.local` name through the C library's
name-service switch and the `nss-mdns` plug-in. KDOS's C library,
[musl](../../kdos/06-reference/glossary.md#musl), has no such switch. On KDOS the lookup goes
through DNS instead, by way of [kdos-mdnsd](#port-kdos-mdnsd). This page explains that path too.

## Installation

You do not need to install anything. The [avahi](#port-avahi) port provides the daemon,
[`avahi-daemon`]{.idx}, and the command-line tools ([`avahi-browse`]{.idx},
`avahi-resolve-host-name`, [`avahi-publish`]{.idx} and the rest). A
[port](../../kdos/06-reference/glossary.md#port) is the recipe KDOS builds a package from. Every
image carries it.

The package also holds [`avahi-autoipd`]{.idx}, a helper that gives a network interface an
address of its own when no DHCP server hands one out. DHCP is the service on a network that hands
each machine its address. The daemon and `avahi-autoipd` each give up root's rights after starting
and carry on as a system account of their own. The port's `postinstall.sh` creates those two
system accounts:

<!-- kfs:include ports/core/net-libs/avahi/postinstall.sh lines=24-32 pin=df89e3cad53e -->

It then gives `/var/lib/avahi-autoipd`, which the package carries, to `avahi-autoipd`. The
directory is that account's home. It is also the root `avahi-autoipd` chroots into: a
[chroot](../../kdos/06-reference/glossary.md#chroot) confines a program to one directory, which
it then sees as the top of the file system.

The service script is the file that starts the daemon. It is part of the base filesystem,
`fs/etc/init.d/45_avahi.sh`, so it runs at every boot on the live medium and on an installed
system alike; the installer offers no choice for it. It runs after `40_dbus`, because the daemon
is a system-bus service. D-Bus is the channel programs on one machine use to call each other, and
the system bus is the one shared by system services. The daemon offers its functions to other
programs over that bus, which `40_dbus` starts.

<!-- kfs:include fs/etc/init.d/45_avahi.sh -->

The service and the process it supervises have different names:

- The service is named `avahi`, from the file name.
- Its supervised process is named `avahi-daemon`, from `NAME`. That is the name
  `service status avahi` reports: `[ OK ] avahi-daemon  (pid <n>)`.

`avahi-autoipd` and `avahi-dnsconfd` are installed, and no script starts either. They run only
if you start them yourself.

Avahi is a library as well as a daemon, so other programs can use it to discover things. The
ports that discover things through it include:

- [cups](#port-cups) and [cups-browsed](#port-cups-browsed) (printers);
- [ipp-usb](#port-ipp-usb) (a USB printer presented as a network one);
- [sane-backends](#port-sane-backends) and [sane-airscan](#port-sane-airscan) (scanners);
- [samba](#port-samba) (which advertises its shares);
- [gvfs](#port-gvfs) (the GTK file managers' network view);
- [kio-extras](#port-kio-extras) (Dolphin's `network:/` and `smb:/` views);
- [pipewire](#port-pipewire) (network audio sinks).

The port's `--enable-compat-libdns_sd` also builds Avahi's `libdns_sd`, for programs written
against Apple's DNS-SD interface.

## Configuration

### /etc/avahi/avahi-daemon.conf

This file holds the daemon's settings. It is the file the Avahi project itself ships (upstream's
file), as the avahi package installs it; KDOS changes nothing in it. The keys are described in
`avahi-daemon.conf(5)`.

The daemon reads the file when it starts, so restart the service after an edit. Restarting a
system service needs root, which is why the command starts with `sudo`:

```bash
sudo service restart avahi
```

### /etc/avahi/services/

This directory holds the services the machine always announces. Each `.service` file here is a
service the daemon publishes for as long as it runs.

Upstream ships two, for SSH and SFTP. The port deletes them, so this machine advertises no SSH
server, whether or not one is running:

<!-- kfs:include ports/core/net-libs/avahi/build.sh lines=52-52 pin=b6918143adf3 -->

### The firewall

The firewall has to let mDNS traffic in, or the machine can neither find others nor be found.
mDNS is UDP port 5353, and the shipped [`/etc/nftables.conf`]{.idx} accepts it in its base rules,
before any [firewall]{.idx} name is turned on.

Beside it are the rules for NetBIOS name replies and WS-Discovery answers. NetBIOS and
WS-Discovery are two other ways a machine announces itself on a local network. Dolphin, the file
manager, asks for those alongside its mDNS query when it browses the network:

<!-- kfs:include fs/etc/nftables.conf lines=67-100 pin=2280c755ab79 -->

### /etc/nsswitch.conf

This file is where a system built on glibc, the GNU C library, chooses how names are looked up.
On a glibc system, `nss-mdns` in this file is what lets every program resolve `.local` names.
KDOS's C library, musl, does not read the file at all, and the file says so:

<!-- kfs:include fs/etc/nsswitch.conf -->

### .local names through DNS

Because musl has no plug-ins for name lookup, KDOS answers `.local` names through ordinary DNS.
The lookup passes through three programs:

1. musl sends every host lookup to the resolver `/etc/resolv.conf` names, `127.0.0.1`, which is
   NetworkManager's dnsmasq. A resolver is the DNS server a machine sends its questions to.
2. dnsmasq passes any name in the `local` domain to [`kdos-mdnsd`]{.idx}.
3. `kdos-mdnsd` asks Avahi and returns the answer.

Step 2 is one line in dnsmasq's configuration directory. It forwards the `local` domain to
`kdos-mdnsd` on UDP port 5380:

<!-- kfs:include fs/etc/NetworkManager/dnsmasq.d/kdos-mdns.conf -->

`kdos-mdnsd` asks the Avahi daemon for each `A` or `AAAA` question, over Avahi's simple-protocol
socket `/run/avahi-daemon/socket`. A socket of this kind is a file two programs on one machine
talk through. An `A` question asks for a name's IPv4 address and an `AAAA` question for its IPv6
address. `kdos-mdnsd` then answers in one of two ways:

- with the address at a ten-second TTL (the TTL is how long the asker may keep the answer before
  asking again);
- with an empty answer when Avahi has none within three seconds.

dnsmasq caches both. `kdos-mdnsd` runs as `nobody`, an account with no rights of its own, and is
started by its own service script after this one:

<!-- kfs:include fs/etc/init.d/45_mdns.sh -->

Its answers, and why a miss is never `NXDOMAIN` (the DNS reply that says a name does not exist),
are in [kdos-mdnsd](../../kdos/04-programs/daemons.md#kdos-mdnsd).

### Who may change the daemon's host name

Any user may browse, resolve and publish through the daemon. One function is more restricted. The
daemon's D-Bus policy is the file that says who may call which of its functions. That file,
`/usr/share/dbus-1/system.d/avahi-dbus.conf`, keeps `SetHostName`, which renames the machine on
the local network, to root and the members of `wheel`. `wheel` is the administrator's group, and
it is the group the avahi port's `--with-avahi-priv-access-group=wheel` names.

A member of `wheel` may run `avahi-set-host-name <name>`. The name lasts until the daemon
restarts.

## Usage

### Seeing what is on the network

Use `avahi-browse` to see which machines on the network offer which services.

1. List every service on the network, resolved to host and port, and exit when the list is
   complete:

   ```bash
   avahi-browse -art
   ```

2. Narrow it to one service type, for example printers or SMB file servers:

   ```bash
   avahi-browse -rt _ipp._tcp
   avahi-browse -rt _smb._tcp
   ```

### Resolving a .local name

Resolving a name means finding the address behind it. You can ask Avahi yourself, or hand the
name to a program and let the system look it up.

1. Ask Avahi for the address:

   ```bash
   avahi-resolve-host-name -4 printer.local
   ```

   It prints the name and one address, separated by a tab.

   For a machine with several interfaces the address may be one the asker cannot reach. For
   example, asked for its own name, a KDOS machine with libvirt's `default` network started
   answers with `192.168.122.1`, the address of its `virbr0` bridge.

2. Or give the name to any program. `ping printer.local`, `ssh kdos@pi.local` and
   `http://printer.local` in a browser resolve through the C library, dnsmasq and `kdos-mdnsd`
   (see [.local names through DNS](#local-names-through-dns)). Check the path with these two
   commands. The first asks the C library for the name's address, and the second reports whether
   `mdns`, the service that runs `kdos-mdnsd`, is up:

   ```bash
   getent hosts printer.local
   service status mdns
   ```

   Printing has a second route. Every program that connects through libcups, the printing
   library, also asks Avahi itself when the C library cannot answer. Those programs are `cupsd`,
   `lpadmin`, `lpstat`, cups-browsed and System Settings' **Printers** page. The cups port's
   `local-names-through-avahi.patch` adds this, so a printer is added by its `.local` name on a
   machine without NetworkManager too. There, for anything else, use the address
   `avahi-resolve-host-name` prints, or put it in `/etc/hosts`.

### Publishing a service

Publishing a service announces it to the network, so that other machines list it when they
browse.

1. For as long as a command runs, `avahi-publish` advertises a service, here a web server on
   port 8080:

   ```bash
   avahi-publish -s "My web page" _http._tcp 8080
   ```

2. For a permanent one, write a file in
   [`/etc/avahi/services/`]{.idx term="/etc/avahi/services"}. This advertises the SSH server
   that the port leaves unadvertised:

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

   Save it as [`/etc/avahi/services/ssh.service`]{.idx}, then run `sudo service restart avahi`.

3. Advertising a service does not open the firewall for it, so other machines would see the
   service and still fail to connect. Open the service's firewall name too; see
   [Opening a service](../../kdos/02-user-guide/administration.md#opening-a-service).

### Turning it off

If you do not want the machine to announce itself or to look for others, turn the service off.
The first command keeps it from starting at boot, and the second stops the running daemon:

```bash
sudo service disable avahi
sudo service stop avahi
```

With the daemon off:

- Printers and scanners on the network are not discovered.
- Dolphin's network view finds only the machines that answer NetBIOS or WS-Discovery.
- `45_mdns` is skipped at the next boot.
- No program resolves a `.local` name.

UDP 5353 stays accepted by the base firewall rules until you edit `/etc/nftables.conf`.

## Tips

- The name other machines find this one by is the hostname set at boot from `/etc/hostname`,
  followed by `.local`. `hostname` prints it. `pgrep -a avahi` shows the name the daemon holds
  in its process title, as in `avahi-daemon: running [kdos.local]`.
- The daemon announces on every interface with an address. Among them are `lo` and, while
  libvirt's network is started, its `virbr0` bridge. That is why `avahi-browse -rt` lists a
  service of this machine once per interface.
- `avahi-browse -p` prints one record per line, separated by semicolons, for scripts. `-k` shows
  service types by their DNS names rather than translated ones.
- Dolphin's `smb:/` lists file servers from `avahi-browse`'s `_smb._tcp` records, a NetBIOS
  query and a WS-Discovery probe together.

## Troubleshooting

**`avahi-browse` says `Failed to create client object: Daemon not running`.** Check the service.
The first command reports whether the daemon is up, and the second prints what its service
script wrote at boot:

```bash
service status avahi
cat /run/kdos-init.avahi.log
```

`[DOWN] avahi-daemon` with no log at all is a service turned off with `service disable`, which
the boot skips. `service list` shows it as `[DISABLED]`. `sudo service enable avahi` followed by
`sudo service start avahi` brings it back.

**The daemon is restarted every five seconds.** `service status avahi` then reports
`[FAIL] avahi-daemon` with the daemon's exit code and the number of failed starts in a row. Read
the daemon's own messages in the supervisor's log, which only root can read, hence `sudo`:

```bash
sudo tail -n 40 /run/kdos-svc.avahi-daemon.log
```

The daemon exits at once when it cannot claim `org.freedesktop.Avahi` on the system bus. That is
the name other programs call it by, and it needs the bus running to claim it, so check
`service status dbus` first.

**Another machine finds this one as `<hostname>-2.local`.** Another machine on the network already
has that name. The log above records the conflict. Give one of the two machines a different
hostname.

**A printer or file server is missing from every list.** mDNS does not cross a router, so a
machine on another subnet (a separate network behind a router) is never listed; reach it by its
address. A machine that is asleep, or whose own firewall drops UDP 5353, does not answer either.

**`ping name.local` fails.** It prints `ping: name.local: Name does not resolve`, and
`getent hosts name.local` prints nothing after about three seconds. A lookup depends on Avahi,
`kdos-mdnsd` and dnsmasq, so check each step of the path. `drill` in step 3 is a tool that sends
one DNS question and prints the reply:

1. `avahi-resolve-host-name -4 name.local` answers. If it does not, the machine is not on this
   network or not announcing, and nothing below can help.
2. `service status mdns` reports `[ OK ] mdns`. Its log is `/run/kdos-svc.mdns.log`.
3. `drill -p 5380 name.local @127.0.0.1` asks `kdos-mdnsd` directly, and `drill name.local`
   asks dnsmasq. When the first answers and the second does not, dnsmasq has not read
   `/etc/NetworkManager/dnsmasq.d/kdos-mdns.conf`. There are two possible causes:
   NetworkManager is not running with `dns=dnsmasq`, or the network is run by `30_network`'s
   dhcpcd, whose resolver knows nothing of `.local`.

A host whose only IPv6 address is link-local resolves to its IPv4 address alone. A link-local
address works only on the one network link it belongs to, and a DNS record cannot say which
interface a link-local address belongs to.

## Known gaps

- [The list of Windows shares on the network is whatever answered a broadcast](../../kdos/06-reference/known-gaps.md#the-list-of-windows-shares-on-the-network-is-whatever-answered-a-broadcast):
  a Windows machine announces itself with WS-Discovery, not mDNS. Dolphin's `smb:/` sends a
  WS-Discovery probe of its own, but GTK programs' `network://` view lists only what Avahi finds.
  A machine that is asleep or on another subnet is missing from both
- [`.local` names resolve only through NetworkManager's dnsmasq](../../kdos/06-reference/known-gaps.md#local-names-resolve-only-through-networkmanagers-dnsmasq):
  on the dhcpcd fallback you give `ping`, `ssh` and the rest an address instead of a name

## See also

- [Services](../../kdos/02-user-guide/administration.md#services): where `45_avahi` and `45_mdns`
  sit in the boot order
- [kdos-mdnsd](../../kdos/04-programs/daemons.md#kdos-mdnsd): the DNS bridge to this daemon
- [The firewall](../../kdos/02-user-guide/administration.md#the-firewall): the base rules, which accept UDP 5353
- [File sharing](file-sharing.md), [Printing and scanning](printing-and-scanning.md),
  [Firewall](firewall.md), [SSH server](ssh-server.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 420.* Previous: [419. File sharing](file-sharing.md) · [Contents](../README.md) · Next: [421. udev and device groups](udev-and-device-groups.md)
