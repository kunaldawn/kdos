## About
Mbed TLS is a small library for TLS, the protocol that encrypts network connections, and for
cryptography in general. It is written to be embedded. KDOS carries it for the programs written
against it rather than against OpenSSL or GnuTLS:

- [obs-studio](#port-obs-studio) uses it for its streaming outputs' TLS;
- [librist](#port-librist) uses it for RIST's encryption;
- [imhex](#port-imhex) uses it for its hashing and cryptography.

The recipe stays on the long-term support line its `series` key names; see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering) for what the key does.
The port installs the shared libraries `libmbedcrypto`, `libmbedx509` and `libmbedtls`, the
headers, their pkg-config files and the CMake package.

## Flags
- `-DUSE_SHARED_MBEDTLS_LIBRARY=ON`, `-DUSE_STATIC_MBEDTLS_LIBRARY=OFF` — Build the shared
  libraries only. Upstream's default is the static ones only.
- `-DGEN_FILES=OFF` — Use the generated sources that ship in the release instead of generating
  them again. Generating them takes Python with Jinja2 and `jsonschema`. This is upstream's
  default, written out.
- `-DENABLE_PROGRAMS=OFF` — Build none of the sample and utility programs under `programs/`.
- `-DENABLE_TESTING=OFF` — Build none of upstream's test suites.
- `-DMBEDTLS_FATAL_WARNINGS=OFF` — Do not add `-Werror`, the compiler option that turns every
  warning into an error. Upstream's default adds it. With it off, a warning a newer compiler adds
  does not stop the build.

## Patches
- `threading-pthread.patch` — Turns on `MBEDTLS_THREADING_C` and `MBEDTLS_THREADING_PTHREAD` in `include/mbedtls/mbedtls_config.h`, the configuration header that is installed, so the library locks its shared state with pthread mutexes and can be used from several threads at once.

## Notes
Threading is set in the installed configuration header, and not with a `-D` on the compiler's
command line, because the setting changes the layout of structures that programs share with the
library.

`MBEDTLS_THREADING_C` adds a mutex, a lock that lets one thread in at a time, to the RSA context
and to the contexts of the random number generators, the entropy source and the SSL cookie,
ticket and session-cache modules. Consumers allocate these structures themselves, so a consumer
compiled without the define would disagree with the library about their layout. With the define
in `mbedtls_config.h`, every program that includes Mbed TLS's headers sees the same value the
library was built with.

`secdb = mbedtls3` points [`kdos cve`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-cve)
at Alpine's `mbedtls3`, the package of the same 3.6 long-term line. Alpine's `mbedtls` is the 4.x
line, and a CVE that only 4.x has, with a fix recorded only on a 4.x row, would otherwise be
reported against every 3.6 release. CVE-2026-90471 is one: Mbed TLS's advisory names 4.1.0 to
4.1.1 and 4.2.0 as affected and 4.0.0 and earlier as not, and Alpine records its fix in
`mbedtls` 4.1.2 alone.
