## Notes

The database tarball is unpacked at the top of the source tree, where
`install(DIRECTORY ../database)` reads it; anywhere else it installs empty and nextpnr's ECP5 chip
database fails to generate. `CURRENT_GIT_VERSION` is set because libtrellis takes its version from
`git describe`, and `BUILD_PYTHON=ON` builds the pytrellis module nextpnr's ECP5 target requires.
