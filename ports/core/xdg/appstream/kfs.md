## About

AppStream is the freedesktop.org standard for describing software. Each application has a metainfo
file that gives its name, summary, description, screenshots, licence and what it provides. A
software centre reads those descriptions from catalogues.

This port installs four things:

- `libappstream`, the library that reads the metadata;
- `appstreamcli`, a command that validates metainfo files and queries and builds catalogues;
- `libAppStreamQt`, the binding for Qt programs;
- `libappstream-compose`, the library of the compose feature described under `-Dcompose=true`
  below.

Discover, KDE's software centre, requires `AppStreamQt`. It lists ports, packs and boxes from
AppStream catalogues. The catalogue of the installed ports is
`/usr/share/swcatalog/xml/kdos-ports.xml`. It is written through `AppStreamQt` by
`kdos-discover-catalog` from [kdos-discover](#port-kdos-discover), which the image build runs over
the finished tree.

## Flags

- `-Dsystemd=false` — Leave out systemd support. KDOS has no systemd.
- `-Dstemming=true` — Reduce search terms to their word stem with [snowball](#port-snowball)'s
  `libstemmer`, so a search for "editing" finds "editor".
- `-Dqt=true` — Build `libAppStreamQt`, the Qt 6 binding. Discover and Plasma's application
  launchers read software metadata through it. The flag makes [qt6-qtbase](#port-qt6-qtbase) a
  dependency, which places the port in the build phase `43_toolkits`, after the toolkits.
- `-Dcompose=true` — Build `libappstream-compose`, the `appstreamcli compose` subcommand and its
  media worker, `asc-mediaworker`, which renders icons, screenshots and font samples. Compose takes
  the metainfo and desktop entries of a directory tree and turns them into a catalogue with its
  icon cache. It is there for anyone building a catalogue of their own; the image build does not
  use it. The media worker requires [libvips](#port-libvips), [cairo](#port-cairo),
  [pango](#port-pango), [fontconfig](#port-fontconfig) and [freetype2](#port-freetype2).
- `-Dvapi=false` — Build no bindings for the Vala language.
- `-Dgir=true` — Build the GObject introspection data, a description of the library that lets
  Python and other bindings load it. This is why
  [gobject-introspection](#port-gobject-introspection) and
  [glib-introspection](#port-glib-introspection) are in `depends`.
- `-Dtools=true` — Build `appstreamcli`.
- `-Dzstd-support=true` — Read and write catalogues compressed with [zstd](#port-zstd).
- `-Dblake3-support=false` — Hash compose's caches with GLib's SHA-256 instead of BLAKE3. The
  BLAKE3 library is not a port.
- `-Dapt-support=false` — Leave out the integration with APT, Debian's package manager.
- `-Ddisplay-detection=wayland` — Measure the screen through Wayland when a component declares a
  display-size requirement, and never through X11.
- `-Dbash-completion=true` — Install `appstreamcli`'s bash completion.
- `-Ddocs=false` — With `-Dapidocs=false` and `-Dinstall-docs=false`: build and install neither the
  specification nor the API reference.
- `-Dman=true` — Build the manual page `appstreamcli(1)` from its DocBook 5 source with `xsltproc`
  from [libxslt](#port-libxslt). The configure step runs `xsltproc --nonet` on the canonical URL of
  the namespaced manual-page stylesheet, and stops when that URL does not resolve.
  [docbook-xsl](#port-docbook-xsl) installs the stylesheet and maps the URL to it in the XML
  catalogue.

## Notes

The release tarball wraps its tree as `./AppStream-<version>/`. `kpkg` strips one path component
when it unpacks a source, which leaves this tree one level down, so `build.sh` changes into that
directory first.

`build.sh` removes `/usr/share/installed-tests`. These are test definitions, and the build
installs them whatever the test options say.

`libvips` sits on the same phase boundary as this port. Compose needs it at build time, so it is
built no later than this port's phase.
