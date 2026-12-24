## About

Maddy is a mail server in one Go program. It speaks SMTP for receiving and sending mail, takes
message submission from mail programs, and serves IMAP for reading, with its own account database
and mail storage. For a small installation, such as a LAN with no mail provider, it replaces the
usual set of three programs: a mail transfer agent (the SMTP server), a mail delivery agent (which
files each message into a mailbox) and an IMAP server.

The package adds a service script, `78_maddy`. It runs Maddy as the `maddy` account under the
supervisor, the program that starts a service and starts it again if it stops. Other machines
reach it once the firewall's `mail` name is on (see
[Opening a service](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service)).

## Flags

- `export CGO_ENABLED=1`, `-tags libsqlite3` — Turn on cgo, the part of Go that lets a Go program
  link C libraries, for one library. The `libsqlite3` tag makes the go-sqlite3 driver link the
  [sqlite](#port-sqlite) port instead of compiling the copy of SQLite's C source it vendors, so
  the credentials and IMAP databases use the library every other program here does. The `libpam`
  tag, which would build the PAM authentication module, is not given; accounts live in Maddy's own
  credentials table and are managed with `maddy creds`.
- `-X github.com/foxcpp/maddy.Version=$version` — Stamp the release into the binary's version
  string, as upstream's own `build.sh` does.

## Notes

The Go modules, the libraries Maddy is built from, come from the vendor bundle,
`maddy-vendor-<version>.tar.xz`. `ports/fetch` makes that bundle with `go mod vendor` because the
recipe says `vendoring = go`. `build.sh` unpacks it and builds with `-mod=vendor`, so the build
needs no network. See [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
The manual page is rendered from `docs/man/maddy.1.scd` with [scdoc](#port-scdoc).

`/etc/maddy/maddy.conf` is upstream's configuration as it ships. The host name, the domain and the
certificate paths at its top are the part every installation edits.

Maddy never drops privileges itself: started as root, it would stay root. The service script
therefore does two things:

- It makes `/run/maddy`, Maddy's runtime directory, which the account cannot create under `/run`.
- It starts Maddy through `setpriv` as the `maddy` account with one capability,
  `net_bind_service`. A capability is one named piece of root's power. This one lets Maddy bind
  ports 25, 143, 465, 587 and 993.

The service skips itself until the `maddy` account exists and `/var/lib/maddy/credentials.db` is
non-empty. Two commands set up the first mail account:

- `maddy creds create <address>` writes the first account into `credentials.db`.
- `maddy imap-acct create <address>` writes its mailbox into `imapsql.db`.

Before that there is no mailbox to deliver to and nobody to let in. Run both commands as the
`maddy` account. A database created as root belongs to root, and the daemon can then read it but
never write to it.

`postinstall.sh`, the script that runs when the package is installed, creates the account and
group and gives the account `/var/lib/maddy` with mode 750. The mode is set there because
`kpkgadd` creates every directory 0755, whatever mode it was packaged with. The script writes
under `PKG_ROOT`, the root the package is being installed into, and reads the ids from that root's
own `passwd`.
