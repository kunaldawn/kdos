## About

Dolphin's Git overlays and menu, its Makefile action, and its disc image mounting.

## Flags

- `-D BUILD_svn=OFF`, `-D BUILD_hg=OFF`, `-D BUILD_bazaar=OFF` — Their tools are not ports, so every
  action would fail. Turn one on together with its tool in `depends`.
- `-D BUILD_dropbox=OFF` — The Dropbox client is proprietary.

## Notes

[dolphin](#port-dolphin) installs the library these plugins need, and `44_apps` may hold only ports
that nothing depends on. That is why dolphin is in `43_toolkits`.
