## About
libxml2 is GNOME's XML library, with `xmllint` and `xmlcatalog`. More than a hundred ports use it. Its
catalogue, `/etc/xml/catalog`, lets documentation builds find DocBook with no network;
[docbook-xsl](#port-docbook-xsl) writes that file.

## Flags
- `--sysconfdir=/etc` — also decides where the default catalogue is.
- `--with-icu` — reads encodings that musl's iconv does not know.
- `--with-history` — gives `xmllint --shell` line editing.
- `--with-zlib` — reads gzip-compressed XML; upstream's default is off.
- `--with-python` — [itstool](#port-itstool) imports the module. The bindings are made from doxygen's
  output, so doxygen is in `depends`.

## Notes
`build.sh` installs the release's own manual pages. `--with-docs` would make them again with
[libxslt](#port-libxslt), which needs libxml2 first.

[gettext](#port-gettext) cannot link this port: libxml2 needs doxygen, which needs bison and so gettext.

libxml2 has no HTTP client. A program that gives it an `http://` address
[gets an error](../../../../docs/kdos/06-reference/known-gaps.md#spatialite-cannot-load-a-wfs-layer-from-a-url).
