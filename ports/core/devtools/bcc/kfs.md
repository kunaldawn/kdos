## About
The [BPF Compiler Collection]{.idx} traces a running kernel. It has `libbcc`, which
[bpftrace](#port-bpftrace) does not configure without, Python tools in `/usr/share/bcc/tools`, and
compiled tools named `bpf-<tool>`.

## Flags
- `-DREVISION=$version` — Otherwise CMake asks git for the version.
- `-DCMAKE_USE_LIBBPF_PACKAGE=ON` — The port. A second libbpf inside `libbcc_bpf` would reach bpftrace twice.
- `-DENABLE_LLVM_SHARED=OFF` — [llvm](#port-llvm) has one library per component and no `libLLVM.so`.
- `-Dlibclang$_c=$_clang` — Links `libclang-cpp.so`. The static archives bcc would find leave 45 symbols
  unresolved, and `import bcc` fails.
- `-DCMAKE_DISABLE_FIND_PACKAGE_LibDebuginfod=TRUE` — `-DENABLE_LIBDEBUGINFOD=OFF` alone still links it.
- `-DCMAKE_DISABLE_FIND_PACKAGE_LuaJIT=TRUE` — No Lua half, even when luajit is installed.
- `EXTRA_LDFLAGS=-largp` — musl has no `argp`.
- `USE_BLAZESYM=0` — On, cargo downloads.
- `BPFTOOL=/usr/sbin/bpftool` — The port; the source's copy lacks its own submodule.
- `APP_PREFIX=bpf-` — Keeps names such as `profile` free.

## Patches
- `llvm23-mccontext.patch` — Passes `MCContext` its arguments by reference, as LLVM 23 wants.

## Notes
- **Fetch the `bcc-src-with-submodule` asset.** The tag archive has empty submodules.
- **The `ldd` test** fails the build on an unresolved symbol. Add the clang library a new bcc looks up
  to the `_c` list.
- **A GPL-3.0 tool.** `bpf-wakeuptime` needs that licence text, and the source has none, so it comes from
  [bison](#port-bison)'s package.
