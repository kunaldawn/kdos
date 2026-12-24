## About

micro is a text editor that runs in a terminal and uses the keys of a desktop editor: `Ctrl-S`
saves, `Ctrl-Q` quits, `Ctrl-C` and `Ctrl-V` copy and paste, and the mouse selects. It also has
syntax highlighting, multiple cursors, split panes and Lua plugins.

It is a single statically linked Go program: one file that loads no shared library when it
starts. KDOS builds it with upstream's `make build` from a vendored module bundle, a second
archive that holds the Go modules micro depends on.

The port installs the program with its manual page and a desktop entry, the small file that puts
a program in the application menu. The entry is named *Editor (micro)*. It opens micro in a
terminal and claims plain text and common source-file types.

## Flags

- `VERSION=$version` — The version compiled into the program, which `micro --version` prints.
  Upstream's makefile computes it with `tools/build-version.go`, which asks `git describe` and
  answers `0.0.0-unknown` when the source is not a git checkout. The source here is a release
  archive, so the recipe gives the version itself.
- `HASH=` — The commit hash compiled in beside the version. The makefile takes it from
  `git rev-parse`; there is no repository to ask, so the recipe sets it empty.

## Notes

- **`make build` is two steps.** First it runs `go generate ./runtime`, which writes the header
  files of the syntax definitions under `runtime/syntax`. The program embeds that directory, the
  colour schemes, the help pages and the plugins with `go:embed`, Go's way of storing files
  inside the compiled program. Then it runs `build-quick`, which is `go build
  -trimpath -ldflags "-s -w …" ./cmd/micro`. The makefile passes `-s -w` itself. Those two linker
  flags leave the symbol table and the debugging information out of the program, and the tree
  requires them of every Go build (see
  [go](../../../../docs/kdos/05-developer/writing-ports.md#go)).
  The makefile names no `-mod=vendor`, the switch that tells Go to use bundled modules. Go uses
  the `vendor/` directory the bundle unpacks on its own, because `go.mod` declares a Go version
  from 1.14 on.
- **The build date is the source date.** The makefile's `DATE` comes from `tools/build-date.go`.
  That tool uses `SOURCE_DATE_EPOCH` when it is set, as it is for every build here, and the
  current time otherwise.
- **The desktop entry is the recipe's own.** `build.sh` writes `micro.desktop`; upstream's
  `assets/packaging/micro.desktop` is not installed.
