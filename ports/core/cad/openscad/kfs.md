## About

[OpenSCAD]{.idx} is a 3D modeller in which the model is a script. The port builds the Qt 6 editor
and viewer from a commit of upstream's main branch.

## Flags

- `-DOPENSCAD_VERSION=$version`, `-DOPENSCAD_COMMIT=${_commit:0:9}` — A commit archive carries
  neither, and the version would be the date of the build.
- `-DUSE_BUILTIN_MANIFOLD=OFF`, `-DUSE_BUILTIN_CLIPPER2=OFF` — Link the [manifold](#port-manifold)
  and [clipper2](#port-clipper2) ports; the submodules are empty.
- `-DENABLE_CAIRO=ON`, `-DENABLE_HIDAPI=ON`, `-DENABLE_SPNAV=ON` — `AUTO` would drop PDF export or a
  3D mouse driver when its library is missing.
- `-DHIDAPI_LIBRARY="$(pkg-config --variable=libdir hidapi-hidraw)/libhidapi-hidraw.so"` — With
  `HIDAPI_INCLUDE_DIR`; upstream's finder does not know the hidraw name, the only one
  [hidapi](#port-hidapi) builds.
- `-DENABLE_GAMEPAD=OFF` — Needs Qt 5; configure stops with it on.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_Lib3MF=ON` — Stops when 3MF support would drop out.

## Notes

- **At a bump, update `_sancommit`, `_micommit` and `_mcadcommit`** from the new commit's submodule
  pins. The archive holds every submodule empty, and these three are not ports. configure loads
  `sanitizers-cmake` in every build.
- `build.sh` removes the bundled Liberation fonts; [font-liberation](#port-font-liberation) provides
  them, and a model's text needs them.
