## About
Qt Tools holds Qt 5's Designer, Linguist and Assistant, and `lrelease`, which Qt 5 ports run to build
their translations.

## Flags
- `-no-feature-qdoc` — leave out the documentation generator, which is built whenever
  [clang](#port-clang) is found.

## Notes
The switches come after `--` on the `qmake` line; before it, qmake takes them as its own.
