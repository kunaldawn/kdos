## About
The DocBook XSL stylesheets turn DocBook into manual pages and HTML. Many ports run `xsltproc` over
them at build time, and so do [xmlto](#port-xmlto) and [asciidoc](#port-asciidoc).
[kdoctools](#port-kdoctools) renders the KDE handbooks with them at run time. The port ships both
releases: *nons* for DocBook 4 and the namespaced one for DocBook 5.

## Flags
- `--strip-components=1` — `build.sh` unpacks each release again into its own directory, because
  kpkg lays the second source over the first.

## Patches
- `string-subst.patch` — uses `str:replace` where the processor has it; the stock template calls itself, and a long page such as git's `git-config.1` passes `xsltproc`'s limit and fails.

## Notes
This package owns `/etc/xml/catalog`. Another port cannot add entries to it: it writes its own
catalogue, as [docbook-xml](#port-docbook-xml) does, and this one delegates to it.

The build has no network, so a stylesheet address that the catalogue does not map fails the build that
uses it.

`build.sh` copies a fixed list of directories. Add a new one by hand. Leave out `extensions/` and
`tools/`, which hold prebuilt Java, and `epub/bin`: its Ruby script fails the image gate, because
the base image has no Ruby.
