## About
Expat is a stream parser for XML in C. `wayland-scanner`, [dbus](#port-dbus),
[fontconfig](#port-fontconfig), [mesa](#port-mesa), [python3](#port-python3) and
[cmake](#port-cmake) link it, so it is built early in `30_foundation`.

## Flags
- `--with-getrandom` — stops configure when `getrandom()` is missing. Expat salts its hash tables with
  it, which protects against a crafted document.
- `--with-getentropy` — the same for `getentropy()`.
- `--without-arc4random` — musl has neither it nor `arc4random_buf()`.
- `--without-docbook` — installs the manual page of the release; configure would otherwise make it with
  whatever tool it finds.
