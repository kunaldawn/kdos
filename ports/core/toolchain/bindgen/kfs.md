## About
Writes Rust declarations from C and C++ headers. [linux](#port-linux)'s Rust support,
[mesa](#port-mesa), [chromium](#port-chromium) and [waypipe](#port-waypipe) run it. Crates that use
bindgen as a library carry their own.

## Flags
- `-C target-feature=-crt-static` — A static program cannot load `libclang.so`.
- `--features logging,runtime` — `runtime` loads libclang when `bindgen` runs. That is why
  [clang](#port-clang) is in `depends`.
