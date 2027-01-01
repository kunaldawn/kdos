## About
NetworkManager is the daemon, a background program, that brings network links up and keeps them
up. It handles Ethernet, Wi-Fi through `wpa_supplicant`, mobile broadband through ModemManager,
PPPoE and serial modems through `pppd`, Bluetooth tethering, VPNs and a shared hotspot.

The package also installs `nmcli`, `nmtui` and `libnm`. `libnm` is the client library that
[networkmanager-qt](#port-networkmanager-qt) and the OpenVPN plugin
[networkmanager-openvpn](#port-networkmanager-openvpn) build on. Plasma's network applet,
[plasma-nm](#port-plasma-nm), drives NetworkManager through networkmanager-qt.
`/etc/init.d/42_networkmanager.sh` starts it under the supervisor with `--no-daemon`, after polkit
and ModemManager.

What sets the KDOS build apart is what is missing around it. There is no systemd, so the build
names no unit directory and no journal. Logins are tracked by [elogind](#port-elogind), which
NetworkManager asks which users have a session and when the machine is about to suspend. Every
helper program it runs (`dnsmasq`, `pppd`, `dhcpcd`, `nft`, `resolvconf`, `modprobe`) is
named by absolute path at configure time, so the paths compiled into the binary are the ones the
image installs.

`build.sh` adds three files of its own:

- `/usr/lib/NetworkManager/conf.d/10-kdos-dns.conf` sets `dns=dnsmasq`. NetworkManager then starts
  a caching [dnsmasq](#port-dnsmasq) on `127.0.0.1` and `::1` and feeds it each connection's
  servers.
  [Networking](../../../../docs/kdos/02-user-guide/administration.md#networking)
  describes the result.
- `20-kdos-connectivity.conf` names KDE's check, `http://networkcheck.kde.org/`, which answers
  `OK`, every 300 seconds, with `enabled=false`. On an installed system nothing is fetched until a
  person turns the check on, on the Welcome tour's Privacy page. On the live medium
  `/etc/init.d/04_live-root.sh` turns it on, with `/run/NetworkManager/conf.d/30-kdos-live.conf`.
  The Welcome page sets NetworkManager's D-Bus property
  `ConnectivityCheckEnabled`, which polkit's
  `org.freedesktop.NetworkManager.enable-disable-connectivity-check` allows the active session to
  do. NetworkManager keeps the choice in `/var/lib/NetworkManager/NetworkManager-intern.conf`,
  which outranks both files. With the check on, a network that answers with a sign-in page is
  reported as a captive portal and Plasma's network applet offers to open it.
- `nmtui.desktop` gives `nmtui` a menu entry under its own name, described as *Network connections
  in a terminal* and run in one. Its categories are `Network;ConsoleOnly;` and not `Settings`. It
  therefore sits beside the network applications rather than among the settings pages, and a
  search for *network* lists System Settings' Wi-Fi & Networking page and it as two plainly
  different things.

## Flags
- `--libexecdir=/usr/lib` — Put the helper programs NetworkManager runs itself (`nm-dhcp-helper`,
  `nm-dispatcher`, `nm-daemon-helper` and the rest) in `/usr/lib` rather than `/usr/libexec`.
- `-Dintrospection=false` — Build no GObject introspection data for `libnm`. That data describes
  a library so that other programming languages can call it, so without it no language binding
  can load `libnm` through GObject introspection. The Vala bindings and the API documentation are
  made from that data, so they cannot be built either.
- `-Ddocs=false` — Build no API reference for `libnm`. Upstream refuses `-Ddocs=true` without
  introspection.
- `-Dman=true` — Install the manual pages: `NetworkManager(8)`, `NetworkManager.conf(5)`,
  `nmcli(1)`, `nmtui(1)` and the settings references. The release tarball carries them already
  built.
- `-Dvapi=false` — Build no Vala bindings. They are generated from the introspection data, which
  this build does not make.
- `-Dtests=no` — Build none of upstream's test programs.
- `-Dsystemd_journal=false` — Log without `libsystemd`'s journal API. KDOS has no systemd
  ([No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)),
  and upstream's default needs it.
- `-Dsystemdsystemunitdir=no`, `-Dsystemdsystemgeneratordir=no` — Install no systemd unit files
  and no generator. Left empty, each is looked up through systemd's pkg-config file, and the
  configure step stops when that file is missing.
- `-Dsession_tracking=elogind` — Track logins through [elogind](#port-elogind)'s `libelogind`
  (upstream's choices are `systemd`, `elogind` and `no`). NetworkManager then knows which users
  have a session. This matters for a profile that names an owner in its `permissions` list (a
  `user:` profile, which Plasma's network applet creates for a connection marked as not shared
  with other users). With tracking, such a profile is visible to that user and connects on its
  own while they are logged in. Without a tracker every user counts as having no session, and
  such a profile is invisible and never connects.
- `-Dsession_tracking_consolekit=false` — Build no ConsoleKit session tracker beside elogind's.
  ConsoleKit is not in the tree, and with it on NetworkManager would watch ConsoleKit's database
  for sessions that never appear.
- `-Dpolkit=true` — Ask polkit, the service that decides whether a user may do a privileged
  thing, before every privileged request a client makes. The actions `wheel` is granted, and those
  it is not, are listed in
  [polkit and the authentication agent](../../../../docs/kdos/03-architecture/security-model.md#polkit-and-the-authentication-agent).
- `-Dpolkit_agent_helper_1=/usr/lib/polkit-1/polkit-agent-helper-1` — The setuid helper `nmcli`
  runs when it acts as a polkit authentication agent itself (`nmcli agent polkit`). The path is
  where the [polkit](#port-polkit) port installs it, compiled in rather than searched for.
- `-Dsuspend_resume=elogind` — Listen for elogind's `PrepareForSleep` signal and take a delay
  inhibitor, which holds the suspend back for a moment. NetworkManager then takes its devices down
  before the machine sleeps and brings them back after it wakes, whatever started the suspend:
  the lid, the power menu or `loginctl`. Nothing else may call NetworkManager's `Sleep()` around a
  suspend, or it sleeps and wakes twice.
- `-Dmodem_manager=true` — Drive mobile broadband modems through
  [modemmanager](#port-modemmanager)'s D-Bus interface, with
  [mobile-broadband-provider-info](#port-mobile-broadband-provider-info) for a carrier's APN.
- `-Dofono=false` — Build no oFono modem support, which upstream marks experimental. oFono is not
  in the tree.
- `-Dbluez5_dun=true` — Support Bluetooth dial-up networking through a phone, built against
  [bluez](#port-bluez)'s headers.
- `-Dteamdctl=false` — Build no support for team devices. It needs `libteamdctl`, which is not in
  the tree.
- `-Dovs=false` — Build no Open vSwitch support. Open vSwitch is not in the tree.
- `-Dclat=true` — Build CLAT (464XLAT), which lets an IPv4-only program reach the IPv4 internet
  over an IPv6-only network through that network's NAT64 gateway. It is a BPF program, a small
  program loaded into the kernel, built with [libbpf](#port-libbpf) and
  [bpftool](#port-bpftool). It is off in every connection until its `ipv4.clat` property, or an
  `ipv4.clat` default in `NetworkManager.conf`, turns it on.
- `-Dbpf-compiler=clang` — Compile that BPF program with `clang -target bpf`. Upstream's other
  choice is a `bpf-gcc` cross compiler, which is not in the tree. [clang](#port-clang) is a
  dependency of this port for this one program.
- `-Dppp=true`, `-Dpppd=/usr/sbin/pppd` — Build the PPP plugin, which carries PPPoE and serial
  modem connections, and name where [ppp](#port-ppp) installs `pppd`.
- `-Dconcheck=true` — Build connectivity checking, which fetches a known URL over
  [curl](#port-curl) to tell a working link from a captive portal. It runs only when a
  `[connectivity]` section names a `uri` and the check is enabled. `20-kdos-connectivity.conf`
  names the uri and leaves the check off, and a live boot turns it on.
- `-Dnm_cloud_setup=false` — Build no `nm-cloud-setup`, the tool that configures networking from
  a cloud provider's metadata service.
- `-Dfirewalld_zone=false` — Install no firewalld zone for shared connections. firewalld is not in
  the tree. The firewall is nftables, and `/etc/nftables.conf` opens what a hotspot needs.
- `-Difupdown=false` — Build no plugin that reads Debian's `/etc/network/interfaces`. Left at
  `auto`, upstream turns it on when `/etc/debian_version` exists on the build machine.
- `-Dnmcli=true`, `-Dnmtui=true` — Build the command line client and the text interface. `nmtui`
  draws with [newt](#port-newt).
- `-Dreadline=libreadline` — Link `nmcli`'s interactive editor with GNU [readline](#port-readline),
  and stop the configure step if it is missing, rather than falling back to libedit.
- `-Dwifi=true` — Build Wi-Fi support, with [wpa_supplicant](#port-wpa_supplicant) as the
  back end.
- `-Diptables=/usr/sbin/iptables`, `-Dip6tables=/usr/sbin/ip6tables`, `-Dnft=/usr/sbin/nft` —
  The firewall commands NetworkManager runs to install a shared connection's NAT, the address
  translation that lets the machines behind it reach the network. They are named by the paths the
  image installs them at.
- `-Ddhcpcd=/usr/sbin/dhcpcd` — Build support for [dhcpcd](#port-dhcpcd) as an alternative DHCP
  client (`main.dhcp=dhcpcd`), at this path. The default stays the internal client.
- `-Ddnsmasq=/usr/sbin/dnsmasq` — The `dnsmasq` NetworkManager starts, both as the local caching
  resolver that `10-kdos-dns.conf` asks for and as the DHCP and DNS server of a shared hotspot.
  Left empty and not found at configure time, upstream compiles in no path at all.
- `-Dmodprobe=/usr/sbin/modprobe` — The `modprobe` NetworkManager runs to load a kernel module
  before it needs one, such as `ppp_generic` or the netfilter modules a shared connection uses.
- `-Dresolvconf=/usr/sbin/resolvconf` — Write `/etc/resolv.conf`, the file that lists the name
  servers, through [openresolv](#port-openresolv)'s `resolvconf`. `resolvconf` is the one writer of
  that file on KDOS, so NetworkManager, `dhcpcd` and `wg-quick` never overwrite each other's
  entries.
- `-Dnetconfig=no` — Build no support for SUSE's `netconfig`, the other resolv.conf manager
  upstream knows.
- `-Diwd=false` — Build no iwd Wi-Fi back end. iwd is not in the tree.
- `-Dlibpsl=true` — Link [libpsl](#port-libpsl), the public suffix list. When the host name is a
  full domain name, NetworkManager adds its domain part to the DNS search list. libpsl keeps it
  from adding a public suffix such as `co.uk` there; without it every domain counts as private.
- `-Dnbft=false` — Build no NBFT support, which reads the firmware's table for an NVMe-over-TCP
  boot disk and configures its network. It lives in `nm-initrd-generator`, which nothing in the
  KDOS boot path runs, and with it on the configure step needs [libnvme](#port-libnvme).
- `-Dconfig_dhcp_default=internal` — Make NetworkManager's built-in DHCP client the default. A
  second client on the same link would take a second lease, so `/etc/init.d/30_network.sh` keeps
  `dhcpcd` down while NetworkManager runs; see
  [One DHCP client on the link](../../../../docs/kdos/03-architecture/boot-and-init.md#one-dhcp-client-on-the-link).
- `-Dconfig_logging_backend_default=syslog` — Log to syslog by default, where KDOS's logs are
  kept. It is also what upstream picks when the journal is off.
- `-Dcrypto=gnutls` — Read certificates and private keys (for 802.1X profiles) with
  [gnutls](#port-gnutls) instead of upstream's default, NSS.
- `-Dqt=false` — Build none of upstream's Qt example programs.
- `-Dselinux=false` — Build without SELinux labelling, which needs `libselinux`. KDOS has no
  SELinux.
- `-Dlibaudit=no` — Send no records to the Linux audit daemon, which is not in the tree. Each
  audited operation is still logged by NetworkManager itself, at `info` level in its `AUDIT`
  logging domain.

## Notes

A wired card whose cable message was lost connects up to six seconds late, and the log then has
`carrier: the kernel has a link that no event reported`. `testing/netcheck.sh carrier` loses the
message on purpose; without `carrier-resync.patch` the card stays *unavailable*.

[Encrypted DNS](../../../../docs/kdos/02-user-guide/administration.md#encrypted-dns) is built on
`dnsmasq-prefer-global.patch`. Without it a global `*` server replaces every connection's DNS, a
VPN's own domains included. A network's own domains are kept only when they have no public suffix,
because a network could otherwise claim `com` and read what encrypted DNS is there to hide.
`testing/netcheck.sh dns` asks for each kind of name.

`dhcpcd` and NetworkManager must not both run, because two DHCP clients on one link would each
take a lease. `/etc/init.d/30_network.sh` (see
[Services](../../../../docs/kfs/16-wiki/services.md)) stands down when
`/usr/sbin/NetworkManager` is executable and `/etc/service.disabled/networkmanager` is absent, and
the marker alone keeps NetworkManager off.

With systemd off, the build installs no D-Bus activation file for
`org.freedesktop.NetworkManager`, the file that would let the system bus start NetworkManager
when something calls that name. The image adds none either, so the system bus never starts
NetworkManager. A call plasma-nm makes while the name has no owner is refused rather than
answered by a second, unsupervised NetworkManager; see
[`/etc/service.disabled/<name>`](../../../../docs/kdos/06-reference/configuration.md#etcservicedisabledname).

ModemManager has to be on the bus first. `42_modemmanager.sh` sorts before
`42_networkmanager.sh` and returns once ModemManager holds its name. The order matters because
NetworkManager's WWAN and Bluetooth DUN devices are ModemManager's modems, and NetworkManager
calls the name as it starts. The call can start nothing, because the modemmanager port deletes
the activation file its build installs; see
[How polkit and ModemManager are started](../../../../docs/kdos/03-architecture/security-model.md#how-polkit-and-modemmanager-are-started).

A file of the same name in `/etc/NetworkManager/conf.d` overrides `10-kdos-dns.conf`. That is
how a machine opts out of the local resolver without editing a packaged file.
