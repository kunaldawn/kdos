## About

xdg-utils is a set of shell scripts from freedesktop.org. A program that is not written for one
particular desktop calls them to reach whichever desktop is running, for example to open a file in
the right application. The scripts are `xdg-open`, `xdg-mime`, `xdg-email`, `xdg-settings`,
`xdg-desktop-menu`, `xdg-icon-resource` and the others.

In KDOS the `xdg-open` a user runs is `kdos-appbox`'s. It is a link in `/usr/local/bin`, which
comes first on the shipped `PATH`, the list of directories the shell searches for a command. It
opens a file in a native or a boxed handler, and falls back to this package's `/usr/bin/xdg-open`
when it finds none (see
[kdos-appbox](../../../../docs/kdos/04-programs/kdos-appbox.md#where-it-is-installed)).

## Flags

- `XML_CATALOG_FILES=/etc/xml/catalog` — Points `xmlto` at the system catalog, a file that maps
  the web addresses of XML resources to copies on disk. The scripts' descriptions are written in
  DocBook, an XML format for documentation, and `xmlto` renders them into manual pages and into
  the text of each script's `--help`. `xmlto` then resolves the DocBook DTD (the definition of the
  format) and stylesheets through the catalog rather than by fetching their URLs.

## Notes

The build needs a text-mode web browser. Each script's `--help` text is made with `xmlto txt`,
which renders the DocBook to HTML and then runs a text browser over it. The result is pasted into
the script. [lynx](#port-lynx) is that browser, which is why it is in `depends`. At run time it is
only one of the text browsers `xdg-open`'s generic fallback tries.

`qtpaths6.patch` changes how `xdg-mime default` finds the KDE configuration directory in a Plasma
session. Upstream runs the unsuffixed `qtpaths`, and this tree puts neither `qtpaths` nor
`qtpaths6` on `PATH`: Qt 6's are `/usr/lib/qt6/bin/qtpaths` and `/usr/lib/qt6/bin/qtpaths6`, and
Qt 5's is `/usr/bin/qtpaths-qt5`. The unpatched script therefore prints
`qtpaths: command not found` on every call.

The patched lookup tries `qtpaths6`, then `qtpaths`, with their errors discarded. If neither
answers, it falls back to `$XDG_CONFIG_HOME` or `~/.config`, the directory Qt names on Linux. On
KDOS both lookups miss, so the fallback is the directory it uses. `mimeapps.list` there is the
file the generic path writes as well. The patch is to be offered upstream as a merge request to
[xdg/xdg-utils](https://gitlab.freedesktop.org/xdg/xdg-utils).
