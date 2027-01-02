## About
[rust-analyzer]{.idx} is the Rust language server, which editors run for completion, navigation and
diagnostics.

## Flags
- `CFG_RELEASE=$version` — Without it the server calls itself `0.0.0` and shows its internal errors to the user
  as messages.
- `--features jemalloc` — The jemalloc allocator, in place of musl's.

## Notes
- **[rust](#port-rust) must install two things for it**: the standard library's source, without which
  nothing in `std` resolves, and `rust-analyzer-proc-macro-srv`, which expands macros.
- **Upstream's tag has hyphens** and the port's version has dots; `_tag` makes the one from the other.
