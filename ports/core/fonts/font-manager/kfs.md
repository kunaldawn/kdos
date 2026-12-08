## About

Font Manager is a desktop program for looking after the fonts on your computer. You use it to
browse, compare and preview the installed fonts, and to enable or disable them for your own user
account. It does the enabling and disabling through fontconfig, the library that programs ask
when they need a font. Font Manager is a GTK 4 program, written in Vala.

The package carries two programs: Font Manager itself, and Font Viewer, which previews one font
file and installs it for the current user.

## Flags

- `-Dmanager=true` — Installs Font Manager. With `-Dviewer=true`, which installs Font Viewer, the
  package holds both programs. These are upstream's defaults, written out in the recipe.
- `-Dsearch-provider=false` — Leaves out the GNOME Shell search provider. It is a `.ini`
  registration file under `share/gnome-shell/search-providers` that only GNOME Shell reads, and
  KDOS has no GNOME Shell.
- `-Dadwaita=false` — Uses upstream's own stylesheet rather than the Adwaita one from libadwaita.
  This is upstream's default, written out.
- `-Dwebkit=false` — Leaves out the Google Fonts integration. It is the one part of the program
  that works over the network: it browses the Google Fonts catalogue in a WebKitGTK 6 view. With
  it off, the program links neither WebKitGTK nor libsoup.
- `-Dlibarchive=true` — Lets you install fonts from archive files, through
  [libarchive](#port-libarchive). This is upstream's default, written out.
- `-Dyelp-doc=false` — Leaves out the help documents. They need yelp-tools to build and a help
  viewer to read, and neither is a port.
- `-Denable-nls=false` — Installs no translations of the program's own text. Upstream's default
  installs them.
- `-Dunihan=true` — Compiles in the Unicode Han unification data for the character map. This is
  upstream's default, written out.
- `-Dnautilus=false` — With `-Dnemo=false` and `-Dthunar=false`, builds no extensions for those
  three file managers, none of which is a port. These are upstream's defaults, written out.
- `-Dgtk-doc=false` — Leaves out the API documentation. This is upstream's default, written out.
- `-Dreproducible=true` — Compiles the C sources with `-DREPRODUCIBLE` instead of
  `-DNOT_REPRODUCIBLE`. With `-DNOT_REPRODUCIBLE`, the build directory's `data/` is compiled into
  the library as a further place to look for the GSettings schemas, so the binary would carry the
  path it was built in.
- `-Dapp-armor=false` — Installs no AppArmor profile. This is upstream's default, written out.

## Notes

Upstream installs its one SVG icon twice, under `hicolor/scalable/apps`, once for each
application id.

A desktop entry is the small `.desktop` file that tells the desktop how to list and start a
program. `build.sh` replaces both of upstream's desktop entries with its own, for two reasons.

The first is matching a window to its entry. Each new entry carries its program's GApplication
id, `com.github.FontManager.FontManager` or `com.github.FontManager.FontViewer`, as its
`StartupWMClass`, because that id is the window's Wayland app_id. Upstream's entries name
`font-manager` and `font-viewer`.

The second is deciding which program opens a font file. Only the viewer claims the font types,
so a font file has one handler rather than a choice between two windows of the same package. The
types it claims are the MIME database's canonical names (`font/ttf`, `font/otf`,
`font/collection`). The desktop works out one of those names from the file's name, so an alias
or an unknown type never matches.
