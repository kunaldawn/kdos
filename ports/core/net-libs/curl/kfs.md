## About

curl transfers data to and from a URL: the `curl` command and `libcurl`. git, cargo and many later
ports link the library. `kdos update fetch` and `kpkg` run the command for every download.

## Flags

- `--with-ca-bundle=/etc/ssl/certs/ca-certificates.crt` — trust what every other program here
  trusts; see
  [TLS trust anchors](../../../../docs/kdos/03-architecture/security-model.md#tls-trust-anchors).
- `--with-ngtcp2`, `--with-nghttp3` — HTTP/3, through [ngtcp2](#port-ngtcp2) and
  [nghttp3](#port-nghttp3).
- `--enable-ldap`, `--enable-ldaps` — `ldap://` URLs, through [openldap](#port-openldap); named, so
  that a missing library stops configure.
- `--with-libssh2`, `--with-libpsl` and the others — named for the same reason.
- `--with-zsh-functions-dir=/usr/share/zsh/site-functions` — where [zsh](#port-zsh) looks for
  completions.
- `--without-fish-functions-dir` — fish ships its own completion.

## Notes

- `--with-libidn2` does not stop configure when [libidn2](#port-libidn2) is missing. It prints a
  warning, and host names in Unicode no longer work.
- An LDAP library that is not OpenLDAP also passes configure. So `build.sh` looks in
  `lib/curl_config.h` for OpenLDAP, and for Brotli. The reason for a failure is in `config.log`.
- `kdos update fetch` takes curl's exit codes for an unresolved name, a refused connection and a
  timeout to mean "offline".
- HTTP/3 needs ngtcp2's helper for the TLS library curl is built on. The port builds only OpenSSL's,
  so keep `--with-openssl`.
