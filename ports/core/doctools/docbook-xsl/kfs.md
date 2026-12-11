## About

DocBook is an XML format for technical documents. The DocBook XSL stylesheets are the
instructions that turn a DocBook document into manual pages, HTML and other formats when
`xsltproc` runs them. The package installs no program and compiles nothing.

In KDOS they serve the builds, and the desktop reads them too:

- A port that renders its manual pages from DocBook, such as dbus, polkit, gtk3, bubblewrap and
  postgresql, runs `xsltproc` over this tree. So do the generators [xmlto](#port-xmlto) and
  [asciidoc](#port-asciidoc)'s `a2x`.
- [kdoctools](#port-kdoctools) renders every KDE handbook through them at run time, so the base
  image carries them.

Two things set this port apart from a plain copy of the stylesheets:

- It ships both of upstream's releases, because ports ask for both. They are the *nons*
  stylesheets, written for DocBook 4 input, and the namespaced ones, written for DocBook 5.
- It owns the system's root XML catalogue, `/etc/xml/catalog`. A catalogue is a file that maps
  the addresses documents name onto local files. This one maps every web address a project names
  a stylesheet by onto the copy installed here.

The build has no network (see
[A build that reaches the network](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-build-that-reaches-the-network)),
so a stylesheet address the catalogue does not map is a failed build, not a slow one.

## Flags

- `--strip-components=1` — `build.sh` unpacks each release again, into `nons` and `ns`, with its
  top directory stripped. It has to, because the namespaced tarball's top directory is
  `docbook-xsl-$version`, which is the name of `$SRC` itself. kpkg's own unpacking of the second
  source therefore lays it over the first, file by file, and the working directory holds neither
  release whole (see
  [Sources, and what each one becomes](../../../../docs/kdos/05-developer/writing-ports.md#sources-and-what-each-one-becomes)).
- `--create` — `xmlcatalog --create` writes an empty catalogue at `$PKG/etc/xml/catalog`. Every
  `--add` after it adds one entry to that file.
- `delegatePublic` — Two entries hand every lookup of a DocBook XML public identifier to the
  catalogue `/etc/xml/docbook`, which [docbook-xml](#port-docbook-xml) writes. A public identifier
  is a fixed name a document gives for a DTD, the definition of what a valid document may
  contain. The two entries cover the `-//OASIS//DTD DocBook XML` and
  `-//OASIS//ENTITIES DocBook XML` families. That catalogue maps the public identifiers and the
  `oasis-open.org` addresses of each DocBook XML version onto that version's installed DTD files.
- `delegateSystem` — Hands every system identifier under `http://www.oasis-open.org/docbook/` to
  the same catalogue. A system identifier is an address a document gives for a DTD. The
  `delegateURI` entry does the same for URI lookups.
- `rewriteSystem` — The two loops add a `rewriteSystem` and a `rewriteURI` entry for every address
  each release is known by. For the nons tree these are
  `http://docbook.sourceforge.net/release/xsl` and the cdn's `release/xsl-nons`, over http and
  https. For the namespaced tree they are `http://docbook.sourceforge.net/release/xsl-ns` and the
  cdn's `release/xsl`, over http and https. Each base is entered twice, under the release's own
  version and under `current`. A stylesheet named by any of these resolves to a file under
  `/usr/share/xml/docbook/`. One named by an address that matches no entry is fetched, and
  `xsltproc --nonet` fails.

## Patches

- `string-subst.patch` — Applied to both trees: it declares the EXSLT strings namespace in `lib/lib.xsl` and gives the `string.subst` template a first branch that calls `str:replace` when the processor provides it (libxslt's libexslt does). The stock template calls itself once per match, so a long page, such as git's `git-config.1`, passes `xsltproc`'s default limit on nested template calls and the build fails; see [Data with no other source form](../../../../docs/kdos/01-philosophy/why-kdos.md#data-with-no-other-source-form).

## Notes

`build.sh` copies a named list of directories from each tree, not the whole release. It leaves
out:

- `extensions/` and `tools/`, which hold prebuilt Java jars for Saxon, Xalan and the webhelp
  indexer;
- `docsrc/`, the sources of the stylesheets' reference documentation;
- everything under `webhelp/` but `webhelp/xsl`.

It then deletes `epub/bin/`, whose `dbtoepub` is a Ruby script. The base image carries no Ruby,
and the image build's checks (`script/phases/70_image/087_gates.sh`) refuse a package on the image
that carries a program whose interpreter the image does not have.

`xsltproc` reads none of what is left out. A stylesheet directory a new release adds is not
installed until it is added to the list.

`/etc/xml/catalog` belongs to this package alone. A port that needs its own entries in the root
catalogue cannot add them to this file: two packages would then claim one path, which kpkg
refuses (see
[Who owns a file](../../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)).
Such a port writes a catalogue of its own, as docbook-xml does, and this one delegates to it.

libxml2 reads `/etc/xml/catalog` by default (see [libxml2](#port-libxml2)), and many recipes also
export `XML_CATALOG_FILES=/etc/xml/catalog` before running `xsltproc`.
