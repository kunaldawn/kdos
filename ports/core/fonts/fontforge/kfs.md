## About

[FontForge]{.idx} is a font editor. You use it to draw, edit and convert fonts, both outline fonts
(glyphs stored as curves) and bitmap fonts (glyphs stored as grids of pixels).

The port builds the `fontforge` command and the `fontforge` Python module. The command opens the
GTK 3 editor window. It also runs FontForge's native scripts (`fontforge -script`) and Python
scripts without a window.

The scripting half is what the font ports use at build time. [ttf-dejavu](#port-ttf-dejavu) and
[terminus-ttf](#port-terminus-ttf) compile their TrueType files from their drawing sources and
bitmaps through it, and [font-liberation](#port-font-liberation)'s `make ttf-dir` builds its
faces with it.

## Flags

- `-DENABLE_GUI=ON` — Builds the editor window, which is GTK 3 with gtkmm
  ([gtk3](#port-gtk3), [gtkmm3](#port-gtkmm3)). FontForge allows GDK, the GTK layer that talks to
  the display, only its X11 backend (`gdk_set_allowed_backends("win32,quartz,x11")` on Linux). The
  window is therefore an Xwayland client and depends on gtk3's X11 backend.
- `-DENABLE_NATIVE_SCRIPTING=ON`, `-DENABLE_PYTHON_SCRIPTING=ON` — Build FontForge's own scripting
  language and its embedded Python interpreter.
- `-DENABLE_PYTHON_EXTENSION=ON` — Builds the `fontforge` and `psMat` modules for the system
  [python3](#port-python3), which the font ports import. Because the flag is named `ON`, a build
  that cannot make the modules stops instead of leaving them out.
- `-DENABLE_LIBGIF=ON`, `-DENABLE_LIBJPEG=ON`, `-DENABLE_LIBPNG=ON`, `-DENABLE_LIBTIFF=ON`,
  `-DENABLE_LIBREADLINE=ON`, `-DENABLE_LIBSPIRO=ON`, `-DENABLE_WOFF2=ON`, `-DENABLE_HARFBUZZ=ON` —
  Name each optional library `ON`. Upstream defaults most of them to `AUTO`, which builds a
  narrower FontForge without a word when a library is missing. `ON` makes the search `REQUIRED`,
  so a missing library stops the build. (HarfBuzz, searched only with the editor window, is
  required whenever it is not `OFF`.) The image libraries read background and glyph images,
  readline gives the script prompt line editing, [libspiro](#port-libspiro) adds Spiro curves,
  [woff2](#port-woff2) reads and writes WOFF2 faces, and [harfbuzz](#port-harfbuzz) shapes text in
  the editor's metrics view.
- `-DENABLE_DOCS=OFF` — Builds no HTML manual, which needs Sphinx. The manual pages are installed
  either way.

## Patches
The numbered patches are upstream's security fixes committed after 20251009. `build.sh` applies
them in their numbered order. `01` and `02` fix CVE-2025-15279 (the BMP reader's RLE decoder).
`03` fixes CVE-2025-15275 (images in an SFD file), `04` fixes CVE-2025-15269 (ligatures in an SFD
file) and `05` fixes CVE-2025-15270 (kerning classes in an SFD file). SFD is FontForge's own font
file format. A release past 20251009 carries these fixes, so a version bump deletes the series.

Three advisories that repology matches against 20251009 are open upstream and in this build. Each
is reached by opening a crafted file: CVE-2025-15276, in the Python data an SFD file can carry
pickled, CVE-2025-15277 in the SGI image reader and CVE-2025-15278 in the XBM image reader.

## Notes

A desktop entry is the small `.desktop` file that tells the desktop how to list and start a
program, and which file types it opens. `build.sh` replaces upstream's desktop entry with its own.

Upstream's entry claims TrueType and OpenType files, which [font-manager](#port-font-manager)'s
viewer claims as well. The replacement lists FontForge's own `.sfd` and the Type 1, BDF, PCF, TeX
and WOFF formats, so a double-clicked `.ttf` or `.otf` opens in the viewer rather than the editor.

`StartupWMClass=fontforge` matches the window under Xwayland. The compositor takes the X window's
`WM_CLASS` instance as its app id, and GDK sets that to the program name, `fontforge`.
