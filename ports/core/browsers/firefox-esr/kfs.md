## About

Firefox ESR is Mozilla's long-support browser and KDOS's default. [librewolf](#port-librewolf) is
built from the same recipe shape.

## Flags

- `--gcc-triple=$(gcc -dumpmachine)` — Rust's `cc` crate gives clang another triple, under which it
  finds no C++ headers.
- `-Wl,-rpath,/usr/lib/firefox-esr` — musl does not match a library loaded by full path to a bare
  name, so libxul would not load.
- `RUSTC_WRAPPER` — Links build scripts dynamically too; cargo gives `RUSTFLAGS` to the target's
  crates only, and a static script cannot load libclang.
- `MOZ_APP_REMOTINGNAME=firefox-esr` — The Wayland app id, which would otherwise be
  `firefox-esr-esr`.
- `--without-wasm-sandboxed-libraries` — That sandbox needs a WASI sysroot, which is not a port.
- `--disable-eme` — No Widevine download.

## Patches

- `fix-rust-target.patch` — Takes the Rust target from `RUST_TARGET`.
- `lfs64.patch` — Uses `stat` in place of `stat64`.
- `musl-no-linux-prctl.patch` — Drops a header that redefines `struct prctl_mm_map`.
- `rust-lto-thin.patch` — Links the Rust crates with thin LTO.
- `sandbox-sched_setscheduler.patch` — Allows that call in the media sandboxes.

## Notes

- **Keep NSS in-tree.** The tree's [nss](#port-nss) declares ML-DSA methods this release does not
  implement, and the certificate verifier does not compile.
- Put no `StartupWMClass` in the desktop entry: Plasma would group every web app under Firefox's
  button.
- `policies.json` must not name `TranslateEnabled` or `GenerativeAI`: `AIControls` replaces them,
  and Firefox logs an error for each.
- `kdos.js` turns off region lookup, geolocation, Normandy and the connectivity probes, which the
  policies do not.
- `series` keeps `ports/update` on the ESR line.
