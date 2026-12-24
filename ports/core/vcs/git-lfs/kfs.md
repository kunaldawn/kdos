## About
[Git LFS]{.idx} stores large files outside a git repository. The repository holds small pointer
files in their place. The `lfs` filter swaps each pointer for the real content on checkout, and
swaps it back on commit. Without Git LFS a clone of such a repository still succeeds, and checks
out the pointer files in place of the files.

It is a Go program built with cgo off, which means the build compiles no C code. Its Go
dependencies come from its
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle), the second
`sha256 =` line of the recipe, which `ports/fetch` generates with `go mod vendor` (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

## Flags
- `-X github.com/git-lfs/git-lfs/v3/config.Vendor=KDOS` — sets the vendor name in git-lfs's
  version string, `git-lfs/<version> (KDOS; linux amd64; go …; git v<version>)`. `git lfs version`
  prints that string, and git-lfs sends it as the HTTP user agent. When the variable is unset the
  name is `GitHub`. Upstream's Makefile sets the same variable from its `VENDOR`.
- `-X github.com/git-lfs/git-lfs/v3/config.GitCommit=v$version` — sets the commit in the same
  string. Upstream's Makefile takes it from `git rev-parse`, which a release archive cannot
  answer because it is not a git repository, so the tag stands in for it.
- `VERSION=v$version` — given to both `make` calls. The Makefile's release rules name
  `$(VERSION)` in their targets, so make expands it while reading the Makefile. When it is unset,
  make runs `git describe HEAD` against whatever repository encloses the build directory.
  `GIT_LFS_SHA` goes with it in place of `git rev-parse`. The Makefile reads `GIT_LFS_SHA` only in
  the link flags of its own `go build` rule, which neither call runs.

## Notes
`go generate ./commands` has to come before `go build`. It runs `docs/man/mangen.go`, which
writes `commands/mancontent_gen.go` from the pages under `docs/man`. That file is the text of
`git lfs help <command>`, and the release archive does not carry it.

The manual pages are built with [asciidoctor](#port-asciidoctor) from upstream's own list,
`MAN_ROFF_TARGETS`. The list names each page under its section's directory, `man/man1`,
`man/man5` or `man/man7`. `make man` would also write an HTML copy of every page, so `build.sh`
asks the Makefile for the list and builds only those targets.

The list is printed by the recipe of a rule given with `--eval`. A recipe, the commands under a
make rule, is expanded when it runs, after the Makefile has been read. An `--eval` string is read
before any makefile, so a prerequisite list written there would expand to nothing.

The package owns `/etc/gitconfig`, which registers the `lfs` filter for every user. Its content
is the block `git lfs install --system` would write. Git hands file content to git-lfs only
through that filter, so the program alone changes no checkout.

Because the package owns the file, the filter is removed with the package. Left behind, a filter
marked `required` would fail every checkout of an LFS repository on a missing program. Another
port that installs `/etc/gitconfig` stops at the
[conflict scan](../../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file) unless its
recipe names git-lfs in `replaces`.
