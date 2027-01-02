## About

Symbols Nerd Font holds only icons: file types, version control, powerline. Prompt themes, file
managers and status bars draw them from it, behind any font.

## Notes

- The archive has no top directory, and kpkg strips the first one. `build.sh` unpacks it again.
- Upstream's `10-nerd-font-symbols.conf` is left out: it puts the wide face first in `monospace`, and a
  terminal then draws icons two cells wide in one.
- The recipe's `66-nerd-font-symbols.conf` lists both Terminus names, because a program that asks for a
  font by name never reaches the `monospace` rule.
