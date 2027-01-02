## About

LibreWolf is a fork of Firefox with telemetry removed and privacy settings on by default. It follows
Firefox's release line, not the ESR one. The recipe is [firefox-esr](#port-firefox-esr)'s with
LibreWolf's names and options; that page explains the switches they share.

## Flags

- `-ftrivial-auto-var-init=zero`, `-fwrapv` — From LibreWolf's own `mozconfig`: zero uninitialised
  variables and let signed overflow wrap.
- `MOZ_APP_REMOTINGNAME=librewolf` — The Wayland app id, equal to the desktop entry's name;
  LibreWolf's own is `LibreWolf`.
- `MOZ_REQUIRE_SIGNING=` — Accepts add-ons Mozilla has not signed, as LibreWolf does.
- `--enable-stl-hardening` — Turns on the C++ library's checks, as LibreWolf does.

## Patches

- `fix-rust-target.patch` — Takes the Rust target from `RUST_TARGET`.
- `musl-no-linux-prctl.patch` — Drops a header that redefines `struct prctl_mm_map`.
- `sandbox-sched_setscheduler.patch` — Allows that call in the media sandboxes.

## Notes

- LibreWolf's `mozconfig` is not read. At a bump, compare it with the one `build.sh` writes.
- NSS stays in-tree, for firefox-esr's reason.
- `policies.json` must not name `TranslateEnabled` or `GenerativeAI`: `AIControls` replaces them,
  and the browser logs an error for each.
- The policies turn remote settings off, so certificate revocations and the add-on blocklist do not
  update. firefox-esr keeps them.
- `build.sh` writes the metainfo file, because the tarball ships none and Discover would say
  "Unknown author". Its id stays `librewolf.desktop`: another id changes the Discover entry.
  `appstreamcli validate` warns about it.
