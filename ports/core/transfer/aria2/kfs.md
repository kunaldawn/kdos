## About

aria2 is a download program you run from the command line. It fetches files over HTTP(S), FTP,
SFTP, BitTorrent and Metalink, and it can split one download over several connections.

aria2 also has a JSON-RPC interface, which lets another program give it orders while it runs.
That interface is how [kiwix-desktop](#port-kiwix-desktop) downloads ZIM archives from the online
catalogue: [libkiwix](#port-libkiwix) starts `aria2c` as a child process with RPC enabled and
drives it.

## Flags

- `--with-gnutls` — Chooses the libraries aria2 uses for encryption. It is passed together with
  `--without-openssl`, `--with-libgcrypt`, `--without-libnettle` and `--without-libgmp`.
  [gnutls](#port-gnutls) is the TLS library, the one that encrypts network connections.
  [libgcrypt](#port-libgcrypt) does the rest of the cryptography: the BitTorrent message digests,
  BitTorrent's Diffie-Hellman handshake and the Metalink checksums. KDOS names them because
  configure otherwise takes whichever library it finds first, and aria2 1.37's OpenSSL and nettle
  code compiles against neither OpenSSL 4 nor nettle 4. OpenSSL 4 makes the certificate name
  types opaque and const, and nettle 4's digest functions take no length.
- `--with-ca-bundle=/etc/ssl/certs/ca-certificates.crt` — Names the trust store, the file of
  certificate authorities that HTTPS connections are verified against. This path is the bundle
  that [ca-certificates](#port-ca-certificates) installs.
- `--with-libxml2` — Metalink and XML-RPC through [libxml2](#port-libxml2). It is passed with
  `--without-libexpat`.
- `--with-sqlite3` — Lets aria2 read the cookie stores of Firefox and Chromium (`--load-cookies`)
  through [sqlite](#port-sqlite).
- `--with-libcares` — Asynchronous DNS through [c-ares](#port-c-ares).
- `--with-libssh2` — SFTP downloads through [libssh2](#port-libssh2).
- `--disable-nls` — Builds no message catalogues, the files that hold a program's messages in
  other languages. The image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
