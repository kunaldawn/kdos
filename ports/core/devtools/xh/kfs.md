## About
xh sends HTTP requests from the terminal: `xh POST example.org name=value` builds a JSON body and
prints the answer in colour. `xhs` is the same program with `https://` as its default.

## Flags
- `--no-default-features` — Leaves out `rustls`, which would compile a TLS library into the program.
- `--features native-tls,http-message-signatures` — TLS through [openssl](#port-openssl), and signed requests,
  which are off by default.

## Notes
The two `readelf` lines stop the build when OpenSSL or [oniguruma](#port-oniguruma) was compiled in
instead of linked. A new oniguruma soname needs its name there.
