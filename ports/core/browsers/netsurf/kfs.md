## About

NetSurf is a small web browser built for slow machines. It has its own layout engine, the part
of a browser that turns a page's HTML and CSS into what you see on screen.

The browser's parts are libraries of the NetSurf project, and each one is a port of its own:

- [libhubbub](#port-libhubbub) parses HTML.
- [libcss](#port-libcss) parses and selects CSS.
- [libdom](#port-libdom) holds the document.
- [libnsbmp](#port-libnsbmp), [libnsgif](#port-libnsgif) and [libsvgtiny](#port-libsvgtiny)
  decode images.

JavaScript runs on the copy of Duktape in its source. This port builds the GTK 3 front end,
`netsurf-gtk3`.

## Flags

- `-fcommon` — Added to `CFLAGS`, the options passed to the C compiler. It places a global
  variable defined without an initialiser in a common block, so the same definition in more than
  one file is merged into one symbol at link time. The compiler's default, `-fno-common`, makes
  that a multiple-definition link error.
- `-g0` — Added to `CFLAGS`. It tells the compiler to write no debugging information. NetSurf's
  GTK makefile puts `-g` in its own flags, which asks for that information. The makefile places
  the environment's `CFLAGS` after its own on every compile line, so `-g0` cancels the `-g` and
  the binary carries no debugging information.
- `-I$SRC_ROOT/shim` — Adds the shim directory to the include path, the list of directories the
  compiler searches for header files. `utils/idna.c` includes `<libutf8proc/utf8proc.h>`, and
  [utf8proc](#port-utf8proc) installs its header as `/usr/include/utf8proc.h`. `build.sh` makes
  `$SRC_ROOT/shim/libutf8proc/utf8proc.h` a link to the real header, so the name the source asks
  for is found.
- `TARGET=gtk3` — Build the GTK front end against GTK 3. An empty `TARGET` builds the same
  thing. Naming it means the build does not rest on that default.
- `LIBDIR=lib`, `INCLUDEDIR=include` — The install directories the NetSurf libraries' makefiles
  read. The browser's own makefiles read neither, so they change nothing here.
- `NETSURF_USE_CURL=YES`, `NETSURF_USE_OPENSSL=YES`, `NETSURF_USE_UTF8PROC=YES`,
  `NETSURF_USE_DUKTAPE=YES`, `NETSURF_USE_JPEG=YES`, `NETSURF_USE_PNG=YES`,
  `NETSURF_USE_WEBP=YES`, `NETSURF_USE_JPEGXL=YES`, `NETSURF_USE_BMP=YES`,
  `NETSURF_USE_GIF=YES`, `NETSURF_USE_RSVG=YES`, `NETSURF_USE_NSSVG=YES`,
  `NETSURF_USE_NSPSL=YES`, `NETSURF_USE_NSLOG=YES`, `NETSURF_USE_GRESOURCE=YES` — Each switch
  turns one feature on. Together they give fetching through curl with OpenSSL certificates,
  internationalised domain names through utf8proc, JavaScript, the image formats, SVG through
  both librsvg and libsvgtiny, the public suffix list through [libnspsl](#port-libnspsl),
  filtered logging through [libnslog](#port-libnslog), and the interface's resources compiled in
  as a GResource. Many of these default to `AUTO`, which enables the feature only when
  pkg-config, the tool a build asks where an installed library is, finds its library. `YES`
  stops the build with "Unable to find library" instead, so a missing library is an error and
  not a feature that is quietly absent.
- `NETSURF_USE_ROSPRITE=NO` — No RISC OS sprite images. The library that reads them,
  librosprite, is not a port.
- `NETSURF_USE_HARU_PDF=NO` — No PDF export through libharu. This is upstream's default. The
  switch has no `AUTO` detection, and `YES` links `-lhpdf` directly, which would need
  [libharu](#port-libharu) in `depends`.
- `NETSURF_USE_VIDEO=NO` — No video. This is upstream's default. The GTK front end looks for
  `gstreamer-0.10`, and the tree's [gstreamer](#port-gstreamer) is not that series.
- `GTK_TRANSLATIONS_HTML=en` — Install the English resource tree only. The default list installs
  German, French, Italian, Japanese, Dutch and Chinese pages and messages as well. The system is
  English only (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  These trees hold plain `Messages` files and HTML pages rather than message catalogues, so
  kpkg's prune would leave them in the package. With this flag they are not installed at all.

## Notes

Upstream's `-src` tarball contains the browser alone. Each NetSurf library in `depends` is built
from its own port first, and the browser finds them through pkg-config.

`make install` installs the binary as `netsurf-gtk3` and its resources under
`/usr/share/netsurf/`. It installs no manual page, icon or desktop entry, the file that puts a
program in the application menu. `build.sh` adds all three:

- It installs `docs/netsurf-gtk.1` under the binary's name, `netsurf-gtk3.1`.
- It makes a 128-pixel hicolor icon from `frontends/gtk/res/netsurf.xpm`. That picture is 132 by
  135 pixels. It is first centred on a transparent 136-pixel square, so the scaled icon keeps
  its proportions.
- It writes the desktop entry last.
