## About
[shfmt]{.idx} is a formatter for shell scripts. It parses POSIX shell, bash, mksh, zsh and Bats
scripts and prints them back in one consistent format. `shfmt -d` shows the difference instead
of the rewritten script, and a script it cannot parse is reported with the line and column.

It comes from the `mvdan/sh` module, a shell parser written in Go. The port builds it from its
vendor bundle with cgo off; cgo is Go's bridge for calling C code.

`testing/preflight.sh` checks every `build.sh` in the tree with `bash -n`, which finds syntax
errors and nothing else. shfmt parses each script into a syntax tree, so it also reports what a
syntax check passes, such as inconsistent formatting.

## Flags
- `-X main.version=v$version` — A Go linker option that sets a string variable in the program,
  here meant to stamp the version into it. It has no effect: `cmd/shfmt` has no `main.version`
  variable, and the Go linker ignores an `-X` for a symbol that does not exist.
  `shfmt --version` prints the main module's version from the build information instead, which
  for a build from a source tree is `(devel)`.

## Notes
The manual page is written in scdoc, a small plain-text format for man pages, as
`cmd/shfmt/shfmt.1.scd`. [scdoc](#port-scdoc) is in `depends` for that reason: it renders the
file to `shfmt.1` at install time.
