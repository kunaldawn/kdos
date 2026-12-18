## About
acl is a library and a set of tools for POSIX [access control lists]{.idx}, or ACLs. An ACL holds
the per-user and per-group permissions a file can carry beyond its owner, group and mode bits.
`getfacl` and `setfacl` read and write them, and `chacl` is an IRIX-compatibility command for the
same.

In KDOS, libacl is what lets [coreutils](#port-coreutils) and [sed](#port-sed) copy a file's ACL
along with its data, and what lets [libarchive](#port-libarchive) store ACLs in an archive.
[samba](#port-samba), [cups](#port-cups) and [udisks2](#port-udisks2) link it too.

## Flags
- `--bindir=/bin` — Install the tools in `/bin`, which is a link to `/usr/bin`. The package records
  them as `./bin/...`, and kpkg, the KDOS package manager, folds that link when it compares
  ownership, so both spellings count as one path.
- `--libexecdir=/usr/lib` — Set the directory for helper programs that other programs run. Nothing
  in acl's build installs into it, so the flag places no file.

## Notes
The recipe depends on [attr](#port-attr) because, without attr's headers, the configure
script stops with "FATAL ERROR: attr/error_context.h does not exist". Two libacl functions,
`perm_copy_file` and `perm_copy_fd`, which copy a file's permissions and ACL, report errors
through attr's error context.
