## About
[rpds-py]{.idx} gives Python programs the data structures of `rpds`, a library (a crate) written
in Rust. The structures are persistent, which means immutable and structurally shared: a change
never alters a structure in place, and the new structure it returns shares the unchanged parts
with the old one. Python sees them as `HashTrieMap`, `HashTrieSet`, `List`, `Stack` and
`Queue`.

[python3-referencing](#port-python3-referencing) imports it. That package is the reference
resolver under [python3-jsonschema](#port-python3-jsonschema).

The port is built by [maturin](#port-python3-maturin), a build backend for Python extensions
written in Rust, from its
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle).
