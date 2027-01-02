## About
attr reads and writes [extended attributes]{.idx}, the name-value pairs kept beside a file's data.
[coreutils](#port-coreutils), [sed](#port-sed) and [patch](#port-patch) keep them on a copied file
through its library, and [acl](#port-acl) does not configure without its headers.

## Flags
- `--bindir=/bin` — A link to `/usr/bin`; kpkg counts both spellings as one path.

## Notes
`/etc/xattr.conf` decides what every such copy carries. `skip` marks an attribute no copy keeps,
`permissions` one kept only with the permissions. An attribute it does not name is copied.
