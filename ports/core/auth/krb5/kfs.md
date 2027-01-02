## About

[Kerberos]{.idx} libraries and client tools. KDOS needs them for `sec=krb5` file shares: `kinit`
gets a ticket and `cifs.upcall` hands it to the kernel. The server half is built and then removed.
See
[Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#kerberos-is-built-and-has-never-been-given-a-ticket).

## Flags

- `--disable-nls` — With it on, the first shared library fails with
  `undefined reference to libintl_dgettext`.
- `--enable-dns-for-realm` — Find a realm's servers in DNS, so `krb5.conf` need not list them.
- `--with-crypto-impl=openssl`, `--with-tls-impl=openssl`, `--with-spake-openssl` — Use OpenSSL, not
  the built-in code.
- `--enable-pkinit`, `--with-keyutils` — Smart card login and the kernel keyring cache. Left to
  configure, each drops out without an error.
- `--with-system-et` — Use `libcom_err` from `e2fsprogs`, so the package installs no second copy.
- `--without-system-verto` — Use the bundled `libverto`, whatever `pkg-config` finds.

## Notes

- **Build everything, then delete.** A partial `make` fails in unrelated places. `build.sh` removes
  the server programs, the samples and their pages.
- **`ksu` is removed.** It would be a setuid-root program nothing needs.
- **`/etc/request-key.d/cifs.spnego.conf`** comes from `build.sh`. Without it a mount fails with
  `Required key not available`. `cifs.idmap` has no rule, because `samba` is built without winbind.
- **`/run`** is deleted from the package, which the lint refuses.
