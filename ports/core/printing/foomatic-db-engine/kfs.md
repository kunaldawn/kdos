## About

Makes printer descriptions for [CUPS](#port-cups) from the [foomatic-db](#port-foomatic-db) database.
CUPS runs it to list every printer in there.

## Notes

- `make install` links the driver into CUPS only if `/usr/lib/cups` exists on the building system.
  Without cups in `depends` the link is missing, and CUPS lists no foomatic printer.
- `build.sh` loads the Perl module, so one that the tree's Perl cannot compile stops the build.
