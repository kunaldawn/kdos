## About

Epson's CUPS driver for its inkjets that speak ESC/P-R, the printer language of most Epson
inkjets from the mid-2000s on: a raster filter, `epson-escpr`, a wrapper CUPS runs in front of
it, and a PPD for each of about 600 models. A newer Epson that answers IPP Everywhere prints
through `ipp-usb` or the network with no driver; this one is for the models that do not. The
port is not on the base image:
`sudo kdos update install epson-inkjet-printer-escpr` adds it, and the printer page of System
Settings then lists the models.

## Flags

- `--disable-static` — No static archive of `libescpr`, which only the filter loads.
- `--with-cupsfilterdir=/usr/lib/cups/filter` — Where [cups](#port-cups) looks for filters;
  configure's default asks `cups-config`, which names the same directory under a prefix of its own.
- `--with-cupsppddir=/usr/share/ppd` — Where cups looks for driver PPDs.

## Notes

Epson publishes the source as a source RPM holding a tarball, at a download address that answers
`403` to curl's own user agent; `ports/fetch` resolves it from the KDOS source archive. `build.sh`
reads the tarball out of the RPM with `bsdtar`, from [libarchive](#port-libarchive), and unpacks
it. The tarball ships a build system Epson generated with older autotools; `autoreconf -fi`
regenerates it with the tree's.

Its successor driver for newer models, escpr2, is not a port: its filter links a prebuilt static
library of Epson's, `libescpr2_64.a`, under Epson's licence, with no source.
