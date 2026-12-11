## About

Inkscape is a vector graphics editor: it draws with lines and shapes that stay sharp at any size.
Its native format is SVG. It draws and edits paths, shapes, text and gradients, and it traces
bitmaps. It imports PDF, EPS, CorelDRAW, Visio and WordPerfect graphics, and exports PNG, PDF,
PostScript and more. You can use it from its window or from `inkscape` on the command line. The
port builds it on GTK 3 through gtkmm, with the Python extensions that ship with it.

## Flags

- `-D BUILD_SHARED_LIBS=ON` — Builds Inkscape's internal library, `inkscape_base`, as a shared
  library that the program links. This is the default of upstream, the Inkscape project itself,
  named: the recipe writes the option out although it changes nothing.
- `-D WITH_INTERNAL_2GEOM=OFF` — Uses the tree's [lib2geom](#port-lib2geom) instead of the copy
  in the tarball. Upstream's default, named.
- `-D ENABLE_POPPLER=ON`, `-D ENABLE_POPPLER_CAIRO=ON` — Build PDF import through
  [poppler](#port-poppler), and poppler's Cairo renderer for the import dialog's preview. The
  `poppler-*` patches are what keep this importer compiling against the tree's poppler.
- `-D WITH_IMAGE_MAGICK=OFF`, `-D WITH_GRAPHICS_MAGICK=ON` — Choose which image library Inkscape
  links. The raster effects under Extensions > Raster, and reading an embedded image's
  resolution, link Magick++ from [graphicsmagick](#port-graphicsmagick). Upstream's ImageMagick
  probe, its check for that library, asks for ImageMagick 6. Its option is off so the probe is
  not made. Without either library the raster effects are absent.
- `-D ENABLE_LCMS=ON`, `-D WITH_LIBCDR=ON`, `-D WITH_LIBVISIO=ON`, `-D WITH_LIBWPG=ON`,
  `-D WITH_GSPELL=ON`, `-D WITH_GSOURCEVIEW=ON`, `-D WITH_GNU_READLINE=ON`, `-D WITH_OPENMP=ON`,
  `-D WITH_SVG2=ON`, `-D WITH_X11=ON` — Upstream's defaults, named. In order they are: colour
  management through lcms2, the CorelDRAW, Visio and WordPerfect importers, spell checking,
  syntax colouring in the XML and CSS editors, readline in `inkscape --shell`, OpenMP threads for
  filters, the SVG 2 features, and GTK 3's X11 half for running under Xwayland.
- `-D WITH_NLS=ON` — Builds the gettext set-up. gettext is the library programs use to look up
  translated text, and this set-up binds the `inkscape` text domain to its catalog directory at
  start. Every extension Inkscape loads, at every start and every export, asks for that binding
  with `bindtextdomain("inkscape", NULL)`. On musl, the C library KDOS uses, an unbound domain
  answers `NULL`, which Inkscape stores in a `std::string` and crashes on. The option needs
  `msgfmt` from [gettext](#port-gettext), and without it upstream turns itself back off with only
  a status message. The translations it compiles are removed by `kpkg`, so the package is still
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D WITH_JEMALLOC=OFF` — Uses the C library's allocator, the code that hands out memory,
  rather than jemalloc. Upstream's default, named.
- `-D WITH_MANPAGE_COMPRESSION=OFF` — Installs the manual pages uncompressed, like every other
  page on the image. Upstream gzips them whenever `gzip` is found.
- `-D ENABLE_BINRELOC=OFF` — Uses fixed install paths rather than ones found relative to the
  program at run time. Upstream's default, named.

## Notes

Upstream looks for gspell, gtksourceview, the CorelDRAW, Visio and WordPerfect libraries,
readline, OpenMP and the Magick++ library. When one is not found, it turns that library's option
off with no error. Naming the option `ON` does not make the library required. The library's entry
in `depends` is what keeps the feature in the package.

The patches are upstream's own commits for poppler releases newer than this Inkscape release. The
loop in `build.sh` applies them in the order of their commit dates, which puts the version-check
correction before the last of the release fixes. The PDF importer uses poppler's private headers,
whose interface changes with every poppler release, so a poppler update can need another such
patch.

After the install, `build.sh` removes three things:

- The extension manager, `extensions/inkman`. It installs extensions from the network into a
  private Python environment and fails on a machine with no network.
- The translated manual-page directories.
- Every translated tutorial file, which is any name with a language before its extension:
  `tutorial-<name>.<language>.svg` and translated screenshots such as `potrace.<language>.png`.
  The English `tutorial-<name>.svg` and its images are kept.

A desktop entry is the `.desktop` file that puts an application in the menu. The port replaces
upstream's with one that has `StartupWMClass=org.inkscape.Inkscape`. GTK 3 takes the Wayland
app_id, the name a window reports to the desktop, from the program name, which Inkscape sets to
its application id. The hicolor PNG icons the entry names are upstream's.
