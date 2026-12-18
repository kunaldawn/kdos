## About

`kdos-pack` is the tool that works on packs. A pack is a filesystem image, signed or unsigned,
that the import [lane](../../../docs/kdos/06-reference/glossary.md#lane) installs applications
from. The tool builds, inspects, signs, indexes and diffs packs.

It is installed on every machine, at `/usr/bin/kdos-pack`, because `kdos-appbox` runs it on the
machine itself:

- `kdos-box freeze` captures a working box's writable layer as a pack;
- exporting a set of applications packs each one and indexes the result.

The [kdos-tools](#port-kdos-tools) port depends on it. Its commands are described in
[Building a pack](../../../docs/kdos/03-architecture/packs-and-boxes.md#building-a-pack)
and the format it writes in
[A pack is an image with parts appended](../../../docs/kdos/03-architecture/packs-and-boxes.md#a-pack-is-an-image-with-parts-appended).

It links nothing beyond the C library. For two jobs it runs another program instead:

- the file system image is made by running `mkfs.erofs` from [erofs-utils](#port-erofs-utils);
- deltas are made by running `zstd --patch-from` from [zstd](#port-zstd).

Each is started through an argument vector, a list of separate arguments, and never through a
shell. Those two programs are why the port depends on the two ports. It links neither of them.

## Flags
- `-std=gnu11`, `-D_GNU_SOURCE` — `-std=gnu11` selects the C dialect, which the tree's `CFLAGS`
  already names. `-D_GNU_SOURCE` defines the macro that exposes the C library's GNU and POSIX
  extensions.
- `-I"$LIBS/libkbase"`, `-I"$LIBS/libksig"`, `-I"$LIBS/libkpkg"`, `-I"$LIBS/libkpack"` — Tell the
  compiler where to find the headers of the four libraries the program is built from. `$LIBS` is
  `src/libs`.
- `"$LIBS"/libkbase/*.c`, `"$LIBS"/libksig/*.c`, `"$LIBS"/libkpkg/*.c`, `"$LIBS"/libkpack/*.c` —
  Compile the libraries' own source files into the binary. Every `libk*` library is used this way;
  see
  [How the libraries are built](../../../docs/kdos/05-developer/c-libraries.md#how-the-libraries-are-built).
  libkpack is the pack format, libksig the signatures and keyring, and libkpkg the version
  comparison that kpkg uses as well.
- `"$LIBS"/libksig/monocypher/*.c` — Compile in Monocypher, the Ed25519 implementation that
  libksig signs with. It is vendored verbatim under `libksig`, which means an unchanged copy of
  its source is kept there. It is the reason for the `BSD-2-Clause OR CC0-1.0` in the licence
  line. See [libksig](../../../docs/kdos/05-developer/c-libraries.md#libksig).
- `-O2`, `-Wall`, `-Wextra` — `-O2` is the tree's optimisation level, named again. `-Wall` and
  `-Wextra` turn on the compiler's common and extra warnings.

## Notes
A pack built twice from the same tree must be the same bytes. Otherwise a delta between two
releases means nothing, and a second builder cannot be checked against the first. To keep the
bytes the same, `main.c` passes `mkfs.erofs` four settings:

- a set time (`SOURCE_DATE_EPOCH`);
- set owners (uid and gid 1000);
- a 4096-byte block size;
- a UUID derived from the pack's id.

Each of those is a source of drift if it is removed; see
[Reproducibility](../../../docs/kdos/03-architecture/packs-and-boxes.md#reproducibility).

The pack digest is the hash that a pack is checked against, and the footer's format number sets
the span of the file it covers. Widening that span without a new format number makes every pack
already in use fail its hash check, so no box composes. Each pack is verified by the format it
declares. `kdos-pack restamp` raises an older pack to the current format. Doing so drops the
pack's signatures, which then have to be made again.
See [Rules the format keeps](../../../docs/kdos/03-architecture/packs-and-boxes.md#rules-the-format-keeps).
