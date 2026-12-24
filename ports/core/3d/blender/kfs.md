## About
[Blender]{.idx} is a program for making 3D graphics. It covers modelling, sculpting, animation,
simulation, rendering with its Cycles and EEVEE renderers, compositing, motion tracking and video
editing, and it is scripted in Python.

This port builds Blender against the tree's libraries and the system Python. It installs as an
ordinary program under `/usr` rather than as upstream's self-contained portable directory.
Cycles renders on the CPU; EEVEE and the viewport draw with OpenGL or Vulkan.

## Flags
- `-DWITH_STRICT_BUILD_OPTIONS=ON` — stops configure, the step in which CMake checks what the
  build needs, when a feature named `ON` lacks its library. The alternative is that configure
  switches the feature off and carries on. With this flag, every `ON` in the list is a feature the
  package has. Every feature that needs a library the tree does not carry is named `OFF`.
- `-DWITH_LIBS_PRECOMPILED=OFF` — with `-DWITH_STATIC_LIBS=OFF` and `-DWITH_INSTALL_PORTABLE=OFF`:
  these three make Blender a normal system package. It uses the installed libraries rather than
  Blender's precompiled set under `lib/linux_x64` in the source tree, links them as shared
  libraries, and installs into `/usr` instead of a redistributable directory with its own runtime.
- `-DWITH_CPU_CHECK=OFF` — leaves out the check of the processor that Blender makes when it
  starts. The check is a library that only a portable install ships, and with strict options
  configure stops when it is left on.
