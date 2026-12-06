## About

Krusader is KDE's twin-panel file manager, in the line of Midnight Commander and Total Commander:
two folders side by side, keyboard-driven copy and move between them, archives browsed as
folders, remote folders through every [kio](#port-kio) worker, folder comparison and
synchronisation, a batch renamer and a disk-usage view. It is a KDE Frameworks program on Qt 6.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compile none of the translation catalogues, under the
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).

## Notes

Its releases sit under `download.kde.org/Attic/krusader/`, not `stable/`. ACL and extended
attribute support needs both [acl](#port-acl) and [attr](#port-attr); the build turns it off
without a word when either is missing. "Start Root Mode Krusader" runs it through
[kdesu](#port-kdesu), whose path is compiled in.
