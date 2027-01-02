## About
dnscrypt-proxy sends this machine's DNS questions over an encrypted connection. The *Encrypted DNS*
page of System Settings turns it on; until then it does not run.

## Notes
The package has no init script. `41_encrypted-dns.sh` comes from `fs/`, and starts nothing without
`/etc/kdos/encrypted-dns.toml`, which [kdos-settingsd](#port-kdos-settingsd) writes.

That file must be readable by everyone: the proxy takes its port as root and then runs as `nobody`.

It checks certificates, so a clock that is years wrong breaks all DNS. chrony cannot repair it then,
because it finds its servers by name.
