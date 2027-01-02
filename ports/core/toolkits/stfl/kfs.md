## Notes

The build includes `<ncursesw/ncurses.h>`, so it gets a directory with that one link into the flat
widec headers, and `-D_XOPEN_SOURCE_EXTENDED`, without which the wide-character calls compile
against the narrow API. `CFLAGS` on the command line replaces the Makefile's, so it carries
`-fPIC`. The recipe makes the `libstfl.so.0` link; without it newsboat links and then does not
start.
