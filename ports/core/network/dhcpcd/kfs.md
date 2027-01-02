## Notes
`--without-openssl` keeps the bundled SHA-2 and HMAC; with any prefix other than `/`, configure
would otherwise link the root daemon to libcrypto.
