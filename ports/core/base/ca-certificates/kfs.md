## About
This port is the trust store for TLS: the root certificates Mozilla trusts to sign servers, as one
PEM bundle, and the `update-ca-certificates` command. How each TLS library finds them, and how to
add a root of your own, is in
[TLS trust anchors](../../../../docs/kdos/03-architecture/security-model.md#tls-trust-anchors).

## Flags
- `-n` — Convert the pinned `certdata.txt` in this directory instead of downloading one.
- `-f` — Write the bundle even if `certdata.txt` is the one converted last.
- `-q` — Print no progress.
- `-d` — Name the pinned NSS tag's URL in the bundle's header. With `-n` nothing is fetched from it.

## Notes
`version` is the NSS release. To bump it, change the helper `_tag` with it. `_curl` is the curl
release that `mk-ca-bundle.pl` comes from.

The converter dates its output from the modification time of `certdata.txt`. `build.sh` deletes that
line, because two builds would differ by it.

The converter drops every root that has expired on the day it runs, so a rebuild can ship fewer
roots from the same sources.

`postinstall.sh` writes `/etc/ssl/cert.pem`, the file OpenSSL reads. Do not ship it in the package:
each upgrade would replace it and lose the local roots added to it.
