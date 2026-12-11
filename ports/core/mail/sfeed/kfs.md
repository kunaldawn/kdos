## About
[sfeed]{.idx} is a set of small programs for following RSS and Atom feeds, the lists of new items
that websites publish. It parses feeds into a tab-separated file, one line per item, and ships the
programs that read that file:

- `sfeed_update` fetches the feeds listed in `~/.sfeed/sfeedrc` with [curl](#port-curl).
- `sfeed_curses` is a terminal reader.
- Others write the items out as plain text, HTML, JSON, an mbox, a gopher page or Atom again.

Where [newsboat](#port-newsboat) is a reader with a database, sfeed is a pipeline whose file can
be read with `grep` and `cut`.

## Flags
- `MANPREFIX=/usr/share/man` — the directory the manual pages go to. Upstream's default is
  `${PREFIX}/man`, which here would be `/usr/man`, a directory `man` does not search.
- `DOCPREFIX=/usr/share/doc/sfeed` — the directory the README and example files go to. Upstream's
  default spells the same path from `PREFIX`.
- `SFEED_CURSES_LDFLAGS` — the link line of `sfeed_curses`, the libraries it is linked against.
  Upstream's default ends in `-lcurses`. This value names the real library, `-lncurses`, with the
  exported `LDFLAGS` before it. The [ncurses](#port-ncurses) port installs `libcurses.so` only as
  a compatibility link.

## Notes
`build.sh` adds three files of KDOS's own.

- `/usr/bin/sfeed-read` is what the desktop entry runs. `sfeed_curses` with no file arguments
  reads a feed from standard input. When it is started from a launcher, standard input is the
  terminal, so it would sit in an empty window waiting for end of input. The wrapper passes every
  file under `~/.sfeed/feeds`, where `sfeed_update` writes by default. With none there yet, it
  prints how to fetch some and waits for Enter.
- `/etc/profile.d/50-sfeed.sh` sets `SFEED_YANKER` to `wl-copy -n` from
  [wl-clipboard](#port-wl-clipboard) unless it is already set. `sfeed_curses` pipes a link to
  that command when you press its yank (copy) key. Its default, `xclip -r`, needs an X clipboard.
- `sfeed.desktop`, with `Terminal=true`, is the desktop entry. Upstream ships none.

The exported `CFLAGS` already carry `-O2`, so the `-O2` that `build.sh` appends changes nothing in
the compile.
