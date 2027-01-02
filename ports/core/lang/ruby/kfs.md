## About
Ruby is a programming language. KDOS has it for asciidoctor, which writes many ports' manual pages, and
for weechat, which runs Ruby scripts. It is built after [rust](#port-rust), which its JIT compiler
needs.

## Flags
- `--enable-shared` — Builds `libruby.so`; upstream's default is static.
- `--disable-install-doc` — No reference; the manual pages stay.
- `--enable-yjit` — Builds [YJIT]{.idx}, whether or not configure would. It is off until `ruby --yjit`.
- `--disable-zjit` — Otherwise a new enough Rust adds this experimental one.
- `--with-mantype=man` — Otherwise the format follows the `nroff` that is installed.

## Patches
- `pc-libs-no-ldflags.patch` — Keeps this build's linker flags out of Ruby's `.pc` file.
- `musl-main-stack.patch` — Measures the main stack from `/proc/self/maps`. musl reports only the part in use, and
  deep recursion then raises `SystemStackError` far too early.

## Notes
- **Keep the check on `openssl`, `psych`, `zlib` and `fiddle`.** A missing library only prints a warning,
  and programs then fail with a `LoadError`.
- **Without [gmp](#port-gmp)** large numbers are slow, and the build does not say so.
- **`strip --strip-debug`** is there because configure adds `-ggdb3` after the tree's flags.
