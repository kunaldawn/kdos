## About

xmlto converts a DocBook document into a manual page, HTML, text or another format. DocBook is
an XML format for writing technical documentation. xmlto does the conversion in three steps: it
picks the stylesheet for the format asked for, runs `xsltproc`, and hands the result to a
post-processor when the format needs one. A stylesheet here is a set of XSLT rules that say how
to turn the XML into the output format, and `xsltproc` is the program that applies them.
`xmlif`, installed with it, selects the conditional sections of an XML file.

In KDOS it is a build tool. git, alsa-utils, zbar and the other ports that depend on it render
their manual pages through `xmlto man` (see
[Manual pages](../../../../docs/kdos/05-developer/writing-ports.md#manual-pages)).

xmlto is a shell script. Its `configure` writes the programs it calls into the installed script,
in one of two ways:

- a program it finds in the build root is written by its absolute path;
- a program it does not find is written by its bare name, which the script then looks up on
  `PATH` each time it runs.

configure also checks that `getopt` handles long options, and stops when it does not. The
`getopt` from [util-linux](#port-util-linux) handles them.

## Flags

- `XML_CATALOG_FILES="/etc/xml/catalog"` — Names the XML catalogue libxml2 reads. A catalogue
  maps the web address of a document onto a file on the disk. The build makes `xmlto.1` and
  `xmlif.1` by running the freshly built `xmlto man` over `doc/xmlto.xml` and `doc/xmlif.xml`.
  The stylesheet it applies is named by its docbook.sourceforge.net address, and only the
  catalogue that [docbook-xsl](#port-docbook-xsl) installs maps that address onto a local file.
  The file named is the one libxml2 reads when the variable is unset.
- `autoreconf -vfi` — Generates the `configure` script. The release tarball carries
  `configure.ac` and `Makefile.am` and no generated `configure`.
- `PAPER_CONF=paperconf` — Presets a variable that configure's `AC_PATH_PROG` would otherwise
  fill with the absolute path of `paperconf`. That is the program of [libpaper](#port-libpaper)
  that xmlto asks for the default paper size. With the bare name, the installed script finds
  `paperconf` on `PATH` each time it runs. libpaper is installed in a later phase, and an
  absolute path would record whether it happened to be present when xmlto was configured (see
  [An optional tool found in the tree](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-optional-tool-found-in-the-tree)).

## Notes

The `LINKS="/usr/bin/links"` line in `build.sh` changes nothing. It sets a shell variable
without exporting it, and `configure` is not passed it. Nothing configure finds would reach the
installed script either. Asked for text output, `xmlto` looks on `PATH` each time it runs for
`w3m`, then `lynx`, then `elinks` or `links`, and uses the first it finds.
