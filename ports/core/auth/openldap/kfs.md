## About

The LDAP client libraries and the `ldapsearch` tools, for [curl](#port-curl), [gnupg](#port-gnupg)
and [kldap](#port-kldap). No server is built.

## Flags

- `--enable-dynamic` — The `ldap*` tools would otherwise carry static copies of the libraries.
- `--with-tls=openssl` — At `auto`, a missing OpenSSL gives a build without TLS and only a warning.

## Notes

- `make install` puts in the server's manual pages even with `--disable-slapd`, so `build.sh`
  deletes them.
- `series` keeps the version check on one release line.
