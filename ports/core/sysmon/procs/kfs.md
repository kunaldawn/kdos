## About

procs lists processes like `ps`, in coloured columns and with a search.

## Flags

- `XML_CATALOG_FILES=/etc/xml/catalog` — Let `xsltproc` find the DocBook files on disk. Otherwise it
  asks the network for them.

## Notes

cargo does not build the manual page. `build.sh` makes it with `a2x`, so [asciidoc](#port-asciidoc),
[docbook-xsl](#port-docbook-xsl) and libxslt are in `depends`.
