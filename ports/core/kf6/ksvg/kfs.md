## About

KSvg is the KDE library that draws themed SVG artwork at any size. SVG is a vector image format:
it describes shapes, so a picture stays sharp however large it is drawn. The Plasma desktop draws
its panels, buttons and frames from such files, and KSvg is the code that renders them. It has
four parts:

- `KSvg::Svg` renders a named element of one SVG file. The file may be plain or a gzip-compressed
  `.svgz`, which is read through [karchive](#port-karchive). A file with a
  `<style id="current-color-scheme">` element has that stylesheet replaced, before it is rendered,
  by `.ColorScheme-*` rules holding the current colour scheme's colours
  ([kcolorscheme](#port-kcolorscheme)), so one image follows every accent.
- `KSvg::FrameSvg` assembles a resizable frame from nine elements: four corners, four edges and a
  centre. Every panel, tooltip, dialog background and button of a Plasma style is drawn from that
  shape.
- `KSvg::ImageSet` finds each file in the active image set. An image set is a theme directory
  under a base path its caller chooses; for a Plasma style that is `plasma/desktoptheme/<name>/`
  under `/usr/share`. For anything the theme leaves out, it falls back to the set named `default`.
- The QML module `org.kde.ksvg` (`SvgItem`, `FrameSvgItem`) puts the same drawing in Qt Quick and
  takes its colours from `Kirigami.Theme` ([kirigami](#port-kirigami)).

[libplasma](#port-libplasma) builds the Plasma style, `Plasma::Theme`, on this library. The panel,
every applet, the lock screen of [kscreenlocker](#port-kscreenlocker) and the window decorations
of [aurorae](#port-aurorae) therefore draw through it. [kwin](#port-kwin), [kclock](#port-kclock)
and [knights](#port-knights) link it directly. KDOS's Plasma style is a directory of SVGs that
this library renders; the library itself carries no artwork.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — The switch tells a KDE build to skip its translations, and here
  it changes nothing. The tarball carries a `po/` directory of `libksvg6.po` catalogues, but its
  CMake files install none of them and do not read the switch, so the configure step reports it as
  unused. Every KDE recipe in the tree passes it, so a later release that installs translations
  builds none of them without a recipe change; the image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Rendering an SVG is slow, so KSvg keeps two caches per user:

- The pixmaps (rendered images) of an image set go into a shared-memory cache,
  `~/.cache/plasma_theme_<set>_v<version>.kcache` (`KImageCache` from
  [kguiaddons](#port-kguiaddons)). The cache is named after the `Version` in the image set's
  `metadata.json`, and it is discarded when that file is newer than the cache.
- The position and size of each element go into `~/.cache/ksvg-elements`. This cache is keyed on
  each SVG's modification time.

Neither test looks at the content of a file. Every file a package installs carries the tree's
pinned `SOURCE_DATE_EPOCH` as its modification time (see
[Reproducible packages](../../../../docs/kdos/03-architecture/packaging.md#reproducible-packages)),
so an update that changes a style's SVGs changes none of those times. A user who ran the old style
keeps seeing its pixmaps until the `Version` changes, which renames the cache and deletes the old
one at the next start. For that reason a style shipped by a port raises `Version` in its
`metadata.json` with every change to its images.

`BUILD_TOOLS` stays at its default, off. It builds `split-plasma-svgs`, a theme author's tool that
cuts a combined SVG into one file per element, and it installs nothing a session uses. The API
documentation is built only by its own `prepare_docs` and `generate_docs` targets, which need
Qt's `qdoc`, and the recipe builds neither.
