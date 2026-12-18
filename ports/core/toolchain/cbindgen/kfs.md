## About
[cbindgen]{.idx} goes the other way from [bindgen](#port-bindgen). It reads Rust source and
writes the C and C++ headers through which C code calls a Rust library.

It is a build tool for the ports that mix the two languages. [firefox-esr](#port-firefox-esr),
[librewolf](#port-librewolf) and [thunderbird](#port-thunderbird) generate their headers for
Gecko's Rust components with it, and [mesa](#port-mesa) and [mesa-opencl](#port-mesa-opencl) for
their Rust code.

cbindgen is a Rust program. cargo, Rust's build tool, builds it from its
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle),
which is the second `sha256 =` line of the recipe. The bundle carries three things:

- the crates, which are Rust library packages, under `vendor/`;
- the `Cargo.lock` they were resolved from;
- a `.cargo/config.toml` that points cargo's crates.io source at `vendor/`.

With those in place, `--frozen --offline` builds it with no network (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

## Flags
- `-C target-feature=-crt-static` — Links `cbindgen` against
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library, dynamically.
  Rust's musl target links statically by default. Every cargo build in the tree sets the flag (see [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)).
