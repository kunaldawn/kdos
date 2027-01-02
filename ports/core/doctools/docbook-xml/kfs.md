## About
DocBook XML is the set of DTDs that a DocBook document is checked against. Many projects, among them
dbus, polkit, gtk3 and [kdoctools](#port-kdoctools), write manual pages in DocBook. A document names
the version it was written for, so the port installs several 4.x versions side by side.

## Notes
The port's catalog is `/etc/xml/docbook`. libxml2 reads `/etc/xml/catalog`, which
[docbook-xsl](#port-docbook-xsl) writes and which points here. A port that depends on this one must
depend on docbook-xsl too, or it resolves nothing.

Map each public identifier straight to a `file://` path, never to the `oasis-open.org` address. libxml2
does not rewrite the result of a public lookup, so the address would send it to the network, and the
build fails.

To add a version, add it to both loops and give it a `source`. 4.1.2 is unpacked on its own, because
its archive has another name, `docbkx412.zip`.