- `-DWITH_PYTHON_INSTALL=OFF` — with `-DWITH_PYTHON_INSTALL_NUMPY=OFF`,
  `-DWITH_PYTHON_INSTALL_REQUESTS=OFF` and `-DWITH_PYTHON_INSTALL_ZSTANDARD=OFF`: Blender runs on
  the system [Python](#port-python3) and bundles no copy of Python's modules. NumPy and zstandard
  come from their own ports ([numpy](#port-numpy), [python3-zstandard](#port-python3-zstandard)).
  Python scripts such as `blend_render_info` use zstandard to read a zstd-compressed `.blend`
  file; Blender's own loader does not need it.
- `-DPYTHON_VERSION` — the Python version. `build.sh` reads it from the interpreter, so CMake
  looks for that version's headers and library.
- `-DWITH_PYTHON_SECURITY=ON` — scripts inside a `.blend` file do not run unless the user allows
  them. This is upstream's default, written out in the recipe.
- `-DWITH_BUILDINFO=OFF` — keeps the build date and the git hash out of the binary.
- `-DWITH_DOC_MANPAGE=ON` — with `-DWITH_BLENDER_THUMBNAILER=ON`: installs the manual page, and
  `blender-thumbnailer`, which file managers run to extract the preview image from a `.blend`.
- `-DWITH_GHOST_WAYLAND=ON` — with `-DWITH_GHOST_X11=ON`, `-DWITH_GHOST_CSD=ON`,
  `-DWITH_GHOST_XDND=ON`, `-DWITH_X11_XINPUT=ON` and `-DWITH_X11_XFIXES=ON`: GHOST is Blender's
  windowing layer, the part that opens windows and reads input. These flags build it for Wayland,
  with its own window decorations, and for X11. It tries Wayland first.
- `-DWITH_GHOST_WAYLAND_DYNLOAD=OFF` — with `-DWITH_PULSEAUDIO_DYNLOAD=OFF` and
  `-DWITH_PIPEWIRE_DYNLOAD=OFF`: links the Wayland, PulseAudio and PipeWire libraries at build
  time instead of opening them at run time. The ELF, the binary file of the program, then names
  what the package needs.
- `-DWITH_PIPEWIRE=ON` — with `-DWITH_PULSEAUDIO=ON` and `-DWITH_OPENAL=ON`: the audio outputs.
  `-DWITH_JACK=OFF` and `-DWITH_SDL_AUDIO=OFF` leave out the other two.
- `-DWITH_GHOST_SDL=OFF` — no SDL windowing in place of the native backends. This is upstream's
  default, written out in the recipe.
- `-DWITH_INPUT_NDOF=ON` — support for 3D mice and other six-degree-of-freedom devices, through
  [libspnav](#port-libspnav).
- `-DWITH_SYSTEM_GLOG=OFF` — with `-DWITH_SYSTEM_GFLAGS=OFF`: uses Blender's bundled copies of
  the glog and gflags libraries. These are the defaults, written out in the recipe. The tree does
  have [glog](#port-glog) and [gflags](#port-gflags), but libmv includes glog's headers with none
  of the definitions glog's CMake target supplies, and the bundled pair is the one Blender tests
  with.
- `-DWITH_SYSTEM_BULLET=OFF` — with `-DWITH_SYSTEM_AUDASPACE=OFF`: uses the bundled Bullet physics
  and Audaspace audio libraries. Upstream marks a system Bullet unsupported, a system Audaspace
  cannot be combined with `-DWITH_RUBBERBAND=ON`, and neither library is a port.
- `-DWITH_JOLT=OFF` — build without the Jolt physics library. With `-DWITH_STRICT_BUILD_OPTIONS=ON`
  upstream's default `ON` makes configure fail when Jolt is missing, and Jolt is not a port. No
  part of Blender's source calls Jolt yet; the option only links it.
- `-DWITH_HARFBUZZ=OFF` — with `-DWITH_FRIBIDI=OFF`: text layout without HarfBuzz and FriBidi.
  This is upstream's default, written out in the recipe.
- `-DWITH_INTERNATIONAL=OFF` — no translations of the interface.
- `-DWITH_EMBREE=ON` — with `-DWITH_OPENIMAGEDENOISE=ON`: Cycles traces rays with
  [Embree](#port-embree) and removes noise from the image with [OpenImageDenoise](#port-oidn).
- `-DWITH_DRACO=ON` — with `-DWITH_MESHOPTIMIZER=ON`: glTF mesh compression, through
  [draco](#port-draco) and [meshoptimizer](#port-meshoptimizer).
- `-DWITH_KTX=OFF` — the glTF add-on reads and writes no KTX2 textures, the GPU-ready texture
  format of glTF. Upstream's default `ON` needs libktx from KTX-Software, which is not a port, and
  `-DWITH_STRICT_BUILD_OPTIONS=ON` makes configure fail without it.
- `-DWITH_OPENTIMELINEIO=OFF` — the Video Sequencer imports and exports no OpenTimelineIO
  timelines. Blender 5.3 is written against an unreleased OpenTimelineIO from upstream's main
  branch, which names its namespace `OPENTIMELINEIO_VERSION_NS`; the released
  [opentimelineio](#port-opentimelineio) does not, and the importer and exporter fail to compile
  against it. Upstream's default `ON` fails configure without the library.
- `-DWITH_CYCLES_OSL=OFF` — no Open Shading Language in Cycles, because OSL is not a port.
- `-DWITH_LLVM=OFF` — with `-DWITH_CLANG=OFF`: links neither LLVM nor Clang. These are upstream's
  defaults, written out in the recipe.
- `-DWITH_CYCLES_PATH_GUIDING=OFF` — no path guiding. It needs OpenPGL, which is not a port.
- `-DWITH_CYCLES_DEVICE_CUDA=OFF` — and the OptiX, HIP, HIP RT and oneAPI devices, with
  `-DWITH_CYCLES_CUDA_BINARIES=OFF` and `-DWITH_CYCLES_HIP_BINARIES=OFF`: no Cycles GPU devices.
  They need vendor compilers the tree does not carry.
- `-DWITH_USD=OFF` — with `-DWITH_MATERIALX=OFF`, `-DWITH_HYDRA=OFF` and `-DWITH_XR_OPENXR=OFF`:
  no USD import and export, MaterialX, Hydra render delegates or OpenXR virtual reality. None of
  their libraries is a port.
- `-DWITH_TRACY=OFF` — with `-DWITH_RENDERDOC=OFF`: no Tracy profiler and no RenderDoc capture
  hooks.
- `-DWITH_TBB_MALLOC_PROXY=OFF` — does not replace the C library's `malloc`, the function
  programs call to get memory, with oneTBB's allocator.
- `-DWITH_LINKER_LLD=OFF` — with `-DWITH_LINKER_MOLD=OFF` and `-DWITH_COMPILER_CCACHE=OFF`: the
  build uses the default linker, and no ccache.
- `-DWITH_GTESTS=OFF` — no test programs.

## Notes
The three numbered patches are Alpine's fixes for musl, the C library KDOS is compiled against,
and each carries its header. They fix three things:

- The bundled glog claims `<execinfo.h>`, which musl does not have.
- One header uses `uint64_t` without including `<cstdint>`.
- `readfile.hh` poisons `off_t`, which makes any later use of that name a compile error, and
  musl's own headers use it after that point.

`build.sh` replaces upstream's desktop entry, the file that puts Blender in the application menu.
Upstream's has `StartupWMClass=Blender`, which does not match `blender`, the app_id GHOST gives its
Wayland windows. The replacement carries `StartupWMClass=blender` and starts
`blender --offline-mode`. That switch disallows internet access for the run whatever Blender's
"Allow Online Access" preference holds, and leaves the preference itself as it is, so the
extensions platform offers nothing that needs the network.

The Extensions platform and the remote asset libraries (`bl_pkg`, registered at every start
whatever `--offline-mode` says) import `cattrs`, `attrs`, `requests` and `urllib3` from
`_bpy_internal`. With `-DWITH_PYTHON_INSTALL_REQUESTS=OFF` none is bundled, so all four are ports in
`depends` ([python3-cattrs](#port-python3-cattrs), [python3-attrs](#port-python3-attrs),
[python3-requests](#port-python3-requests), [python3-urllib3](#port-python3-urllib3)). Without them
the add-on fails to register at start.

Upstream's build compiles with `-march=x86-64-v2`, its floor, so the package needs a processor with
SSE4.2 and `POPCNT`. `-DWITH_CPU_CHECK=OFF` leaves no start-up message to say so on an older one.
