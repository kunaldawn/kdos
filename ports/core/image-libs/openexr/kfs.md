## About

[OpenEXR]{.idx} is the high-dynamic-range image format of film and 3D rendering. A
high-dynamic-range image stores a much wider range of brightness than an ordinary picture does.
The port installs the library that reads and writes the format (`libOpenEXR`, `libOpenEXRCore`,
`libOpenEXRUtil`, `libIex`, `libIlmThread`) and a set of `exr*` command-line tools (`exrheader`,
`exrinfo`, `exrmaketiled`, `exrmultipart` and others).

In KDOS, blender, gimp, krita, darktable, imagemagick, opencv and libjxl link it.
[imath](#port-imath) is its maths library.

## Flags

- `-DOPENEXR_BUILD_TOOLS=ON` — Build the `exr*` programs. This is upstream's default, and the
  recipe names it.
- `-DOPENEXR_BUILD_EXAMPLES=OFF` — Build and install no example programs, which upstream builds by
  default.
- `-DOPENEXR_INSTALL_DOCS=ON` — Generate and install a manual page for each tool. The page is made
  by running `help2man` on the built program; `help2man` turns a program's own help text into a
  manual page.

## Notes

The build runs twice. The rules that generate the manual pages name each tool by its path in the
build tree, not as a CMake target (a named thing CMake knows how to build), so nothing orders the
manual pages after the programs they read. `build.sh` therefore builds everything first. It then
reconfigures the same tree with `-DOPENEXR_INSTALL_DOCS=ON` and builds again, when the programs
already exist.

`exrcheck` is built but not installed. Upstream installs it only with
`OPENEXR_INSTALL_DEVELOPER_TOOLS`, which is off by default and not set here. Its manual page is
still generated from the binary in the build tree and installed with the others. `build.sh`
removes `exrcheck.1` after the install, because a page that stayed would document a program the
package does not contain.

OpenJPH is the High-Throughput JPEG 2000 codec that OpenEXR uses for its HTJ2K compression. It is
not a port. When OpenEXR does not find it, it compiles the copy it carries in `external/OpenJPH`
into `libOpenEXRCore`, and that is what happens here.
