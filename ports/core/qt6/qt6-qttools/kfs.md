## About
Qt Tools is the set of helper programs and libraries that come with Qt 6 for people who write Qt
software. This port builds:

- Designer, for laying out a user interface, and Linguist, for translating one. Linguist comes
  with the command-line tools `lrelease` and `lupdate`.
- Assistant, Qt's documentation viewer.
- `qdbus`, `qtdiag`, `qtplugininfo`, `pixeltool` and the distance field generator.
- The QtHelp, QtUiTools and QtDesigner libraries.

A Qt 6 port that ships translations runs this port's `lrelease` while it builds. A program that
loads `.ui` files, the interface descriptions Designer writes, when it runs links QtUiTools.

## Flags
- `-DFEATURE_clang=OFF` — with `-DFEATURE_qdoc=OFF`: build nothing against libclang, the Clang
  compiler's library, and leave out QDoc. QDoc is Qt's documentation generator and the one part
  of the module that uses libclang. The configure step, where CMake looks at what is installed
  and decides what to build, still searches for libclang. [clang](#port-clang) is installed in an
  earlier phase and is not in `depends`, so left to the configure, QDoc would be built whenever
  libclang is found.
- `-DFEATURE_assistant=ON` — with `designer`, `linguist`, `qdbus`, `qtdiag`, `pixeltool`,
  `qtplugininfo` and `distancefieldgenerator`: ask for each tool by name, so that one that cannot
  be built stops the configure.

## Notes
Like every Qt 6 module but `qt6-qtbase`, this port passes no install paths of its own (see
[How Qt 6 is built](../../../../docs/kdos/05-developer/writing-ports.md#how-qt-6-is-built)).

The layout that `qt6-qtbase` sets links each user-facing tool into `/usr/bin` with a `6` suffix.
The Qt 6 tools then sit beside Qt 5's, which carry `-qt5` names.
