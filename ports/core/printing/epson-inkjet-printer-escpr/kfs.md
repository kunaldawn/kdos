## About

This is Epson's printer driver for [CUPS](#port-cups), the print system. It serves the Epson
inkjets that speak ESC/P-R, the printer language of most Epson inkjets from the mid-2000s on.
A newer Epson that answers IPP Everywhere prints through `ipp-usb` or the network with no
driver; this port is for the models that do not.

The driver has three parts:

- a raster filter, `epson-escpr`, the program that turns a page image into the printer's
  language;
- a wrapper that CUPS runs in front of it;
- a PPD, the file that describes a printer to CUPS, for each of about 600 models.

The port is not on the base image. `sudo kdos update install epson-inkjet-printer-escpr` adds
it, and the printer page of System Settings then lists the models.

## Flags

- `--disable-static` — builds no static archive of `libescpr`, a library that only the filter
  loads.
- `--with-cupsfilterdir=/usr/lib/cups/filter` — sets where the filter is installed, which is
  where [cups](#port-cups) looks for filters. Configure's default asks `cups-config`, which names
  the same directory under a prefix of its own.
- `--with-cupsppddir=/usr/share/ppd` — sets where the PPDs are installed, which is where cups
  looks for driver PPDs.

## Notes

Epson publishes the source as a source RPM, a package file, holding a tarball. Its download
address answers `403` to curl's own user agent, so `ports/fetch` resolves the file from the
KDOS source archive. `build.sh` reads the tarball out of the RPM with `bsdtar`, from
[libarchive](#port-libarchive), and unpacks it.

The tarball ships a build system Epson generated with older autotools. `autoreconf -fi`
regenerates it with the tree's.

Its successor driver for newer models, escpr2, is not a port. Its filter links a prebuilt static
library of Epson's, `libescpr2_64.a`, under Epson's licence, with no source.
