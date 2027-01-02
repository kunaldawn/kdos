## About

LibVNCServer is two C libraries for VNC. [krfb](#port-krfb) shares the desktop with `libvncserver`,
and [krdc](#port-krdc) and [Remmina](#port-remmina) connect to other machines with `libvncclient`.

## Flags

- `-DWITH_OPENSSL=ON`, `-DWITH_GNUTLS=OFF`, `-DWITH_GCRYPT=OFF` — one library for encryption,
  whatever else is installed.
- `-DWITH_SDL=OFF`, and the GTK, Qt, XCB, FFmpeg and libsshtunnel ones — only the example programs
  use them.
- `-DWITH_EXAMPLES=OFF` — no example programs.

## Notes

A `WITH_` switch only means "look for it". A library that is missing, such as [lzo](#port-lzo) or
[cyrus-sasl](#port-cyrus-sasl), is left out without an error, so keep each one in `depends`.
