## About
sd is find-and-replace for the command line. `sd before after file` replaces the text in the file
in place. The search text is a regular expression, a pattern that describes text, written in the
syntax JavaScript and Python use. With `-F` it is a literal string instead. There are none of
`sed`'s delimiters to escape.

The port installs `sd` and the manual page upstream ships pre-generated in `gen/`.

## Notes
sd is built from a [vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle),
`sd-vendor-<version>.tar.xz`, an archive of the Rust crates it depends on. `ports/fetch` makes it
with `cargo vendor`; see [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

`gen/sd.1` is the page upstream generates with its `xtask` crate and commits to the source. The
build installs it as released and runs no generator.
