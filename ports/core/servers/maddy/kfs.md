## About
Maddy is a complete mail server in one program: it receives, sends and stores mail, and serves it over
IMAP. It suits a small network with no mail provider. The `mail`
[firewall name](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service) opens it.

## Flags
- `-tags libsqlite3` — links the [sqlite](#port-sqlite) port, not the copy in the vendor bundle. It needs
  `CGO_ENABLED=1`.
- `-X github.com/foxcpp/maddy.Version=$version` — sets the version the program reports.

## Notes
Maddy never gives up root itself. The service starts it as the `maddy` account, with only the right to
open low ports, and makes `/run/maddy`, which that account cannot.

The service skips itself until there is a mail account. Make one with `maddy creds create <address>` and
`maddy imap-acct create <address>`, as the `maddy` account. A database made by root cannot be written by
the server.

`postinstall.sh` sets the mode of `/var/lib/maddy` to 750, because `kpkgadd` creates every directory 0755.
