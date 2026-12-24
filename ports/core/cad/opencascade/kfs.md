## About
[Open CASCADE Technology]{.idx} (OCCT) is a geometry kernel: the library a CAD program uses to
do the mathematics of 3D shapes. It is a boundary-representation kernel, which means it describes
a solid by the surfaces that enclose it. It does solid modelling, Boolean operations (joining,
cutting and intersecting solids) and meshing, and it exchanges data through STEP, IGES, glTF,
OBJ, PLY, STL and VRML.

In KDOS it is there for other programs. [FreeCAD](#port-freecad), [KiCad](#port-kicad),
[netgen](#port-netgen), [gmsh](#port-gmsh), [IfcOpenShell](#port-ifcopenshell),
[LibrePCB](#port-librepcb), [Horizon EDA](#port-horizon-eda) and
[PrusaSlicer](#port-prusaslicer) link it, for their geometry and their STEP import and export.

## Flags
- `-DBUILD_LIBRARY_TYPE=Shared` — Build the toolkits, which is OCCT's name for its libraries
  (`libTKernel.so`, `libTKMath.so`, `libTKDESTEP.so` and the rest), as shared libraries rather
  than static archives.
- `-DINSTALL_DIR_LIB=lib`, `-DINSTALL_DIR_CMAKE=lib/cmake/opencascade` — Say where the libraries
  and the `OpenCASCADEConfig.cmake` files go. A program that uses OCCT finds it with
  `find_package(OpenCASCADE)` in its own CMake build, and that call reads this directory.
- `-DINSTALL_DIR_SCRIPT=share/opencascade/scripts` — Install the environment scripts OCCT
  generates (`env.sh`, `custom.sh` and the `custom_*` scripts they source) under `share`. For the
  Unix layout their default is the `bin` directory, which would put them in `/usr/bin` as
  commands.
- `-DBUILD_MODULE_Draw=OFF`, `-DUSE_TK=OFF` — Do not build Draw (`DRAWEXE`), OCCT's
  Tcl/Tk test shell. Tcl is a scripting language and Tk is its graphical toolkit. Do not use Tk
  either, because only Draw's user interface uses it. The one program left is `ExpToCasExe`,
  from the DETools module, which is on by default. It generates OCCT classes from a STEP EXPRESS
  schema and is installed in `/usr/bin`.
- `-DBUILD_DOC_Overview=OFF`, `-DINSTALL_SAMPLES=OFF`, `-DINSTALL_TEST_CASES=OFF` — Generate no
  HTML overview, and install neither the samples nor the non-regression test scripts.
- `-DUSE_XLIB=OFF` — Build the OpenGL driver, `libTKOpenGl`, on EGL instead of GLX and Xlib.
  EGL and GLX are two ways for a program to get an OpenGL drawing surface from the display
  system, and GLX works only under X11. With `HAVE_XLIB` undefined on Linux, OCCT defines
  `HAVE_EGL` and links `libGL` and `libEGL` instead of `libGL` and `libX11`. OCCT's viewer then
  works in any EGL context, a Wayland one among them. Built with Xlib it is GLX and X11 only.
- `-DUSE_OPENGL=ON`, `-DUSE_GLES2=OFF` — Build the visualization module against desktop OpenGL
  through [libglvnd](#port-libglvnd), not OpenGL ES 2.0.
- `-DUSE_FREETYPE=ON` — Render text with [FreeType](#port-freetype2). OCCT's font manager,
  `Font_FontMgr`, asks [fontconfig](#port-fontconfig) for the font directories to search. This
  switch is also what links `libfontconfig`.
- `-DUSE_RAPIDJSON=ON`, `-DUSE_DRACO=ON` — Read and write glTF, a file format for 3D models.
  [RapidJSON](#port-rapidjson) parses the JSON of a glTF file, and [Draco](#port-draco) decodes
  meshes compressed with the `KHR_draco_mesh_compression` extension. Both are off by default.
- `-DUSE_FREEIMAGE=OFF`, `-DUSE_FFMPEG=OFF`, `-DUSE_OPENVR=OFF` — Build without FreeImage
  (image files in the visualization module), FFmpeg (recording a view to video) and OpenVR
  (virtual reality). All three are off by default. FreeImage and OpenVR are not in the tree.
  [ffmpeg](#port-ffmpeg) is, and the switch keeps the visualization module from linking it.
- `-DUSE_TBB=OFF` — Run OCCT's parallel algorithms on its own thread pool instead of Intel's
  Threading Building Blocks. Upstream's description says OCCT stays parallel without it.
  [onetbb](#port-onetbb) is in the tree, and with the switch on, every toolkit that lists
  `CSF_TBB` would link it: `libTKernel`, `libTKMath`, `libTKGeomBase`, `libTKTopAlgo`, the
  Boolean toolkit `libTKBO`, `libTKV3d` and `libTKOpenGl`.
- `-DUSE_EIGEN=OFF` — Do not search for Eigen. No toolkit of this release lists `CSF_EIGEN` in
  its `EXTERNLIB`, the file in a toolkit's source directory that lists what the toolkit links
  (other toolkits and outside libraries alike), so the switch changes no library.
- `-DUSE_VTK=OFF` — Build without the VTK Integration Services, OCCT's bridge from its shapes to
  [VTK](#port-vtk) pipelines.

## Patches
- `no_mallinfo.patch` — Replaces the `mallinfo()` heap figures of `OSD_MemInfo` with `getrusage()`'s peak resident set size (`ru_maxrss`), in the Linux branch and the Emscripten one. `mallinfo()` is a C library call that reports how much heap memory a program has allocated, and the resident set size is the amount of physical memory the program occupies. On Linux the unpatched code already reads `mallinfo` only under glibc and reports 0 otherwise; with the patch, on musl, the C library KDOS uses, the heap-usage counter reports the peak resident size in KiB instead of 0.
- `no_feenableexcept.patch` — Rewrites two `#ifdef __linux__` lines of `OSD_signal.cxx`, around the `<cfenv>` include and the SIGFPE handler's call to `OSD::SetFloatingSignal()`, as `#ifdef __linux__ && defined(__GLIBC__)`; see the Notes for what that does.
- `no_backtrace.patch` — Removes `#include <execinfo.h>` and the body of `Standard::StackTrace()` that calls `backtrace()` and `backtrace_symbols()`, so the function returns false. Those two calls list the chain of functions a program is running, for a crash report. musl has no `execinfo.h`, and without the patch the file does not compile.

## Notes
- **`no_feenableexcept.patch` changes nothing.** Its header says it limits `feenableexcept()`
  and `fedisableexcept()` to glibc. Those two calls turn floating-point error signals on and
  off, and musl lacks them. The calls the patch means are already guarded by
  `defined(__linux__) && defined(__GLIBC__)` in this release's `OSD::SetFloatingSignal`. The two
  lines it edits read `#ifdef __linux__ && defined(__GLIBC__)`, and `#ifdef` takes one name. The
  compiler warns about the extra tokens and tests `__linux__` alone, which is what the unpatched
  lines test.
- **The 7.x line.** `series = 7` in the recipe holds the port on that line of releases. OCCT 8.0
  changes its API in ways that break source compatibility, and none of the consumers above
  builds against it yet.
- **The Draco check.** The last line of `build.sh` requires `libTKDEGLTF.so`, the glTF toolkit,
  to have `libdraco` among its `NEEDED` entries, the list of libraries a shared library loads.
  If the configure step did not find Draco, the build stops there instead of installing a glTF
  reader that cannot open compressed meshes.
