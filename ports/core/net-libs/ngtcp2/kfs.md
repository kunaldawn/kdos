## About

ngtcp2 implements QUIC, the transport under HTTP/3. [curl](#port-curl) builds its HTTP/3 support on
it and [nghttp3](#port-nghttp3).

## Flags

- `--enable-lib-only` — leave out the examples and the libraries that only they need.

## Notes

Keep `--with-openssl`. Without it, configure silently drops the helper `ngtcp2_crypto_ossl` when
OpenSSL does not fit, and curl's configure then stops.
