# VPN

This page is for anyone who needs to connect a KDOS machine to a [VPN]{.idx} (virtual private
network). A VPN carries your network traffic through an encrypted connection, called a tunnel, to
another network such as your employer's or a VPN provider's.

KDOS can join these kinds of VPN:

- [OpenVPN]{.idx}
- [WireGuard]{.idx}
- the corporate VPNs that [`openconnect`]{.idx} speaks: AnyConnect, GlobalProtect, Fortinet,
  Pulse, F5 and Array
- Cisco IPsec, through [`vpnc`]{.idx}

NetworkManager, the service that looks after the machine's network connections, manages each of
them, and the network applet in the system tray lists them. `wg-quick`, `openconnect` and `vpnc`
also run from a terminal.

The page gives the files each one reads, how to bring a tunnel up and down, and where its name
servers go. A name server is the server that turns a name such as `vpn.example.com` into a network
address.

## Installation

You have nothing to install. Every [port](../17-appendices/glossary.md#port) here is part of the
base system, so the live medium and every installation have them:

| Port | Provides |
|---|---|
| [openvpn](#port-openvpn) | [`openvpn`]{.idx}, the OpenVPN client and server |
| [networkmanager-openvpn](#port-networkmanager-openvpn) | NetworkManager's OpenVPN plugin: `nmcli connection import type openvpn`, and the service that runs `openvpn` for a profile |
| [wireguard-tools](#port-wireguard-tools) | `wg` and [`wg-quick`]{.idx} |
| [openconnect](#port-openconnect) | `openconnect`, the client for AnyConnect, GlobalProtect, Fortinet, Pulse, F5 and Array |
| [networkmanager-openconnect](#port-networkmanager-openconnect) | NetworkManager's OpenConnect plugin: the service that runs `openconnect` for a profile |
| [vpnc](#port-vpnc) | `vpnc`, the client for Cisco IPsec (EasyVPN) concentrators (the gateways that many VPN clients connect to), and `pcf2vpnc` |
| [networkmanager-vpnc](#port-networkmanager-vpnc) | NetworkManager's vpnc plugin: the service that runs `vpnc` for a profile |
| [vpnc-script](#port-vpnc-script) | The script `openconnect` and `vpnc` run to give a tunnel its routes and name servers |

WireGuard support in NetworkManager is part of the [networkmanager](#port-networkmanager) port
itself and needs no plugin.

The kernel side is two modules of the [linux](#port-linux) port. A module is a part of the kernel
that can be loaded while the system is running:

- `wireguard` is loaded when the first WireGuard device is created.
- `tun` is the device that OpenVPN, `openconnect` and `vpnc` use.
  `/etc/modules-load.d/kdos-containers.conf` loads it at every boot.

No VPN has a service script, the kind of script that starts a program at boot. A NetworkManager
profile comes up when you start it, and `wg-quick`, `openconnect` and `vpnc` run when you run
them. [Starting a tunnel on its own](#starting-a-tunnel-on-its-own) covers bringing one up without
being asked.

## Configuration

This section explains how each VPN client is built and set up on KDOS, and which files it reads.
To connect, you can go straight to [Usage](#usage).

### The OpenVPN plugin

<!-- kfs:include ports/core/network/networkmanager-openvpn/postinstall.sh lines=22-34 pin=1e036feb972f -->

The package's `postinstall.sh`, the script that runs after the package is installed, creates the
`nm-openvpn` account and its chroot directory. A chroot directory is one a program is confined to,
so that the program sees it as the top of the file system.

NetworkManager's OpenVPN service runs `openvpn` as that account. It confines `openvpn` to that
directory only when the directory and its `tmp` exist and the account can write both. Otherwise
`openvpn` runs unconfined. When the account is missing, the service refuses every connection.

The plugin is built with `--without-gnome`, so it has no GNOME dialog of its own. When a
connection needs a password or a one-time code, the session's secret agent asks for it. A secret
agent is the program in your session that NetworkManager turns to for passwords. On KDOS it
belongs to plasma-nm, Plasma's network applet (see
[The system tray](../../kdos/04-programs/plasma-shell.md#the-system-tray)).

<!-- kfs:include ports/core/network/openvpn/build.sh lines=12-20 pin=4917d9bd938a -->

`--disable-pkcs11` leaves out PKCS#11, the interface through which a program uses a smart card or
a hardware token. A certificate on a smart card or a hardware token therefore cannot authenticate
an OpenVPN connection. Certificates and keys kept in files, and passwords, are not affected.

### The OpenConnect and vpnc plugins

Both are built service-only (`--without-gnome`), like the OpenVPN plugin. The profile editors are
plasma-nm's, and so is every question a connection asks:

- An OpenConnect login opens in plasma-nm's OpenConnect window, whether it is a gateway's form or
  its single sign-on page. A gateway is the VPN server you connect to, and single sign-on is a
  login on your organisation's own web page. The window renders the page with Qt WebEngine.
- A vpnc profile's group and user passwords are asked for by plasma-nm's secret agent.

The OpenConnect package's `postinstall.sh` creates the `nm-openconnect` account. The service makes
that account the owner of the tunnel device and runs `openconnect` as it. Without the account,
`openconnect` runs as root.

Each plugin hands its client a helper of its own in place of `vpnc-script`. The helper passes the
tunnel's addresses, routes and name servers to NetworkManager. The vpnc plugin runs
`/usr/sbin/vpnc`.

### WireGuard

<!-- kfs:include ports/core/network/wireguard-tools/build.sh lines=12-15 pin=b03f36207363 -->

`wg-quick <name>` reads `/etc/wireguard/<name>.conf`. KDOS ships no such file. The one your VPN
provider gives you goes there, owned by root with mode 600, since it holds the private key. Mode
600 means that only the file's owner can read or write it. The format is in `wg-quick(8)` and
`wg(8)`.

A WireGuard profile made in NetworkManager lives in `/etc/NetworkManager/system-connections/` like
every other profile.

### openconnect and its script

<!-- kfs:include ports/core/network/openconnect/build.sh lines=12-25 pin=8171dfb4e6fc -->

Three of these flags are explained here:

- `--with-vpnc-script` compiles in the path of the script `openconnect` runs on every connect and
  disconnect.
- `--without-stoken` leaves out RSA SecurID software tokens (`--token-mode=rsa`), and
  `openconnect --help` says so under `--token-secret`. The TOTP, HOTP and YubiKey OATH token modes
  are there, and the *Features present* line at the top of the help lists them.
- `--with-external-browser` names the program a single sign-on login opens.

[`vpnc-script`]{.idx} picks the first resolver manager it finds. A resolver manager is the program
that keeps the list of name servers the machine asks. On KDOS `/sbin` is a link to `/usr/sbin`,
so the test below finds openresolv's [`resolvconf`]{.idx}:

<!-- kfs:include ports/core/network/vpnc-script/vpnc-script lines=199-203 pin=e0ce40eebcf8 -->

and the tunnel's servers are handed to it under the tunnel's interface name, and taken back on
disconnect:

<!-- kfs:include ports/core/network/vpnc-script/vpnc-script lines=814-829 pin=4d927636d216 -->

The script also sources every file in `/etc/vpnc/<hook>.d/` (such as `connect.d` and
`disconnect.d`) when that directory exists, which means it runs each file's commands as part of
itself. None is shipped. `vpnc` run from a terminal uses the same script, whose path is compiled
into it.

## Usage

The first five sections below are each one way to connect. Pick the one that matches your VPN and
whether you prefer the network applet or a terminal. The sections after them cover starting a
tunnel without being asked, the firewall rule a WireGuard server needs, and the live medium.

### An OpenVPN profile

1. Import the `.ovpn` file your provider gave you. The profile takes the file's name, without
   `.ovpn`:

   ```bash
   nmcli connection import type openvpn file ~/client.ovpn
   ```

2. Bring it up. In the network applet the profile is a row of its own: click **Connect**. From a
   terminal:

   ```bash
   nmcli --ask connection up client
   ```

   `--ask` asks for a password on the terminal. What happens without it depends on who runs the
   command:

   - Run as the desktop user, `nmcli` prints *A password is required to connect to 'client'* and
     the question goes to the session's secret agent, which opens a dialog for it.
   - Run as root, the request reaches no agent and fails with *No valid secrets*.

3. Take it down with **Disconnect** on the same row, or `nmcli connection down client`.

### A WireGuard tunnel through NetworkManager

1. Name the configuration file after the interface the tunnel should have, followed by `.conf`,
   and import it. An interface is the network device the kernel creates for the tunnel, here
   `wg0`. NetworkManager refuses a file whose name is not a valid interface name (one of more
   than fifteen characters, for example) with *The name of the WireGuard config must be a valid
   interface name followed by ".conf".*:

   ```bash
   nmcli connection import type wireguard file ~/wg0.conf
   ```

   The import saves the profile with `connection.autoconnect yes`, and the tunnel comes up at
   once and at every later start of NetworkManager. To bring it up only when asked, turn that off:
   `nmcli connection modify wg0 connection.autoconnect no`.

2. Bring it up and down: its row in the network applet, or `nmcli connection up wg0` and
   `nmcli connection down wg0`.

The `DNS=` servers of the file go to NetworkManager's local resolver. Which names the resolver
asks them about depends on the file:

- When the file names no search domain (a domain name on the `DNS=` line, beside the server
  addresses), the import adds the wildcard domain `~` to the profile, so the resolver asks the
  tunnel's servers about every name.
- With domains named, it asks them about those.

See [DNS](dns.md).

### A WireGuard tunnel with `wg-quick`

`wg-quick` brings a WireGuard tunnel up from a terminal, without NetworkManager.

1. Put the file at [`/etc/wireguard/wg0.conf`]{.idx}, owned by root and mode 600. The command
   copies it there with that mode, and needs `sudo` because writing under `/etc` takes root:

   ```bash
   sudo install -m 600 ~/wg0.conf /etc/wireguard/wg0.conf
   ```

2. Bring the tunnel up, look at it, and take it down:

   ```bash
   sudo wg-quick up wg0
   sudo wg show
   sudo wg-quick down wg0
   ```

A `DNS=` line is handed to `resolvconf` as the tunnel's only servers (`resolvconf -a wg0 -m 0
-x`). While the tunnel is up, `/etc/resolv.conf` names them alone and every name is asked of
them. `wg-quick down` removes them, and the file names the servers it named before.

`nmcli device status` lists the tunnel as `connected (externally)`, and the network applet shows
it as a WireGuard row. NetworkManager reports the tunnel and does not manage it, so take it down
with `wg-quick down`.

### A corporate VPN in the network applet

1. Open **System Settings → Wi-Fi & Internet**, press **+**, and pick the VPN type. For a gateway
   that `openconnect` speaks to, pick one of the types whose name ends in *(openconnect)*, by the
   protocol your gateway speaks. For an IPsec concentrator, pick *Cisco Compatible VPN (vpnc)*. A
   Cisco `.pcf` profile is imported from the same list.
2. Give the gateway's address (and, for vpnc, the group name and the group password), and save.
3. Connect from the profile's row in the network applet. For OpenConnect a window opens with the
   gateway's login, its own form or its single sign-on page, and the tunnel comes up when it is
   done. For vpnc the passwords the profile does not keep are asked for in a dialog.

From a terminal, `nmcli connection add type vpn vpn-type openconnect con-name work vpn.data
"gateway=vpn.example.com,protocol=gp"` makes the same OpenConnect profile, and
`nmcli --ask connection up work` logs in on the terminal.

### A corporate VPN with `openconnect`

`openconnect` connects from a terminal, without a NetworkManager profile.

1. Connect, naming the protocol unless it is AnyConnect, the default:

   ```bash
   sudo openconnect --protocol=gp vpn.example.com
   ```

   The protocol names are `anyconnect`, `nc`, `pulse`, `gp` (GlobalProtect), `f5`, `fortinet`
   and `array`. `openconnect` asks for the user name, the password and any code on the terminal.

2. Leave it running for as long as the tunnel should stay up. `Ctrl+C` disconnects, and
   `vpnc-script` removes the routes and the servers it added.

`openconnect` runs as root because it creates the tunnel device itself, which is why the command
starts with `sudo`.

### Starting a tunnel on its own

You can have a tunnel come up without starting it yourself. How depends on the kind of profile.

A WireGuard profile in NetworkManager is an ordinary connection, and an imported one comes up
whenever NetworkManager starts, because the import sets `connection.autoconnect yes`; see
[A WireGuard tunnel through NetworkManager](#a-wireguard-tunnel-through-networkmanager).

NetworkManager does not bring up a VPN profile such as an OpenVPN one on its own, although the
import also saves it with `connection.autoconnect yes`. Instead, name it as a secondary of the
connection it should ride on, and it comes up each time that connection does:

```bash
nmcli connection modify "<Wi-Fi or wired profile>" +connection.secondaries "<OpenVPN profile>"
```

`nmcli` splits the value at spaces and commas and turns each name into the profile's UUID, its
unique identifier. A VPN profile whose name has a space in it is therefore given by its UUID,
which `nmcli connection show` prints. Only a VPN profile can be a secondary; `nmcli` refuses a
WireGuard one.

### Opening a port for a WireGuard server

This section matters only when other WireGuard peers, the machines at the far end of a tunnel,
connect to your machine. Such a machine has to accept their UDP port, and none of the firewall's
names, the services it can open by name, opens it.

Put a rule for the port the configuration's `ListenPort =` names in a `.nft` file of your own
under `/etc/nftables.d`, such as `/etc/nftables.d/60-wireguard.nft` for port 51820:

```text
table inet filter {
    chain input {
        udp dport 51820 accept
    }
}
```

Check it with `sudo nft -c -f /etc/nftables.conf` and apply it with `sudo service start nftables`,
as [Adding a rule of your own](firewall.md#adding-a-rule-of-your-own) describes.

A client needs no rule: replies to a tunnel this machine opened are accepted.

### On the live medium and on an installed system

The two behave the same. On the live medium an imported profile and a file under
[`/etc/wireguard`]{.idx} last until the next reboot unless the medium has a
[persistence store](live-persistence.md). The installer copies both to the disk with the rest of
the live tree.

## Tips

- `nmcli connection show --active` lists the tunnels that are up, with their device names.
- `sudo wg show` reports each WireGuard peer's last handshake and the bytes sent each way. Look
  there first when a tunnel is up and nothing passes.
- `openconnect -b` continues in the background after it has started, which frees the terminal.

## Troubleshooting

**An OpenVPN profile fails as soon as it starts.**
`grep '^nm-openvpn:' /etc/passwd` should print the account. If it does not, create it as the
package's `postinstall.sh` does, shown under [The OpenVPN plugin](#the-openvpn-plugin):

```bash
sudo groupadd -r nm-openvpn
sudo useradd -r -g nm-openvpn -d /var/lib/openvpn/chroot -s /sbin/nologin nm-openvpn
```

`openvpn` itself logs to the system log under the name `nm-openvpn`. To read its lines, run
`sudo grep nm-openvpn /var/log/messages`.

**A VPN profile fails without asking for a password.**
The question went to a secret agent and none answered. In a session the agent is plasma-nm's
kded module, a part of KDE's background service; from a terminal, use
`nmcli --ask connection up <profile>`.

**`nmcli connection import` says "failed to load VPN plugin".**
The whole message names the type, as in *Error: failed to load VPN plugin: unknown VPN plugin
"org.freedesktop.NetworkManager.l2tp".* The VPN types with a NetworkManager plugin here are
`openvpn`, `openconnect` and `vpnc`, each with its file in `/usr/lib/NetworkManager/VPN/`;
`wireguard` needs none. Another type, L2TP, PPTP, SSTP, strongSwan or Libreswan among them, has
an editor in plasma-nm and no plugin to run it.

**An OpenConnect profile fails right after the login window closes.**
`sudo grep nm-openconnect /var/log/messages` shows the service's lines, and `openconnect`'s own
reason. `grep '^nm-openconnect:' /etc/passwd` should print the account its `postinstall.sh`
creates. Without the account the connection still comes up, with `openconnect` running as root.

**The tunnel is up and names do not resolve.**
`resolvconf -l` shows whether the tunnel's servers reached `resolvconf`. For a NetworkManager
profile, `nmcli -f IP4.DNS,IP4.DOMAIN device show <tunnel>` shows what the local resolver was
given. See [DNS](dns.md).

**`wg-quick up` prints `signature mismatch: /etc/resolv.conf` and takes the tunnel down.**
`/etc/resolv.conf` does not start with `# Generated by resolvconf`, so `resolvconf` refused the
tunnel's servers and `wg-quick` undid everything it had done. `sudo resolvconf -u` rewrites the
file with the signature; see [DNS](dns.md#etcresolvconf). The refused entry stays listed in
`resolvconf -i` until `sudo resolvconf -d <tunnel>` removes it.

**`wg-quick up` stops at its `ip link add` line.**
The kernel could not create the WireGuard device, which usually means the `wireguard` module did
not load. `sudo modprobe wireguard` loads it, or prints the reason it cannot.

## Known gaps

- [Features whose library has no port](../../kdos/06-reference/known-gaps.md#features-whose-library-has-no-port):
  the `glib-networking`/`openconnect` row (no PAC proxy configuration)

## See also

- [Networking](../../kdos/02-user-guide/administration.md#networking): VPNs, and DNS split by
  connection
- [The system tray](../../kdos/04-programs/plasma-shell.md#the-system-tray): the networks applet,
  where VPN and WireGuard profiles are listed
- [The firewall](../../kdos/02-user-guide/administration.md#the-firewall)
- [NetworkManager](networkmanager.md), [DNS](dns.md)
- [Firewall](firewall.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 416.* Previous: [415. DNS](dns.md) · [Contents](../README.md) · Next: [417. Mobile broadband](mobile-broadband.md)
