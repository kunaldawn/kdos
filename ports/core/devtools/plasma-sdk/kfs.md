## About
The Plasma SDK has the tools for writing Plasma widgets and themes: `plasmoidviewer` runs a widget in
a window, `lookandfeelexplorer` edits a global theme, and `iconexplorer` searches the icon themes.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Core5Compat=ON` — The build links nothing from it, but the theme explorer
  imports its QML module.

## Notes
`plasmoidviewer` and `lookandfeelexplorer` also load QML modules of the Plasma session. An application
cannot depend on a session port, so they need a machine with Plasma.
