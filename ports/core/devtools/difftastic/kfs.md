## About
[difftastic]{.idx} (`difft`) shows the differences between two versions of a file, as `diff` does,
but it compares the structure of the code and not its lines. It parses both versions with a
tree-sitter grammar for the file's language and compares the syntax trees, the parsed structure
of each version. A reindented block or a moved line break is therefore not reported as a change.
It can stand in for `git diff`'s output through `GIT_EXTERNAL_DIFF` or `diff.external`.

Every grammar is compiled into the binary at build time. The grammars come from the
`tree-sitter-*` crates in the vendor bundle, the archive of the Rust libraries (crates) the build
depends on, and from the `vendored_parsers` directory of upstream's source. Syntax-aware diffs
therefore work with no grammar downloaded.

## Notes
The manual page, `difft.1`, is shipped rendered at the top of the source and installed as it is.
