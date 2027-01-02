## About

**AppImage** opens when you double-click an `.AppImage` file. It says what the file is and that nobody has
checked it, and then installs it in a box of its own or runs it once. A second part shows each file's own
picture in Dolphin. See
[AppImages](../../../docs/kdos/04-programs/kdos-appbox.md#appimages).

## Notes

- Neither part opens the file. Both ask `kdos-appbox appimage`, which reads it in a sandbox.
- KIO opens an AppImage with this program only with its `appimage-preferred-app.patch`; see [kio](#port-kio).
- The install passes the SHA-256 the window showed, so a file changed after that is refused.
