## About

QCoro lets a Qt program wait for a reply, a D-Bus call or a timer with C++ `co_await`. Plasma,
Discover, kio-extras and several Gear applications need it.

## Flags

- `-D USE_QT_VERSION=6` — Upstream falls back to Qt 5 when a Qt 6 module is missing; with this, the
  configure stops.
- `-D QCORO_BUILD_EXAMPLES=OFF` — Upstream builds them by default.

## Notes

The QML part uses Qt's private API. Rebuild the port with every Qt release.
