## Notes

`Makefile.conf` sets `CFLAGS` and `LDFLAGS` outright, so both go on the make line, with upstream's
defines and libraries and without its `-g`. `HAVE_SWIG=` leaves out a Python binding that does not
build with Python 3.
