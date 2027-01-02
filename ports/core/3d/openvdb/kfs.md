## About
OpenVDB is a file format and library for smoke, fire, clouds and other volumes. NanoVDB is its
read-only form for renderers. [Blender](#port-blender), [OpenImageIO](#port-openimageio) and
[PrusaSlicer](#port-prusaslicer) use it.

## Flags
- `-DOPENVDB_BUILD_PYTHON_MODULE=ON` — builds the `openvdb` Python module.
- `-Dnanobind_DIR="$_nanobind"` — says where the nanobind port keeps its CMake files.
- `-DOPENVDB_BUILD_NANOVDB=ON` — installs the NanoVDB headers, which Cycles compiles against.
- `-DOPENVDB_USE_DELAYED_LOADING=OFF` — the delayed reader is the one part that needs Boost.
- `-DCONCURRENT_MALLOC=Tbbmalloc` — the default links `vdb_print` to jemalloc if it happens to be
  installed.
- `-DNANOVDB_ALLOW_FETCHCONTENT=OFF` — stops CMake from downloading a missing dependency.

## Patches
- `tbb-version.patch` — includes TBB's version header in `Threading.h`; without it that header picks the old TBB task API, and nothing that includes it compiles with oneTBB 2023.

## Notes
The version is the one Blender pins, held by `series = 13.0`. Bump the two ports together: Cycles
compiles against the NanoVDB headers, whose API moves between minor releases, and OpenVDB 14.0
removes `io::File::setCopyMaxBytes`, which Blender calls.
