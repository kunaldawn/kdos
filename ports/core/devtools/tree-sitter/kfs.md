## About
[tree-sitter]{.idx} turns source text into a syntax tree and updates the tree as you type. The port
has the command, which compiles a grammar's parser, and the C library that the parser runs on.
[lldb](#port-lldb) colours code with it.

## Flags
- `LIBCLANG_PATH=/usr/lib` — The command's JavaScript engine is bound with [clang](#port-clang)'s library.
- `PREFIX=/usr`, `LIBDIR=/usr/lib` — For the makefile, which also writes `LIBDIR` into `tree-sitter.pc`.

## Notes
[neovim](#port-neovim) does not use this library. It builds the release that its own recipe names.
