## About

GNU groff is the [roff]{.idx} typesetting system. roff is the markup language manual pages are
written in, and groff turns text written in it into formatted output. The package holds:

- `troff` and `nroff`, the formatters;
- the `eqn`, `tbl`, `pic` and `refer` preprocessors;
- the `man`, `mdoc`, `ms`, `me` and `mm` macro packages;
- output drivers for terminals, PostScript, PDF, HTML and DVI.

On KDOS manual pages are formatted by [mandoc](#port-mandoc). groff is there for documents
written for the full roff language and for typesetting a page to PostScript, PDF or HTML.

## Flags

- `--disable-rpath` — Does not write a run-time library search path into the programs.
- `--without-x` — Does not build `gxditview`, the X11 previewer for troff output, or
  `xtotroff`, which writes groff font descriptions for X11 fonts.
- `--with-uchardet=yes` — Builds `preconv`, the input-encoding converter, against
  [uchardet](#port-uchardet), so it can guess the encoding of a file that does not declare one.
  `yes` makes a missing uchardet a configure error instead of a `preconv` without it.
- `--with-gs=gs` — Names the Ghostscript program instead of searching for one. configure takes
  the name as given and does not look for it on `PATH`. Ghostscript matters to grohtml, the HTML
  output driver, which renders the pictures, tables and equations of an HTML page through
  [ghostscript](#port-ghostscript) (`gs` and `ps2ps`) and the [netpbm](#port-netpbm) tools
  (`pnmcrop`, `pamcut`, `pnmtopng`, `pnmtops`). configure looks for `ps2ps` and the netpbm tools.
  With any missing it warns that grohtml will not work properly and makes no HTML documentation.
- `--without-urw-fonts` — Turns off the search for the URW Type 1 fonts. That search takes
  Ghostscript's `Resource/Font` directory for the URW set and finds no AFM metrics, the files
  that give each character's size, there. The install then stops on the `U-*` font descriptions
  that were never generated. Without them, configure rates gropdf's font support `intermediate`
  (Ghostscript found) and not `full`.
- `--with-compatibility-wrappers=no` — Installs no wrappers that let groff use a vendor's non-GNU
  troff macro packages. There is no vendor troff on the system.

## Notes

- **mandoc owns `soelim` and `roff(7)`.** The package deletes groff's `soelim`, its manual page and
  `roff.7`, because [mandoc](#port-mandoc) installs the same paths and two packages cannot own one
  file. Both `soelim` programs read the same `.so` requests, so the manual-page pipeline is
  unchanged.
- **`charset.alias` is removed.** groff's bundled gnulib installs `/usr/lib/charset.alias`, a table
  of character-set name aliases, on C libraries other than glibc. The package does not ship it.
