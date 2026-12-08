## About

[Winetricks]{.idx} installs what a Windows program expects into a [Wine](#port-wine) prefix, the
directory in which Wine keeps one Windows installation. That includes the Visual C++ and .NET
runtimes, DirectX pieces, fonts, and settings such as the Windows version a prefix reports.

There are two ways to use it:

- `winetricks` with no argument opens its menus through [kdialog](#port-kdialog).
- `winetricks vcrun2022 corefonts` installs from the command line, into `$WINEPREFIX` or
  `~/.wine`.

It downloads each runtime from its vendor when asked, with [curl](#port-curl), and unpacks it
with [cabextract](#port-cabextract), [unzip](#port-unzip) and [7zip](#port-7zip). It is in the
`gaming` group (`kdos update install gaming`).

## Notes

Winetricks is one shell script, installed with its manual page, desktop entry, icon and bash
completion. It runs every tool it needs by name, and the recipe lists those tools under two
different keys.

The download and unpacking tools are in `depends`, because an install follows `depends` and not
`runtime`, and cabextract is not on the base.

Wine and kdialog are `runtime` only. The reason is build order: a port that another port depends
on and whose closure reaches a toolkit belongs in `43_toolkits`, and Wine is built in `44_apps`.
kdialog is on the base, and Wine comes with the `gaming` group. `kdos update install winetricks`
alone does not install Wine.
