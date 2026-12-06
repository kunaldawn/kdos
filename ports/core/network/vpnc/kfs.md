## About

vpnc is a client for Cisco's IPsec "EasyVPN" concentrators (VPN 3000, IOS routers, PIX and ASA in
IPsec mode), the VPN that predates AnyConnect. It speaks IKE with pre-shared group keys and XAUTH
and carries the traffic in a tun device; [vpnc-script](#port-vpnc-script), shared with
openconnect, sets the routes and DNS. It is on the base image for
[networkmanager-vpnc](#port-networkmanager-vpnc), which runs it for the Networks applet's "Cisco
compatible VPN" connections; `pcf2vpnc` converts a Cisco client profile (`.pcf`) into vpnc's own
configuration.

## Flags

- `PREFIX=/usr` — The Makefile defaults to `/usr/local`.
- `SCRIPT_PATH=/usr/share/vpnc-scripts/vpnc-script` — The script vpnc runs by default is compiled
  in, as `/etc/vpnc/vpnc-script` unless told otherwise; the vpnc-script port installs it where
  openconnect finds it too. NetworkManager passes its own helper instead.

## Notes

The source is a snapshot of the maintained repository: the last release, 0.5.3, is from 2008,
and the repository has carried the fixes since, with no tags. The version is `0.5.3.git<date>`,
and `_commit` names the commit. The Makefile is plain make: the crypto is GnuTLS and libgcrypt,
`CFLAGS` and `LDFLAGS` reach it from the environment, which it appends its own to, and `perl` runs
the scripts that generate the debug tables and the manual page. A `CFLAGS=` on the make command
line would replace those additions and lose the GnuTLS selection. `build.sh` removes the systemd
unit the install writes, and the sample `/etc/vpnc/default.conf`, which the install makes
readable by root alone and which is a template with placeholder secrets.
