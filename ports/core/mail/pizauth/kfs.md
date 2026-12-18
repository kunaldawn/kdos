## About

[pizauth]{.idx} obtains and refreshes [OAuth2]{.idx} access tokens for mail programs. You need it
with providers that refuse a plain password over IMAP and SMTP. It runs as a per-user daemon, a
program that stays running in the background. `pizauth show <account>` prints a current token,
which a mail program reads as its password.

aerc and msmtp present the token over OAUTHBEARER or XOAUTH2. mbsync presents it over XOAUTH2
only, through cyrus-sasl and cyrus-sasl-xoauth2 (see [isync](#port-isync)).

pizauth is written in Rust, and its HTTP client uses rustls, so nothing links openssl for it.

## Flags

- `-C target-feature=-crt-static` — Set in `RUSTFLAGS`. It links pizauth dynamically against musl,
  the C library. Rust's musl target links statically unless told otherwise. See
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).

## Notes

The crates (Rust's word for packages) come from the vendor bundle,
`pizauth-vendor-<version>.tar.xz`. `ports/fetch` writes that bundle with `cargo vendor` and pins it
with its own `sha256 =` line. `build.sh` unpacks it at the top of the tree, and cargo builds
`--frozen --offline` from it (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The crate has one optional feature, `systemd`, which adds sd-notify readiness reports. The recipe
builds the default features, so it is not compiled in.

The manual pages, `pizauth(1)` and `pizauth.conf(5)`, and the bash, fish and zsh completions are
upstream's own files, installed as they are.
