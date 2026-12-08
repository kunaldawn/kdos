## About

GNU Go is a program that plays the board game Go. Started with `--mode gtp`, it speaks the Go Text
Protocol on standard input and output, which lets another program send it moves and read its
replies. That is how [kigo](#port-kigo), KDE's Go board, runs it as the computer opponent. GNU Go
also has an ASCII board of its own, which you can play on in a terminal.

The package carries `gnugo`, its manual page in section 6 and its Texinfo manual.

## Flags

- `export CFLAGS="$CFLAGS -fcommon"` — Tells the compiler to place uninitialised global variables
  in a common block, where the linker merges definitions of the same name into one.
  `patterns/mkmcpat.c` and `engine/globals.c` each define `meaningless_white_moves` and
  `meaningless_black_moves` without `extern`, so each variable is defined twice. Under GCC's
  default, `-fno-common`, the link of the `mkmcpat` pattern generator fails with a
  multiple-definition error.
- `--with-readline` — Gives the ASCII board's move prompt line editing and history, through
  [readline](#port-readline). Upstream's default is without it.
- `--with-curses` — Gives coloured debugging output through [ncurses](#port-ncurses)'s terminfo,
  its database of terminal capabilities. This is upstream's default, stated.

## Notes

The engine's strength settings (level 10, the owl and semeai node limits, the cache size) and its
rules (Japanese counting, resignation allowed) are upstream's compiled-in defaults. The recipe
changes none of them; Kigo passes the level it wants on the command line. Socket support for GTP
over TCP, that is, over a network connection, is on by default.
