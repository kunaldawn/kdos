## About
libnl is a set of libraries over the kernel's netlink sockets. Netlink is a kind of socket through
which a program exchanges messages with the Linux kernel, mostly to ask about the network or
change it. The set is `libnl-3` for the protocol itself, `libnl-route-3` for links, addresses and
routes, `libnl-genl-3` for generic netlink, and smaller ones for netfilter and the rest.

KDOS's wireless stack talks to the kernel through it: [wpa_supplicant](#port-wpa_supplicant),
[hostapd](#port-hostapd), [iw](#port-iw) and [NetworkManager](#port-networkmanager).
[libpcap](#port-libpcap) uses it to put a wireless interface into monitor mode.

## Notes
The build is configure's plain shape: configure, `make`, then `make install`.

[flex](#port-flex) and [bison](#port-bison), which generate scanners and parsers, are in
`depends` because the route library parses classifier expressions (`ematch`) and packet location
aliases (`pktloc`) with scanners and grammars the release tarball carries only as `.l` and `.y`
sources, so the build generates them.
