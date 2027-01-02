## About
[Draco]{.idx} is Google's compression for 3D meshes and point clouds, with the `draco_encoder` and
`draco_decoder` commands. glTF files may use it. [blender](#port-blender),
[opencascade](#port-opencascade), [pdal](#port-pdal) and [qgis](#port-qgis) link it.

## Flags
- `-D DRACO_JS_GLUE=OFF` — leaves out the JavaScript glue, which only an Emscripten build has.

## Notes
`DRACO_TRANSCODER_SUPPORTED` and the tests must stay off: they need git submodules, and the release
archive has those directories empty.

The two patches are Debian's. Without them the CMake package is not usable: it goes under `/usr/share`
and does not set `DRACO_LIBRARIES`.
