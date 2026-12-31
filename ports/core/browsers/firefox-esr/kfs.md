## About

Firefox ESR is Mozilla's Extended Support Release of the Firefox web browser. It is KDOS's
default browser: web pages and links that begin `http` or `https` open in it, because
`/usr/share/kdos/xdg/kde-mimeapps.list` names it for them.

The port builds Firefox from Mozilla's source tarball with the clang compiler, the lld linker and
Rust. It uses the GTK 3 toolkit with both its Wayland and X11 backends, and the session's
`MOZ_ENABLE_WAYLAND=1` puts it on Wayland (see
[toolkits, Wayland and X11](../../../../docs/kdos/02-user-guide/applications.md#toolkits-wayland-and-x11)).
[librewolf](#port-librewolf) is built from the same recipe shape.

## Flags

- `CC=clang`, `CXX=clang++` — Choose clang as the C and C++ compiler. Mozilla builds with clang,
  and the C++ parts of the Rust crates (packages of Rust code) are compiled by clang as well.
- `--gcc-triple=$(gcc -dumpmachine)` — Added to `CFLAGS`, `CXXFLAGS` and `LDFLAGS`. It tells clang
  the name of the gcc installation to search for. Rust's `cc` crate passes clang Rust's own target
  name, `x86_64-unknown-linux-musl`. Clang then looks for a gcc installation under that name,
  finds none, and loses the C++ headers. Naming gcc's triple points the search at gcc's own
  installation (see
  [an LLVM that guessed its triple](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-llvm-that-guessed-its-triple)).
- `${CFLAGS/-std=gnu11/}` — Removes the tree's `-std=gnu11` from `CFLAGS`, so each C source is
  compiled with the language standard that Mozilla's build gives it.
- `-Wl,-rpath,/usr/lib/firefox-esr` — Adds a run path, a directory the program searches for its
  shared libraries, pointing into the program's private directory. The launcher loads `libxul.so`
  and its neighbours there by full path. Other libraries then ask for them by bare name in a
  `DT_NEEDED` entry, and musl, the C library KDOS uses, does not accept an already-loaded library
  for that bare name as glibc does. Without the run path libxul fails to load (see
  [a private library loaded by full path, then not found](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-private-library-loaded-by-full-path-then-not-found)).
- `-C target-feature=-crt-static`, `RUSTC_WRAPPER` — Make every Rust program in the build link
  dynamically. Rust's musl target links statically by default, and a statically linked build
  script cannot load libclang for bindgen, the tool that generates Rust bindings from C headers.
  `RUSTFLAGS` turns static linking off, but mach, Mozilla's build command, always passes
  `--target`, and cargo then gives `RUSTFLAGS` to the target's crates alone. The `rustc-dynamic`
  wrapper, which `RUSTC_WRAPPER` names, appends the same flag to every rustc call, build scripts
  included (see
  [Rust with a binding generator](../../../../docs/kdos/05-developer/build-troubleshooting.md#rust-with-a-binding-generator)).
- `RUST_TARGET=x86_64-unknown-linux-musl` — The Rust target, read by `fix-rust-target.patch`.
- `MACH_BUILD_PYTHON_NATIVE_PACKAGE_SOURCE=none` — Mach runs on the Python packages vendored in
  the source tree. It installs none of its Python dependencies into a virtual environment with
  pip, which would need the network, and checks none against the system.
- `MOZBUILD_STATE_PATH` — Mach's state directory. It is `~/.mozbuild` by default; the recipe keeps
  it inside the source tree instead.
- `MOZ_NOSPAM=1` — No desktop notification when the build finishes.
- `MOZ_BUILD_DATE` — The 14-digit build ID compiled into the program. The recipe takes it from
  `SOURCE_DATE_EPOCH`, so two builds of the same recipe carry the same ID. Without it Mozilla
  uses the time of the build.
- `--with-app-name=firefox-esr`, `MOZ_APP_REMOTINGNAME=firefox-esr` — The program's name, and its
  internal name, which is the Wayland app id and the profile and remoting name. With an update
  channel other than `release` the remoting name would default to `firefox-esr-esr`. The binary,
  `/usr/lib/firefox-esr`, the desktop entry and the app id all carry the one name, so the panel finds
  the entry for the window. The entry names no `StartupWMClass`: Plasma compares that key with the
  program's file name before it looks at the app id, so with it every window Firefox draws, a
  [web app's](../../../../docs/kdos/04-programs/plasma-shell.md#web-apps) included, would go under
  Firefox's own button.
- `--enable-official-branding` — Build with the Firefox name and logo from
  `browser/branding/official` rather than the unbranded artwork. Mozilla's help text for the switch
  asks that such builds be distributed only with permission under its trademark policy; KDOS
  distributes this patched build under the name without that permission, as
  [Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#firefox-esr-and-thunderbird-carry-mozillas-names-without-its-permission) records.
- `--enable-update-channel=esr` — Build for the ESR channel rather than `default`.
- `--with-distribution-id=org.kdos` — The distribution id, which is `org.mozilla` by default.
- `MOZ_TELEMETRY_REPORTING=` — Left empty, so telemetry reporting is compiled out.
- `--enable-application=browser`, `--enable-default-toolkit=cairo-gtk3-x11-wayland` — Build the
  browser on GTK 3 with both the Wayland and X11 backends.
- `--enable-release`, `--enable-optimize=-O2`, `--enable-hardening` — Use the release
  configuration, compile at `-O2`, and add Mozilla's hardening flags. Release is the default for
  a release or beta milestone, which an ESR is, and hardening is on unless it is disabled. The
  recipe names both so that neither rests on a default.
- `--enable-linker=lld` — Link with LLVM's lld.
- `--with-libclang-path=/usr/lib` — Where bindgen finds `libclang.so`.
- `--without-wasm-sandboxed-libraries` — Compile in none of the libraries Mozilla runs inside a
  WebAssembly sandbox (graphite, ogg, hunspell, expat, woff2 and soundtouch, by default). That
  build needs a WASI sysroot and a compiler for the wasm32-wasi target, which no port provides.
  The libraries are linked as ordinary code instead.
- `--disable-bootstrap` — Mach downloads no toolchains of its own.
- `--disable-cargo-incremental` — No incremental Rust compilation.
- `--disable-crashreporter`, `--disable-updater` — No crash reporter and no updater. The package
  manager updates the program.
- `--disable-eme` — No Encrypted Media Extensions, the hook through which Firefox downloads and
  runs the closed Widevine module for protected video.
- `--disable-jemalloc` — Use the C library's `malloc` to allocate memory rather than Mozilla's
  jemalloc, which is the default on Linux.
- `--disable-necko-wifi` — No Wi-Fi scanner in the network library.
- `--disable-debug`, `--disable-debug-symbols`, `--disable-tests` — No debug build, no debugging
  information, and none of the test libraries and programs.
- `--disable-strip`, `--disable-install-strip` — Mozilla does not strip anything itself, that is,
  it removes no symbols from the binaries. kpkg's own symbol policy applies to the package (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `--enable-dbus`, `--enable-alsa`, `--enable-pulseaudio` — Build with D-Bus, and with sound
  through ALSA and through the PulseAudio API, which `pipewire-pulse` serves (see
  [audio](../../../../docs/kdos/03-architecture/session.md#audio)).
- `--disable-jack`, `--disable-sndio` — No JACK or sndio audio backend, so sound goes only
  through the PulseAudio and ALSA backends above. sndio is not a port. The JACK library is
  [pipewire](#port-pipewire)'s `pipewire-jack`, which Firefox is then not built against.
- `--with-system-nspr`, `--with-system-icu`, `--with-system-ffi`,
  `--with-system-libevent`, `--with-system-jpeg`, `--with-system-libvpx`, `--with-system-webp`,
  `--with-system-zlib`, `--with-system-pixman`, `--with-system-pipewire`, `--with-system-gbm`,
  `--with-system-libdrm` — Link the tree's own ports of these libraries instead of compiling the
  copies in Mozilla's source. NSS stays in-tree, with no `--with-system-nss`: the tree's
  [nss](#port-nss) declares the ML-DSA methods of mozpkix's `TrustDomain`, which this release's
  trust domains do not implement, so the certificate verifier does not compile against it. The
  in-tree NSS libraries are installed in `/usr/lib/firefox-esr`, on the run path.
- `MOZ_OBJDIR=$SRC/obj` — The object directory, where the build writes its output, inside the
  source tree.

## Patches

- `fix-rust-target.patch` — In `build/moz.configure/rust.configure`, takes the rustc target from the `RUST_TARGET` environment variable instead of matching the C target (`x86_64-pc-linux-musl`) against rustc's list of targets, and imports what that needs.
- `lfs64.patch` — Makes three places use `stat`, `lstat` and `fstat` rather than their `*64` forms: `xpcom/io/nsLocalFileUnix.h`, the base profiler's `mozglue/baseprofiler/core/shared-libraries-linux.cc`, and the sandbox broker's `SandboxBrokerUtils.h`. musl's `stat` is already 64-bit, and its headers spell the `*64` names only as macros, under `_LARGEFILE64_SOURCE`.
- `musl-no-linux-prctl.patch` — Drops `#include <linux/prctl.h>` from libwebrtc's `rtc_base/platform_thread_types.cc`. musl's `<sys/prctl.h>` defines `struct prctl_mm_map` as well, and with both headers the compile fails on the redefinition.
- `rust-lto-thin.patch` — In `config/makefiles/rust.mk`, links the Rust crates with thin LTO (`-Clto=thin`) instead of the default `-Clto`, and, on riscv64, with no LTO at all. LTO is link-time optimisation, which optimises across the whole program when it is linked.
- `sandbox-sched_setscheduler.patch` — In the seccomp filters of the media plugin (GMP) and remote data decoder (RDD) processes, allows `sched_setscheduler` outright. A seccomp filter is the kernel's list of the system calls a process may make. Upstream allows this call for the calling thread and returns `EPERM` for any other thread id; the patch names Mozilla bug 1657849.

## Notes

After `mach install`, `build.sh` adds the files that make the package KDOS's own: a policies
file, a distribution file, a preferences file, the icons and a desktop entry.

**The policies.** `distribution/policies.json` holds Firefox's enterprise policies, settings an
administrator fixes for every user. They turn off:

- telemetry, studies and remote improvements;
- application and system add-on updates;
- the feedback commands and Firefox accounts;
- the default-browser check, captive portal detection, network prediction and search
  suggestions;
- IP Protection, the terms-of-use prompt, and the first-run and post-update pages;
- the weather, and sponsored and recommended content on the new tab page and in the address bar;
- Mozilla's messaging and onboarding.

They also lock DNS over HTTPS off. `AIControls` blocks and locks every AI feature, translation
and the chatbot among them. It supersedes the older `TranslateEnabled` and `GenerativeAI`
policies, so the file leaves those out: Firefox logs "Ignoring … policy in favor of AIControls"
at every start for each one present.

**The distribution file.** `distribution/distribution.ini` names the distributor.

**The preferences.** `browser/defaults/preferences/kdos.js` sets default preferences:

- It points the spelling checker at the [hunspell-en](#port-hunspell-en) dictionaries in
  `/usr/share/hunspell`, opens files through the desktop's FileChooser portal, and turns off the
  media plugin downloads (OpenH264) and the remaining data reporting.
- It empties `browser.region.network.url` and sets `browser.region.update.enabled` to false.
  Without these two Firefox asks Mozilla's region service at its first start, and again on a
  timer, and sets `browser.search.region` from the machine's IP address.
- It empties `geo.provider.network.url` and sets `geo.provider.use_geoclue` to false. Without
  these two a page granted the user's location is answered first by [geoclue](#port-geoclue),
  which is on the base for `xdg-desktop-portal` and whose wifi source asks BeaconDB and falls
  back to the IP address. It is answered next by Google's geolocation service, the default
  `geo.provider.network.url`. With all four preferences set, the region follows the locale and
  Firefox has no network location source, so a page's location request fails.
- It sets `app.normandy.enabled` and `app.shield.optoutstudies.enabled` to false and empties
  `app.normandy.api_url`. The policies already turn studies off, and the prefs leave Normandy's
  recipe client nothing to fetch when its timer fires.
- It sets `network.connectivity-service.enabled` to false. That stops the network connectivity
  service's probes of `detectportal.firefox.com`, `example.org`, `cloudflare-dns.com` and
  `ipv4only.arpa` at start and on every network change. The `CaptivePortal` policy turns off only
  the captive-portal check, which is a separate service.

Some connections stay on, each for a reason:

- Safe Browsing stays on, so Firefox keeps its malware, phishing and tracking-protection lists
  current from `safebrowsing.googleapis.com` and `shavar.services.mozilla.com`. Those requests
  carry list versions and hash prefixes, not the pages visited.
- Remote settings stay on (`firefox.settings.services.mozilla.com` and its attachments CDN). They
  carry the certificate revocations, intermediate certificates and add-on blocklist.
  `DisableRemoteSettingsAndAcceptSecurityConsequences` would stop those updates while its
  attachment downloads still contact the server.
- The push connection (`push.services.mozilla.com`) stays on for site notifications.
- The add-on update check (`services.addons.mozilla.org`, `versioncheck-bg.addons.mozilla.org`)
  stays on so an add-on with a known vulnerability is updated. It runs on its own timer on a
  fresh profile too, with no add-on of the user's installed.

The Welcome tour's Privacy page says that KDOS itself phones home for nothing and describes each
of these connections, without the host names.

**The icons and the desktop entry.** The branding PNGs are installed as `firefox-esr` icons in
hicolor, the icon theme that every other theme falls back to, and `firefox-esr.desktop` is named
plain `Firefox`.

When `mach install` leaves `firefox-esr-bin` as a second copy of the program, `build.sh` replaces
it with a link to `firefox-esr`.

The recipe's `series` key keeps `ports/update` offering only releases on the ESR line it names.
