## About
ngIRCd is a small server for IRC, a text chat. It is enough for a local network with no internet. The
`irc` [firewall name](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service) opens it.

## Flags
- `--with-openssl` — configure builds no TLS unless asked.
- `--with-iconv` — also built only when asked; lets a client use another character set.
- `--without-ident` — libident is not a port.
- `--without-tcp-wrappers` — libwrap is not a port.

## Notes
Keep the line that deletes `/etc/ngircd.conf` from the package. The service runs whenever that file
exists, so shipping it would start a chat server on every machine. The template is
`/etc/ngircd.conf.example`: an installed machine leaves `/usr/share/doc` out.

The service starts the server as the `ngircd` account, so `ServerUID` is not needed in the configuration.
`postinstall.sh` makes the account, in `$PKG_ROOT`.
