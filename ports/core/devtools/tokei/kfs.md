## About
[tokei]{.idx} counts the lines of code, comments and blank lines in a source tree, and reports
the totals per language.

## Flags
- `--features all` — Turn on the `cbor` and `yaml` output formats beside the default `cli`
  feature. A cargo feature is an optional part of a Rust program, chosen when it is built. JSON
  output needs no feature. Without `all`, `tokei -o yaml` and `-o cbor` are refused. Both formats
  come from pure Rust crates in the vendor bundle.
