## About

aria2 downloads over HTTP, FTP, SFTP, BitTorrent and Metalink from the command line.
[libkiwix](#port-libkiwix) runs it for [kiwix-desktop](#port-kiwix-desktop)'s downloads.

## Flags

- `--with-gnutls` — With `--with-libgcrypt`, and OpenSSL and nettle off.
- `--with-ca-bundle=/etc/ssl/certs/ca-certificates.crt` — The bundle of
  [ca-certificates](#port-ca-certificates).

## Notes

Keep the crypto switches. configure takes the first library it finds, and aria2 1.37 compiles
against neither OpenSSL 4 nor nettle 4.
