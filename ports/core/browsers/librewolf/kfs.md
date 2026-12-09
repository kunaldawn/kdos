## About

LibreWolf is a web browser. It is a fork of Firefox, a separate project built on Firefox's code,
with telemetry removed and its privacy settings on by default.

The port builds it from LibreWolf's source tarball, which is Firefox's source with LibreWolf's
patches, branding and settings already applied. LibreWolf follows Firefox's release line rather
than the ESR one that [firefox-esr](#port-firefox-esr) follows. The recipe is firefox-esr's with
LibreWolf's names and LibreWolf's own build options.

## Flags

Some switches are the same as firefox-esr's: the toolchain, the Rust target and wrapper, the run
path, the mach variables, the feature switches and the system libraries. They do the same thing
here and are explained on [firefox-esr's page](#port-firefox-esr), NSS staying in-tree among them.
These are the ones that differ.

- `-ftrivial-auto-var-init=zero`, `-fwrapv` — Added to the front of `CFLAGS` and `CXXFLAGS`.
  The first has clang fill with zeros every automatic variable (a function's local variable) that
  the code does not initialise. The second makes signed integer overflow wrap instead of leaving
  it undefined, so the optimiser cannot assume it never happens. Both come from the `mozconfig`
  LibreWolf ships in its tarball.
- `-Wl,-rpath,/usr/lib/librewolf` — The run path, a directory the program searches for its
  shared libraries, into the program's private directory. It is there for the same musl reason
  as firefox-esr's.
- `--with-app-name=librewolf`, `MOZ_APP_REMOTINGNAME=librewolf` — The program's name and its
  internal name, which is the Wayland app id. LibreWolf's own `mozconfig` sets the remoting name
  to `LibreWolf`. Here it is the same lower-case name as the binary, `/usr/lib/librewolf`, the
  desktop entry and `StartupWMClass`, so the panel finds the entry for the window.
- `--with-branding=browser/branding/librewolf` — Build with LibreWolf's name and artwork.
- `MOZ_REQUIRE_SIGNING=` — Left empty, so the build does not enforce that add-ons are signed by
  the trusted root. LibreWolf's `mozconfig` sets it the same way.
- `--enable-stl-hardening` — Turns on the C++ standard library's hardening checks, as
  LibreWolf's `mozconfig` does.
- `MOZ_CRASHREPORTER=0`, `MOZ_DATA_REPORTING=0`, `MOZ_SERVICES_HEALTHREPORT=0`,
  `MOZ_TELEMETRY_REPORTING=0` — Set for make through `mk_add_options`, as in LibreWolf's
  `mozconfig`. They mean no crash reporter, data reporting, health report or telemetry.

## Patches

- `fix-rust-target.patch` — In `build/moz.configure/rust.configure`, takes the rustc target from the `RUST_TARGET` environment variable instead of matching the C target (`x86_64-pc-linux-musl`) against rustc's list of targets.
- `musl-no-linux-prctl.patch` — Drops `#include <linux/prctl.h>` from libwebrtc's `rtc_base/platform_thread_types.cc`. musl's `<sys/prctl.h>` defines `struct prctl_mm_map` as well, and with both headers the compile fails on the redefinition.
- `sandbox-sched_setscheduler.patch` — In the seccomp filters of the media plugin (GMP) and remote data decoder (RDD) processes, allows `sched_setscheduler` outright. A seccomp filter is the kernel's list of the system calls a process may make. Upstream allows this call for the calling thread and returns `EPERM` for any other thread id; the patch names Mozilla bug 1657849.

## Notes

**LibreWolf's own `mozconfig` is not read.** The recipe writes its configuration to
`$SRC/kdos.mozconfig` and names it in `MOZCONFIG`. The `mozconfig` LibreWolf ships at the top of
its tarball is left as it is and not read, so that file's other choices are not in this build:

- it uses jemalloc with a replaceable allocator (this build passes `--disable-jemalloc`);
- it enables Rust SIMD and proxy bypass protection;
- it disables the default-browser agent at build time;
- it sets the `release` update channel and `MOZILLA_OFFICIAL=1`;
- it points `--with-l10n-base` at its bundled translations.

**The policies.** The policies file adds to firefox-esr's:

- remote settings off (`DisableRemoteSettingsAndAcceptSecurityConsequences`, which also stops the
  certificate-revocation and add-on blocklist updates firefox-esr keeps);
- no default bookmarks;
- HTTPS-only mode;
- no Encrypted Media Extensions;
- content analysis off at every interception point;
- local network access protection on, with trackers blocked and a prompt;
- an update URL of `https://localhost`;
- no default-browser agent;
- language packs refused as extensions;
- the new-tab top sites and highlights off.

Like firefox-esr's, it blocks and locks every AI feature, translation among them, through
`AIControls` alone. It leaves out the older `TranslateEnabled` and `GenerativeAI` policies, which
the browser ignores beside `AIControls` with an "Ignoring … policy in favor of AIControls" line
at every start. `kdos.js` keeps only the spelling dictionary path and the portal file chooser,
and no `distribution.ini` is written.

**The metainfo file.** AppStream metainfo is the file that describes a program to a software
centre. The source tarball ships none of LibreWolf's own, only Firefox's flatpak templates under
`browser/installer/linux/app/flatpak`, so `build.sh` writes
`/usr/share/metainfo/librewolf.metainfo.xml` beside the desktop entry. Discover's author line and
the description on the program's page come only from a metainfo file the package installs. With
the desktop entry alone the catalogue component has no `<developer>` and Discover says "Unknown
author".

The component id is `librewolf.desktop`, the id the catalogue gives the bare desktop entry, so
the Discover entry keeps its identity. `appstreamcli validate` reports one warning for it,
`cid-desktopapp-is-not-rdns`, and one pedantic hint, and exits non-zero on the warning. It
reports no error, and a reverse-domain id would change the Discover entry's id.
