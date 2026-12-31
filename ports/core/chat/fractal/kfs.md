## About
[Fractal]{.idx} is a graphical client for Matrix, an open standard for chat. It reads and writes
encrypted and unencrypted rooms, with pictures, videos, voice messages, locations, reactions,
replies and edits, and it verifies your other devices by comparing emoji or by QR code. It has no
voice or video calls. It is a GTK 4 program, written in Rust over the Matrix Rust SDK, whose
encryption is vodozemac.

## Flags
- `-Dprofile=default` — Builds the release Fractal: the application id `org.gnome.Fractal` and a
  data directory of its own. The other values build the development versions.
- `-Ddisable-glycin-sandbox=false` — Keeps every picture's decoder in
  [glycin](#port-glycin)'s sandbox. A chat's pictures come from anybody.

## Notes
- **The session is kept in the desktop's password store**, through the portal or the Secret
  Service. With neither running, Fractal shows "Secret Portal Error" and no login page, rather than
  write the key to a file. That is what the live medium shows, where the wallet is off. It is also
  what an automatic login can show, because no password opens the wallet then and nothing starts
  `ksecretd` until a KDE program asks for a secret: see [kwallet](#port-kwallet).
- **What it finds at run time**, and no library link shows: [glycin](#port-glycin)'s loaders for
  pictures, [gst-plugin-gtk4](#port-gst-plugin-gtk4) for video, and the desktop portal for the
  camera and the file dialogs. They are in `runtime =`.
- **Three links are checked.** The tree's environment points the SDK's SQLite at the system
  library, the patch does the same for libwebp, and `build.sh` stops when the program does not load
  `libsqlite3.so.0`, `libwebp.so` and `libglycin-2.so.0`. A crate (a Rust library) that falls back
  to its own copy would otherwise ship it unseen.
- **AWS-LC is compiled in.** The SDK's TLS goes through rustls and its default provider, AWS-LC,
  which has no switch for a system copy. It has a row in
  `src/system/kdos-tools/secdb/bundled.txt`, so `kdos cve` still sees its version; see
  [Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).
- **The build needs no network.** `fractal-vendor-<version>.tar.xz` is a vendor bundle holding
  every Rust library it depends on. See [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
- **The desktop entry** gets `StartupWMClass=org.gnome.Fractal`, the window's Wayland app_id, and a
  name and comment that say what the program is.
