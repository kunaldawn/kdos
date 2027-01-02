## About
The parser generator that builds many ports, [linux](#port-linux) and [mesa](#port-mesa) among them.

## Patches
`html-xsltproc-from-path.patch` fixes CVE-2026-56389. CVE-2026-56390, in which a grammar can name any
output file, stays open: its fix needs a newer Bison to regenerate Bison's own parser. Run it only on
grammars you trust.

## Notes
- Bison runs `/usr/bin/m4` each time, so [m4](#port-m4) is needed at run time too.
- gettext is in `depends` for its libtextstyle. configure probes for it, and without it the diagnostics have
  no colour.
