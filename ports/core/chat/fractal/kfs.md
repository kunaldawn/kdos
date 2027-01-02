## About
[Fractal]{.idx} is a Matrix chat client for GTK 4, written in Rust, with encrypted rooms, pictures,
video and voice messages. It makes no calls.

## Flags
- `-Dprofile=default` — Build the release: the other profiles use another application id and data
  directory.
- `-Ddisable-glycin-sandbox=false` — Decode pictures in [glycin](#port-glycin)'s sandbox.

## Notes
Fractal keeps its session in the desktop's password store. With none running it shows "Secret Portal
Error" and no login page. The live medium does, and so can an automatic login; see
[kwallet](#port-kwallet).

It loads glycin's loaders, [gst-plugin-gtk4](#port-gst-plugin-gtk4) and the portal at run time. No
link shows them, so keep them in `runtime =`.

The `readelf` checks stop a build in which a crate used its own SQLite, libwebp or glycin. Keep
them.

AWS-LC is compiled in, and has no switch for a system copy. A bump that moves it changes its row in
`src/system/kdos-tools/secdb/bundled.txt`; see
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).

`StartupWMClass` must be the window's app_id, `org.gnome.Fractal`.
