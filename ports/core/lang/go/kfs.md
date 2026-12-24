## About
This port is the [Go]{.idx} toolchain, the set of programs that turn source code written in the
Go language into executables. It installs the `go` command, `gofmt` (which formats Go source),
the compiler, linker and assembler under `pkg/tool`, and the standard library as source.

Many ports are Go programs built with it, among them [podman](#port-podman),
[buildah](#port-buildah) and [skopeo](#port-skopeo), [syncthing](#port-syncthing),
[restic](#port-restic), [rclone](#port-rclone), [gh](#port-gh), [git-lfs](#port-git-lfs),
[fzf](#port-fzf), [caddy](#port-caddy), [esbuild](#port-esbuild) and the language server
[gopls](#port-gopls). [chromium](#port-chromium) also needs it to build. How a Go port is
written, and which flags every Go build in the tree gets, is in
[go](../../../../docs/kdos/05-developer/writing-ports.md#go).

Go's compiler is written in Go, so a working Go is needed to build it. The build therefore
starts from upstream's prebuilt `linux-amd64` release, the second `source =` line of the recipe,
which unpacks beside the source as `$SRC_ROOT/go`. That release is a [bootstrap seed]{.idx}:
`make.bash`, Go's build script, compiles the new toolchain with it, and nothing of the seed is
installed. The tree's list of seeds is in
[Bootstrap seeds](../../../../docs/kdos/01-philosophy/why-kdos.md#bootstrap-seeds).

The toolchain is installed whole into `/usr/lib/go`. That directory is its `GOROOT`, the place
where Go keeps its tools and standard library. `go` and `gofmt` are linked into `/usr/bin`. The
`go` command finds its `GOROOT` from the path of its own executable, so the links in `/usr/bin`
reach the tree under `/usr/lib/go`.

## Flags
- `GOROOT_BOOTSTRAP` — The Go tree that `make.bash` compiles the new toolchain with. The recipe
  points it at the unpacked bootstrap release.
- `GOROOT_FINAL` — This release of Go does not read the variable: neither `make.bash` nor
  `cmd/dist` refers to it. The installed toolchain locates `/usr/lib/go` from the path of its
  own binary, as described above.
- `GOOS=linux` — The operating system the toolchain is built for and targets by default.
- `GOARCH=amd64` — The architecture the toolchain is built for and targets by default. `GOAMD64`
  stays unset, so the default instruction level is upstream's `v1`.
- `CGO_ENABLED=1` — Compiles cgo, Go's way of calling C code, into the toolchain. It also
  records cgo as on in the installed toolchain's defaults (`cmd/dist` writes the value into
  `DefaultCGO_ENABLED`). A Go build on the system then uses cgo unless it sets
  `CGO_ENABLED=0`, which most Go ports in the tree do. A program that binds a C library leaves
  it on.
- `GO_LDFLAGS` — Extra arguments for the Go linker when `make.bash` links the commands:
  `-buildmode=pie -s -w`. `-buildmode=pie` makes a position-independent executable, a program the
  system can load at a different memory address on each run. `-s` and `-w` leave out the symbol
  table and the DWARF debugging information, which the Go linker writes by default: about 25 MB
  across the ten commands. The tree exports `-buildmode=pie` to every Go build in `GOFLAGS`,
  and every Go port passes `-s -w` itself, but `cmd/dist`, which `make.bash` runs to build the
  toolchain, unsets `GOFLAGS` and reads no recipe's `-ldflags`. This variable is therefore how
  `go`, `gofmt` and the tools under `pkg/tool` become position-independent executables without
  debugging information, like every other program in the tree (see
  [The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags)).

## Patches
- `go-env-toolchain-local.patch` — Changes `GOTOOLCHAIN=auto` to `GOTOOLCHAIN=local` in upstream's `go.env`, the file of defaults that the `go` command reads from its `GOROOT`, and rewrites the comment above it to match. A project's `go.mod` file can name the Go version it needs. With `auto`, a `go.mod` that names a newer Go than the installed one makes `go` download and run that toolchain. With `local`, `go` uses the installed toolchain only, and such a module fails to build. The module proxy and checksum database lines are left as upstream has them.

## Notes
`cp -a bin pkg src lib api` does not copy the files at the top of the source tree, so the recipe
installs `go.env` and `VERSION` by name after it. Without `go.env` in `GOROOT`, the patch above
would not reach the installed system.

The source archive carries object files that upstream compiled and that no step here rebuilds.
They are the race detector's runtime under `src/runtime/race` and the BoringCrypto module under
`src/crypto/internal/boring/syso`. The `find ... -delete` removes them from the package, so
`go build -race` and `GOEXPERIMENT=boringcrypto` fail to link on KDOS. This follows the rule in
[What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).

Three more things are removed:

- `pkg/obj`, which is `make.bash`'s scratch directory;
- every `testdata` directory under `src`, which only `go test std` reads;
- the Plan 9 build scripts `src/*.rc`.
