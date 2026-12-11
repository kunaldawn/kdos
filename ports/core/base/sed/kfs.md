## About
GNU sed is the stream editor: it reads text, changes it as a short script of commands says, and
writes the result.

Configure scripts and Makefiles run it throughout the build. The recipe's description names the
reason the tree carries GNU's version: the extensions upstream build systems assume (see
[The base userland](../../../../docs/kdos/05-developer/build-troubleshooting.md#the-base-userland)).

It is also one of the programs the initramfs carries for the rescue shell. The initramfs is the
small file system the kernel starts from, in memory, before the real one is mounted. The image
build stops unless the `--version` of the sed in it names GNU (see
[The initramfs](../../../../docs/kdos/03-architecture/boot-and-init.md#the-initramfs)).

The port replaces the copy the bootstrap built and adds what that one has no libraries for:
`sed -i`, which edits a file in place, gives the file it writes the original's access control
lists. An access control list (ACL) is a list of extra permissions stored with a file.

## Flags
- `--bindir=/bin` — Installs `sed` as `/bin/sed`. `/bin` is a link to `/usr/bin`, so the program
  lands in the same directory as with the default. The package records it as `./bin/sed`, and
  when kpkg compares who owns a path it follows that link first (see
  [Who owns a file](../../../../docs/kdos/03-architecture/packaging.md#who-owns-a-file)).
- `--enable-acl` — Makes `sed -i` copy the input file's access control list to the file it writes,
  through gnulib's `qcopy_acl`. Upstream's default is `auto`, which warns and builds without ACLs
  when libacl is missing. `yes` makes configure stop with "ACLs enabled but support not detected"
  instead. The recipe depends on [acl](#port-acl), so the library is there.
- `--enable-xattr` — Lets that copy go through libattr, the library for extended attributes (named
  pieces of extra data stored with a file). `qcopy_acl` then copies the ACL attributes
  (`system.posix_acl_access`, `system.posix_acl_default`, `system.nfs4_acl`) whole with
  `attr_copy_fd`, which carries an NFSv4 ACL as well as a POSIX one. This is upstream's default,
  and when libattr is missing configure only warns and builds without it. The recipe depends on
  [attr](#port-attr).
- `--without-libsmack` — Tells configure not to look for libsmack, the Smack security module's
  library. gnulib's ACL code uses it to read a file's Smack label. It is not a port in the tree.
- `--without-selinux` — Builds without libselinux. With that library, `sed -i` gives the file it
  writes the original's SELinux context. It is not a port in the tree.
