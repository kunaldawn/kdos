## About
Reads Microsoft Word files up to Word 2000. [abiword](#port-abiword) opens `.doc` files through it.

## Flags
- `-Werror=int-conversion` — wv is compiled as C90, where a call without a prototype is taken to return
  `int`. Half of a returned pointer is then lost, and the program crashes. This stops the build
  instead.
- `MKDIR_P` — configure accepts only GNU `mkdir`. Otherwise it uses wv's old `install-sh`, which has no
  `-d`, and the install stops.
- `--without-libwmf` — libwmf is not a port.

## Patches
- `werrorformat.patch` — Passes a colour string to `rtf_output()` as an argument and not as the format.
- `wvsummary-gsf-include.patch` — Includes the header that declares the two libgsf functions `wvSummary.c` calls.
