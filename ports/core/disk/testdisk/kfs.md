## About
This port holds two data-recovery programs built from the same source. [TestDisk]{.idx} recovers
lost partitions and repairs partition tables and boot sectors. [PhotoRec]{.idx} recovers deleted
files from a disk, a memory card or a disk image. It does that by carving: it recognises each file
by its content, so it works whatever the filesystem.

Both are terminal programs on ncurses, the library for text interfaces that fill the terminal.
`qphotorec` is PhotoRec's Qt 6 window. The port builds a pinned commit of upstream's development
line (`_commit` in the recipe).

## Flags
- `--enable-qt` — build `qphotorec` with Qt 6. Upstream's default is on, and it turns off quietly
  when Qt 6 is not found. The `grep` on `src/Makefile` after the configure catches that.
- `--enable-sudo=no` — leave out the *Sudo* menu entry, "Use the sudo command to restart as root",
  that the programs offer when they run as a user other than root. It is upstream's default,
  named.
- `--with-ncurses` — build the terminal interface. This switch and five others name libraries the
  configure uses by default: `--with-ext2fs` ([e2fsprogs](#port-e2fsprogs)' libext2fs, to list and
  recover files from ext2, ext3 and ext4), `--with-jpeg` (checking recovered JPEGs),
  `--with-iconv`, `--with-zlib` and `--with-uuid`. ncurses is always required. Once named, ext2fs
  and jpeg stop the configure when they are missing.
- `--with-ntfs3g` — read NTFS, the Windows filesystem, through [ntfs-3g](#port-ntfs-3g)'s library,
  to list and undelete files on it. `--without-ntfs` leaves out the alternative, the older
  `libntfs` from ntfsprogs, which the tree does not carry.
- `--without-reiserfs` — build without ReiserFS support. It needs `libreiserfs` from progsreiserfs,
  which the tree does not carry.
- `--with-ewf` — read and write Expert Witness (EnCase `.E01`) disk images through
  [libewf](#port-libewf).

## Notes
The source is the archive of one commit. It carries `configure.ac` but no generated `configure`
script, so `build.sh` first runs `autoreconf -f -i`, which generates one.
[autoconf](#port-autoconf) and [automake](#port-automake) are in `depends` for it.

The configure only warns when ntfs-3g or libewf is missing, and drops Qt 6 without a word. So
`build.sh` checks the result before it compiles:

- `config.h` must define `HAVE_LIBNTFS3G`.
- `config.h` must define the two libewf functions `HAVE_LIBEWF_HANDLE_READ_BUFFER_AT_OFFSET` and
  `HAVE_LIBEWF_HANDLE_WRITE_BUFFER_AT_OFFSET`. These are the current libewf calls `src/ewf.c` reads
  and writes images with. Without them it falls back to the older `libewf_handle_read_random`
  family.
- `qphotorec_LDADD` in `src/Makefile` must link `Qt6Widgets`.

A build that would lack any of them stops with a message naming it.

Upstream installs `linux/qphotorec.desktop`, the file that puts the program in the application
menu, and `build.sh` writes its own over it. The replacement adds a `Comment`, search keywords and
`StartupWMClass=qphotorec`, drops `TryExec` and `Version`, and runs plain `qphotorec` where
upstream runs `/usr/bin/qphotorec %F`.
