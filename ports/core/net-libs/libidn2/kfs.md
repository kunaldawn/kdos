## About

libidn2 converts host names with accents or in other scripts to the ASCII form that DNS uses, and
back. [curl](#port-curl), [libpsl](#port-libpsl) and [gnutls](#port-gnutls) use it.

## Flags

- `--disable-valgrind-tests` — configure otherwise looks for `valgrind`, and its result depends on
  what is installed.

## Notes

`make install` puts the HTML reference in `/usr/share/gtk-doc`, which kpkg does not prune, so
`build.sh` deletes it.
