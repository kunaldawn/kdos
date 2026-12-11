## About
glow renders Markdown in the terminal. It shows headings, lists, tables, code blocks with
highlighting and links, in a style that suits a light or dark background. Given a file, it prints
the file rendered. Run with no argument, it opens a browser of the Markdown files under the
current directory.

The port installs `glow`, a manual page and completions generated from the binary, and a desktop
entry. A desktop entry is the file that puts a program in the application menu; this one opens a
Markdown file in a terminal as *Markdown Reader*.

## Flags
- `-X main.Version=$version` — Stamp the release into the binary. `-X` is the Go linker option
  that sets a string variable in the program at build time. glow's `main.Version` is empty in the
  source and is set only by upstream's release tooling. Left empty, `glow --version` reports
  `unknown (built from source)`.
- `HOME="$PWD/.home"`, `XDG_CACHE_HOME="$PWD/.home"`, `XDG_CONFIG_HOME="$PWD/.home"` — Run the
  freshly built `glow` with a home inside the build tree when it writes its manual page and
  completions. Every start of glow creates a log file in its cache directory and a default
  `glow.yml` in its configuration directory. These three variables keep both inside the source
  tree.

## Notes
glow is a pure Go program, built with cgo off. cgo is the part of Go that lets a Go program call C
code.

Its Go modules come from a vendor bundle, `glow-vendor-<version>.tar.xz`, an archive made in
advance so that the build needs no network. `ports/fetch` makes it with `go mod vendor`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

`glow man` writes the manual page with mango, which dates the page's header with the day it runs.
Two builds of the port on different days therefore install different `glow.1` files. The `sed`
after it deletes any terminal colour sequence from the page.
