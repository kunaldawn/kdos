## About
A small TLS and cryptography library, for the programs written against it and not against OpenSSL or
GnuTLS: [obs-studio](#port-obs-studio), [librist](#port-librist) and [imhex](#port-imhex).

## Flags
- `-DUSE_SHARED_MBEDTLS_LIBRARY=ON`, `-DUSE_STATIC_MBEDTLS_LIBRARY=OFF` — Upstream builds only static
  libraries by default.
- `-DENABLE_PROGRAMS=OFF` — Leave out the sample programs.
- `-DMBEDTLS_FATAL_WARNINGS=OFF` — Drop upstream's `-Werror`.

## Patches
- `threading-pthread.patch` — Turns on `MBEDTLS_THREADING_C` and `MBEDTLS_THREADING_PTHREAD` in the installed `mbedtls_config.h`, so several threads can share the library.

## Notes
- Threading changes the layout of structures that programs allocate themselves. Set it only in the
  installed header, never with a `-D`, or a program and the library disagree about the layout.
- Keep `series = 3.6`, the long-term line.
- `secdb = mbedtls3` compares the port with Alpine's 3.6 package. Alpine's `mbedtls` is the 4.x line,
  whose CVEs would be reported here too.
