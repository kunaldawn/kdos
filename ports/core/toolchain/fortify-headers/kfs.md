## About
Headers that stand in front of musl's and trap a buffer overflow before it writes. Every port is compiled
with them, so this is the first port `20_selfhost` installs. See
[The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags).

## Patches
- `late-feature-macro.patch` — Declares `realpath`, `mempcpy`, `strlcat` and three others before wrapping them, so a source that sets `_GNU_SOURCE` late still compiles.
- `lto-no-always-inline.patch` — Drops `always_inline` for GCC. With it, a link with LTO fails when a program takes the address of a wrapped function.

## Notes
- A makefile that replaces `CFLAGS` drops `-isystem /usr/include/fortify`. The port then builds unchecked, and
  nothing says so.
- The checks work only in optimised code.
