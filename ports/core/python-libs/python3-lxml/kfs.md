## About
[lxml]{.idx} lets Python programs read, change and write XML and HTML. It does so by binding two
C libraries, [libxml2](#port-libxml2) and [libxslt](#port-libxslt), to Python. It offers the
ElementTree API, XPath, XSLT, XML Schema and an HTML parser.

It is the XML parser the tree's document tools build on, among them [calibre](#port-calibre),
[ocrmypdf](#port-ocrmypdf), [inkscape](#port-inkscape)'s extensions and
[fonttools](#port-fonttools).

## Notes
`lxml.etree` links the system `libxml2.so`, `libxslt.so` and `libexslt.so`. lxml's `setup.py`
builds against the installed libraries unless it is given its `--static-deps` option, which
downloads and compiles private copies. The recipe passes no such option.

lxml is written in Cython, a language that is translated to C and then compiled. The source
distribution ships the C files already generated from lxml's Cython sources. `setup.py` compiles
those as they are unless `--with-cython` is given or one of them is missing.
