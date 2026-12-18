## About
Raptor is the RDF syntax library of the Redland project. RDF is the data format of the semantic
web, in which every statement is a triple. Raptor parses and writes it in RDF/XML, Turtle,
N-Triples, N-Quads, TriG, JSON and other syntaxes, and it installs the `rapper` command-line
converter. It is in the tree for [lrdf](#port-lrdf), the library audio programs use to read the
RDF descriptions of LADSPA plugins.

## Flags
- `--with-www=none` — Build with no WWW library, so Raptor reads only `file:` URIs itself. A
  document at any other address has to be fetched by the calling program and handed over.
  Upstream's default is libcurl.
- `--enable-parsers="rdfxml ntriples turtle trig guess rss-tag-soup rdfa nquads json"` — Build these
  parsers: every one upstream offers except GRDDL, which needs libxslt. Naming them as a list
  keeps the set from changing with what happens to be installed. Left at its default, configure
  adds GRDDL whenever [libxslt](#port-libxslt) is present. The JSON parser needs
  [yajl](#port-yajl); if it is missing, configure drops the parser with only a warning.
- `--enable-serializers="rdfxml rdfxml-abbrev turtle mkr ntriples rss-1.0 dot html json atom nquads"`
  — Build every serializer (the code that writes one syntax) upstream offers, named for the same
  reason.
- `--disable-gtk-doc` — Do not rebuild the API reference with gtk-doc. The pre-built reference in
  the tarball is still installed by `make install`, and `build.sh` deletes `/usr/share/gtk-doc`
  afterwards.

## Patches
- `libxml-2.11.0.patch` — Comments out the two lines in `raptor_libxml.c` that set the `checked` field of a libxml2 entity. libxml2 dropped that member from `xmlEntity` in the commit the patch's first line links, so against the tree's libxml2 the lines do not compile.

## Notes
configure finds [icu](#port-icu) through pkg-config and uses it for the Unicode NFC check the
RDF/XML parser performs. Without ICU the check is skipped, with no error.
