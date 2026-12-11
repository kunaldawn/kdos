## About

procs lists the running processes, like `ps`. It shows them in coloured columns with a search
over every field, and can show a tree, a watch mode and each process's ports and Docker
container. The package adds a desktop entry, *Processes*, so that the launcher can open it in a
terminal.

## Flags

- `XML_CATALOG_FILES=/etc/xml/catalog` — Points `xsltproc` at the system XML catalog, a file that
  maps the identifiers and URLs of standard XML files to local copies. `a2x` runs `xsltproc` to
  turn the DocBook it generates into a manual page. With the variable set, `xsltproc` resolves the
  DocBook DTD and stylesheets through the system catalog rather than by fetching their URLs.
  [docbook-xsl](#port-docbook-xsl) writes that catalog, maps the stylesheet URLs to its local
  copy, and delegates the DocBook DTD's identifiers to `/etc/xml/docbook`, the catalog
  [docbook-xml](#port-docbook-xml) writes.

## Notes

procs is built with cargo, Rust's build tool, and the Rust libraries it depends on are called
crates. They come from the vendor bundle, `procs-vendor-<version>.tar.xz`, an archive that
`ports/fetch` makes in advance with `cargo vendor`. `build.sh` unpacks it into the top of the
source tree, where cargo finds its configuration. The build then runs `--frozen --offline`, so
cargo stays off the network (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

Upstream ships its manual as AsciiDoc, `man/procs.1.adoc`, and cargo does not build it. `build.sh`
renders it with [asciidoc](#port-asciidoc)'s `a2x -f manpage`, which is why `asciidoc`,
`docbook-xsl` and `libxslt` are in `depends`.

The desktop entry is written by the recipe because upstream ships none; see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port).
