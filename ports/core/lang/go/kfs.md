## About
The [Go]{.idx} toolchain compiles [podman](#port-podman), [syncthing](#port-syncthing), [gh](#port-gh) and the
other Go ports. It is written in Go, so the build starts from upstream's release, a
[bootstrap seed]{.idx} that is not installed.

## Flags
- `GOROOT_BOOTSTRAP` — The unpacked seed.
- `CGO_ENABLED=1` — Go programs may bind C libraries unless their recipe turns that off.
- `GO_LDFLAGS` — The only way to give `go` itself the tree's link flags: its build drops `GOFLAGS`.

## Patches
- `go-env-toolchain-local.patch` — Sets `GOTOOLCHAIN=local`. Upstream's `auto` downloads and runs another Go when a
  project asks for a newer one.

## Notes
- **Install `go.env` by name.** The `cp` line does not take it, and without it the patch has no effect on
  the installed system.
- **Prebuilt objects are deleted**, because no step here rebuilds them. So `go build -race` and
  `GOEXPERIMENT=boringcrypto` do not link; see
  [What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source).
- **`GOROOT_FINAL` has no effect.** This Go finds `/usr/lib/go` from the path of its own program.
