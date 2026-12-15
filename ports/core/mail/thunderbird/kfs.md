## About
[Thunderbird]{.idx} is Mozilla's program for mail, calendars, address books, chat and feeds. It is
built from its extended-support release, on the same Gecko engine as
[firefox-esr](#port-firefox-esr). It is the graphical mail client of KDOS and the default handler
for `mailto:` links, `message/rfc822` and `text/calendar` in
`/usr/share/kdos/xdg/kde-mimeapps.list`.

Thunderbird reaches the network for the accounts, calendars and feeds you give it. The paths that
reach the network on their own are off: update checks, telemetry, add-on updates, the start page,
captive-portal and connectivity probes, and safe-browsing lists. They are turned off by a build
switch where one exists, and by default prefs (preferences) and policies where none does.

## Flags
- `CC=clang` — with `CXX=clang++`, `AR=llvm-ar`, `NM=llvm-nm`, `RANLIB=llvm-ranlib` and
  `--enable-linker=lld`: compile Gecko with [clang](#port-clang) and link it with
  [lld](#port-lld) rather than the phase's gcc. Gecko's Rust bindings are generated through
  libclang, and Mozilla builds its own Linux releases with clang. `build.sh` also cuts the
  phase's `-std=gnu11` out of `CFLAGS`, because mozbuild, Mozilla's build system, sets each C
  file's standard itself.
- `--gcc-triple=$(gcc -dumpmachine)` — added to `CFLAGS`, `CXXFLAGS` and `LDFLAGS`. A triple is
  the name of the kind of system a compiler builds for. Rust's `cc` crate hands clang
  `--target=x86_64-unknown-linux-musl`, and clang then looks for gcc's headers and libstdc++
  under that triple. Naming gcc's own triple finds them. Without it the build stops on
  `'new' file not found` under `dist/system_wrappers`; see
  [An LLVM that guessed its triple](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-llvm-that-guessed-its-triple).
- `-Wl,-rpath,/usr/lib/thunderbird` — a run path into the program's private library directory. A
  run path is a directory, recorded in a program, where the loader looks for its shared
  libraries. `libxul.so` names `libmozsandbox.so`, `libgkcodecs.so` and its other siblings by
  bare name. The launcher loads them by full path first, but musl, the C library KDOS uses, does
  not reuse an already-loaded library for a bare-name `DT_NEEDED` (a library's record of another
  library it needs). Without the run path libxul fails to load; see
  [A private library loaded by full path, then not found](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-private-library-loaded-by-full-path-then-not-found).
- `RUST_TARGET=x86_64-unknown-linux-musl` — the Rust target, read by `fix-rust-target.patch`.
- `RUSTFLAGS="-C target-feature=-crt-static"` — with `RUSTC_WRAPPER`, which points at a small
  script that runs rustc with the same flag appended: link the Rust code against the shared
  musl. mach, Mozilla's build command, always passes cargo `--target`, and cargo then gives
  `RUSTFLAGS` to the target's crates only. Build scripts, bindgen's among them, would still link
  statically, so every rustc call goes through the wrapper. See
  [Rust with a binding generator](../../../../docs/kdos/05-developer/build-troubleshooting.md#rust-with-a-binding-generator).
- `MACH_BUILD_PYTHON_NATIVE_PACKAGE_SOURCE=none` — mach builds its virtualenv, a private Python
  environment, from the packages vendored under `third_party/python` and installs nothing more
  into it, so no pip reaches the network. `MOZBUILD_STATE_PATH` keeps mach's state directory
  inside the build tree.
- `MOZ_NOSPAM=1` — skip the desktop notification mach sends through `notify-send` when a build
  finishes. The build chroot has no desktop session to show one on, and a notification that
  cannot be sent ends the build log with a `Notification center failed` warning.
- `MOZ_BUILD_DATE` — the build ID, a timestamp compiled into the binary and written into every
  profile's `compatibility.ini`. Taking it from `SOURCE_DATE_EPOCH` makes two builds of the
  recipe agree.
- `--enable-application=comm/mail` — build Thunderbird, the application under `comm/`, rather
  than Firefox from the same tree.
- `--enable-default-toolkit=cairo-gtk3-x11-wayland` — compile in both of GTK 3's display
  backends and link them, so a missing X11 library is a configure error rather than a build with
  Wayland only. GDK tries Wayland first; the X11 backend serves Xwayland.
- `--enable-official-branding` — use the Thunderbird name and artwork under
  `comm/mail/branding/thunderbird`, which `build.sh` installs the icons and AppStream file from.
  KDOS distributes this patched build under the name without Mozilla's trademark permission, as
  [Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#firefox-esr-and-thunderbird-carry-mozillas-names-without-its-permission) records.
  `--enable-update-channel=release` sets the update channel to `release` in place of upstream's
  `default`.
- `--with-distribution-id=org.kdos` — the distribution id compiled into the build, in place of
  upstream's default `org.mozilla`.
- `--with-unsigned-addon-scopes=app,system` — accept add-ons in the application and system
  scopes without a Mozilla signature. Those are the add-ons installed into the program's own
  directory and the system's extension directories.
- `--disable-bootstrap` — do not download or update toolchains; every compiler comes from the
  tree.
- `--disable-crashreporter` — with `--disable-updater`: no crash reporter and no self-updater.
  The program is updated as a package.
- `--disable-tests` — with `--disable-debug` and `--disable-debug-symbols`: no test programs and
  no debug information in the package.
- `--disable-strip` — with `--disable-install-strip`: Mozilla's packaging strips nothing, that
  is, it removes no symbols from the binaries. What the package keeps is the tree's size policy;
  see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).
- `--disable-jemalloc` — run on musl's allocator, the code that hands out memory, instead of
  Mozilla's own mozjemalloc, which is unproven on musl.
- `--disable-necko-wifi` — leave out the Wi-Fi scanner of Necko, Gecko's network library.
- `--disable-cargo-incremental` — compile the Rust code without cargo's incremental cache, which
  serves only a rebuild in the same tree.
- `--without-wasm-sandboxed-libraries` — no RLBox sandboxing. It needs wasi-sdk, which the tree
  does not carry, so the libraries it would isolate (graphite, ogg, hunspell, expat, woff2,
  soundtouch) run in the content process as in any build without it.
- `--enable-release` — with `--enable-optimize` and `--enable-hardening`: release-engineering
  options instead of developer ones, an optimised build, and Mozilla's set of hardening compiler
  options. `--enable-release` also turns off `DEVELOPER_OPTIONS`, which is what lets
  `config/makefiles/rust.mk` run link-time optimisation on the Rust library (see
  `rust-lto-thin.patch`).
- `--with-libclang-path=/usr/lib` — where bindgen finds `libclang.so`.
- `--enable-dbus` — with `--enable-alsa` and `--enable-pulseaudio`: D-Bus support and the ALSA
  and PulseAudio sound backends, the second reaching [pipewire](#port-pipewire) through
  `libpulse`. `--disable-jack` and `--disable-sndio` leave out the JACK and sndio backends;
  sndio is not a port.
- `--with-system-nspr` — and the `--with-system-*` switches after it (jpeg, webp, libvpx,
  libevent, ffi, zlib, pixman, jsonc, bz2, pipewire, gbm, libdrm): link the tree's library
  instead of the copy in the source. `jsonc` and `bz2` are for librnp, the in-tree OpenPGP
  library, which runs on the in-tree Botan. PNG stays in-tree, because Mozilla's configure
  refuses a system libpng without APNG support, which this one lacks. AV1 stays in-tree too,
  because `--with-system-av1` requires aom as well as [dav1d](#port-dav1d), and aom is not a
  port. NSS stays in-tree, as in [firefox-esr](#port-firefox-esr), with no `--with-system-nss`. ICU stays in-tree as well, with no `--with-system-icu`. Mozilla's copy carries
  `intl/icu-patches/bug-1790071-ICU-22132-standardize-vtzone-output.diff`, which writes the
  `X-TZINFO:` property name before the zone id in `VTimeZone::write()`. The tree's
  [icu](#port-icu) is upstream's and writes a bare `Europe/Berlin[2026a]` line there. The
  calendar hands that text to ical.js for every zone but UTC, ical.js refuses the line, and
  calendar startup fails. That leaves the main window without account setup, tabs or a working
  menu in any non-UTC time zone. Patching the tree's icu instead would rebuild `30_foundation`
  and everything after it.
- `MOZILLA_OFFICIAL` — unset, together with `MOZ_TELEMETRY_REPORTING`, so no telemetry upload
  code is compiled in.
- `MAKEFLAGS` — unset after its job count is read off it. mach runs its own make, so the phase's
  `-j` is handed to `./mach build` instead and is not read twice.

## Patches
- `fix-rust-target.patch` — in `build/moz.configure/rust.configure`, take the Rust target from the `RUST_TARGET` environment variable instead of matching the C triple against `rustc --print target-list`. The C triple `x86_64-pc-linux-musl` matches both `x86_64-unknown-linux-musl` and `x86_64-unikraft-linux-musl`, and configure refuses the pair as ambiguous.
- `lfs64.patch` — use `stat` and `lstat` instead of `stat64` and `lstat64` in `xpcom/io/nsLocalFileUnix.h` and in the sandbox broker's `SandboxBrokerUtils.h`, and take the 64-bit branch in the base profiler's `shared-libraries-linux.cc`. musl has no `stat64`; its `stat` is already 64-bit.
- `musl-no-linux-prctl.patch` — drop `#include <linux/prctl.h>` from libwebrtc's `platform_thread_types.cc`, keeping `<sys/prctl.h>`. musl's `<sys/prctl.h>` and the kernel's header both define `struct prctl_mm_map`, and the second definition stops the compile.
- `rust-lto-thin.patch` — in `config/makefiles/rust.mk`, link the top-level Rust library with `-Clto=thin` instead of full LTO (link-time optimisation), and skip LTO on riscv64. Together with `glean-stub.patch` it keeps the Rust link within a build machine's memory.
- `sandbox-sched_setscheduler.patch` — allow `sched_setscheduler` whatever thread it names in the media plugin (GMP) and remote data decoder (RDD) sandbox policies. Upstream allows it only for the calling thread and answers any other thread id with `EPERM`; musl's `pthread_setschedparam` makes the call with the target thread's id.
- `fix-libresolv-path.patch` — on Linux, make `comm/mail/modules/DNS.worker.mjs` look for the resolver functions in `libc` instead of `libresolv.so.9`, `libresolv.so.2` or `libresolv.so`. musl's resolver is part of its C library, so account setup's SRV and MX lookups would otherwise find no library.
- `metainfo.patch` — add `<launchable type="desktop-id">thunderbird.desktop</launchable>` to the AppStream file, tying it to the desktop entry `build.sh` writes.

## Notes
`glean-stub.patch` carries its own description. It empties the Glean telemetry functions for
boolean, counter, event and string metrics and drops those metrics from the generated Rust code.
With telemetry compiled out the stubbed metrics record nothing either way.

After the install, `build.sh` writes two files under `/usr/lib/thunderbird`:

- `defaults/pref/kdos-prefs.js`. A file under `defaults/pref` is read at every start and a user's
  own `prefs.js` overrides it, so each line there is a default.
- `distribution/policies.json`. The policies (no update check, no telemetry, no add-on update)
  are what the settings page cannot turn back on.

The `dictionaries` and `hyphenation` directories there are links to `/usr/share/hunspell` and
`/usr/share/hyphen`, from [hunspell-en](#port-hunspell-en) and [hyphen](#port-hyphen), so the
spell checker shares its dictionaries with every other program.
