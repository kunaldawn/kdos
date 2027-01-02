## About
[OpenEXR]{.idx} is the high-dynamic-range image format of film and 3D work. The port is its library
and the `exr*` programs. Blender, GIMP, Krita, darktable and ImageMagick link it.
[imath](#port-imath) is its maths library.

## Flags
- `-DOPENEXR_BUILD_EXAMPLES=OFF` — Build no examples, which are on by default.
- `-DOPENEXR_INSTALL_DOCS=ON` — Make a manual page for each program with `help2man`.

## Notes
Keep the two builds. Nothing orders the manual pages after the programs they run, so `build.sh`
turns them on only once the programs exist.

`exrcheck` is not installed, but its page is, so `build.sh` removes `exrcheck.1`.

OpenJPH is not a port. OpenEXR compiles its own copy into `libOpenEXRCore`.
