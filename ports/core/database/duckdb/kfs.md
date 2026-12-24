## Flags
- `-DDUCKDB_OPTIMIZATION_PROFILE=NONE` — builds every target for the tree's x86-64 baseline.
  Upstream's default profile, `CLI`, compiles the shell and `libduckdb.so` alike with
  `-march=x86-64-v3`, which needs AVX2, BMI2 and FMA, and the result stops with an illegal
  instruction on any processor without them: Proxmox's default `x86-64-v2-AES` virtual CPU,
  QEMU's `qemu64`, and Intel processors before Haswell. [usql](#port-usql) links `libduckdb.so`
  and would stop with it.
