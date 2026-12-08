## About
Cyrus SASL is a library that a client program uses to prove who you are to a server. SASL is the
sign-in negotiation that IMAP, SMTP, LDAP and VNC share: the server offers a list of sign-in
methods, called mechanisms, and the client picks one. The library itself, `libsasl2`, knows no
mechanism. It loads each one as a plugin from `/usr/lib/sasl2`, and the program asks it for
whichever mechanism the server offers.

KDOS builds it as a mechanism loader for the client side, and mail is the reason it is here:

- `mbsync` from [isync](#port-isync) authenticates through it.
- Some mail providers offer no application passwords and require the XOAUTH2 mechanism. That
  mechanism comes from the separate plugin [cyrus-sasl-xoauth2](#port-cyrus-sasl-xoauth2), which
  installs into the same plugin directory.

What that pair can and cannot sign in to is in
[`mbsync` has XOAUTH2 but not OAUTHBEARER](../../../../docs/kdos/06-reference/known-gaps.md#mbsync-has-xoauth2-but-not-oauthbearer-and-no-synchroniser-has-met-a-server).

[openldap](#port-openldap), [qemu](#port-qemu)'s VNC server, [libvirt](#port-libvirt) and
[spice](#port-spice) link the library as well.

The build has no `saslauthd` client, no `sasldb` password store, no PAM check and no sample
programs.

## Flags
- `-std=gnu17` — Compiles the code as C17 with GNU extensions. The compiler's default is C23,
  which does not accept old-style (K&R) function definitions. `lib/md5.c`, one of the files the
  library is built from, has such definitions.
- `-include time.h` — Includes `<time.h>` in every file. `lib/saslutil.c` calls `time()`, but
  includes `<time.h>` only under `HAVE_TIME_H`, which configure never defines. Configure checks
  for `<sys/time.h>` only, and the generated `config.h` then includes `<sys/time.h>` in place of
  `<time.h>`. The `<sys/time.h>` of
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, does not
  declare `time()`, and the compiler refuses a call to an undeclared function.
- `--with-plugindir=/usr/lib/sasl2` — Sets the directory where `libsasl2` looks for mechanism
  plugins. This build and [cyrus-sasl-xoauth2](#port-cyrus-sasl-xoauth2) install their plugins
  there. It is upstream's default for this prefix.
- `--with-openssl` — Links OpenSSL's `libcrypto`. The SCRAM mechanisms are built only with it:
  configure disables SCRAM, with a warning, when OpenSSL is not found.
- `--with-dblib=none` — Builds no `sasldb` user database (Berkeley DB, GDBM or LMDB), and so no
  `saslpasswd2` or `sasldblistusers2`, the two tools that manage it. Only a server reads such a
  store.
- `--without-pam` — Leaves out the check of passwords through PAM, the system's login library.
  Configure would otherwise look for it. [pam](#port-pam) is a `41_system` port, so it is not
  installed when this port builds in `30_foundation`.
- `--without-saslauthd`, `--without-authdaemond` — Builds no client of the `saslauthd` daemon or
  of Courier's `authdaemond`. Both are password checks that run on a server.
- `--disable-sample` — Builds none of the sample client and server programs.
- `--disable-gssapi`, `--disable-krb4` — Builds no Kerberos mechanisms: GSSAPI (and GS2, which
  needs it) and KERBEROS_V4. [krb5](#port-krb5) is a `41_system` port.
- `--disable-otp`, `--disable-srp`, `--disable-ntlm`, `--disable-digest`, `--disable-cram`,
  `--disable-sql`, `--disable-ldapdb` — Builds none of these plugins: the OTP, SRP, NTLM,
  DIGEST-MD5 and CRAM-MD5 mechanisms, and the SQL and LDAP auxiliary property stores. OTP,
  DIGEST-MD5 and CRAM-MD5 are on by upstream's default; the others are off.
- `--enable-plain`, `--enable-login` — Builds the PLAIN and LOGIN mechanisms. Both send the user
  name and password as they are, and are meant for use over TLS, which encrypts the connection.
  LOGIN is off by upstream's default.
- `--enable-scram` — Builds the SCRAM-SHA-1 and SCRAM-SHA-256 mechanisms.

## Notes
With `--with-dblib=none`, upstream's `utils/Makefile.am` installs no manual pages at all. That
includes the page for `pluginviewer`, a program that is built regardless. `build.sh` therefore
installs `pluginviewer.8` itself. `pluginviewer -c` lists the client mechanisms the library can
load, which is the quickest way to see whether the XOAUTH2 plugin is in place.

The ANONYMOUS mechanism, `libanonymous.so`, is installed too. Upstream builds it by default, and
`build.sh` does not pass `--disable-anon`.
