## About
acl gives files POSIX [access control lists]{.idx}: permissions for named users and groups.
`getfacl` and `setfacl` read and write them. [coreutils](#port-coreutils) and [sed](#port-sed) copy
a file's ACL through its library, and [libarchive](#port-libarchive) archives it.

## Flags
- `--bindir=/bin` — A link to `/usr/bin`; kpkg counts both spellings as one path.

## Notes
The recipe depends on [attr](#port-attr): without its headers configure stops with "FATAL ERROR:
attr/error_context.h does not exist".
