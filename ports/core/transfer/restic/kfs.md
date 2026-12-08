## About

restic is a backup program. It makes deduplicated, encrypted backups into a repository and
restores from it. Deduplicated means that data which appears more than once is stored once. The
repository is on a local disk or on one of the remote backends restic speaks, such as SFTP or its
own REST server.

`restic mount` shows the snapshots, the saved states of the backed-up files, as a filesystem
through FUSE, the kernel interface that lets an ordinary program provide a filesystem. To mount,
it runs fuse's setuid `fusermount`, a helper that runs with root's rights, which is why
[fuse](#port-fuse) is in `depends`.

## Flags

- `CGO_ENABLED=0` — Build without cgo, the part of Go that calls C code. The binary then links no
  C library and needs no shared library at run time. It is still a position-independent
  executable, from the `-buildmode=pie` in the tree's `GOFLAGS`, and asks for musl's loader,
  `/lib/ld-musl-x86_64.so.1`, so it starts only where that file exists.
- `-X main.version=$version` — Asks the Go linker to store the version in the variable
  `main.version`. Upstream's `build.go` sets the same variable. This release declares no
  `main.version`: `restic version` reports the constant in `internal/global`, which is the
  source's own version, and the Go linker ignores an `-X` that names no variable.

## Notes

The Go modules restic depends on come from the vendor bundle, `restic-vendor-<version>.tar.xz`.
`ports/fetch` makes it with `go mod vendor`, and `build.sh` unpacks it into the top of the source
tree. `go build -mod=vendor` builds from it alone (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The manual pages and the shell completions are written by the binary just built, with
`restic generate`, so they always describe the commands of the version installed. `generate`
creates neither the directory `--man` writes into nor the one above a completion file, which is
why `build.sh` makes all four directories first.
