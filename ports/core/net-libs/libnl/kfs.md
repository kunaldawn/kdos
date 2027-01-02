## About

libnl talks to the kernel over netlink, mostly about the network.
[wpa_supplicant](#port-wpa_supplicant), [hostapd](#port-hostapd), [iw](#port-iw),
[NetworkManager](#port-networkmanager) and [libpcap](#port-libpcap) link it.

## Notes

[flex](#port-flex) and [bison](#port-bison) must stay in `depends`: the release tarball has the
route library's parsers only as `.l` and `.y` sources.
