## About

libxslt is a processor for XSLT, a language for transforming one XML document into another
document. It is built on [libxml2](#port-libxml2). It comes with libexslt, which provides the EXSLT
extension functions, and with `xsltproc`, its command-line tool.

In KDOS its main work is at build time. Every port that renders manual pages from DocBook runs
`xsltproc` with the [docbook-xsl](#port-docbook-xsl) stylesheets, directly or through
[xmlto](#port-xmlto) and [asciidoc](#port-asciidoc)'s `a2x`. Applications link it too, among them
GIMP, Inkscape, LibreOffice, darktable and digiKam.

docbook-xsl's patch makes its string replacement call `str:replace`, an EXSLT function libexslt
provides, when the processor has it; see that port's page.

## Flags

- `--with-python=/usr/bin/python3` — Builds the Python bindings, the `libxslt` module and its
  `libxsltmod.so`. configure tests only whether the value is `no`, which upstream's default is
  not. It finds the interpreter itself with `AM_PATH_PYTHON`, so the path given here is not read.
