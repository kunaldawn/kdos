## About

dnsmasq is a small DNS server that remembers the answers it has fetched, and a DHCP server that
hands out network addresses. DNS turns a site's name into an address.

NetworkManager runs it, never an init script. One copy is the machine's own resolver, on
`127.0.0.1` and `::1`, with each connection's servers given to it over D-Bus (see
[networkmanager](#port-networkmanager)). A second runs for each hotspot. libvirt starts its own for
its virtual networks.

## Flags

- `COPTS` — Options upstream leaves out unless they are named:
  - `-DHAVE_DBUS` for the interface NetworkManager gives the servers through;
  - `-DHAVE_DNSSEC` for checking signed answers;
  - `-DHAVE_NFTSET` for filling nftables sets from names;
  - `-DHAVE_LIBIDN2` for names outside ASCII.

## Notes

NetworkManager replaces the list of servers whole at every change. A server given with no network
interface, such as the loopback address encrypted DNS uses, is answered only because
`server-reuse-socket.patch` gives a reused entry a socket of its own. Without it the question
leaves through the interface of the server that was in the list before, and nothing answers.
`testing/netcheck.sh dns` shows both.
