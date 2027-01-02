## About
A small API over PKCS#11 tokens, and an [openssl](#port-openssl) provider that uses a key held on
one. [nextcloud-desktop](#port-nextcloud-desktop) links it.

## Notes
configure takes the default module, [p11-kit](#port-p11-kit)'s proxy, from `p11-kit-1.pc`. If
p11-kit is missing the build passes, but the library has no default module.
