## About

kglobalacceld is the registry of global shortcuts. It is a library: [kwin](#port-kwin) links it and
serves `org.kde.kglobalaccel`, so the shortcuts work only while KWin runs.

## Flags

- `-D qdbus_EXECUTABLE=/usr/bin/qdbus6` — the command written into shortcuts migrated from an old
  `khotkeysrc`; upstream takes the first `qdbus` on the build's `PATH`.

## Notes

There is no unversioned `libKGlobalAccelD.so`, so `-lKGlobalAccelD` fails. Link the CMake package
`KGlobalAccelD`.
