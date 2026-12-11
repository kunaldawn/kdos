## About
fzf is a fuzzy finder. It reads a list of lines, lets you narrow the list by typing, and prints
the lines you pick, so any command's output becomes a menu.

The port installs `fzf`, the `fzf-tmux` wrapper and both manual pages. It also installs the bash
and zsh key bindings and completion scripts under `/usr/share/fzf`. A shell's start-up file
sources them to get `Ctrl-R` history search, `Ctrl-T` file insertion and `**` completion.

## Flags
- `-X main.version=$version` — Stamp the release into the binary, so `fzf --version` reports it.
  `-X` is the Go linker option that sets a string variable in the program at build time. The
  source carries only the major and minor version.

## Notes
fzf is a pure Go program, built with cgo off. cgo is the part of Go that lets a Go program call C
code.

Its Go modules come from a vendor bundle, `fzf-vendor-<version>.tar.xz`, an archive made in
advance so that the build needs no network. `ports/fetch` makes it with `go mod vendor`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring) and the
[go build shape](../../../../docs/kdos/05-developer/writing-ports.md#go).

The `go build` line passes no `-mod=vendor`, the option that tells Go to build from the `vendor/`
directory. When a `vendor/` directory is present and `go.mod` declares Go 1.14 or later, the go
command builds from it by default.
