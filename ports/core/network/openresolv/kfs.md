## About
openresolv is `resolvconf`, the one writer of `/etc/resolv.conf` on KDOS. NetworkManager, `dhcpcd`
and `wg-quick` each give it the servers of a link.

## Flags
- `RESTARTCMD` — Restart a service through `ksvc`. Unset, `resolvconf` calls
  `service <name> restart`, which `ksvc` does not take, and restarts nothing.

## Notes
Set it on both `make` lines, not with `--restartcmd`, whose result depends on which shell `/bin/sh`
is.

`sed` puts the value in place, so it must hold no `:`, and `&` is written `\&`. Check it with
`resolvconf -R`.
