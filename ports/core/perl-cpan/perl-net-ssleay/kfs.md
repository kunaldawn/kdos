## About

[Net::SSLeay]{.idx} lets Perl programs use [openssl](#port-openssl). `git send-email` sends over TLS
with it and [perl-io-socket-ssl](#port-perl-io-socket-ssl).

## Flags

- `OPENSSL_PREFIX=/usr` — otherwise the first `openssl` program found decides.
- `PERL_MM_USE_DEFAULT=1` — answer the question about tests that need the network with "no".

## Patches

- `openssl-4.patch` — Builds against OpenSSL 4: reads `ASN1_STRING` through its accessors, and replaces or drops the functions for a single TLS version.

## Notes

When `Makefile.PL` does not find OpenSSL, it exits 0 and writes no `Makefile`. The build then stops
one step later, at `make`. Read the output of `perl Makefile.PL`.
