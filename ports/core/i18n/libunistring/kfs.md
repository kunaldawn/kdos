## About

GNU libunistring is a library of Unicode string functions for programs written in C. It covers
conversion between UTF-8, UTF-16 and UTF-32, character properties, case mapping, normalisation,
word and line breaking, and display width.

In KDOS its main users sit on the network path:

- [libidn2](#port-libidn2) links it. libidn2 turns an internationalised domain name into the form
  DNS carries.
- [libpsl](#port-libpsl) links it. libpsl reads the public suffix list that decides which domains
  may share a cookie.
- [curl](#port-curl), which links both, names it in its own `depends`.
- [gnutls](#port-gnutls) and [guile](#port-guile) link it directly.
- [gettext](#port-gettext) is built against it rather than its bundled copy.

The recipe is upstream's autotools build with no switches of its own.
