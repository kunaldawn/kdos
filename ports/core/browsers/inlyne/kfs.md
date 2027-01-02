## About

[Inlyne]{.idx} shows a Markdown or HTML document in a window, drawn on the GPU, and reloads it when
the file changes. It is offered under Open With and has no menu row, because it does nothing without
a file.

## Flags

- `-p inlyne` — Leaves out `xtask`, a helper that regenerates the shell completions already in the
  release.

## Notes

- The `readelf` line stops a build that compiled its own Oniguruma instead of linking
  [oniguruma](#port-oniguruma), which `RUSTONIG_SYSTEM_LIBONIG` asks for.
- The installed `inlyne.default.toml` is an example; Inlyne reads `~/.config/inlyne/inlyne.toml`.
