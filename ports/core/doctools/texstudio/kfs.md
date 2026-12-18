## About
[TeXstudio]{.idx} is an editor for LaTeX documents. LaTeX is a typesetting system in which you
write a document as plain text with markup commands, and a compiler turns it into a PDF. The
editor offers:

- command and reference completion;
- a structure view;
- spelling and grammar checking;
- a built-in PDF viewer kept in step with the source through SyncTeX.

TeXstudio does not compile documents itself. It runs the compilers of [texlive](#port-texlive),
which is in `depends` for that reason. It is a Qt 6 application.

## Flags
- `-D QT_VERSION_MAJOR=6` — build against Qt 6. Left unset, upstream looks for Qt 6 and then Qt 5,
  and builds against the first it finds.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Hunspell=ON` — stop the configure step with an error when the
  system's [hunspell](#port-hunspell), the spelling checker library, is missing. Upstream looks
  for it quietly and compiles its own copy under `src/hunspell` when it is absent.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_QuaZip-Qt6=ON` — the same for [quazip](#port-quazip). Without
  `QuaZip-Qt6` TeXstudio looks for an older `QuaZip` package. When that is missing too, it
  compiles its bundled copy under `src/quazip` and links it statically, which means the copy
  becomes part of the TeXstudio program.
- `-D CMAKE_DISABLE_FIND_PACKAGE_QTermWidget=ON` — skip the search for QTermWidget, the library
  behind the optional built-in terminal panel. The tree does not carry that library.
- `-D TEXSTUDIO_ENABLE_MEDIAPLAYER=ON` — let the viewer play videos embedded in PDF files,
  through Qt Multimedia. Upstream leaves this off by default.
- `-D TEXSTUDIO_ENABLE_TESTS=OFF` — build no internal tests. This is upstream's default; the
  recipe names it.

## Patches
- `no-update-check.patch` — in `src/configmanager.cpp`, changes the default of the `Update/AutoCheck` setting from `true` to `false`, so TeXstudio does not check for a newer release on its own; the check stays available in its preferences, where the user can turn it on.

## Notes
The PDF viewer exists only when the configure step finds `poppler`, `poppler-cpp` and
`poppler-qt6` through pkg-config, the tool a build uses to locate installed libraries. Without
them upstream compiles TeXstudio with `NO_POPPLER_PREVIEW` and reports no error. `build.sh`
therefore reads `CMakeCache.txt`, the file where CMake records what it found, after the
configure step. It stops unless `POPPLER_FOUND` is set, so a TeXstudio with no PDF preview
cannot be packaged.

After the install, `build.sh` removes every file in `/usr/share/texstudio` that belongs to a
language other than English:

- the translation catalogues (`*.qm`);
- the spelling dictionaries, thesauri, hyphenation patterns and grammar word lists upstream
  ships for other languages.

It keeps the `en_*`, `th_en_*` and `hyph_en_*` files. The HTML manual under
`/usr/share/doc/texstudio` stays, because the Help menu opens it. The tree's
[HTML prune](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)
exempts that directory.
