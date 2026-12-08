## About
Qt HTTP Server for Qt 6 is a small HTTP server library. An application embeds it to serve a
local interface over HTTP, the protocol of the web. It provides:

- a `QHttpServer` with request routing on URL patterns and handler return types;
- responses built from Qt types;
- the upgrade of a connection to a WebSocket.

In KDOS, [arianna](#port-arianna) serves the open book to its reader view through it.

## Flags
- `-DCMAKE_REQUIRE_FIND_PACKAGE_Qt6WebSockets=ON` — makes Qt WebSockets a requirement. Upstream
  looks for it as an optional component. Without it the library builds with no WebSocket upgrade,
  with only a `Failed to find optional Qt component "WebSockets"` warning, so the flag turns that
  loss into a stopped build.
  [qt6-qtwebsockets](#port-qt6-qtwebsockets) is in `depends`.

## Notes
Like every Qt 6 module but `qt6-qtbase`, it passes no install paths of its own (see [How Qt 6 is built](../../../../docs/kdos/05-developer/writing-ports.md#how-qt-6-is-built)).
