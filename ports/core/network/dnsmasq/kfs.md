## About
dnsmasq is a small DNS and DHCP server. [NetworkManager](#port-networkmanager) runs one copy as the
machine's resolver, on `127.0.0.1`, and one for each hotspot. libvirt starts its own.

## Flags
- `COPTS` — Turn on D-Bus, through which NetworkManager gives the servers, DNSSEC, nftables sets and
  international names. Upstream leaves all four out.

## Notes
Keep `server-reuse-socket.patch`. NetworkManager replaces the whole list of servers at every change,
and without the patch a server such as encrypted DNS on a loopback address then gets no answers.
`testing/netcheck.sh dns` shows it.
