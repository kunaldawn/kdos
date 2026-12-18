## About

AsciiDoc is a way to write documents and manual pages as plain text with light markup. This port
installs the two programs that read it: `asciidoc`, and `a2x`, a front end that renders AsciiDoc
through DocBook (an XML format for technical documents) into a manual page, HTML or other formats.
It is the original Python implementation, `asciidoc-py`. Asciidoctor is a different program and
has a port of its own.

In KDOS it is a build tool. git, calcurse, imv, libtraceevent, ocl-icd and the other ports that
depend on it write their manual pages in AsciiDoc and run `asciidoc` or `a2x` to make them (see
[Manual pages](../../../../docs/kdos/05-developer/writing-ports.md#manual-pages)).

`a2x -f manpage` works in three steps, and the last two use other ports:

- It writes DocBook.
- It checks the result with `xmllint --nonet --valid` against the DTD from
  [docbook-xml](#port-docbook-xml). A DTD (document type definition) is the set of rules that says
  what a valid document may contain.
- It converts the result with `xsltproc` and the [docbook-xsl](#port-docbook-xsl) stylesheets.

That is why docbook-xml, libxslt and docbook-xsl are in `depends`. `xmllint` comes with
[libxml2](#port-libxml2), which libxslt depends on.

## Flags

- `XML_CATALOG_FILES=/etc/xml/catalog` — Names the XML catalogue libxml2 reads. A catalogue is a
  file that maps the addresses documents name onto local files. `make` renders `asciidoc.1` and
  `a2x.1` by running `a2x` from the source tree, and the manual-page stylesheet it applies imports
  `http://docbook.sourceforge.net/release/xsl/current/manpages/docbook.xsl`. The catalogue maps
  that address onto the installed docbook-xsl. The file named is the one libxml2 reads when the
  variable is unset.
- `autoconf` — Generates the `configure` script. The source is GitHub's archive of the release
  tag, which carries `configure.ac` and no generated `configure`.
- `--ignore-installed` — Installs the Python package into `$PKG`, the
  [staging tree](../../../../docs/kfs/17-appendices/glossary.md#staging-tree), without pip first
  removing an installed asciidoc from the build root; see
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
- `--no-build-isolation` — Builds with the setuptools already installed. Without the flag, pip
  fetches one into a fresh environment, which needs the network.
- `--no-deps` — Installs asciidoc alone; pip resolves no dependencies.

## Notes

The recipe runs `make` and then `pip install` itself. It never runs `make install`, because
upstream's install target calls `python3 -m pip install --root $(DESTDIR) .` with none of the
flags above.

`make` renders three manual pages. The recipe installs two of them, `asciidoc.1` and `a2x.1`, by
hand. The third, `testasciidoc.1`, is not installed, and neither is a `testasciidoc` program: the
package's entry points are `asciidoc` and `a2x`.
