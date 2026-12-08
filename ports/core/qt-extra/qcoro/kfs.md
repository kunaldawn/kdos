## About

QCoro lets a Qt program use C++20 coroutines. A coroutine is a function that can pause while it
waits for a result and carry on from where it stopped when the result arrives. With QCoro, a
program can `co_await` a `QNetworkReply`, a D-Bus pending call, a `QProcess`, a timer, a socket or
a QML-facing task, instead of chaining the steps together through Qt signals.

The package is a set of shared libraries: `libQCoro6Core`, with one more library beside it for
each Qt module. It also installs CMake packages named `QCoro6`, with a component for each, which
is how another project's build finds them.

In KDOS, plasma-workspace, powerdevil, plasma-nm and Discover require it, and so does kio-extras'
`sftp:/` worker. The Gear applications that `co_await` a [futuresql](#port-futuresql) query build
on it too.

## Flags

- `-D CMAKE_INSTALL_LIBDIR=lib` — Names the directory the libraries are installed in, under the
  `/usr` prefix. QCoro is a plain CMake project that includes `GNUInstallDirs` itself and reads no
  ECM install variable (ECM is KDE's set of CMake helpers), so the recipe names the directory the
  CMake way.
- `-D BUILD_SHARED_LIBS=ON` — Build shared libraries, which programs load when they run. QCoro
  declares its libraries with no type, so CMake's default makes them static archives, and every
  consumer would then copy them into itself.
- `-D USE_QT_VERSION=6` — Build against Qt 6 only. Upstream looks for Qt 6 and falls back to
  Qt 5. With the version named, a missing Qt 6 module stops the configure step instead of
  selecting the other Qt.
- `-D QCORO_BUILD_EXAMPLES=OFF` — Build no example programs. Upstream builds them by default,
  and they install nothing.
- `-D QCORO_WITH_QTDBUS=ON` — Build the `QCoro6DBus` component, for `co_await` on a
  `QDBusPendingCall`.
- `-D QCORO_WITH_QTNETWORK=ON` — Build the `QCoro6Network` component, which covers replies,
  sockets and servers.
- `-D QCORO_WITH_QTWEBSOCKETS=ON` — Build the `QCoro6WebSockets` component, over
  [qt6-qtwebsockets](#port-qt6-qtwebsockets).
- `-D QCORO_WITH_QTQUICK=ON` — Build the `QCoro6Quick` component, an image provider whose loading
  is a coroutine. With this switch on, the configure step also requires Qt Quick's private module,
  `QuickPrivate`. The component's own source includes only public Qt Quick headers and links only
  the public libraries.
- `-D QCORO_WITH_QML=ON` — Build the `QCoro6Qml` component, which hands a coroutine to QML as a
  promise-like task. It uses Qt Qml's private API (`private/qjsvalue_p.h`, linked through
  `Qt::QmlPrivate`), so the library is tied to the Qt release it was built against.
- `-D QCORO_WITH_QTTEST=ON` — Build the `QCoro6Test` component, header-only helpers that a
  consumer's own tests include.

Each `QCORO_WITH_*` switch is on by default upstream on Linux. The recipe names them anyway, so a
component that a consumer requires cannot drop out of the package unnoticed.

## Notes

Coroutines need C++20. `QCoro6Coro`'s CMake package installs the `qcoro_enable_coroutines()`
macro, which adds GCC's `-fcoroutines`. A project that uses QCoro calls that macro itself.

The package refuses `find_package(QCoro6)` with no component, so a consumer always names the
components it uses.
