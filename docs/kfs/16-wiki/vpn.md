# VPN

This page connects the machine to a [VPN]{.idx}: [OpenVPN]{.idx}, [WireGuard]{.idx}, the company VPNs that
[`openconnect`]{.idx} speaks (AnyConnect, GlobalProtect, Fortinet, Pulse, F5 and Array), and Cisco IPsec
through [`vpnc`]{.idx}.

## Installation

Everything is on every image:

| VPN | Port | In NetworkManager through |
|---|---|---|
| WireGuard, with `wg` and [`wg-quick`]{.idx} | [wireguard-tools](#port-wireguard-tools) | [networkmanager](#port-networkmanager) itself |
| OpenVPN | [openvpn](#port-openvpn) | [networkmanager-openvpn](#port-networkmanager-openvpn) |
| AnyConnect and its like | [openconnect](#port-openconnect) | [networkmanager-openconnect](#port-networkmanager-openconnect) |
| Cisco IPsec | [vpnc](#port-vpnc) | [networkmanager-vpnc](#port-networkmanager-vpnc) |

L2TP, PPTP, SSTP, strongSwan and Libreswan appear in System Settings' list and cannot connect, because
nothing here runs them.

## Configuration

| File | Used by |
|---|---|
| `/etc/NetworkManager/system-connections/` | Every VPN profile made in NetworkManager |
| `/etc/wireguard/<name>.conf` | `wg-quick`. It holds a private key, so keep it root's, mode 600. The format is in `wg-quick(8)` and `wg(8)` |
| `/etc/vpnc/connect.d/`, `/etc/vpnc/disconnect.d/` | Your own scripts, run by [`vpnc-script`]{.idx} when `openconnect` or `vpnc` connects or disconnects in a terminal |

Two things are left out of the builds:

- OpenVPN cannot use a certificate on a smart card or a hardware token. Certificates in files work.
- `openconnect` cannot use RSA SecurID software tokens. TOTP, HOTP and YubiKey OATH codes work.

## Usage

### An OpenVPN profile

Import the file your provider gave you. The profile takes the file's name:

```bash
nmcli connection import type openvpn file ~/client.ovpn
nmcli --ask connection up client
nmcli connection down client
```

`--ask` asks for a password in the terminal. In the network applet, the profile has a row with **Connect**
and **Disconnect**.

### A WireGuard tunnel through NetworkManager

```bash
nmcli connection import type wireguard file ~/wg0.conf
nmcli connection down wg0
nmcli connection up wg0
```

The file's name must be a valid interface name of at most fifteen characters, followed by `.conf`. The tunnel
comes up at once, and again at every start. To start it only by hand:

```bash
nmcli connection modify wg0 connection.autoconnect no
```

If the file's `DNS=` line names search domains, the tunnel's servers are asked about those names only.
Otherwise they are asked about every name.

### A WireGuard tunnel with `wg-quick`

Without NetworkManager, install the file and bring the tunnel up:

```bash
sudo install -m 600 ~/wg0.conf /etc/wireguard/wg0.conf
sudo wg-quick up wg0
sudo wg show
sudo wg-quick down wg0
```

With a `DNS=` line, its servers answer every name while the tunnel is up. The network applet lists the tunnel
but does not manage it; take it down with `wg-quick down`.

### A corporate VPN in the network applet

1. Open System Settings → **Wi-Fi & Internet** → **Wi-Fi & Networking** and press **+**. Pick the type
   ending in *(openconnect)* for your gateway's protocol, or *Cisco Compatible VPN (vpnc)*. A Cisco
   `.pcf` file is imported from the same list.
2. Type the gateway's address, and for vpnc the group name and password. Save.
3. Connect from the applet. OpenConnect opens a window with the gateway's own sign-in page.

In a terminal:

```bash
nmcli connection add type vpn vpn-type openconnect con-name work \
    vpn.data "gateway=vpn.example.com,protocol=gp"
nmcli --ask connection up work
```

### A corporate VPN with `openconnect`

```bash
sudo openconnect --protocol=gp vpn.example.com
```

The protocols are `anyconnect` (the default), `nc`, `pulse`, `gp`, `f5`, `fortinet` and `array`. The tunnel
lasts while the command runs; `Ctrl+C` disconnects. `-b` puts it in the background once connected.

### Starting a tunnel on its own

A WireGuard profile starts by itself. An OpenVPN, OpenConnect or vpnc profile does not, even with
`connection.autoconnect yes`. Tie it to the network it should follow:

```bash
nmcli connection modify "<Wi-Fi or wired profile>" +connection.secondaries "<VPN profile>"
```

If the VPN profile's name has a space in it, give its UUID from `nmcli connection show`.

### Opening a port for a WireGuard server

A machine that other peers connect to must let their UDP port in. Write
`/etc/nftables.d/60-wireguard.nft` with the port from `ListenPort =`:

```text
table inet filter {
    chain input {
        udp dport 51820 accept
    }
}
```

Then check and load it:

```bash
sudo nft -c -f /etc/nftables.conf
sudo service start nftables
```

A machine that only connects outwards needs no rule.

### On the live medium

Profiles and files in [`/etc/wireguard`]{.idx} are lost at power-off unless the medium has a
[persistence store](live-persistence.md). The installer copies them to the disk.

## Tips

- `nmcli connection show --active` lists the tunnels that are up.
- `sudo wg show` prints each peer's last handshake. Look there first when a tunnel is up and nothing passes.

## Troubleshooting

**An OpenVPN or OpenConnect profile fails as it starts.** Read the reason:

```bash
sudo grep -E 'nm-openvpn|nm-openconnect' /var/log/messages
```

OpenVPN also needs its own account. If `grep '^nm-openvpn:' /etc/passwd` prints nothing, make it:

```bash
sudo groupadd -r nm-openvpn
sudo useradd -r -g nm-openvpn -d /var/lib/openvpn/chroot -s /sbin/nologin nm-openvpn
```

**A profile fails with *No valid secrets*.** Nothing could ask for the password, as on a text console or as
root. Use `nmcli --ask connection up <profile>`.

**The tunnel is up and names do not resolve.** See which servers it gave, then read
[DNS](dns.md#troubleshooting):

```bash
resolvconf -l
nmcli -f IP4.DNS,IP4.DOMAIN device show <tunnel>
```

**`wg-quick up` prints `signature mismatch: /etc/resolv.conf` and takes the tunnel down.** The file's
[first line](dns.md#etcresolvconf) was changed. Write it again, and remove the refused entry:

```bash
sudo resolvconf -d wg0
sudo resolvconf -u
```

**`wg-quick up` stops at `ip link add`.** The kernel module did not load. `sudo modprobe wireguard` loads it
or says why not.

## Known gaps

- `openconnect` is built without libproxy, so it reads no automatic (PAC) proxy configuration

## See also

- [VPNs and web sign-ins](../../kdos/02-user-guide/administration.md#vpns-and-web-sign-ins): the short
  version
- [NetworkManager](networkmanager.md), [DNS](dns.md), [Firewall](firewall.md#adding-a-rule-of-your-own)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 421.* Previous: [420. DNS](dns.md) · [Contents](../README.md) · Next: [422. Mobile broadband](mobile-broadband.md)
