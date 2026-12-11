## About

Krusader is KDE's twin-panel file manager, in the line of Midnight Commander and Total Commander.
It shows two folders side by side and offers:

- keyboard-driven copy and move between the two folders;
- archives browsed as folders;
- remote folders through every [kio](#port-kio) worker;
- folder comparison and synchronisation;
- a batch renamer and a disk-usage view.

It is a KDE Frameworks program on Qt 6.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues, the files that
  hold the interface text in other languages. KDOS passes it under the
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).

## Notes

Krusader's releases sit under `download.kde.org/Attic/krusader/`, not `stable/`, and the recipe's
`source` points there.

Support for ACLs (access control lists) and extended attributes needs both [acl](#port-acl) and
[attr](#port-attr). The build turns that support off without a word when either is missing, so
both are in `depends`.

The "Start Root Mode Krusader" command runs Krusader through [kdesu](#port-kdesu), whose path is
compiled in.
