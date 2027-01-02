## About
A relay between two endpoints of almost any kind: sockets, TLS connections, files, ttys, programs.

## Flags
- `--disable-libwrap` — TCP wrappers are not a port.

## Patches
- `openssl4.patch` — Reads an IP address in a certificate through accessor functions, because OpenSSL 4 hides the fields of `ASN1_STRING`.

## Notes
configure drops readline and OpenSSL without an error when its probes fail. The two `grep` lines after
it stop the build.
