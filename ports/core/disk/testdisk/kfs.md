## About
[TestDisk]{.idx} recovers lost partitions and repairs boot sectors. [PhotoRec]{.idx} recovers deleted files
by their content, whatever the filesystem. `qphotorec` is its window. The source is one commit of
upstream's development line.

## Flags
- `--with-ntfs3g`, `--without-ntfs` — NTFS through [ntfs-3g](#port-ntfs-3g), and not the older library.
- `--without-reiserfs` — Its library is not a port.
- `--with-ewf` — Reads and writes EnCase images through [libewf](#port-libewf).

## Notes
**Keep the checks after configure.** It only warns when ntfs-3g or libewf is missing, and drops Qt 6
without a word. The checks stop a build that would lose one.
