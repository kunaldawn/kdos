## About

[Kerberos]{.idx} is a network sign-in system. A server called the key distribution centre (KDC)
hands out tickets that prove who you are, and other servers accept a ticket in place of a
password. The group of machines one KDC serves is a realm. MIT Kerberos 5 provides the libraries
(`libkrb5`, `libgssapi_krb5` and the rest) and the client tools (`kinit`, `klist`, `kdestroy`,
`kpasswd`, `kvno`) with which a machine gets and uses those tickets.

KDOS needs it as a client and nothing more. `kinit` gets a ticket, and `cifs.upcall` from
`cifs-utils` hands it to the kernel's cifs module, so that a `sec=krb5` mount reaches a file
server that will not take a password.

The server half is the KDC, `kadmind` and the database utilities. It is built, because there is
no switch to leave it out, and then removed from the package. See also
[Kerberos is built and has never been given a ticket](../../../../docs/kdos/06-reference/known-gaps.md#kerberos-is-built-and-has-never-been-given-a-ticket).

## Flags

- `--sbindir=/usr/sbin`, `--runstatedir=/run` — Set where the server programs and the run-time
  files go. The server programs install to `/usr/sbin`, and `build.sh` removes them from there.
  `libkrb5` also compiles that directory in, as the value of `%{SBINDIR}` in a `krb5.conf` path.
  The run-time directory compiled in is `/run`. `make install` creates that directory in the
  package, and the
  [package lint](../../../../docs/kdos/03-architecture/packaging.md#the-package-lint) refuses
  `run` in a port's payload, so `build.sh` removes it again.
- `--disable-rpath` — Writes no rpath, a library search path stored inside a binary. Every library
  lands in `/usr/lib`, and an rpath naming the build tree is one the package manager cannot
  rewrite.
- `--disable-nls` — Turns off NLS, the support for translated messages. krb5 calls `dgettext`
  directly. With NLS left on, `configure` finds `libintl.h` from the `gettext` port and then looks
  for `dgettext` by linking a test program. It finds the function in musl's C library and adds no
  `-lintl`. But the `gettext` port's `libintl.h` renames the call to `libintl_dgettext`, which
  only `libintl` defines, so the first shared library fails with
  `undefined reference to libintl_dgettext` (see
  [Gettext on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#gettext-on-musl)).
  What is given up is translated messages from the Kerberos libraries.
- `--enable-dns-for-realm` — Finds a realm's KDCs from the DNS SRV records a domain publishes,
  so that not every realm has to be written out in `krb5.conf`. That is the shape a `sec=krb5`
  mount is used in.
- `--with-crypto-impl=openssl` — Takes AES, SHA-2 and the rest from OpenSSL rather than krb5's
  built-in code. A second implementation on the same disk is a second set of security advisories
  to track.
- `--with-tls-impl=openssl` — Builds the TLS module that reaches a KDC through an MS-KKDCP HTTPS
  proxy.
- `--with-spake-openssl` — Builds SPAKE pre-authentication with libcrypto's NIST elliptic-curve
  groups.
- `--enable-pkinit` — Builds PKINIT, which is `kinit` with a certificate or a smart card.
- `--with-keyutils` — Builds the kernel-keyring credential cache, `KEYRING:`. A credential cache
  is where tickets are kept, and a `krb5.conf` may name this one instead of a file. `keyutils` is
  a dependency for it.
- `--with-system-et` — Uses `compile_et` and `libcom_err` from `e2fsprogs`, so krb5 does not build
  and install its own copy.
- `--without-system-verto` — Builds and installs the bundled `libverto`, the event-loop
  abstraction that the KDC, `kadmind`, `libkrad` and the OTP pre-authentication plug-in link.
  There is no libverto port. Left alone, `configure` would take a system libverto whenever
  `pkg-config` found one and the bundled copy otherwise, so the switch fixes the choice.
- `--without-ldap`, `--without-lmdb` — Leave out the LDAP and LMDB database back ends. They serve
  the KDC, which this package does not ship.
- `--without-readline`, `--without-libedit` — Leave out line editing. The line editor they would
  give is `kadmin`'s, and `kadmin` administers a realm this system does not serve.

## Notes

- **The TLS module, SPAKE, PKINIT and the keyring are named, not probed.** Left to `configure`,
  each is dropped without an error when its probe misses.
- **The configure script is in `src`.** Everything above it in the tarball is documentation. The
  patch is written against the top of the tarball, so `build.sh` applies it first and changes
  directory afterwards.
- **What is removed after the install.** The whole tree is built, because a partial `make` in a
  tree with this many inter-library dependencies fails in places that have nothing to do with the
  KDC. `build.sh` then takes these back out: the server programs (`krb5kdc`, `kadmind`,
  `kadmin.local`, `kdb5_util`, `kprop`, `kpropd`, `kproplog`) and their manual pages; the
  tutorial servers and their clients (`sserver`/`sclient`, `gss-server`/`gss-client`,
  `sim_server`/`sim_client`, `uuserver`/`uuclient`); `krb5-send-pr`, which mails a bug report
  through a mail transport nothing configures; and `ksu`.
- **`ksu` would be a setuid-root binary nothing needs.** A setuid-root program runs as root
  whoever starts it. `ksu` is `su` for a Kerberos principal, on a machine whose accounts are local
  and whose privilege escalation is `sudo`; see
  [setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).
- **The `request-key` rule.** `build.sh` installs `/etc/request-key.d/cifs.spnego.conf`, which
  tells `request-key` to run `cifs.upcall` when the kernel's cifs module asks for a ticket.
  `keyutils` owns that directory and ships it empty. Without the rule the mount fails with
  `Required key not available`, and nothing says which key. There is no rule for `cifs.idmap`:
  it needs winbind's client library, which `samba` here is built without.
