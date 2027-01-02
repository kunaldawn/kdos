## About
[Typst]{.idx} turns a `.typ` text file into PDF, PNG, SVG or HTML. [kdos-kfs](#port-kdos-kfs) makes the
PDF of this book with it. It reads fontconfig's configuration itself and links only OpenSSL, for
downloading packages.

## Flags
- `--no-default-features` — with `--features`, names the two defaults, so that `self-update` and
  `vendor-openssl` stay off.
- `GEN_ARTIFACTS="$PWD/gen"` — without it the build writes no manual pages and no shell completions.

## Notes
`-C target-feature=-crt-static` is needed to link at all. A static link takes `libcrypto.a`, which
calls zlib, and nothing in the archive says so.
