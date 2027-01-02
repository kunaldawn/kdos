## Notes

`make` takes no variables. The Makefile assigns its own `CFLAGS`, and one given on the command line
drops `-DARCH_BITS=64` with it and fails the build.
