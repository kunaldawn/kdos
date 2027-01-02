## About
NetworkManager brings up Ethernet, Wi-Fi, mobile broadband, VPNs and hotspots. Plasma's network
applet, [plasma-nm](#port-plasma-nm), drives it. `42_networkmanager.sh` starts it. See
[Networking](../../../../docs/kdos/02-user-guide/administration.md#networking).

## Flags
- `-Dsystemdsystemunitdir=no`, `-Dsystemdsystemgeneratordir=no` — Left empty, configure stops for
  want of systemd's pkg-config file.
- `-Dsession_tracking=elogind` — Without it, a connection of one user only is never seen and never
  connects.
- `-Dsuspend_resume=elogind` — Nothing else may call `Sleep()`, or it sleeps twice.
- `-Dresolvconf=/usr/sbin/resolvconf` — [openresolv](#port-openresolv) is the one writer of
  `/etc/resolv.conf`.
- `-Ddnsmasq=/usr/sbin/dnsmasq`, `-Dnft=/usr/sbin/nft`, `-Dpppd=/usr/sbin/pppd` — Name each helper
  program, so that configure does not search.
- `-Dbpf-compiler=clang` — [clang](#port-clang) is needed for this alone, the program behind
  `-Dclat=true`.
- `-Dcrypto=gnutls` — The default is NSS.
- `-Dteamdctl=false`, `-Dovs=false`, `-Diwd=false`, `-Dofono=false` — None is a port.
- `-Dnbft=false` — Only an initramfs that KDOS does not use needs it.

## Notes
Keep `dnsmasq-prefer-global.patch`. Without it, encrypted DNS replaces the DNS of every connection,
a VPN's own names included. `testing/netcheck.sh dns` shows it.

Keep `carrier-resync.patch`. Without it, a wired card whose cable message was lost stays
*unavailable*; `testing/netcheck.sh carrier` shows it.

`dhcpcd` must not run beside it: each would take a lease. See
[One DHCP client on the link](../../../../docs/kdos/03-architecture/boot-and-init.md#one-dhcp-client-on-the-link).

ModemManager must be on the bus first, so keep the order of the two `42_` scripts.

Install no D-Bus activation file, or a call would start a second, unsupervised copy.

To change `10-kdos-dns.conf`, put a file of that name in `/etc/NetworkManager/conf.d`.
