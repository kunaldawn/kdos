## About

direnv loads and unloads environment variables as the shell enters and leaves a directory. You
put a file named `.envrc` in a project directory and allow it once with `direnv allow`. From then
on bash runs that file when the shell enters the directory, and the variables it exports are
removed again when the shell leaves.

The port installs the `direnv` binary, its manual pages and upstream's fish hook in
`/usr/share/fish/vendor_conf.d/direnv.fish`, which turns it on in every fish shell. The system
`bash.bashrc` does not hook it, so a bash user adds `eval "$(direnv hook bash)"` to their own
`~/.bashrc`.

## Flags

- `CGO_ENABLED=0` — Builds without cgo, the part of Go that links C code, so the binary needs no
  shared library. It is still a position-independent executable, from the `-buildmode=pie` in the
  tree's `GOFLAGS`, and names musl's loader as its interpreter. direnv is pure Go; this is the
  tree's usual setting for a Go port (see
  [go](../../../../docs/kdos/05-developer/writing-ports.md#go)).
- `GO_LDFLAGS="-s -w"` — Sets the variable upstream's `GNUmakefile` turns into the `-ldflags`, the
  linker options, of its `go build`. `-s -w` leave out the symbol table and the DWARF debugging
  data, which kpkg does not strip from a Go binary. The flag is passed to the `install` run as
  well: upstream's `install` target depends on `all`, so a binary make rebuilds there is built
  with the same flags.
- `PREFIX=/usr` — Sets the directory the files are installed under. Upstream's makefile installs
  under `/usr/local` unless told otherwise.

## Notes

direnv's dependencies are Go modules. They come from the vendor bundle,
`direnv-vendor-<version>.tar.xz`, which `ports/fetch` makes with `go mod vendor` and which
`build.sh` unpacks into the top of the source tree (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The makefile's `go build` names no `-mod=vendor`, and it does not need to. With
`vendor/modules.txt` present and a `go.mod` that asks for Go 1.14 or later, the go command builds
from `vendor/` by default. The build has no network to reach a module proxy in any case.
