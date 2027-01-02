## About

Graphviz draws graphs from a text description in the DOT language: `dot` for hierarchies, `neato`,
`fdp`, `sfdp` and others. [gramps](#port-gramps) draws family trees with it and [yosys](#port-yosys)
draws circuits.

## Flags

- `--disable-man-pdfs` — otherwise built whenever `groff` and `ps2pdf` are installed.
- `--without-included-ltdl` — load plugins through [libtool](#port-libtool)'s libltdl, not the
  bundled one.
- `--enable-swig=no`, and the languages after it — no language bindings.
- `--with-gts=yes` — [gts](#port-gts), which gives `neato` and `sfdp` the `overlap=prism` setting.
- `--with-sfdp=yes`, `--with-ortho=yes`, `--with-digcola=yes`, `--with-ipsepcola=yes` — extra
  layouts and orthogonal edges.
- `--with-gdk-pixbuf=no`, `--with-gdk=no` — the gd, rsvg and poppler plugins already load those
  formats.
- `--with-gtk=no`, `--with-qt=no`, and those beside them — no graphical programs.
- `--with-lasi=no`, `--with-devil=no`, `--with-ann=no` — not ports.

## Notes

- configure drops a plugin silently when its library is missing, even with `=yes`. `build.sh` checks
  each plugin after the install; add a check with each new one.
- `dot` knows no output format without `/usr/lib/graphviz/config8`. Upstream writes it only when
  `DESTDIR` is empty, so `build.sh` runs `dot -c` on the staged plugins.
