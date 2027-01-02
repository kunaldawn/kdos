## Notes

- The source is a tag archive with no finished manual, so asciidoc and a2x are both needed. Do not
  use `--with-asciidoc` alone: it leaves `calcurse.1` with no rule, and the build fails after
  everything has compiled.
- a2x finds docbook-xsl only through `XML_CATALOG_FILES`. Without it, xsltproc exits 5.
