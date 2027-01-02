## About
[UnZip]{.idx} is Info-ZIP's extractor for ZIP archives. Many recipes unpack a source with it. Info-ZIP
makes no more releases, so every fix since 6.0 is a patch. The numbered series is Alpine's.

## Flags
- `unzips` — this make target does not run `unix/configure`, so the build has only the features that the
  command line names.
- `D_USE_BZ2=-DUSE_BZIP2` — with `L_BZ2=-lbz2`, turns on bzip2.
- `LF2="$LDFLAGS"` — replaces the makefile's `-s`.

## Patches
- `06-unzip-6.0-exec-shield.patch` — marks the assembler file as not needing an executable stack.
- `07-unzip-6.0-format-secure.patch` — prints messages through `"%s"`, not as format strings.
- `10-CVE-2014-8139.patch` — checks the length of a PKVMS extra field.
- `11-CVE-2014-8140.patch` — refuses a compressed extra field of size zero.
- `12-CVE-2014-8141.patch` — checks the bytes left before each Zip64 field.
- `16-CVE-2018-1000035.patch` — sizes the password prompt's buffer from the file names.
- `17-CVE-2018-18384.patch` — widens the buffer for the compression factor.
- `30-gcc15.patch` — gives `gmtime()` and `localtime()` their prototypes.

## Notes
Keep the patches in the order of their numbers; a later one may depend on an earlier one.

Repology lists CVEs against 6.0. The series fixes all of them.

`LOCAL_UNZIP` needs `-include time.h`: with `-DBSD`, the source includes `<time.h>` only for glibc.

The makefile has no `DESTDIR`, and its default manual directory is wrong, so `prefix` and `MANDIR` both
name `$PKG`.
