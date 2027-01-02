## About
[Winetricks]{.idx} installs runtimes, fonts and settings that a Windows program expects into
[Wine](#port-wine). Started with no argument, it shows menus. It downloads each piece from its
vendor.

## Notes
Keep the download and unpacking tools in `depends`: an install follows `depends` and not `runtime`.

Keep Wine and kdialog in `runtime` only. In `depends`, Wine would have to move from `44_apps` to
`43_toolkits`. So `kdos update install winetricks` alone does not install Wine; the `gaming` group
does.
