## About
This script gives a VPN tunnel its addresses, routes and DNS servers.
[openconnect](#port-openconnect) and [vpnc](#port-vpnc) run it at
`/usr/share/vpnc-scripts/vpnc-script`.

## Notes
The source is the one script, at a pinned commit, and it carries no licence text. `build.sh` copies
the GPL-2.0 that [iproute2](#port-iproute2) installs, so keep that in `depends`.
