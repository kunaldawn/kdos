## About
[Ruff]{.idx} checks and formats Python code. It is a Rust program installed as a Python package, so
`python3 -m ruff` works too. [python3-lsp-ruff](#port-python3-lsp-ruff) and [spyder](#port-spyder)
use that module.

## Flags
- `MATURIN_PEP517_ARGS="--frozen"` — pip runs cargo through [maturin](#port-python3-maturin), and this is how
  `--frozen` reaches it.

## Notes
Keep the `test -x` line: it stops a package that holds the Python module without the `ruff` program.
