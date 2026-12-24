## About
lf is a file manager that runs in a terminal, in the style of ranger. It shows columns of parent,
current and preview directories, uses vi-style keys, and its commands are shell snippets. It is
written in Go as a single binary.

KDOS seeds a configuration for it in `/etc/skel/.config/lf/`. The contents of `/etc/skel` are
copied into each new user's home. The configuration is `lfrc` and a `preview` script that shows
text through `bat`; see
[configuration](../../../../docs/kdos/06-reference/configuration.md#shipped-configuration-for-third-party-software).

## Flags
- `-X main.gVersion=r$version` — Stamps the release into the `gVersion` variable that
  `lf -version` prints. `-X` is the Go linker option that sets a string variable at build time.
  Upstream names its releases `r` and a number, so the stamp carries the `r` that the recipe's
  `version` leaves out.

## Notes
`build.sh` installs `etc/lfcd.sh` to `/usr/share/lf/lfcd.sh`, and `/etc/bash.bashrc` sources it
when `lf` is on the path. The file defines `lfcd`, a shell function that runs
`lf -print-last-dir` and leaves the shell in the directory `lf` quit in. The `bashrc` line
sources the file only when it is readable. If the file is moved, the shell has no `lfcd` and says
nothing, so the two paths have to stay in step.

The build has no network, so the Go modules lf depends on come from the vendor bundle,
`lf-vendor-<version>.tar.xz`. It is made by `go mod vendor` and pinned by its own `sha256 =` line
in the recipe. `go build` uses the `vendor/` directory by default (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).
