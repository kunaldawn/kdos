## About
[sfeed]{.idx} is a set of small programs for RSS and Atom feeds. `sfeed_update` fetches them into plain
text files, `sfeed_curses` reads them, and others turn them into HTML, JSON or mbox.

## Flags
- `MANPREFIX=/usr/share/man` — the default is `/usr/man`, which `man` does not search.
- `SFEED_CURSES_LDFLAGS` — adds the tree's `LDFLAGS` and links `-lncurses` by its real name.

## Notes
The menu entry runs our wrapper, `sfeed-read`. Started without files, `sfeed_curses` waits on an empty
terminal for input, so the wrapper passes it everything in `~/.sfeed/feeds`.

`/etc/profile.d/50-sfeed.sh` makes the copy key use `wl-copy`. The default, `xclip`, needs an X clipboard.
