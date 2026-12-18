## About

OpenLDAP is the reference implementation of LDAP, the directory protocol. A directory is a
database on a server that programs query over the network, for example to look up people,
accounts or certificates.

KDOS builds only the client half:

- the libraries `libldap` and `liblber`;
- the `ldapsearch` family of command-line tools;
- the client configuration file `/etc/openldap/ldap.conf`.

There is no `slapd` server and no load balancer.

The `30_foundation` list names the library for two consumers. [curl](#port-curl) sends its
`ldap://` and `ldaps://` URLs through `libldap`. [gnupg](#port-gnupg) has a helper, `dirmngr`,
that looks keys and certificates up in LDAP directories. [postgresql](#port-postgresql),
[nfs-utils](#port-nfs-utils) and [libreoffice](#port-libreoffice) link it too.

The recipe is held to one upstream release line by its `series` key, so a version check never
offers a release from a later line (see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering)).

## Flags

- `--enable-dynamic` — Links the `ldap*` programs against the shared `libldap` and `liblber`.
  At configure's default, `auto`, the programs get the libraries built in statically, even
  though the shared libraries are built and installed.
- `--disable-slapd` — Builds no `slapd`, the LDAP server, and none of its tools (`slapadd`,
  `slapcat` and the rest). The image serves no directory.
- `--with-tls=openssl` — Does TLS, the encryption behind `ldaps://` and StartTLS, with OpenSSL
  rather than GnuTLS. Named this way, configure stops when OpenSSL is missing. At `auto` it would
  try GnuTLS next and, finding neither, build with no TLS and only a warning.
- `--with-cyrus-sasl` — Authenticates binds with SASL through [cyrus-sasl](#port-cyrus-sasl). A
  bind is the step where a client logs in to the server, and SASL is a framework of login
  methods.
- `--without-systemd` — Builds no systemd service notification. KDOS has no systemd
  ([No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)),
  and the notification is only for the servers. With `--disable-slapd` configure ignores the
  switch anyway.
- `--without-fetch` — Does not read URLs through FreeBSD's `fetch(3)` library, which the tree
  does not carry.

## Notes

`make depend` runs before `make`, as OpenLDAP's `INSTALL` file prescribes. It writes the header
dependencies into each directory's Makefile.

The manual pages are installed by directory, whether or not the server is built. So even with
`--disable-slapd`, `make install` puts `slapd(8)`, `lloadd(8)`, `slapd.conf(5)` and the other
server pages on the system. `build.sh` removes every page in `man8`, which holds only server
pages, and the `slap*` and `lloadd*` pages of `man5`. That way `man` does not describe programs
the package does not install.
