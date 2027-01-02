## About

FutureSQL runs a Qt program's SQLite queries on a thread of their own, so its window does not
freeze. Angelfish, Kontrast and other Kirigami applications keep their data with it.

## Flags

- `-D BUILD_EXAMPLES=OFF` — Examples and tests would make the configure require
  [qcoro](#port-qcoro), which is not in `depends`.
