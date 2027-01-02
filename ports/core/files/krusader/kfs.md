## About

Krusader is KDE's file manager with two panels, for work from the keyboard.

## Notes

- **The source is in `Attic/`,** not `stable/`, on `download.kde.org`.
- **[acl](#port-acl) and [attr](#port-attr)** must both be in `depends`. Without either, the build
  leaves out access control lists without a word.
