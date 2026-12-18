## About

libp11 makes smartcards and hardware tokens easier for programs to use. These devices hold keys
and are reached through the PKCS#11 interface, which libp11 wraps in a smaller API. It also adds
an [openssl](#port-openssl) provider, `pkcs11prov.so`, that lets any OpenSSL program use a key
held on a token. [nextcloud-desktop](#port-nextcloud-desktop) links it for end-to-end encryption
keys on a token.

## Notes

A PKCS#11 module is the library that talks to one kind of token. When a caller names none,
libp11 uses [p11-kit](#port-p11-kit)'s proxy, `/usr/lib/p11-kit-proxy.so`, which reaches every
module registered with p11-kit, [opensc](#port-opensc)'s among them. `configure` reads that
path from `p11-kit-1.pc`, which is why p11-kit is in `depends`. Without it the library has no
default module.

OpenSSL here has no engines directory, so the build puts its engine, `libpkcs11.so`, beside the
provider in `/usr/lib/ossl-modules`.
