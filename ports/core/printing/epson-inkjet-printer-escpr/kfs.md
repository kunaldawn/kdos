## About

Epson's driver for about 600 inkjets that speak ESC/P-R. A newer Epson prints without it. Add it with
`sudo kdos update install epson-inkjet-printer-escpr`.

## Flags

- `--with-cupsfilterdir=/usr/lib/cups/filter` — where [cups](#port-cups) looks for filters.
- `--with-cupsppddir=/usr/share/ppd` — where it looks for printer descriptions.

## Notes

- Epson's server answers `403` to curl, so `ports/fetch` takes the file from the KDOS archive. Download
  a new version by hand and publish it.
- The source is an RPM with an archive inside; `bsdtar` reads it.
- Its successor, escpr2, cannot be a port: it links a closed library of Epson's.
