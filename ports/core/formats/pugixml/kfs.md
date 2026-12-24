## About
pugixml is a small, fast C++ library that reads XML. It loads a document into a DOM-style tree of
objects and answers XPath 1.0 queries, which pick nodes out of that tree by a path expression.
Desktop applications use it to read their XML formats and project files.
[libkiwix](#port-libkiwix) reads its OPDS catalogues with it, and [blender](#port-blender),
[darktable](#port-darktable), [audacity](#port-audacity), [mkvtoolnix](#port-mkvtoolnix),
[musescore](#port-musescore) and [filezilla](#port-filezilla) link it.

## Flags
- `-DBUILD_SHARED_LIBS=ON` — Build the shared library `libpugixml.so`. Upstream's default is a
  static archive, which would put a private copy of the parser into every program that links it.
