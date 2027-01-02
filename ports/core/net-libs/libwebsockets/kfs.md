## About

libwebsockets is a library for WebSocket and HTTP clients and servers. [ardour](#port-ardour) and
[ddnet](#port-ddnet) link it.

## Flags

- `-DLWS_WITH_LIBUV=ON` — run on [libuv](#port-libuv); the other event loops are off.
- `-DLWS_WITH_EVLIB_PLUGINS=OFF` — build the event loop into the library, not as a plugin.
- `-DLWS_WITHOUT_EXTENSIONS=OFF` — build the compression extension.
- `-DLWS_WITHOUT_TESTAPPS=ON`, `-DLWS_WITH_MINIMAL_EXAMPLES=OFF` — no test programs and no examples.

## Notes

Keep `-DLWS_WITH_HTTP3=OFF`; it is on by default. QUIC has no OpenSSL back end here, so with HTTP/3
configure silently moves the whole library to GnuTLS, which is not in `depends`.
