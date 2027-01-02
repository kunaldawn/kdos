## About
[newsboat]{.idx} is a feed reader for the terminal, for RSS and Atom, with the podcast downloader
`podboat`. It is not in the menu, because it exits until `~/.config/newsboat/urls` lists a feed.

## Flags
- `-lintl` — the makefile adds it only when the system is not Linux, and musl has no gettext, so the link
  fails on `libintl_gettext` without it. Put it in `LDFLAGS`; the makefile overwrites `NEWSBOAT_LIBS`.
- `-g0` — cancels the makefile's own `-ggdb`.

## Notes
Name the make targets, as `build.sh` does. The default ones also build and install an HTML manual.

Unpack the vendor bundle at the top of the tree, because the makefile runs cargo there.
