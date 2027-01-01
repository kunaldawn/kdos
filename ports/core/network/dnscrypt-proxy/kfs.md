## About

dnscrypt-proxy is a small DNS server for this machine alone that asks its questions over an
encrypted connection. DNS turns a site's name into an address. An ordinary DNS question travels in
the clear, so the network a machine is on can read the name of every site it opens.

On KDOS it is the *Encrypted DNS* page of System Settings that uses it. It is on every image and
runs on none until an administrator picks a service there:

- [kdos-settingsd](#port-kdos-settingsd) then writes `/etc/kdos/encrypted-dns.toml` and starts
  `/etc/init.d/41_encrypted-dns.sh`, which runs the proxy on `127.0.0.54`, port 53.
- NetworkManager's [dnsmasq](#port-dnsmasq) stays the machine's one resolver and sends the proxy
  every name that no VPN, private domain or `.local` rule claims.

The proxy speaks DNS over HTTPS to the services in `/usr/share/kdos/dns-providers`, which
kdos-settingsd ships. Their addresses are in that file, so it downloads no list of servers.

## Flags

- `CGO_ENABLED=0` — Compile with no C code, so the program uses Go's own network code rather than
  the C library's.
- `-mod=vendor` — Take every Go module from the `vendor/` directory in upstream's own archive. The
  recipe therefore needs no `vendoring` line and no bundle.
- `-ldflags "-s -w"` — Leave out the symbol table and the debugging data.

## Notes

The port installs no init script, no configuration and no D-Bus file of its own. The init script
comes from `fs/`, and with no `/etc/kdos/encrypted-dns.toml` it starts nothing. Upstream's
annotated `example-dnscrypt-proxy.toml` is in `/usr/share/doc/dnscrypt-proxy/`.

The proxy binds its port as root and then runs itself again as `nobody`, with no capabilities, so
the configuration file must be readable by everyone.

It checks each server's certificate, so [ca-certificates](#port-ca-certificates) is a run-time
dependency, and a clock that is years wrong makes every server unusable. chrony cannot repair such
a clock while encrypted DNS is on, because it finds its servers by name.
