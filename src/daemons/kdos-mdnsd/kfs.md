## About

`kdos-mdnsd` lets programs such as `ping`, `ssh`, a browser and CUPS find a machine on your network
by its `.local` name. musl cannot load the module other systems use for this, so dnsmasq sends the
`.local` questions to this daemon, which asks [avahi](#port-avahi). The details are in
[kdos-mdnsd](../../../docs/kdos/04-programs/daemons.md#kdos-mdnsd).

## Notes

Never answer a miss with `NXDOMAIN`. musl asks for the IPv4 and the IPv6 address together and fails
the whole lookup when either answer is `NXDOMAIN`, so a host with IPv4 alone would not be found. The
answer is `NOERROR` with no address and an SOA.

Leave out a link-local IPv6 address: a DNS record cannot say which interface it belongs to.

The parser must refuse a compression pointer that does not point before the last one, or a crafted
packet keeps it in a loop. `testing/selftest.sh` runs packets through `kdos-mdnsd --answer`.

It works only through NetworkManager's dnsmasq. A machine on dhcpcd
[does not have it](../../../docs/kdos/06-reference/known-gaps.md#local-names-resolve-only-through-networkmanagers-dnsmasq).
