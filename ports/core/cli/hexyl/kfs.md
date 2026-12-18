## About
hexyl is a hex viewer for the terminal: it shows the bytes of a file as hexadecimal numbers, which
is how you look inside a file that is not text. It colours each byte by its class (NUL, printable
ASCII, ASCII whitespace, other ASCII and non-ASCII), so the structure of a binary file shows
without a legend. The port installs `hexyl` and its manual page.

## Flags
- `-M` — Give [lowdown](#port-lowdown), the tool that converts the Markdown manual page, the
  page's `source` field, `hexyl <version>`. The Markdown page's title block carries a version
  string of its own, which need not match the release. lowdown takes the value given here over
  the document's.

## Notes
hexyl is a Rust program. Its crates, the Rust libraries it depends on, come from a vendor bundle,
`hexyl-vendor-<version>.tar.xz`, an archive made in advance so that the build needs no network.
`ports/fetch` makes it with `cargo vendor`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
