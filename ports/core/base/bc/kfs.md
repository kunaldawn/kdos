## About
GNU bc is a calculator you drive by typing, with a small language of its own. It is
arbitrary-precision, which means a number can have as many digits as you ask for. The package also
installs `dc`, a reverse-Polish calculator: one where you type the numbers first and the operation
after them.

In KDOS the [linux](#port-linux) port depends on it to build the kernel.

## Flags
- `--with-readline` — Give `bc`'s interactive prompt line editing and history through GNU
  readline. configure links `-lreadline` together with a terminal library: `-lncurses` when
  ncurses provides `tparm`, and `-ltermcap` otherwise. That is why the recipe depends on
  [readline](#port-readline) and [ncurses](#port-ncurses). When readline is not found, configure
  prints no warning and builds without it.
- `--mandir=/usr/share/man` — Where the manual pages `bc(1)` and `dc(1)` go. With `--prefix=/usr`
  it is also the default.

## Notes
configure stops with "readline works only with flex" when readline is in use and the lexer
generator it finds is not flex. A lexer generator is a tool that writes the code which splits
input into words and symbols. [flex](#port-flex) is not in the recipe's `depends`. It is one of
the build tools `30_foundation` installs first, before any of the phase's shelf sections, so it is
always present when bc builds.

The recipe depends on [texinfo](#port-texinfo) because `make` rebuilds the info manuals.
`bc.info` and `dc.info` ship in the source, but each depends on `texi-ver.incl`, a file configure
writes. The generated file is therefore always newer than the manuals, and `make` runs `makeinfo`
to build them again.
