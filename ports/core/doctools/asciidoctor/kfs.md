## About
Asciidoctor turns AsciiDoc into HTML, DocBook and manual pages. It is a Ruby gem that other ports use
at build time. A build uses it whenever it is installed, so a port whose manual pages need it names it
in `depends`.

## Flags
- `GIT_DIR` — names a directory that does not exist. The gem's file list comes from `git ls-files`,
  which would otherwise answer for a Git checkout around the build directory.
- `--install-dir` — Ruby's own gem directory, inside `$PKG`.
