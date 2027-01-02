## About

KIconThemes finds an icon by name in the installed themes and recolours the symbolic ones to the
colour scheme. [kio](#port-kio), [kxmlgui](#port-kxmlgui) and many KDE applications link it.
`kiconfinder6` prints the file an icon name resolves to.

## Notes

`USE_BreezeIcons`, which is upstream's default, makes [breeze-icons](#port-breeze-icons) the
fallback of every program that links this library. It needs the library of that port at build time.
