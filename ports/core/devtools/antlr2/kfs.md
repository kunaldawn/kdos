## About
[ANTLR 2]{.idx} is the second generation of the ANTLR parser generator. A parser generator reads a
grammar, which is a formal description of a language's syntax, and writes the code that reads text
in that language. The port installs two things:

- the `antlr` tool, a Java program that turns a grammar into a lexer (the code that splits text
  into tokens) and a parser;
- `libantlr`, the C++ runtime that a generated C++ parser links.

ANTLR 2 grammars are not compatible with later ANTLR releases, so a program whose grammar is
written for it needs this version. [NCO](#port-nco) is the port that names it in `depends`.

## Flags
- `--enable-java`, `--enable-cxx` — Build the tool, `antlr.jar`, and the C++ runtime library. The
  tool is compiled with `javac`, the Java compiler from [openjdk](#port-openjdk).
- `--disable-python` — Install no Python runtime. The bundled `lib/python` module is Python 2
  code (`print` statements), which the tree's [python3](#port-python3) cannot run.
- `--disable-csharp` — Build no C# runtime. The tree carries no .NET or Mono compiler to build it
  with.
- `--disable-examples` — Build none of the example grammars.
- `prefix=$PKG/usr`, `libdir=$PKG/usr/lib` — The install directories, given to `make install`
  directly. `$PKG` is the staging root, the empty directory a port installs into instead of `/`.
  The usual way to pass it to `make install` is a variable called `DESTDIR`, but ANTLR's makefiles
  do not use `DESTDIR`, so the staging root goes into the prefix at install time. `configure`
  keeps `/usr` for the paths written into the installed `antlr` script.

## Patches
- `gcc-headers.patch` — Adds `#include <cstdio>` and `#include <cstring>` to `lib/cpp/antlr/CharScanner.hpp`. That header uses `EOF` (for `EOF_CHAR`) and C string functions without including either header, so without the patch it compiles only where another header happens to pull them in.
- `reproducible-timestamp.patch` — Makes `configure` take its `TIMESTAMP` from `SOURCE_DATE_EPOCH` instead of today's date, in `configure` and `configure.in` alike. `TIMESTAMP` is the build date compiled into `antlr.Version` and printed in the tool's version string, and `SOURCE_DATE_EPOCH` is the fixed date a reproducible build uses in place of the clock, so the version string is the same from build to build.

## Notes
- **The jar is rebuilt.** A jar is a Java archive, and it records the modification time of each
  entry in it. The jar that `make` writes therefore carries the time of the build. The `jar-tree`
  block after `make` unpacks `antlr/antlr.jar`, lists its files in a fixed order, and packs them
  again with the original manifest and every entry dated `SOURCE_DATE_EPOCH`. The repacked jar is
  the same from build to build.
- **One copy of the jar.** The install puts `antlr.jar` both in `/usr/lib` and in
  `/usr/share/antlr-<version>`. The installed `antlr` script reads `/usr/lib/antlr.jar`, so
  `build.sh` removes the second copy. It also removes `/usr/share/doc`, where the install puts
  `LICENSE.txt`, `README.txt` and `INSTALL.txt`.
