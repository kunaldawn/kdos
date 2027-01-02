## About
The English manuals and examples of [texlive](#port-texlive)'s packages, in the
[binhost](../../../../docs/kfs/17-appendices/glossary.md#binhost) only. kpkg removes HTML and PDF from
the package, so
[`texdoc` has no manual to open](../../../../docs/kdos/06-reference/known-gaps.md#texdoc-finds-no-manuals-and-html-and-pdf-manuals-are-not-installed).

## Notes
`TL_ROOTS` must be the same as in texlive's recipe, or `texdoc` lists manuals that are missing. The two
ports share `group = texlive` and are bumped together.

The manual and info pages are left out because texlive owns them. So are `.jar` and `.class` files,
which nothing here compiled.

Install the licence texts before the Perl block, which moves `lppl.txt` away. The package database is
[a bundle made by hand](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
