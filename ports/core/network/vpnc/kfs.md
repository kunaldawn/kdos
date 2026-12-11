## About

vpnc connects a machine to a Cisco VPN, a private network reached through an encrypted tunnel. It
is a client for Cisco's IPsec "EasyVPN" concentrators (VPN 3000, IOS routers, PIX and ASA in
IPsec mode), the VPN that predates AnyConnect.

It speaks IKE, the protocol that negotiates the tunnel's keys, with pre-shared group keys and
XAUTH, an extension that adds a user name and password login. It carries the traffic in a tun
device, a network interface whose packets a program handles instead of hardware.
[vpnc-script](#port-vpnc-script), shared with openconnect, sets the routes and DNS.

vpnc is on the base image for [networkmanager-vpnc](#port-networkmanager-vpnc), which runs it for
the Networks applet's "Cisco compatible VPN" connections. Its `pcf2vpnc` tool, installed in
`/usr/bin`, converts a Cisco client profile (`.pcf`) into vpnc's own configuration.

## Flags

- `PREFIX=/usr` — The directory the programs and manual pages are installed under. The
  Makefile defaults to `/usr/local`.
- `SCRIPT_PATH=/usr/share/vpnc-scripts/vpnc-script` — The script vpnc runs by default. The path is
  compiled in, as `/etc/vpnc/vpnc-script` unless told otherwise; the vpnc-script port installs the
  script where openconnect finds it too. NetworkManager passes its own helper instead.

## Notes

The source is a snapshot of the maintained repository. The last release, 0.5.3, is from 2008, and
the repository has carried the fixes since, with no tags. The version is therefore
`0.5.3.git<date>`, and `_commit` in the recipe names the commit.

The Makefile is plain make, with no configure step:

- The crypto is GnuTLS and libgcrypt.
- `CFLAGS` and `LDFLAGS` reach it from the environment, and it appends its own to them. A
  `CFLAGS=` on the make command line would replace those additions and lose the GnuTLS selection.
- `perl` runs the scripts that generate the debug tables and the manual page.

After the install, `build.sh` removes two files. One is the systemd unit the install writes. The
other is the sample `/etc/vpnc/default.conf`, which the install makes readable by root alone and
which is a template with placeholder secrets.
