## About
`kdos-pack` builds, signs, lists and compares packs: the file system images that the import
[lane](../../../docs/kdos/06-reference/glossary.md#lane) installs applications from.
[kdos-appbox](#port-kdos-appbox) runs it when you freeze a box or export applications, so every machine has it.
Its commands are in [Building a pack](../../../docs/kdos/03-architecture/packs-and-boxes.md#building-a-pack).

It runs `mkfs.erofs` from [erofs-utils](#port-erofs-utils) and `zstd` from [zstd](#port-zstd), and never through a
shell.

## Flags
- `"$LIBS"/libksig/monocypher/*.c` — Monocypher, the signing code, kept unchanged in
  [libksig](../../../docs/kdos/05-developer/c-libraries.md#libksig). It is why the licence line names two licences.

## Notes
- **A pack built twice must be the same bytes**, or a delta between releases means nothing. `main.c` gives
  `mkfs.erofs` a fixed time, owner, block size and UUID. Removing any of them breaks this; see
  [Reproducibility](../../../docs/kdos/03-architecture/packs-and-boxes.md#reproducibility).
- **Never change what the digest covers without a new format number.** Every existing pack would fail its
  check, and no box would start. `kdos-pack restamp` raises an old pack to the new format. That drops its
  signatures, so sign it again; see
  [Rules the format keeps](../../../docs/kdos/03-architecture/packs-and-boxes.md#rules-the-format-keeps).
