## About
GNU patch applies a diff to the files it names. A diff is a text file that lists the lines to take
out of a file and the lines to put in.

In KDOS it is the program that applies every patch kept beside a recipe. kpkg, the package
manager, applies none by itself: a `*.patch` reaches its source only through a `patch -p1` line in
the port's own `build.sh` (see
[Anatomy of a kpkg install](#04-chroot-kpkg-install)).

Until this port is installed in `30_foundation`, the copy the bootstrap built does that job. This
port adopts its file: no package owns the bootstrap's copy, so kpkg lets this package take the
path over instead of refusing it (see
[Who owns a file](../../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)).

The port differs from the bootstrap build in one feature. It links libattr, so a file that `patch`
rewrites keeps its extended attributes, the named pieces of extra data a file system can store
with a file.

## Flags
- `--enable-xattr` — Makes `patch` copy the original file's extended attributes onto the file it
  writes in its place. It does the copy through libattr's `attr_copy_file` and `attr_copy_fd`,
  which copy every attribute except the ones `/etc/xattr.conf` marks `skip` (see
  [attr](#port-attr)). This is upstream's default, and when libattr is missing configure only
  warns and builds without it. The recipe's `depends = attr` is what makes the library present, so
  the switch takes effect.

## Notes
A diff is made of hunks, each one a block of changed lines. When a hunk applies only at an offset
or with fuzz, or fails, `patch` keeps the original as `<file>.orig` beside the patched file.

That matters for a recipe whose `make install` copies a whole source directory: it then ships the
`.orig`, and the package lint refuses it. Such a recipe applies its patch with
`patch -p1 --no-backup-if-mismatch`, as [cmake](#port-cmake) does (see
[What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).
