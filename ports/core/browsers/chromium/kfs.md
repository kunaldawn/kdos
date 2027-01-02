## About

Chromium is the browser under Google Chrome, built for musl with the tree's clang, lld, Rust and
Node. It also applies patches from copium, a collection for packagers.

## Flags

- `use_alloc_token = false` — The tree's clang lacks the sanitizer mode Chromium passes, and every
  C++ object would fail.
- `clang_version = "23"` — Must be the major version of [clang](#port-clang): it names the directory
  where the build finds compiler-rt.
- `v8_use_metagen = false` — Metagen needs libclang's Python bindings, which [clang](#port-clang)
  does not install.

## Patches

- `kdos-toolchain.patch` — Fits the build to the tree's compiler-rt layout and target triples, and drops flags its clang refuses.
- `musl-conditional-tkill.patch` — Allows a sandboxed renderer the `tkill` that musl's `pthread_kill` uses.
- `musl-tid-caching.patch` — Writes the real thread id into musl's thread structure after the sandbox forks. It holds a copy of musl's private layout, so compare the two at each musl bump.
- `no-res-ninit-nclose.patch` — Uses `res_init`; musl has no `res_ninit`.
- `no-sandbox-settls.patch` — Keeps `CLONE_SETTLS` out of the sandbox's `clone`.
- `unbundle-official-build.patch` — Lets an official build use system libraries.
- `gnrt-no-tls.patch` — Builds `gnrt` without a TLS stack.
- `protobuf-pure-python.patch` — Avoids the system's compiled protobuf module, which is another release.

## Notes

- `build.sh` deletes every prebuilt ELF file and links the tree's tools in. A tool it does not link
  is one the build cannot find.
- Bump [esbuild](#port-esbuild) and [crubit](#port-crubit) with Chromium, to the versions it names.
- The vendor bundle is for `gnrt`, which generates the rules for Rust's standard library.
- `watch` reads `releases/latest`, because the repository tags every channel.
- Without `initial_preferences` a new profile opens on a placeholder terms dialog and the grey
  theme.
