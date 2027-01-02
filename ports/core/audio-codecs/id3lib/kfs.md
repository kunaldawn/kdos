## About

id3lib reads, writes and strips [ID3]{.idx} tags in MP3 files, and installs `id3tag`, `id3info`,
`id3convert` and `id3cp`. No port links it. Upstream has made no release since 3.8.3; the patches
are Alpine's.

## Patches

- `10-fix-compilation-with-cpp-headers.patch` — Includes `<cstring>` where `memcpy` is called.
- `30-fix-utf16.patch` — Writes UTF-16 bytes unsigned, so a byte with its top bit set does not corrupt its character.
- `50-remove-outdated-check.patch` — Stops configure asking for the pre-standard header `iomanip.h`.
- `60-id3lib-missing-nullpointer-check.patch` — Checks that a tag header has version information before reading its flags.
- `61-fix_vbr_stack_smash.patch` — Reads a full 120-byte Xing header without overrunning its buffer.
- `CVE-2007-4460.patch` — Uses the temporary file `mkstemp` made, not a predictable name.
- `bool-typedef.patch` — Skips the C `typedef int bool` under C23, where it is an error.

## Notes

- The autotools run by hand in this order, because `50` edits `configure.in`. Do not add
  `autoheader`: it would rewrite the `config.h.in` the sources expect from the obsolete
  `acconfig.h`.
- `aclocal -I m4` finds id3lib's own macros, the iconv probes among them.
- The `nm` line fails the build when `libid3` does not use iconv. Without it, a failed probe ships
  id3lib's own converter and says nothing.
