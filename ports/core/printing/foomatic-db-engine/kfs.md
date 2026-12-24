## About
foomatic-db-engine reads the [foomatic-db](#port-foomatic-db) printer and driver database and
generates CUPS PPD files from it. A PPD is the file that describes one printer model to CUPS.
Two entry points do the work:

- `foomatic-ppdfile` generates the PPD for one printer.
- `/usr/lib/cups/driver/foomatic` is a link to `foomatic-ppdfile`. `cups-driverd`, a helper of
  [CUPS](#port-cups), runs it to list and generate the PPD of every printer in the database.

Its Perl modules, `Foomatic::DB`, `Foomatic::PPD`, `Foomatic::UIElem` and `Foomatic::Defaults`,
are installed under `vendor_perl`, where the system Perl finds them.

## Notes
`make install` creates the `/usr/lib/cups/driver/foomatic` link only when `LIB_CUPS` exists.
`build.sh` sets `LIB_CUPS` to `/usr/lib/cups`, and the test looks for that directory on the
building system rather than under `DESTDIR`, the staging directory the package is collected in.
The [cups](#port-cups) dependency is what puts it there. Without it the package carries no
driver link and CUPS lists no foomatic printers.

`build.sh` loads `Foomatic::PPD` from the package after the install. A module that the installed
Perl cannot compile then stops the build, instead of failing in the first script that requires
it.
