## About
glibc's command-line parser as a static library, for programs that need it on musl:
[elfutils](#port-elfutils), dwarves, bcc, crun and others.

## Flags
- `CFLAGS="$CFLAGS -g0"` — configure appends `-ggdb3`. A value on the `make` command line replaces it.

## Notes
- `make install` installs nothing, so `build.sh` copies the header and the library.
- The source has no licence text. It is taken from gcc's `/usr/share/licenses/gcc/COPYING.LIB`.
