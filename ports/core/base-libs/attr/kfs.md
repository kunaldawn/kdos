## About
attr is a library and a set of tools for [extended attributes]{.idx}, the name-value pairs a file
system keeps beside a file's data. `getfattr`, `setfattr` and `attr` read and write them. The
library, `libattr`, has two functions, `attr_copy_file` and `attr_copy_fd`, that copy them from one
file to another.

Those two functions are why the base userland depends on attr:

- [coreutils](#port-coreutils) (`cp -a`, `mv` across file systems), [sed](#port-sed) and
  [patch](#port-patch) call them so that a file they copy or rewrite keeps its attributes.
- [acl](#port-acl)'s configure requires its `attr/error_context.h`.

The bootstrap's builds of those programs have no libattr; see
[A minimal KDOS: `10_bootstrap`](../../../../docs/kdos/05-developer/how-kdos-is-built.md#a-minimal-kdos-10_bootstrap).

## Flags
- `--bindir=/bin` — Install the tools in `/bin`, which is a link to `/usr/bin`. The package records
  them as `./bin/...`, and kpkg, the KDOS package manager, folds that link when it compares
  ownership, so both spellings count as one path.
- `--sysconfdir=/etc` — Set the directory for configuration files. It is compiled into libattr as
  `SYSCONFDIR`. `attr_copy_file` and `attr_copy_fd` read `/etc/xattr.conf` from it, and the package
  installs that file into it. The tree's `config.site`, a file of defaults that configure reads,
  already turns a `/usr` prefix's `${prefix}/etc` into `/etc`, so the switch names that choice.
  Without either, both the file and the path libattr reads would be `/usr/etc/xattr.conf`. That is
  outside `/etc`, where the system's configuration is kept.

## Notes
`/etc/xattr.conf` decides what every caller of the copy functions carries over. Each line names an
attribute pattern and an action:

- `permissions` marks the ACL attributes. A caller copies these only when it preserves
  permissions.
- `skip` marks attributes no copy should carry, such as XFS's internal ones and `security.evm`,
  which only the kernel may write.

An attribute the file does not name is copied.
