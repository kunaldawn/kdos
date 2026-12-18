## About
[pydantic-core]{.idx} is the engine inside pydantic, a Python library that checks data against
a declared shape. pydantic-core does the validation and the serialisation. It is written in
Rust and built by [maturin](#port-python3-maturin) from its vendor bundle, the tarball that
holds the Rust libraries it depends on.

pydantic itself, the pure Python half, is not a port. [ocrmypdf](#port-ocrmypdf) carries it in
its own vendor bundle and depends on this port for the compiled part.

## Notes
pydantic pins pydantic-core to one exact version (`pydantic-core==<version>` in its
`pyproject.toml`), and `import pydantic` raises `SystemError` when the installed one is any
other.

The recipe's `series` key holds this port at the version that the pydantic in ocrmypdf's
`pypackages` names, so the update check never offers a release past it. A bump of either is
therefore a bump of both; see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
