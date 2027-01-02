## About
Scripts such as `xdg-open` and `xdg-mime`, which reach whichever desktop is running. The `xdg-open` a user runs is
[kdos-appbox](#port-kdos-appbox)'s, which falls back to this one.

## Flags
- `XML_CATALOG_FILES=/etc/xml/catalog` — `xmlto` finds the DocBook files on disk, not over the network.

## Notes
- [lynx](#port-lynx) is needed to build: it renders each script's `--help` text.
- `qtpaths6.patch` matters because neither `qtpaths` nor `qtpaths6` is on `PATH` here. Without it `xdg-mime default`
  prints an error and does not find the KDE configuration directory.
