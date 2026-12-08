## About
[GnuPG]{.idx} encrypts and signs files and messages. It is the GNU implementation of OpenPGP, the
standard for encrypted and signed messages, and of S/MIME through its X.509 support. It is made
of several programs:

- `gpg` encrypts and signs;
- `gpg-agent` holds the secret keys and asks for passphrases through
  [pinentry](#port-pinentry);
- `dirmngr` fetches keys and certificate revocation lists;
- `scdaemon` talks to smart cards.

In KDOS it is the engine behind [gpgme](#port-gpgme), and so behind Kleopatra, `notmuch` and
podman's image signatures. [pass](#port-pass) runs `gpg` directly.

## Flags
- `--libexecdir=/usr/lib/$name` — Installs the helper programs that the other GnuPG programs
  start, such as `scdaemon`, `keyboxd`, `dirmngr_ldap` and `gpg-check-pattern`, in
  `/usr/lib/gnupg`.
- `--enable-ldap` — Builds `dirmngr_ldap` against [openldap](#port-openldap). `dirmngr` runs it
  for `ldap://` keyservers and for the certificates and revocation lists an X.509 directory
  serves. When `libldap` is missing, configure only prints a warning and builds a `dirmngr`
  without LDAP. So `build.sh` checks `config.h` for `USE_LDAP` after configure, and stops the
  build when it is not defined.
- `--disable-ntbtls` — Passed with `--enable-gnutls`. Together they make
  [GnuTLS](#port-gnutls) the TLS library of `dirmngr`, which it uses for `hkps://` keyservers and
  HTTPS fetches. configure prefers NTBTLS, GnuPG's own TLS library, whenever it finds it, and
  falls back to GnuTLS; ntbtls is not a port.
- `--with-tss=intel` — Builds `tpm2daemon`, which keeps a key in the TPM (Trusted Platform
  Module, a chip in the machine that stores keys), against the Intel TPM software stack,
  [tpm2-tss](#port-tpm2-tss). Left to detect, configure looks for IBM's stack first. When it
  finds neither, it builds no `tpm2daemon` and says so only in its summary. With the stack
  named, a missing tpm2-tss stops configure.
- `--enable-card-support` — Passed with `--enable-ccid-driver`. The first builds `scdaemon`. The
  second builds `scdaemon`'s own CCID driver, which reaches a USB card reader directly through
  [libusb](#port-libusb). Both are upstream's default, named.
- `--enable-sqlite` — Builds the two parts of GnuPG that keep their data in an
  [SQLite](#port-sqlite) database: the TOFU (trust on first use) trust model and `keyboxd`, the
  key-database daemon. Upstream's default, named. When SQLite is missing, configure only prints a
  warning and builds neither.
- `--with-readline` — Passed with `--with-zlib` and `--with-bzip2`. They give line editing in
  `gpg`'s interactive prompts, and the ZLIB and BZIP2 compression algorithms of OpenPGP messages.
- `--disable-tests` — Runs none of the regression tests in `make check`.

## Notes
`import-ecdh-key.patch` is upstream's own fix, taken from GnuPG's repository with its commit
header. Without it, importing an unprotected ECDH key builds its private key from the wrong public
parameter. A Curve25519 encryption subkey is then stored under a keygrip nothing asks for, and
every decryption with that subkey fails with "No secret key". A keygrip is the identifier
`gpg-agent` files a secret key under.

pinentry's dialog is Qt, so `gnupg` builds in `43_toolkits`, the build phase that holds the
graphical toolkits. So does everything that reaches it through `gpgme`. See
[Build phases are named, banded and closed](../../../../docs/kdos/01-philosophy/decisions.md#build-phases-are-named-banded-and-closed).
