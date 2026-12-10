## About

libwebsockets is a C library for WebSocket and HTTP clients and servers. WebSocket is a protocol
that keeps a two-way connection open between a program and a server. On KDOS,
[ardour](#port-ardour) and [ddnet](#port-ddnet) link it.

## Flags

- `-DLWS_WITH_SSL=ON` — encrypt connections with TLS, the protocol behind `https` and `wss`,
  through [openssl](#port-openssl). `-DLWS_WITH_MBEDTLS=OFF` and `-DLWS_WITH_WOLFSSL=OFF` name
  the other TLS libraries off.
- `-DLWS_WITH_HTTP3=OFF` — build no HTTP/3. HTTP/3 runs over QUIC, a transport for which
  libwebsockets has no OpenSSL back end, so with HTTP/3 on the configure step switches the whole
  library from OpenSSL to GnuTLS. The library then links `libgnutls.so.30`, which is
  not in `depends`, and no OpenSSL at all. HTTP/3 is on by default upstream.
- `-DLWS_WITH_LIBUV=ON` — run the library's event loop on [libuv](#port-libuv), and
  `-DLWS_WITH_EVLIB_PLUGINS=OFF` builds it into the library rather than as a plugin loaded at run
  time. The other event loops (libev, libevent, GLib, sd-event) are off.
- `-DLWS_WITH_ZLIB=ON` — compress with [zlib](#port-zlib), with `-DLWS_WITHOUT_EXTENSIONS=OFF`
  building the WebSocket compression extension, permessage-deflate.
- `-DLWS_WITHOUT_TESTAPPS=ON` — and `-DLWS_WITH_MINIMAL_EXAMPLES=OFF`: install no test programs
  and no examples.
