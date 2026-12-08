## About
`file` tells you what kind of file something is. It looks at the contents, not the name, and
compares them with the magic database in `/usr/share/misc/magic.mgc`. `libmagic` is the same
engine as a library, for other programs to call.

It is one of the first ports `30_foundation` installs, ahead of every shelf, because builds run it
without naming it as a dependency. On x86-64, libtool's configure runs `file` on a test object to
learn whether the compiler produces 32-bit or 64-bit code, and picks the linker emulation from the
answer.

On the finished system, the `less` input filter asks `file` what a file is
(`file -L -s -b --mime`, see [Shell environment](../../../../docs/kdos/06-reference/configuration.md#shell-environment)).
[nano](#port-nano), [yazi](#port-yazi), [recoll](#port-recoll) and
[e2fsprogs](#port-e2fsprogs) are among the ports that depend on it.

## Flags
- `--enable-zlib`, `--enable-bzlib`, `--enable-xzlib`, `--enable-zstdlib` — Let `file -z` look
  inside gzip, bzip2, xz and zstd compressed files through the libraries, inside its own process,
  instead of running an external decompressor. Because the switches are named, a missing library
  stops configure. Left unnamed, configure would drop the format.
- `--enable-libseccomp` — Confine `file` to the system calls it needs with a seccomp filter, through
  [libseccomp](#port-libseccomp). A system call is a request a program makes to the kernel. The
  filter is on by default when `file` runs, and `file -S` turns it off.
- `--enable-landlock` — Also confine it with Landlock, the kernel's file system sandbox, which the
  KDOS kernel has (`CONFIG_SECURITY_LANDLOCK=y` in `kdos.config`).
- `--disable-lzlib`, `--disable-lrziplib` — Build without lzip or lrzip decompression through a
  library. Neither `lzlib` nor `liblrzip` is in the tree. The [lzip](#port-lzip) port is the
  program alone.

## Notes
The sandbox and `-z` affect each other. With the seccomp filter on, `file` can decompress only
through the linked libraries, because the filter forbids running another program. To look inside
a compressed format that has no library here, run `file -S -z`.
