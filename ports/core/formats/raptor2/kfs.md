## About
Raptor reads and writes RDF in RDF/XML, Turtle, JSON and other syntaxes. [lrdf](#port-lrdf) needs it, for
the descriptions of LADSPA audio plugins.

## Flags
- `--with-www=none` — reads only `file:` addresses; the default is libcurl.
- `--enable-parsers="rdfxml ntriples turtle trig guess rss-tag-soup rdfa nquads json"` — all but GRDDL,
  which configure would add whenever libxslt is installed.

## Patches
- `libxml-2.11.0.patch` — removes two lines that set a field libxml2 does not have.

## Notes
Without [yajl](#port-yajl) configure only warns and drops the JSON parser. Without [icu](#port-icu) it
says nothing and skips the Unicode check. Keep both in `depends`.
