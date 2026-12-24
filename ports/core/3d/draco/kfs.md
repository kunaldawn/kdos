## About
[Draco]{.idx} is Google's library for compressing 3D meshes and point clouds, so that the files
that hold them are smaller. It comes with the `draco_encoder` and `draco_decoder` commands. A glTF
asset may carry its meshes compressed with it, and in this tree [blender](#port-blender),
[opencascade](#port-opencascade), [pdal](#port-pdal) and [qgis](#port-qgis) link it.

## Flags
- `-D BUILD_SHARED_LIBS=ON` — adds the shared library `libdraco.so` to the build. On Linux draco
  always builds the static `libdraco.a`, and both are installed. With this switch the exported
  `draco::draco` target, the name other CMake projects link, is the shared library.
- `-D DRACO_TRANSCODER_SUPPORTED=OFF` — leaves out the transcoder, which reads and writes glTF
  scenes. It needs the `tinygltf`, `eigen` and `filesystem` submodules under `third_party/`, and
  the release archive carries them as empty directories. Off is upstream's default.
- `-D DRACO_MESH_COMPRESSION=ON` — builds mesh compression, and `DRACO_POINT_CLOUD_COMPRESSION`
  builds point cloud compression. Both are upstream's defaults, written out in the recipe.
- `-D DRACO_JS_GLUE=OFF` — leaves out the JavaScript glue targets, which exist only in an
  Emscripten build. Upstream's default is on; on a native build it changes nothing.
- `-D DRACO_TESTS=OFF` — with `DRACO_WASM`, `DRACO_UNITY_PLUGIN` and `DRACO_MAYA_PLUGIN`, turns
  off the parts of the tree this build leaves out: the test suite (whose `googletest` submodule is
  empty too), the WebAssembly decoder, and the plugin libraries for Unity and Maya. Each is off by
  upstream's default.

## Notes
The two patches are Debian's, and each carries its own description. Together they make the
installed CMake package usable. That package is the set of files another project's
`find_package(draco)` reads to learn where draco is. The patches change two things:

- The package configuration goes to `/usr/lib/cmake/draco` rather than under `/usr/share`.
- It sets `DRACO_LIBRARIES` as well as the `draco::draco` target, so a consumer's
  `find_package(draco)` resolves to the shared library whichever of the two it reads.
