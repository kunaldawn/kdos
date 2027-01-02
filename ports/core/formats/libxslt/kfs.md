## About
libxslt transforms XML with XSLT stylesheets, as a library and as `xsltproc`. Most ports that make
manual pages from DocBook run it with [docbook-xsl](#port-docbook-xsl). GIMP, Inkscape, LibreOffice and
darktable link the library.

## Notes
configure does not read the path in `--with-python`. It takes the first Python on `PATH`.
