## About

[maturin]{.idx} builds Python packages written in Rust, such as
[python3-cryptography](#port-python3-cryptography),
[python3-pydantic-core](#port-python3-pydantic-core) and [ruff](#port-ruff).

## Flags

- `MATURIN_SETUP_ARGS` — Upstream's default features but `xwin`, for Windows. Left unset, `setup.py`
  builds without any. The value replaces the whole list, so compare it with `Cargo.toml` at each
  version.
