## About

OpenVDB is a file format and a library for smoke, fire, clouds and other volumetric data. It
stores a volume sparsely, which means it spends no space on the empty parts. NanoVDB is its
compact read-only form for renderers. [Blender](#port-blender) reads and writes volumes through
OpenVDB, and its Cycles renderer compiles against the NanoVDB headers.
[OpenImageIO](#port-openimageio) and [PrusaSlicer](#port-prusaslicer) link the library too.

The package carries the core library, the `vdb_print` tool, the NanoVDB headers and the Python
module.

## Flags

- `-DOPENVDB_ENABLE_RPATH=OFF` — Installs the library and tools with no RPATH, the list of library
  directories a binary can carry. Everything is in `/usr/lib`.
- `-DOPENVDB_BUILD_CORE=ON`, `-DOPENVDB_CORE_SHARED=ON`, `-DOPENVDB_CORE_STATIC=OFF` — Builds the
  core library, shared only. Upstream builds both a shared and a static library by default.
- `-DOPENVDB_BUILD_BINARIES=ON` — Builds the command-line tools whose own switches are on, which by
  upstream's defaults is `vdb_print` alone.
- `-DOPENVDB_BUILD_PYTHON_MODULE=ON` — Builds the `openvdb` Python module, off by default
  upstream. The module is written on nanobind, so two more settings go with it: `-Dnanobind_DIR`
  is the CMake directory that [python3-nanobind](#port-python3-nanobind) reports with
  `python3 -m nanobind --cmake_dir`, and `-DPython_EXECUTABLE` names the system Python. `build.sh`
  fails if the module was not installed.
- `-DOPENVDB_BUILD_UNITTESTS=OFF`, `-DOPENVDB_BUILD_DOCS=OFF` — No unit tests and no Doxygen
  documentation.
- `-DOPENVDB_BUILD_AX=OFF` — No OpenVDB AX, the expression language for volumes, which needs LLVM.
- `-DOPENVDB_BUILD_NANOVDB=ON`, `-DUSE_NANOVDB=ON` — Installs NanoVDB with OpenVDB.
- `-DOPENVDB_USE_DELAYED_LOADING=OFF` — Builds without delayed loading, the memory-mapped reader
  that loads a grid's voxels only when they are first touched. It is on by default upstream, and
  it is the one part of the library that needs Boost (`Boost::iostreams`). With it off, Boost is
  not linked.
- `-DOPENVDB_ENABLE_UNINSTALL=OFF` — No `uninstall` target.
- `-DUSE_BLOSC=ON`, `-DUSE_ZLIB=ON`, `-DUSE_TBB=ON` — Blosc and zlib compression of grids on disk,
  and oneTBB for threading. [c-blosc](#port-c-blosc), [zlib](#port-zlib) and
  [onetbb](#port-onetbb) are in `depends`.
- `-DUSE_EXR=OFF`, `-DUSE_PNG=OFF`, `-DUSE_LOG4CPLUS=OFF` — No OpenEXR or PNG image output and no
  log4cplus logging. Only the `vdb_render` program uses the image output, and it is not built.
  `USE_EXR` off also leaves `USE_IMATH_HALF` off, so the library uses its own embedded half-float
  type instead of Imath's.
- `-DUSE_CCACHE=OFF` — Compiles without ccache, which upstream uses by default whenever it
  is on the path.
- `-DCONCURRENT_MALLOC=Tbbmalloc` — Links `vdb_print` against oneTBB's scalable allocator, the
  code that hands out memory. The switch applies to the programs only; the library links no
  allocator and leaves the choice to the program that uses it. The default, `Auto`, takes
  [jemalloc](#port-jemalloc) whenever the build root holds it and falls back to tbbmalloc, so the
  allocator would follow what other ports happened to install.
- `-DNANOVDB_BUILD_TOOLS=OFF`, `-DNANOVDB_USE_OPENVDB=OFF` — NanoVDB as headers only, without its
  command-line tools: `nanovdb_print`, `nanovdb_validate`, and `nanovdb_convert`, which converts
  OpenVDB grids and is built only with `NANOVDB_USE_OPENVDB`. Nothing here runs them.
- `-DNANOVDB_USE_CUDA=OFF` — No CUDA.
- `-DNANOVDB_ALLOW_FETCHCONTENT=OFF` — Stops NanoVDB's CMake from downloading a missing dependency,
  because the build has no network.

## Patches

- `tbb-version.patch` — In the installed `openvdb/thread/Threading.h`, includes `tbb/version.h` when that header exists, and `tbb/task_arena.h` otherwise, ahead of the TBB headers the file already includes. Unpatched, the header reaches TBB's version macros only through `tbb/blocked_range.h`, which in oneTBB 2023 includes no version header; `TBB_INTERFACE_VERSION` is then undefined, the branch for the old TBB task API (`tbb::task::self()`), which oneTBB does not have, is chosen, and neither OpenVDB nor anything that includes the header compiles.

## Notes

The version follows the one Blender pins, and `series = 13.0` in the recipe holds it there. Two
things tie the two ports together:

- Cycles compiles against the NanoVDB headers, whose API moves between minor releases.
- OpenVDB 14.0 removes `io::File::setCopyMaxBytes`, which Blender calls.

So a bump of either port checks the other and moves the `series` with it.
