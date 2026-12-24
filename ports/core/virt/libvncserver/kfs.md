## About

LibVNCServer is a pair of C libraries for VNC, a protocol that lets you see and control one
computer's screen from another over a network. `libvncserver` is for writing a VNC server, the
program that shares a screen. `libvncclient` is for writing a viewer, the program that shows it.

Three programs in KDOS use them. [krfb](#port-krfb) serves the desktop over VNC with
`libvncserver`. [krdc](#port-krdc) and [Remmina](#port-remmina)'s VNC plugin connect to other
machines with `libvncclient`. Only the libraries are built.

## Flags

- `-DLIBVNCSERVER_INSTALL=ON`, `-DBUILD_SHARED_LIBS=ON` — Generate the install target, and build
  shared libraries, which are the kind a program loads when it starts. Both are upstream's
  defaults on Linux.
- `-DWITH_ZLIB=ON`, `-DWITH_LZO=ON`, `-DWITH_JPEG=ON`, `-DWITH_PNG=ON` — Use the compression
  libraries behind the zlib, ZRLE, Tight and TightPNG encodings, which are the ways VNC packs
  screen contents for sending. With LZO found, the bundled miniLZO is not compiled. Each of
  upstream's `WITH_` switches means "search for", and a library it does not find is left out
  without an error. So that nothing goes missing, the recipe names every one of them and
  lists the libraries in `depends`.
- `-DWITH_THREADS=ON`, `-DWITH_TIGHTVNC_FILETRANSFER=ON` — Turn on thread support, and the
  TightVNC file transfer extension, which upstream builds only with threads.
- `-DWITH_OPENSSL=ON` — Use OpenSSL as both the TLS layer, which encrypts the connection, and the
  cryptographic backend. It is used for VeNCrypt, Apple Remote Desktop and MSLogon
  authentication.
- `-DWITH_GNUTLS=OFF`, `-DWITH_GCRYPT=OFF` — Turn off the alternative TLS and cryptography
  libraries. Both are ports, and with them off the backend cannot change with what the build root
  holds.
- `-DWITH_SASL=ON` — Turn on SASL authentication, a standard way for a server to check who is
  connecting, through [cyrus-sasl](#port-cyrus-sasl). It is there for servers that ask for it.
- `-DWITH_WEBSOCKETS=ON`, `-DWITH_IPv6=ON`, `-DWITH_24BPP=ON` — Turn on WebSocket transport, IPv6
  and 24-bit pixel formats. All three are upstream's defaults.
- `-DWITH_SYSTEMD=OFF` — Turn off systemd socket activation, which would link libsystemd. KDOS
  has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
- `-DWITH_SDL=OFF`, `-DWITH_GTK=OFF`, `-DWITH_QT=OFF`, `-DWITH_XCB=OFF`, `-DWITH_FFMPEG=OFF`,
  `-DWITH_LIBSSHTUNNEL=OFF` — Do not search for the libraries that only upstream's example
  programs use. Those programs are the SDL, GTK and Qt example viewers, the `x11` example server
  (XCB with its XTest and keysyms libraries), the VNC-to-MPEG encoder and the SSH-tunnelled
  client.
- `-DWITH_EXAMPLES=OFF`, `-DWITH_TESTS=OFF` — Leave out the example programs and the tests.
