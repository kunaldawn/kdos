## About

libp11 wraps the PKCS#11 interface of smartcards and hardware tokens in a smaller API, and adds
an [openssl](#port-openssl) provider, `pkcs11prov.so`, that lets any OpenSSL program use a key
held on a token. [nextcloud-desktop](#port-nextcloud-desktop) links it for end-to-end encryption
keys on a token.

## Notes

The module used when a caller names none is [p11-kit](#port-p11-kit)'s proxy,
`/usr/lib/p11-kit-proxy.so`, which reaches every module registered with p11-kit,
[opensc](#port-opensc)'s among them. `configure` reads that path from `p11-kit-1.pc`, which is
why p11-kit is in `depends`; without it the library has no default module.

OpenSSL here has no engines directory, so the build puts its engine, `libpkcs11.so`, beside the
provider in `/usr/lib/ossl-modules`.
