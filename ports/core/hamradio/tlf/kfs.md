## About

Tlf is a contest logger for amateur radio: it records each contact an operator makes during a
radio contest and keeps the score. It runs in a terminal, where it is drawn with curses, a library
for text-mode screens. During a contest:

- it checks each contact for duplicates;
- it tracks multipliers and scores;
- it controls the radio through [hamlib](#port-hamlib);
- it writes the Cabrillo file a contest asks for at the end. Cabrillo is the log format contests
  take entries in.

Two features need a network: the DX-cluster feed, and the LAN link that shares one contest among
several logging stations. Everything else works with no network: the log is local, and the
Cabrillo file is a local file.

## Flags

- `-largp` — Link `libargp`, from [argp-standalone](#port-argp-standalone). tlf parses its command
  line with `argp_parse()`, which is a glibc extension that
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, does not
  implement. The flag goes in `LIBS`, not `LDFLAGS`, because of where each lands on the link
  command: automake's link rule puts `$(LDFLAGS)` before the object files and `$(LIBS)` after
  them. `libargp` is a static archive, and a static archive resolves only the symbols that objects
  named before it need. In `LDFLAGS` the link fails with `undefined reference to
  argp_parse` with the library on the command line. `configure` reads `LIBS` for its own test
  links too.
- `--enable-fldigi-xmlrpc` — Talk to fldigi over XML-RPC, through [xmlrpc-c](#port-xmlrpc-c), so
  tlf can read fldigi's carrier frequency in the RTTY and digital modes. It is off by default.

## Patches

- `hamlib4-and-musl.patch` — Two changes, neither available as a flag. In `src/sendqrg.c`, it replaces `FILPATHLEN` with `HAMLIB_FILPATHLEN`: hamlib's public macros carry a `HAMLIB_` prefix, and tlf's release uses the unprefixed name, which the installed `rig.h` does not define. In `src/sockserv.c`, it adds `#include <sys/select.h>` for `FD_SETSIZE` and `fd_set`. glibc's `<sys/socket.h>` brings that header in on the way and musl's does not, so on musl the file has to include it itself.

## Notes

The release is a tag archive: a snapshot of the source repository, with `configure.ac` and no
generated `configure`. `configure` is the script that inspects the system and prepares the build,
and `configure.ac` is the template it is generated from. `build.sh` therefore runs
`autoreconf -fi` first, which generates the script.
