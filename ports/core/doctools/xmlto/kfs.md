## About
xmlto converts DocBook to manual pages, HTML or text with `xsltproc`. [git](#port-git),
[alsa-utils](#port-alsa-utils) and [zbar](#port-zbar) make their manual pages with it.

## Flags
- `PAPER_CONF=paperconf` — keeps a bare name in the script.
  [libpaper](#port-libpaper) comes in a later phase, and configure would record whether it was there.

## Notes
The build makes its own manual pages, so it needs `XML_CATALOG_FILES` and
[docbook-xsl](#port-docbook-xsl). The release has no `configure`; `autoreconf` makes it.
