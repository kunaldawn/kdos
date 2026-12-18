## About
duf shows how full your disks are. It lists the mounted filesystems with their size, use and free
space, in the manner of `df`, as coloured tables grouped into local, network, FUSE and special
devices. It is a single Go binary with no C dependencies. The interactive shell aliases it as
`dff` (`/etc/bash.bashrc`), so typing `dff` runs it.

## Flags
- `-X main.Version=$version` — Stamps the release into the `Version` variable that
  `duf --version` prints. `-X` is the Go linker option that sets a string variable at build time.
  Left empty, duf takes the main module's version from the Go build information. A build from a
  source tree records that as `(devel)`, and duf then prints `(built from source)`.

## Notes
The build has no network, so the Go modules duf depends on come from the vendor bundle,
`duf-vendor-<version>.tar.xz`. `ports/fetch` writes it with `go mod vendor` and pins it with its
own `sha256 =` line in the recipe.

`build.sh` passes no `-mod=vendor`, because `go build` uses a vendor directory by default when a
`vendor/` directory with its `modules.txt` sits beside a `go.mod` whose `go` line is 1.14 or
later. See
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
