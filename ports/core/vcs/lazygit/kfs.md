## About
[lazygit]{.idx} is a terminal interface to git. From panels driven by the keyboard it stages files
and single lines, commits, branches, rebases interactively and resolves conflicts. It runs the
`git` command underneath, which is why [git](#port-git) is in `depends`. Where
[tig](#port-tig) reads a repository, lazygit acts on one.

It is a Go program built with cgo off, which means the build compiles no C code. Its Go
dependencies come from its
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle), the second
`sha256 =` line of the recipe, which `ports/fetch` generates with `go mod vendor` (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

## Flags
- `-X main.version=$version` — set the `version` variable of lazygit's `main` package at link
  time, when the compiled code is joined into one program. `lazygit --version` prints that
  variable. Without the flag lazygit falls back to the commit Go records from version control, and
  `-buildvcs=false` in the exported `GOFLAGS` records none, so it would report `unversioned`.
  The flag shares one `-ldflags` string with `-s -w`, because a second `-ldflags` would replace
  the first (see [go](../../../../docs/kdos/05-developer/writing-ports.md#go)).

## Notes
The release archive already carries a `vendor/` tree, and the bundle is unpacked over it. `go
build` is given no `-mod=vendor`, because it does not need one here: when a `vendor/modules.txt`
is present and `go.mod` declares a Go version of 1.14 or later, as lazygit's does, the go command
builds from `vendor/` by default.

`build.sh` writes two files for the desktop:

- The package's own desktop entry, `lazygit.desktop`, named *Git* in the menu. It has
  `Terminal=true`, so the launcher opens lazygit in the session's terminal (see
  [Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).
- A Dolphin service menu, `/usr/share/kio/servicemenus/lazygit.desktop`. It adds
  *Git Status Here* to a folder's right-click menu and opens lazygit in Konsole in that folder.
  KIO does not check a service menu's `TryExec`, the key that names a program which has to be
  installed for an entry to show. So the menu ships with the program it runs rather than with the
  desktop.
