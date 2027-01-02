## About
groff typesets roff documents to terminals, PostScript, PDF and HTML. [mandoc](#port-mandoc) formats
the manual pages, so groff is for the other documents.

## Flags
- `--with-uchardet=yes` — makes a missing [uchardet](#port-uchardet) an error.
- `--without-urw-fonts` — the search takes Ghostscript's font directory for the URW set, and the
  install then stops on `U-*` font files that were never made.

## Notes
mandoc owns `soelim` and `roff(7)`, so `build.sh` deletes groff's. Two packages cannot own one file.

[ghostscript](#port-ghostscript) and [netpbm](#port-netpbm) must be there, or HTML output does not work
well and configure only warns.
