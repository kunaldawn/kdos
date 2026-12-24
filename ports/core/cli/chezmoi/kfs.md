## About
chezmoi manages dotfiles across machines. Dotfiles are the configuration files in your home
directory, most of which have names that start with a dot. chezmoi keeps the wanted state of those
files in a source directory, usually a Git repository, and applies it to the machine you are on.
Templates cover what differs between machines, and encrypted files hold secrets.

## Flags
- `-tags noupgrade` — Build without the `chezmoi upgrade` command. That command asks the GitHub
  API for the newest release, downloads it and installs it the way it judges chezmoi was
  installed. Upstream's page for the command warns that a package manager's build may leave it
  out.
- `-X main.version=$version`, `-X main.builtBy=kdos` — Stamp the release and the builder into the
  binary. `-X` is the Go linker option that sets a string variable in the program at build time.
  `chezmoi --version` prints both values, the builder as `built by kdos`.

## Notes
chezmoi is a pure Go program, built with cgo off. cgo is the part of Go that lets a Go program call
C code.

Its Go modules come from a vendor bundle, `chezmoi-vendor-<version>.tar.xz`, an archive made in
advance so that the build needs no network. `ports/fetch` makes it with `go mod vendor`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
