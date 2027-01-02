## About
[Netpbm]{.idx} is several hundred small image converters and filters, `pngtopnm`, `pnmscale` and
`pamcut` among them, and their library. groff and gts depend on it.

## Flags
- `LDRELOC="ld --reloc"`, `LINKER_CAN_DO_EXPLICIT_LIBRARY=Y` — Say what the linker can do; the
  defaults say less.
- `CFLAGS_SHLIB=-fPIC` — A shared library needs it, and the default is empty.
- `STRIPFLAG=` — Install the programs unstripped; the default strips them.
- `TIFFLIB=-ltiff`, `JPEGLIB=-ljpeg`, `PNGLIB=-lpng`, `ZLIB=-lz` — The default, `NONE`, leaves their
  converters out.
- `JASPERLIB=-ljasper` — Use the [jasper](#port-jasper) port, not the copy in the source.
- `RGB_DB_PATH=/usr/share/netpbm/rgb.txt` — The default also names `/etc/X11`, which must not exist
  on KDOS.

## Notes
The settings of `config.mk` go on the `make` line, because there is no configure script.

`X11LIB=NONE` does not keep `pamx` out: its makefile ignores the setting once pkg-config knows
`x11`. `no-pamx.patch` does.

Do not use `installnetpbm`, which asks questions. `build.sh` copies the parts from `make package`
and writes `netpbm.pc`.

The BSD licence text is only in source headers, so `build.sh` copies it from each file. If a bump
moves one of them, fix the list.

The manual pages are made from the HTML guide with `python3`. The `grep` leaves out pages of
programs that are not built.

`jbigtopnm` links the copy of libjbig in the source, not the [jbigkit](#port-jbigkit) port.
