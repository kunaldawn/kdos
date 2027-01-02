## About

hicolor is the icon theme every icon lookup ends in, and the directory where programs install their
own icons. The package holds the `index.theme` file and empty directories, and no icons.

## Notes

Several ports put icons here before this one is installed, so the directory can exist without its
`index.theme` during the build. kpkg writes the icon cache only once that file is there; see
[Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes).
