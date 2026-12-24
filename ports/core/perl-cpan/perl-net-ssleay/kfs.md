## About

[Net::SSLeay]{.idx} lets a Perl program use OpenSSL, the library that provides encrypted network
connections (TLS) and the cryptography behind them. It is the Perl binding to OpenSSL's `libssl`
and `libcrypto`. It is an XS module, which means part of it is C code compiled for Perl, and here
that code is compiled against the [openssl](#port-openssl) port.

[perl-io-socket-ssl](#port-perl-io-socket-ssl) is built on it, and the two are what
`git send-email` loads to send over TLS.

## Flags

- `OPENSSL_PREFIX=/usr` — tells `Makefile.PL` where to find OpenSSL. When it is unset,
  `Makefile.PL` looks for an `openssl` program in a list of places and takes the first it finds.
  Homebrew's, LinuxBrew's, `/usr/local` and MacPorts' `/opt/local` all come before `/usr` in that
  list.
- `PERL_MM_USE_DEFAULT=1` — answers every `prompt()` in `Makefile.PL` with its default, so the
  build does not wait for someone to type. The one question asks whether to run the external
  tests, which need the network; the default is no.
- `INSTALLDIRS=vendor` — installs into perl's vendor directories, the place for modules that the
  distribution packages. The alternative is the site directories, which are kept for modules a
  user installs later.

## Patches

- `openssl-4.patch` — Builds Net::SSLeay against OpenSSL 4. It changes `SSLeay.xs` and the documentation in `lib/Net/SSLeay.pod`. In `ASN1_TIME_timet`, `X509_get_subjectAltNames` and `P_ASN1_TIME_get_isotime` it reads `ASN1_STRING` contents through the accessor functions (`ASN1_STRING_get0_data`, `ASN1_STRING_length`, `ASN1_STRING_type`) instead of the structure's fields. `P_ASN1_TIME_set_isotime` sets the time with `ASN1_TIME_set_string` instead of filling in an `ASN1_TIME` on the stack. When OpenSSL is 4 or later, the patch drops the bindings of the single-version methods (`SSLv3_method`, and `TLSv1_method`, `TLSv1_1_method` and `TLSv1_2_method` with their client and server forms) and `CTX_v3_new`. It keeps `CTX_tlsv1_new`, `CTX_tlsv1_1_new` and `CTX_tlsv1_2_new` by building each from `TLS_method` with the minimum and maximum protocol version set to that one version.

## Notes

`Makefile.PL` exits with status 0 and writes no `Makefile` when it cannot find OpenSSL. Such a
failure therefore shows up at the next step, where `make` finds no makefile.

The `find` lines after the install remove `.packlist` and `perllocal.pod`, and then the empty
directories those two leave. Both files are records of what was installed, kept by MakeMaker, the
Perl tool that turns `Makefile.PL` into a `Makefile`. kpkg's own database replaces them.
