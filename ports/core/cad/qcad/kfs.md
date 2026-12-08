## About
[QCAD]{.idx} is a 2D CAD program for technical drawings, plans and parts. It works in DXF, a
common file format for CAD drawings. DWG import and export belong to the proprietary QCAD
Professional and are not in this build.

Most of QCAD's interface and tools are written in ECMAScript, the standard language behind
JavaScript. `QJSEngine`, from Qt 6's QML module, runs those scripts. They reach the C++ code
through two bindings layers released beside QCAD: `qtjsapi` gives the scripts Qt's API and
`qcadjsapi` gives them QCAD's own. The port builds the community edition with all three, which
is why the recipe has three sources at one version.

## Flags
- `-DBUILD_QT6=ON` — builds against Qt 6. It is upstream's default. The recipe names it because
  the main tree's `CMakeInclude.txt` selects Qt 5 when it is off, while both bindings layers find
  Qt 6 unconditionally.
- `-DCMAKE_SKIP_RPATH=ON` — writes no RPATH into any binary. An RPATH is a list of directories,
  stored inside a program, where it looks for its shared libraries. `build.sh` copies the program
  and its libraries straight out of the build directories, with no install step to rewrite them.
  CMake's build-tree RPATH would therefore ship pointing into the work directory, which the
  [package lint](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)
  refuses. The libraries are found through the wrapper described below instead.

## Patches
- `musl-fcloseall.patch` — in the bundled openNURBS (`src/3rdparty/opennurbs/opennurbs_defines.cpp`), `ON::CloseAllFiles()` returns `EOF` on a Linux C library that is not glibc, the branch upstream already takes on macOS, Android and WebAssembly. `fcloseall()` is a GNU extension that musl, the C library KDOS uses, does not declare, so the unpatched call does not compile.
- `no-execinfo.patch` — in `src/core/RDebug.cpp`, the `<execinfo.h>` include and the body of `RDebug::printBacktrace()` are compiled only when `__has_include(<execinfo.h>)` holds. musl has no such header, so on KDOS the function prints nothing.

## Notes
**Three sources, built in order.** The two bindings layers are separate CMake projects. They
find the main tree by relative path, `../qcad`, and write their libraries back into it: `qtjsapi`
into `release/` and `qcadjsapi` into `plugins/`. `qcadjsapi` also reads
`../qcad/CMakeInclude.txt` and the headers under `../qcad/src` and `../qtjsapi`. kpkg unpacks the
three sources beside each other as `qcad-<version>`, `qtjsapi-<version>` and
`qcadjsapi-<version>`, so `build.sh` first makes the symbolic links `qcad` and `qtjsapi` in
`$SRC_ROOT` that those paths name. The order matters: `qcadjsapi` links the main tree's libraries
(`qcadcore`, `qcadgui` and the rest) and `qtjsapi`'s, so it is built after both.

Without the two layers QCAD starts with no menus, since its menus and tools are scripts.

**The scripts.** They are compiled into the `qcadscripts` plugin as Qt resources, which are
files stored inside a binary. The `.qrc` lists that name them are regenerated at build time by
`src/scripts/update_qrc.sh`, a bash script, which is why [bash](#port-bash) is in `depends`.

**The installed layout.** Everything is installed under `/usr/lib/qcad`, laid out as upstream's
run-in-place tree: `qcad-bin`, its libraries, `plugins/`, and the fonts, patterns, line types,
part libraries, themes and examples it reads relative to itself. `/usr/bin/qcad` is a small
wrapper that puts `/usr/lib/qcad` on `LD_LIBRARY_PATH`, the variable that tells the system where
else to look for shared libraries, and runs `qcad-bin`.

`fonts/qt` is removed. It holds DejaVu and Bitstream Vera TrueType faces, Type 1 faces (Utopia,
Charter, Courier, Luxi) and Qt's prerendered QPF fonts. QCAD's `--help` text names the directory
as a `QT_QPA_FONTDIR` for running it in a server environment. Nothing in the program loads it by
itself, and on the desktop Qt finds fonts through fontconfig. QCAD's own CXF stroke fonts in
`fonts/` stay.

**The desktop entry.** It is `build.sh`'s own, named `org.QCAD.qcad-bin.desktop` after the
window's Wayland app id. QCAD sets no desktop file name, so Qt makes the app id from its
organisation domain, `QCAD.org`, reversed, and the executable's name, `qcad-bin`. KWin finds a
Wayland window's icon only in the entry whose file name is that app id. The icon keeps upstream's
name, `org.qcad.QCAD`.

**The first-start dialog.** It asks for the language, units and paper size, and it has a
fixed-height layout: at the system font's metrics its last line ("…later in the Preferences
Dialog") is cut off. The settings it offers are all in Edit > Application Preferences.
