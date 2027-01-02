## About

[Git LFS]{.idx} keeps large files outside a git repository, with small pointer files in their place.

## Flags

- `-X github.com/git-lfs/git-lfs/v3/config.Vendor=KDOS` — The name in the version string, `GitHub`
  otherwise.
- `-X github.com/git-lfs/git-lfs/v3/config.GitCommit=v$version` — Upstream asks git, which an
  archive cannot answer.

## Notes

- **`go generate ./commands` runs before `go build`.** It writes the text of `git lfs help`, which
  the archive lacks.
- **The package owns `/etc/gitconfig`**, which registers the `lfs` filter. git-lfs does nothing
  without it. Because it is marked `required`, a copy left behind would fail every checkout once the
  program is gone. A port that installs the same file needs git-lfs in `replaces`.
- `make` needs `VERSION`, or it asks whatever repository encloses the build directory.
- `make man` also writes HTML, so `build.sh` builds the targets in `MAN_ROFF_TARGETS`. The list is
  printed from a rule's commands, because `--eval` is read before the Makefile and would expand to
  nothing. [asciidoctor](#port-asciidoctor) builds the pages.
