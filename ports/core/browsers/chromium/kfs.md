## About

Chromium is the open-source web browser that Google Chrome is built from. This port builds it
from the Linux source tarball for musl, the C library KDOS uses. It uses the tree's own clang (the
compiler), lld (the linker), Rust and Node. The interface is GTK 3, and the build includes both of
Chromium's display back ends, which Chromium calls Ozone platforms: Wayland and X11.

The port installs one program, `/usr/lib/chromium/chromium`. You start it through the
`/usr/bin/chromium` wrapper, a short script that sets a few variables first. Firefox ESR stays
the default browser; Chromium claims no MIME type, so no kind of file or link opens in it by
default.

Three sets of changes make the build possible:

- this port's own patches;
- the musl and distribution patches of copium, a patch collection for Chromium packagers, which
  is fetched as a second source and applied by name;
- the steps in `build.sh` that put the tree's own tools and libraries where Chromium's build
  would otherwise use the prebuilt copies it downloads for its developers.

## Flags

- `${CFLAGS/-std=gnu11/}` — Removes the tree's `-std=gnu11` from `CFLAGS`, the C compiler flags
  in the environment. The unbundle toolchain puts the environment's flags last on every compile
  line. There the tree's choice of C standard would override the one Chromium picks for each
  source.
- `CC=clang`, `AR=llvm-ar`, `NM=llvm-nm` — Together with `CXX=clang++`, these name the programs
  that the unbundle toolchain reads from the environment.
- `-Wno-unknown-warning-option`, `-Wno-builtin-macro-redefined`, `-Wno-deprecated-declarations`
  — Added to `CFLAGS` and `CXXFLAGS`. They turn off three warnings: for a warning switch clang
  does not know, for redefining a built-in macro, and for a call to a deprecated declaration.
- `-D__THROW=` — Defines `__THROW` as nothing. It is a glibc header macro that musl does not
  provide, and with this definition the declarations written with it compile.
- `RUSTC_BOOTSTRAP=1` — Lets the stable `rustc` accept the unstable features that Chromium's Rust
  code uses.
- `is_official_build = true`, `is_debug = false`, `symbol_level = 0`, `blink_symbol_level = 0`
  — Ask for a release build with Chromium's official optimisation settings and no debugging
  symbols, Blink's included. Blink is Chromium's page-rendering engine.
- `is_clang = true`, `clang_base_path = "/usr"`, `clang_version = "23"`,
  `clang_use_chrome_plugins = false` — Compile with the system clang. `clang_version` is the
  major version that names clang's resource directory, where the build finds compiler-rt, the
  compiler's run-time support library. The plugins are turned off because Chromium's own clang
  plugins are not part of the tree's clang.
- `is_musl = true` — An argument added by copium's `cr147-is-musl-libcxx.patch`. musl defines no
  macro by which code can detect it, so the build tells libc++, the C++ standard library, through
  this argument (`_LIBCPP_HAS_MUSL_LIBC`).
- `custom_toolchain = "//build/toolchain/linux/unbundle:default"`,
  `host_toolchain = "//build/toolchain/linux/unbundle:default"` — Select Chromium's toolchain
  for distributions. It takes the compiler and the `CFLAGS`, `CXXFLAGS` and `LDFLAGS` from the
  environment, for both the target and the build host.
- `use_sysroot = false` — Compiles against the system's headers and libraries rather than the
  Debian sysroot Chromium downloads. A sysroot is a directory that holds a second set of
  headers and libraries to build against.
- `use_custom_libcxx = true` — Builds and links the copy of libc++ in Chromium's source. This is
  Chromium's default.
- `use_lld = true`, `use_mold = false`, `use_siso = false` — Link with lld, not mold, and drive
  the build with ninja rather than Google's siso.
- `use_thin_lto = false`, `is_cfi = false`, `chrome_pgo_phase = 0` — Turn off link-time
  optimisation (LTO), and also the control-flow-integrity (CFI) checks and the profile-guided
  optimisation that an official Linux build turns on by default. Clang's CFI works only under
  LTO.
- `use_alloc_token = false` — Leave out Clang's allocation-token sanitizer. Chromium passes
  `-falloc-token-mode=typefunchashpointersplit`, a mode KDOS's Clang 23 does not have, and every
  C++ object fails to compile.
- `treat_warnings_as_errors = false`, `fatal_linker_warnings = false` — Keep warnings from
  stopping the build. A compiler or linker version other than Chromium's raises warnings that
  Chromium's does not.
- `enable_nocompile_tests = false`, `blink_enable_generated_code_formatting = false` — Build no
  no-compile tests, and do not run clang-format over Blink's generated code.
- `enable_rust = true`, `rust_bindgen_root = "/usr"` — Build Chromium's Rust code with the tree's
  Rust, and find `bindgen` in `/usr/bin`.
