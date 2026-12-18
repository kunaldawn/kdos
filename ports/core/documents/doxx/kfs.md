## About

doxx opens a Word `.docx` file in the terminal. It renders the headings, paragraphs, lists and
tables, and lets you search the document and jump through an outline. It can also export the
document as Markdown, plain text, ANSI-coloured text or JSON, or its tables alone as CSV.

doxx is a Rust program. It is built from a vendored crate bundle: an archive, made in advance,
of the Rust libraries (crates) it depends on. The port also writes a desktop entry for it, so a
`.docx` file opened from the desktop can open in doxx in a terminal.

## Notes

- **Zstandard is the system's.** The `zip` crate reads Zstandard-compressed archive members through
  `zstd-sys`, a crate that can either link an installed Zstandard library or compile its own
  copy. The tree's environment sets `ZSTD_SYS_USE_PKG_CONFIG=1` for every Rust build from
  `40_lang` on, so it links [zstd](#port-zstd) instead of compiling its own copy (see
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)).

  `RUSTFLAGS` carries `-C target-feature=-crt-static` because the musl target links statically
  otherwise, and a static binary cannot take the system's shared `libzstd`. A static binary has
  its libraries copied into it at build time; a shared library is loaded when the program
  starts.

  The `readelf -d` line after `cargo build` is a check. It stops the build unless the binary
  names `libzstd.so.1` among the shared libraries it needs.
- **The desktop entry is a handler, not a launcher.** `build.sh` writes `doxx.desktop` with
  `MimeType=` set to the `.docx` type, `Terminal=true` and `NoDisplay=true`. The `MimeType=` line
  is how a document opened from the file manager reaches doxx. `NoDisplay=true` keeps the entry
  out of the Start menu and the launcher. The rules for such entries are in
  [Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port).
