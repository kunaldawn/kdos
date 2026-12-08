## About

FutureSQL is a library that lets a Qt program use an SQLite database without freezing its
interface. It runs the SQLite queries on a thread of its own and hands the results back as
`QFuture`s, Qt's objects for a value that arrives later, so the program reads and writes its
database without blocking. It also maps result rows onto C++ structs, and it runs schema
migrations (the steps that change a database's layout) from a directory of SQL files.

Angelfish, Kontrast and other Kirigami applications keep their data with it. The library is
`libfuturesql6`, found with `find_package(FutureSQL6)`.

## Flags

- `-D BUILD_WITH_QT6=ON` — Builds the library against Qt 6. The project asks ECM, KDE's shared
  set of CMake scripts, for a version older than KDE Frameworks 6, so ECM's `QtVersionOption`
  would otherwise pick Qt 5.
- `-D BUILD_EXAMPLES=OFF` — Builds no example programs. Off is upstream's default too. The
  recipe names it because the examples, like the tests, make the configure step require
  [qcoro](#port-qcoro), which this port's `depends` does not name.

## Notes

The queries go through `QSQLITE`, the SQLite driver of Qt SQL.
[qt6-qtbase](#port-qt6-qtbase) builds that driver over the system [sqlite](#port-sqlite), so
the library links no SQLite of its own.

A program that waits for a future with `co_await`, as Angelfish does, names qcoro as its own
dependency.
