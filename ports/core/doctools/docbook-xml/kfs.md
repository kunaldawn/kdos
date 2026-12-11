## About

DocBook is an XML format for technical documents. DocBook XML is the set of document type
definitions (DTDs) a DocBook document is validated against: the rules that say what a valid
document may contain.

Many projects write their manual pages and manuals in DocBook and turn them into roff or HTML at
build time with `xsltproc` or `xmlto`. The dbus, polkit, udisks2, gtk3, PostgreSQL, samba and KDE
`kdoctools` ports are among those that depend on this one.

A document names the DTD version it was written against in its `DOCTYPE`. So the port installs
several 4.x versions side by side, each in `/usr/share/xml/docbook/xml-dtd-<version>`. It lists
all of them in an XML catalog, `/etc/xml/docbook`, a file that maps the identifiers and addresses
a document names onto local files.

The catalog lets every lookup be answered from disk. The build has no network, and `xmllint
--nonet` and `xmlto` validate only when each DTD the document asks for resolves to a local file.

## Notes

A document can name a DTD in two ways: by a public identifier, a fixed name such as
`-//OASIS//DTD DocBook XML V<version>//EN`, or by a system identifier, which is an address.

Each version's public identifiers (the one above and the rest) map straight to
`file:///usr/share/xml/docbook/xml-dtd-<version>/…`. The other way would be to map them to the
`http://www.oasis-open.org/…` URL and leave a `rewriteSystem` entry to turn that into a local
path. That does not work, because libxml2 does not pass the result of a public lookup through the
`rewriteSystem` entries. A public entry that names the URL therefore sends a document whose system
identifier is relative (`"docbookx.dtd"`, as gnuradio's gr-trellis manual writes it) to the
network, and validation fails. The `rewriteSystem` and `rewriteURI` entries serve a document that
names the DTD by its URL alone.

`/etc/xml/docbook` is not the catalog libxml2 reads by default. That one is `/etc/xml/catalog`,
which the [docbook-xsl](#port-docbook-xsl) port writes. It delegates the DocBook XML DTD and
entity public identifiers, and the `http://www.oasis-open.org/docbook/` system identifiers and
URIs, to `/etc/xml/docbook`. A build that has this port but not docbook-xsl resolves nothing
through the default catalog. Every other port that depends on this one also depends on
docbook-xsl.

The 4.1.2 archive is named `docbkx412.zip` and not `docbook-xml-4.1.2.zip`, so `build.sh` unpacks
it on its own, after the loop over the others. The files are unpacked with `bsdtar`, from
[libarchive](#port-libarchive), which reads zip archives. `chown -R root:root` then gives them to
root before `cp -af` copies them with their ownership.
