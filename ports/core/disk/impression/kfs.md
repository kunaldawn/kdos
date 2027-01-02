## About
[Impression]{.idx} writes a disk image to a USB stick, and can download one first. A Windows ISO becomes a
bootable FAT32 drive, which is why it links [libcdio](#port-libcdio) and [wimlib](#port-wimlib).

## Flags
- `OPENSSL_NO_VENDOR=1` — Links [openssl](#port-openssl), even where a crate asks for its own copy.

## Notes
- **Unpack the vendor bundle at the top of the source.** meson runs cargo inside `build/`, and cargo
  looks upward for the configuration that points at `vendor/`.
- **Do not set `CARGO_HOME`**: meson sets its own.
- **No check catches a compiled-in OpenSSL.** After a bump, run `readelf -d` on the program and look
  for `libssl.so`.
- **The entry is ours.** Upstream's claims disk images, which would compete with the handler
  `mimeapps.list` names.
