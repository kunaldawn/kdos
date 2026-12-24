## About
[KOReader]{.idx} is an e-book and document reader for EPUB, PDF, DjVu, FB2, MOBI and comic book
archives. It is written in Lua and runs on LuaJIT, a just-in-time compiler for that language. It
uses crengine for reflowable formats, where the text is laid out again to fit the window, and
MuPDF and DjVuLibre for fixed-layout ones.

KOReader is made for e-ink readers. This port makes its desktop build, which draws its own
interface in an SDL3 window with no toolkit. Every library it runs on, apart from SDL3 and the
system's C and C++ runtimes, is built by its own `base` tree and installed privately under
`/usr/lib/koreader`.

## Flags
- `TARGET=` — Chooses what to build for. An empty target is upstream's desktop build, which it
  calls the emulator. It uses SDL for the window, input and audio, against the system's
  [SDL3](#port-sdl3).
- `KODEBUG=` — An empty `KODEBUG` asks for a release build. The desktop build defaults to a
  debug one (`-Og`, no `NDEBUG`).
- `VERBOSE=` — Overrides any `VERBOSE` in the environment with an empty one. With `VERBOSE` and
  `V` both empty, `base` marks its makefiles `.SILENT` and adds no make trace or `ninja -v`.
- `TARGET_CFLAGS=` — Replaces the desktop build's `-march=native` with nothing. That option
  would tune every library to the processor of the machine that built it.
- `QFLAGS=-fstack-clash-protection`, `COMPAT_LDFLAGS=-Wl,-z,now` — Carry the tree's hardening,
  the compiler and linker options that make a bug harder to exploit, into this build. `base`
  assigns its own `CFLAGS`, `CXXFLAGS` and `LDFLAGS` and does not read the tree's, so without
  these two the hardening would be lost. `QFLAGS` (empty under GCC) is part of every C and C++
  compile line, and `COMPAT_LDFLAGS` is appended to every link. Through them the tree's
  `-fstack-clash-protection` and `-z now` reach the third-party libraries and KOReader's own
  code.
- `unset PKG_CONFIG_PATH` — Clears a variable that tells pkg-config, the tool a build asks where
  a library is, which directories to search first. `base` points `PKG_CONFIG_LIBDIR` at its
  staging directory and, for the desktop build, leaves `PKG_CONFIG_PATH` alone. The
  [chroot](../../../../docs/kdos/06-reference/glossary.md#chroot)'s `PKG_CONFIG_PATH` names
  `/usr/lib/pkgconfig`, so the system's Leptonica and Tesseract would be found before `base`'s
  patched copies. k2pdfopt calls the additions in those patched copies, and stops compiling
  against the system's.

## Patches
- `koreader-sh-enable-ko-multiuser.patch` — Exports `KO_MULTIUSER=1` in the `koreader.sh` launcher, so settings, history and caches go to `~/.config/koreader` instead of the read-only install directory.
- `koreader-sdl-app-id.patch` — Exports `SDL_APP_ID=rocks.koreader.KOReader` in the launcher. The app_id is the name a window gives the desktop to identify its program. The process SDL runs in is `luajit`, whose name would otherwise be the window's app_id. The menu entry's `StartupWMClass` names the same id.

## Notes
- **Two sources, one made by hand.** The first source is the KOReader superproject with its
  submodules (`base`, crengine, fonts and translations), as Alpine mirrors it.

  `base` builds its third-party libraries (LuaJIT, MuPDF, the libraries crengine needs,
  DjVuLibre, HarfBuzz, SQLite and the rest) at pinned versions. It downloads each one at build
  time into `base/thirdparty/<project>/build/downloads`, as a tarball checked by MD5 or a git
  clone at a pinned revision.

  The second source is those downloads, packed by hand after
  `make TARGET= KODEBUG= download-all`. With each archive present and each clone at its
  revision, the download step reaches nothing and git checks the revisions out offline.
  `build.sh` unpacks this second source over the source tree before anything else. How to
  rebuild it on a version bump is in
  [A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
- **What ships as upstream made it.** The fonts in the tree and the certifi CA bundle are
  installed as they come. Both are exempt under
  [What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).
- **The install is the emulator tree.** `make` leaves the finished program in
  `koreader-emulator-*/koreader`. `build.sh` then does three things:

  - it copies that directory, with links resolved, to `/usr/lib/koreader`;
  - it links `/usr/bin/koreader` to the program's `koreader.sh`;
  - it removes the debug files (`*.dbg`) and the test suite (`spec`).

  `git-rev` is written by hand, because the tarball is not a git checkout and KOReader shows
  that file as its version.
- **English only.** Every translation is a directory under `l10n`, read as `.po` at run time.
  The tree-wide language prune does not match those directories, so `build.sh` removes them.
  The interface falls back to its built-in English strings.
- **The menu entry is KDOS's own.** `build.sh` writes `rocks.koreader.KOReader.desktop`, which
  claims no MIME type. Upstream's own entry claims PDF, PNG, ZIP, HTML and plain text among many
  types that belong to other programs. `build.sh` also rasterises upstream's SVG icon to PNGs,
  which the session's icon lookup reads.
