## About

`kdos-mdnsd` lets ordinary programs find another machine on your network by its `.local` name. It
is a daemon, a program that runs in the background, and it answers DNS questions about `.local`
host names from Avahi, so that `ping`, `ssh`, a browser, `getent hosts` and CUPS resolve
`<host>.local`. DNS is the service that turns a host name into a network address.

KDOS needs it because of its C library,
[musl](../../../docs/kdos/06-reference/glossary.md#musl). musl has no NSS (the Name
Service Switch, which lets a C library load extra modules for looking names up), so no `nss-mdns`
module can plug into `getaddrinfo()`, the library function programs call to look a name up. Every
lookup takes this route instead:

- It goes to NetworkManager's dnsmasq on `127.0.0.1`.
- `/etc/NetworkManager/dnsmasq.d/kdos-mdns.conf` forwards the `local` domain to this daemon on UDP
  `127.0.0.1:5380`.
- This daemon asks [avahi](#port-avahi) over the Avahi daemon's simple-protocol socket,
  `/run/avahi-daemon/socket`, and answers with the address at a ten-second TTL. The TTL is how
  long the asker may keep the answer.

What it answers for each kind of question is in
[kdos-mdnsd](../../../docs/kdos/04-programs/daemons.md#kdos-mdnsd).

The port is KDOS's own C, with no upstream source. `build.sh` compiles `main.c` with the sources
of `libkbase` and nothing else; see
[How the libraries are built](../../../docs/kdos/05-developer/c-libraries.md#how-the-libraries-are-built).
It depends on avahi because every answer is Avahi's: without the daemon it could only say
`SERVFAIL`.

## Notes

`/etc/init.d/45_mdns.sh` starts it after `45_avahi.sh`, under `ksvc` with
`--restart-with avahi-daemon`. `ksvc` is the
[supervisor](../../../docs/kdos/06-reference/glossary.md#ksvc): it watches a daemon and starts it
again if it stops. The script skips the daemon when `avahi-daemon` is not installed or
`/etc/service.disabled/avahi` exists. The daemon binds its port as root and then becomes `nobody`,
with no supplementary groups and `no_new_privs`, before it reads a packet.

A miss is one of three things: no address from Avahi within three seconds, a `-` reply, or an
IPv6 link-local address. The answer to a miss is `NOERROR` with no answer and an SOA for `local`,
never `NXDOMAIN`, the DNS reply that says a name does not exist. musl's `getaddrinfo()` sends the
`A` and `AAAA` questions together and fails the whole lookup on an `NXDOMAIN` to either, so
answering one would make an IPv4-only host unresolvable. The SOA's ten-second minimum lets dnsmasq
cache the miss. A link-local address is left out because a DNS record cannot carry its interface.

The parser refuses a compression pointer that does not point before the last one it followed, so
a pointer loop cannot keep it reading. `kdos-mdnsd --answer QUERY-FILE AVAHI-REPLY` runs one
packet through the parser and answer builder offline. `testing/selftest.sh` drives that mode with
`testing/fixtures/mdnsd/drive.py`, under ASan as well when `CC` asks for it.

A machine whose network is run by `30_network`'s dhcpcd has no dnsmasq to forward to the daemon.
It resolves `.local` only through Avahi's own tools and libcups; see
[Known gaps](../../../docs/kdos/06-reference/known-gaps.md#local-names-resolve-only-through-networkmanagers-dnsmasq).
