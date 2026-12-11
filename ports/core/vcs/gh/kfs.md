## About
[gh]{.idx} is GitHub's command-line client. With it you work on pull requests, issues, releases,
Actions runs and repositories from a terminal. Its `gh auth` command signs in to GitHub and can
act as git's credential helper for it, the program git asks for a user name and password.

It is a Go program built with cgo off, which means the build compiles no C code. Its Go
dependencies come from its
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle), the second
`sha256 =` line of the recipe, which `ports/fetch` generates with `go mod vendor` (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

Upstream builds it through `make`, whose targets run `script/build.go`. The `bin/gh` target
builds the program. The `manpages` target writes the manual pages under `share/man/man1`, which
the port installs.

## Flags
- `GO_LDFLAGS="-s -w"` — extra flags for the linker, the tool that joins the compiled code into
  one program. `script/build.go` puts them after the `-X` flags it writes itself, inside the one
  `-ldflags` it passes to `go build`. This is how `-s -w` reaches a Go link that a makefile runs
  (see [go](../../../../docs/kdos/05-developer/writing-ports.md#go)).
- `GH_VERSION=$version` — the version `script/build.go` stamps into `internal/build.Version`,
  which `gh --version` prints. When it is unset, the script asks `git describe --tags`, and a
  release archive is no git repository.
- `HOME="$PWD/.home"` — together with `GH_CONFIG_DIR`, points the configuration gh reads at a
  directory inside the build tree while `bin/gh completion` writes the bash, zsh and fish
  completions, the files that let a shell finish a command when you press Tab. Generating them
  then reads and writes nothing of the builder's own.

## Notes
The date `gh --version` prints is not the day of the build. `script/build.go` takes it from
`SOURCE_DATE_EPOCH`, a variable that holds a fixed date for the build and which the tree pins (see
[Reproducible packages](../../../../docs/kdos/03-architecture/packaging.md#reproducible-packages)).
