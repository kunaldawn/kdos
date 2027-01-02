## About
bpftrace traces the running kernel with one-line [eBPF]{.idx} scripts.

## Flags
- `-DUSE_SYSTEM_LIBBPF=ON` — The source's own libbpf directory is empty. It needs the static `libbpf.a` of
  [libbpf](#port-libbpf).
- `-DASCIIDOCTOR=/usr/bin/asciidoctor` — A missing tool stops the build, instead of dropping the manual page.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_LibBfd=ON` — This and the three after it stop a build that would lose a feature.
- `-DCMAKE_DISABLE_FIND_PACKAGE_LibBlazesym=ON` — Not a port.
- `-DCMAKE_CXX_STANDARD_LIBRARIES` — Every LLVM library. With only those bpftrace names, `--as-needed` drops
  some and the link fails on `llvm::raw_ostream`.
