## About
Qt Tools holds Qt 6's Designer, Linguist, Assistant and `qdbus6`, the libraries behind them, and
`lrelease`, which Qt 6 ports run to build their translations.

## Flags
- `-DFEATURE_clang=OFF`, `-DFEATURE_qdoc=OFF` — leave out the documentation generator, which is built
  whenever [clang](#port-clang) is found.
