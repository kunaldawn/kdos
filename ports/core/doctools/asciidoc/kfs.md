## About
The original Python tools for AsciiDoc, `asciidoc` and `a2x`. [git](#port-git),
[calcurse](#port-calcurse), [imv](#port-imv) and others make their manual pages with them.
[asciidoctor](#port-asciidoctor) is another program.

## Notes
`a2x` needs [docbook-xml](#port-docbook-xml), [docbook-xsl](#port-docbook-xsl) and `xsltproc`, with
`XML_CATALOG_FILES=/etc/xml/catalog`: the build has no network, and the catalogue maps the stylesheet
addresses to local files.

Do not use `make install`. It calls pip without the switches that keep it off the network.
