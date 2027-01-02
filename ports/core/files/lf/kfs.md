## About

lf is a file manager for the terminal, in the style of ranger. KDOS ships a configuration for it in
`/etc/skel/.config/lf/`.

## Flags

- `-X main.gVersion=r$version` — Set what `lf -version` prints. Upstream's releases start with `r`,
  which `version` leaves out.

## Notes

`/etc/bash.bashrc` reads `/usr/share/lf/lfcd.sh`, which defines `lfcd`. If the file moves, the shell
has no `lfcd` and says nothing.
