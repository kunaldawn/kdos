## About
OpenPGP and S/MIME: `gpg`, its agent, `dirmngr` for key servers and `scdaemon` for smart cards.
[gpgme](#port-gpgme), and so Kleopatra and podman, run it.

## Flags
- `--enable-ldap` — configure only warns when OpenLDAP is missing. `build.sh` checks `config.h` and
  stops.
- `--enable-sqlite` — configure only warns here too, and drops `keyboxd`.
- `--with-tss=intel` — Build `tpm2daemon` on [tpm2-tss](#port-tpm2-tss). When left to detect, a missing
  library drops it without an error.
- `--disable-ntbtls` — configure prefers ntbtls, which is not a port, to GnuTLS.

## Notes
[pinentry](#port-pinentry) has a Qt dialog, so this port and everything that needs gpgme is in
`43_toolkits` or later.
