## About
[Thunderbird]{.idx} is Mozilla's program for mail, calendars, contacts and feeds, from its long-support
release. It is KDOS's default for `mailto:` links. Update checks, telemetry and the other traffic it
would start on its own are off.

## Flags
- `CC=clang` — Mozilla builds with clang, and the Rust bindings need its library. `-std=gnu11` is cut from
  `CFLAGS` because the build sets each file's standard.
- `--gcc-triple=$(gcc -dumpmachine)` — without it clang does not find gcc's C++ headers; see
  [An LLVM that guessed its triple](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-llvm-that-guessed-its-triple).
- `-Wl,-rpath,/usr/lib/thunderbird` — without it `libxul.so` does not load; see
  [A private library](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-private-library-loaded-by-full-path-then-not-found).
- `RUSTC_WRAPPER` — adds `-crt-static` to the build scripts too, which `RUSTFLAGS` does not reach; see
  [Rust with a binding generator](../../../../docs/kdos/05-developer/build-troubleshooting.md#rust-with-a-binding-generator).
- `MACH_BUILD_PYTHON_NATIVE_PACKAGE_SOURCE=none` — keeps pip off the network.
- `--enable-default-toolkit=cairo-gtk3-x11-wayland` — makes a missing X11 library an error, not a build
  with Wayland only.
- `--enable-official-branding` — Mozilla has not given permission for the name; see
  [Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#firefox-esr-and-thunderbird-carry-mozillas-names-without-its-permission).
- `--disable-jemalloc` — Mozilla's own allocator is not proven on musl.
- `--without-wasm-sandboxed-libraries` — needs wasi-sdk, which is not a port.
- `--enable-release` — also turns on link-time optimisation of the Rust code.

## Patches
- `fix-rust-target.patch` — takes the Rust target from `RUST_TARGET`, because two targets match the C triple and configure stops.
- `lfs64.patch` — uses `stat` and `lstat`, because musl has no `stat64`.
- `musl-no-linux-prctl.patch` — drops `<linux/prctl.h>`, which defines the same struct as musl's `<sys/prctl.h>`.
- `rust-lto-thin.patch` — uses thin link-time optimisation for the Rust library, to keep the link within memory.
- `sandbox-sched_setscheduler.patch` — lets the media sandboxes call `sched_setscheduler` for any thread, as musl does.
- `fix-libresolv-path.patch` — looks for the DNS functions in `libc`; without it account setup finds no mail servers.
- `metainfo.patch` — names our desktop entry in the AppStream file.

## Notes
Do not add these `--with-system` switches:

- `icu` — Mozilla's copy has a patch to how a time zone is written. With ours, the calendar fails at start
  in every time zone but UTC, and the main window has no menu, tabs or account setup.
- `png` — configure refuses a libpng without APNG support, which ours is.
- `av1` — it needs aom, which is not a port.

Settings go in two files under `/usr/lib/thunderbird`. A user can change what is in
`defaults/pref/kdos-prefs.js`, but not what is in `distribution/policies.json`.

Keep `MOZILLA_OFFICIAL` and `MOZ_TELEMETRY_REPORTING` unset, or the code that uploads telemetry is
compiled in.

Unset `MAKEFLAGS` after reading the job count. `mach` runs its own make and takes `-j` itself.
