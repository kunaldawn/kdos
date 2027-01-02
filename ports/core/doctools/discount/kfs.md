## About
[Discount]{.idx} turns Markdown into HTML: the library `libmarkdown` and the `markdown` command.
[okular](#port-okular), [labplot](#port-labplot) and [kdepim-addons](#port-kdepim-addons) link the
library.

## Flags
- `--shared` — the default is a static library.
- `--pkg-config` — installs `libmarkdown.pc`, through which the other ports find the library.
- `--container` — does not run `ldconfig` at the install.

## Patches
- `install-data-mode.patch` — installs headers and manual pages with mode 644, not 444.

## Notes
`configure.sh` is Discount's own script, not autoconf's. `./configure.sh --help` lists its switches.
