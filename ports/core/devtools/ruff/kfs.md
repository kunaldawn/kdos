## About
[Ruff]{.idx} is a linter and formatter for Python, written in Rust. A linter reads source code
and reports likely mistakes; a formatter rewrites the code in one consistent layout.

The port installs Ruff the way upstream publishes it: as a Python distribution built by
[maturin](#port-python3-maturin), the tool that packages Rust programs for Python, with
`bindings = "bin"`. That gives two pieces:

- the `ruff` executable, which goes to `/usr/bin`;
- a small `ruff` Python package beside it in `site-packages`, which finds and runs that
  executable, so `python3 -m ruff` works too.

In KDOS, [python3-lsp-ruff](#port-python3-lsp-ruff) reaches Ruff through the Python module, and
[spyder](#port-spyder) depends on it.

## Flags
- `MATURIN_PEP517_ARGS="--frozen"` — Extra arguments for the `maturin` command. pip does not run
  maturin directly: it calls maturin's PEP 517 backend (PEP 517 is the Python standard for how
  pip asks a project to build itself), and the backend runs `maturin` with these arguments.
  `--frozen` is one of the cargo options maturin hands on to `cargo`, Rust's build tool. With it
  the build takes exactly what `Cargo.lock` names from the vendor bundle, and stops instead of
  resolving anything else.
- `CARGO_NET_OFFLINE=true` — Cargo's switch for never touching the network. It is set in the
  environment because pip, not `build.sh`, runs cargo.

## Notes
On x86-64 Linux `ruff` links tikv-jemallocator, compiled from the vendor bundle, rather than
using musl's `malloc`, the C library's memory allocator. The choice is a target-specific
dependency in Ruff's `Cargo.toml`, not a feature.

`test -x "$PKG/usr/bin/ruff"` stops the build if maturin produced a wheel (Python's package
archive) without the executable.

The shell completions are written after the install by running that binary:
`ruff generate-shell-completion <shell>`.
