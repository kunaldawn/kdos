## About
[pydantic-core]{.idx} is the Rust half of pydantic, which checks data against a declared shape. pydantic
itself is not a port: [ocrmypdf](#port-ocrmypdf) carries it in its vendor bundle.

## Notes
pydantic accepts exactly one version of pydantic-core, and `import pydantic` raises `SystemError` with
any other. `series` holds this port at the version ocrmypdf's pydantic names, so bump the two together.