- `v8_use_metagen = false` — Makes V8, Chromium's JavaScript engine, take its instance types and
  object layouts from Torque rather than from metagen. Metagen parses V8's headers through
  libclang's Python bindings. By default it loads them from `third_party/llvm-libclang`, a
  prebuilt library with its bindings. The source tarball does not carry that directory, and the
  [clang](#port-clang) port installs no Python bindings. With metagen on, the `run_metagen`
  action has nothing to load.
- `node_version_check = false` — An argument added by copium's
  `cr138-node-version-check.patch`. With it the build accepts the tree's Node.js, whose version
  differs from the one Chromium pins.
- `use_official_google_api_keys = false`, `google_api_key = ""`, `google_default_client_id = ""`,
  `google_default_client_secret = ""` — Build with no Google API keys, so the services that need
  them (sync and sign-in among them) are not available.
- `disable_fieldtrial_testing_config = true` — Compiles in none of the field-trial testing
  configuration.
- `enable_hangout_services_extension = false`, `enable_widevine = false`, `enable_vr = false` —
  Leave out the Hangouts services extension, Widevine support for protected video, and WebXR.
- `safe_browsing_use_unrar = false` — Builds without `third_party/unrar`, which Chromium allows
  leaving out for licence reasons. `build.sh` deletes that source as well.
- `proprietary_codecs = true`, `ffmpeg_branding = "Chrome"` — Decode the patent-encumbered
  formats, H.264 and AAC among them, through the bundled FFmpeg.
- `ozone_platform_wayland = true`, `ozone_platform_x11 = true` — Compile both display platforms.
  The wrapper passes `--ozone-platform-hint=auto`, which picks Wayland in the session.
- `use_qt5 = false`, `use_qt6 = false` — Leave out the Qt platform integration, so the browser
  uses GTK 3 alone.
- `use_gio = true`, `use_cups = true`, `use_kerberos = true`, `use_vaapi = true` — Turn on GIO,
  printing through [cups](#port-cups), Kerberos authentication through [krb5](#port-krb5), and
  VA-API video decoding through [libva](#port-libva).
- `use_pulseaudio = true`, `link_pulseaudio = true` — Play sound through the PulseAudio API. The
  library is linked with `DT_NEEDED`, a record in the program that names a library it needs,
  rather than loaded with `dlopen` while the program runs. A missing or mismatched library then
  shows at load time.
- `rtc_use_pipewire = true`, `rtc_link_pipewire = true` — Capture the screen for WebRTC through
  PipeWire, linked directly the same way.
- `use_system_libffi = true` — Links the tree's [libffi](#port-libffi).
- `icu_use_data_file = true` — Loads ICU's data from `icudtl.dat` beside the program instead of
  linking it in.

## Patches

- `kdos-toolchain.patch` — Fits Chromium's build to this toolchain. It looks for compiler-rt in `lib/linux` with an architecture suffix (`libclang_rt.builtins-x86_64.a`), the layout the tree's compiler-rt installs, instead of a per-triple directory. It targets `x86_64-pc-linux-musl` in C and C++ and `x86_64-unknown-linux-musl` in Rust, and adds the latter to `known-target-triples.txt`. It passes `-Ctarget-feature=-crt-static` to rustc, because Rust's musl target links statically and this Rust code links into dynamically linked programs. It also drops some compiler flags: `-fdiagnostics-show-inlining-chain`, `-fno-lifetime-dse`, the `-split-threshold-for-reg-with-hint` option, `-fsanitize-ignore-for-ubsan-feature`, and the `-Wall` on Chromium's own code.
- `musl-conditional-tkill.patch` — Lets a renderer (the sandboxed process that draws a page) call `tkill`, which musl's `pthread_kill` uses and V8 calls while profiling. The call is allowed only when the renderer is PID 1 of its own PID namespace with the user-namespace sandbox, where a signal can reach only its own threads.
- `musl-tid-caching.patch` — After the sandbox forks a process into a new PID namespace, writes the real thread id into musl's thread structure, as Chromium already does for glibc's cache. musl's structure is not public, so the patch declares a copy of its layout.
- `no-res-ninit-nclose.patch` — Makes `ScopedResState` use the global `res_init` path rather than `res_ninit`, and makes its destructor call no `res_nclose`. musl has neither function.
- `no-sandbox-settls.patch` — Turns off the `CLONE_VM | CLONE_VFORK | CLONE_SETTLS` path in `sandbox/linux/services/credentials.cc`, so that `clone` runs without them. The patch's own note gives the reason: that use of `CLONE_SETTLS` is invalid, and musl's `clone()` is to refuse it with `EINVAL`.
- `unbundle-official-build.patch` — Lets an official build use system libraries. The shim headers that stand in for bundled libraries refuse to compile in an official build; the patch ties that check to a Google Chrome build instead.
- `gnrt-no-tls.patch` — Builds `gnrt`'s `reqwest` dependency without its default features, so no TLS stack is among the crates the tool needs. `gnrt` makes no network request here.
- `protobuf-pure-python.patch` — Adds `_api_implementation.py` to Chromium's protobuf Python package, choosing the pure-Python implementation before protobuf probes for a compiled one. The system's compiled `google._upb` belongs to another protobuf release and fails against this tree's `google.protobuf.message`.

## Notes

**Prebuilt tools.** The source tarball carries prebuilt programs for Chromium's developers.
Before anything is configured, `build.sh` deletes every ELF file in the tree; ELF is the format
of Linux programs and libraries. It then links the tree's own tools into the places where the
build looks for its downloaded toolchains:

- `node`, `gperf`, `go`, `esbuild`, `clang-format`, `cargo`, `rustc`, `rustfmt` and Crubit's
  `cc_bindings_from_rs`;
- the Rust standard library and Crubit's support library;
- a copy of `typescript-go`'s `tsc`.

It also writes `rustc -V` into `third_party/rust-toolchain/VERSION`, which the GN files read as
the toolchain's revision. GN is the tool that generates Chromium's build files. A tool this step
does not link is a tool the build cannot find. The `esbuild` and `crubit` ports are pinned to the
versions this Chromium names (see
[the ports catalogue](../../../../docs/kdos/06-reference/ports-catalogue.md)).

**The release channel.** The port follows the stable channel. The tarball repository tags every
channel, and its tags are what the version checker would otherwise read, so it would offer the
newest dev release. The recipe's `watch` key points the checker at that repository's
`releases/latest` in the GitHub API, which names only the newest stable release (see
[Discovery](../../../../docs/kdos/05-developer/writing-ports.md#discovery)).

**Rust's standard library.** Chromium compiles Rust's standard library itself, from GN rules
that its `gnrt` tool generates. `gnrt` is a Rust program in `tools/crates/gnrt`, and its crates
(Rust packages) are the port's vendor bundle (`vendoring = rust`,
`vendordir = tools/crates/gnrt`, see
[vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)). `build.sh` unpacks
the bundle there, builds `gnrt` offline, and runs `gnrt gen --for-std` against the Rust source
that the tree's Rust installs.

**System libraries.** The libraries in `_system`, a list in `build.sh`, are taken from their
ports. `build.sh` deletes the sources of the bundled copies and keeps their GN files, and
`build/linux/unbundle/replace_gn_files.py` points the build at the system's. ffmpeg, ICU, libxml
and the rest stay bundled. The GN file that replaces zstd's defines no `headers` target, and
`tools/binary_size`'s size viewer depends on it on every Linux build, so `gn gen` would stop on
the missing label; copium's `cr159-unbundle-zstd-caspian.patch` drops that dependency.

**Building and installing.** `ulimit -n`, the limit on open files, is raised to 4096 (or the hard
limit) before ninja runs. Only the `chrome` and `chrome_crashpad_handler` targets are built. From
the build's output, the install copies:

- the program and its crash handler;
- the resource packs, ICU's data and the V8 snapshot;
- the ANGLE, Vulkan loader and SwiftShader libraries;
- the `en-US` and `en-GB` locale packs alone, out of all the locale packs.

**The wrapper and the policy file.** The `/usr/bin/chromium` wrapper sets the three Google API
variables to `no`. With none configured, Chromium shows an infobar about missing API keys at
every start. The wrapper also adds the contents of `$CHROMIUM_FLAGS` to the command line.

The managed policy file, `/etc/chromium/policies/managed/kdos.json`, holds settings that
Chromium enforces, so the user cannot change them in the browser. It turns off:

- metrics and URL-keyed data collection;
- component updates;
- Safe Browsing and password leak detection;
- sign-in and sync;
- spell checking and its network service;
- translation, search suggestions and the suggestions on error pages;
- network prediction and DNS over HTTPS;
- promotions, the default-browser check and background mode;
- the generative AI features.

**First-run defaults.** `/usr/lib/chromium/initial_preferences`, beside the program, is read
once, when a profile is created. It gives that profile three defaults, which the user can change
afterwards in Settings > Appearance:

- `distribution.require_eula` false skips the Linux terms-of-service dialog. An unbranded build
  fills that dialog with the placeholder "This Space Intentionally Blank", and without the file
  the dialog opens on every new profile.
- `browser.custom_chrome_frame` false gives the window KWin's title bar instead of Chromium's
  own, which is the default on Wayland.
- `extensions.theme.system_theme` 1 selects the GTK theme. Under Plasma, Chromium's own choice
  is the Qt theme, which `use_qt6 = false` leaves out of the build, so without the key a new
  profile falls back to the grey Classic theme. GTK 3 reads the Breeze GTK theme and the colours
  `kde-gtk-config` writes from the Plasma colour scheme, so the toolbar follows the accent and
  light or dark mode.
