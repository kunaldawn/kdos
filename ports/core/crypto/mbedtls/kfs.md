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

`kdos cve` lists this port behind CVE-2026-90471, because Alpine records that CVE's fix in 4.1.2
and has no 3.6 row for it. Mbed TLS's advisory names 4.1.0 to 4.2.0 as the affected versions, and
3.6.8's release notes, which list every other CVE fixed with it, do not name it: the 3.6 line is
not affected, and 3.6.8 is the newest 3.6 release.
