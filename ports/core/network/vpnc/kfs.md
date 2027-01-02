## About
vpnc is a client for Cisco's older IPsec VPNs. [networkmanager-vpnc](#port-networkmanager-vpnc) runs
it for Plasma's "Cisco compatible VPN". `pcf2vpnc` converts a Cisco profile.

## Flags
- `SCRIPT_PATH=/usr/share/vpnc-scripts/vpnc-script` — Use the script of the
  [vpnc-script](#port-vpnc-script) port. The default is in `/etc/vpnc`.

## Notes
The source is a snapshot of the repository at `_commit`, because the last release is from 2008 and
there are no tags.

Leave `CFLAGS` in the environment. On the `make` line it would replace the Makefile's own, which
choose GnuTLS.
