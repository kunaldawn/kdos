## About

Graphviz draws graphs, in the sense of nodes joined by edges. You describe the graph as text in
the DOT language, and Graphviz works out where each node and edge goes and draws the picture. Each
layout style has its own command: `dot` for hierarchies, `neato`, `fdp` and `sfdp` for
force-directed layouts, and `circo` and `twopi`. Programs that want to do the same themselves link
the `cgraph` and `gvc` libraries. Output formats are plugins under `/usr/lib/graphviz`. In the
tree, [gramps](#port-gramps) draws family trees with it and [yosys](#port-yosys) draws circuits.

## Flags

- `--disable-man-pdfs` — Make no PDF copies of the manual pages. Left at its default, `auto`,
  configure makes them whenever `groff` and `ps2pdf` happen to be installed.
- `--enable-ltdl`, `--disable-ltdl-install`, `--without-included-ltdl` — Load the plugins on
  demand through libltdl, a library for loading plugins while a program runs. The build uses the
  libltdl of [libtool](#port-libtool) and neither builds nor installs the copy bundled in the
  source.
- `--enable-swig=no` and `--enable-sharp=no` to `--enable-tcl=no` — Build no language bindings:
  no SWIG wrappers for C#, D, Go, Guile, Java, JavaScript, Lua, Perl, PHP, Python, R, Ruby or Tcl.
- `--without-x` — Build no X11 support, which only adds the `-Txlib` preview window.
- `--with-ghostscript=no` — Build no Ghostscript plugin. configure builds it only together with
  Xrender, which `--without-x` leaves out.
- `--with-expat=yes`, `--with-pangocairo=yes`, `--with-freetype2=yes`, `--with-libgd=yes`,
  `--with-webp=yes`, `--with-rsvg=yes`, `--with-poppler=yes` — Turn on the XML parser for HTML-like
  labels and the renderers. The renderers are Cairo with Pango for PNG, PDF, SVG and PostScript
  output, [libgd](#port-libgd) for its bitmap formats, WebP, SVG images in nodes through
  [librsvg](#port-librsvg), and PDF images in nodes through [poppler](#port-poppler).
- `--with-gts=yes` — Link the GNU Triangulated Surface library, [gts](#port-gts), into the neato
  layout plugin. It is what gives `sfdp` and `neato` the `overlap=prism` overlap removal.
- `--with-sfdp=yes`, `--with-ortho=yes`, `--with-digcola=yes`, `--with-ipsepcola=yes` — Build the
  `sfdp` layout, orthogonal edge routing, and neato's hierarchical (`mode=hier`) and constrained
  (`mode=ipsep`) layouts.
- `--with-gdk-pixbuf=no`, `--with-gdk=no` — Build no GdkPixbuf or GDK plugins. The gd, rsvg and
  poppler plugins already load the image formats they would.
- `--with-gtk=no`, `--with-gtkgl=no`, `--with-gtkglext=no`, `--with-glade=no`, `--with-qt=no`,
  `--with-glut=no`, `--with-smyrna=no` — Build no graphical programs. `gvedit` is a Qt program and
  `smyrna` is an OpenGL viewer built on GTK and GLUT.
- `--with-lasi=no`, `--with-devil=no`, `--with-ann=no`, `--with-aalib=no` — Build no LASi
  PostScript text plugin, no DevIL image plugin, no ANN library (used by the `mingle`
  edge-bundling tool) and no AAlib ASCII-art output. LASi, DevIL and ANN are not ports.

## Notes

In configure, every renderer is a pkg-config probe, a check for an installed library. When the
library is missing, configure drops the plugin without a word, even when it was asked for with
`=yes`. `build.sh` therefore checks after the install that the core, dot, neato, pango, gd, rsvg,
poppler and webp plugins exist, and that the neato plugin links libgts. A missing one fails the
build.

`dot` also needs a plugin index, `/usr/lib/graphviz/config8`. Without the index `dot` loads no
plugin and knows no output format. Upstream's install hook writes it by running `dot -c`, but only
when `DESTDIR` is empty, which is not the case when a package is being built. `build.sh` therefore
runs `dot -c` itself, against the staged plugins through `GVBINDIR`. Every plugin is in this one
package, so the index is complete when the package is built.
