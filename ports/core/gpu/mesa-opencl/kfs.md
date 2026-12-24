## About
mesa-opencl lets programs run calculations on the graphics card through OpenCL, the standard
interface for that. It is rusticl, Mesa's OpenCL implementation, packaged as an OpenCL installable
client driver (ICD), which is an implementation that a loader library finds at run time. The
package holds `libRusticlOpenCL.so.1` and its `/etc/OpenCL/vendors/rusticl.icd`, which
[ocl-icd](#port-ocl-icd)'s loader reads to offer rusticl's devices to every OpenCL program
(`clinfo`, darktable, ffmpeg's OpenCL filters).

It is a second build of [mesa](#port-mesa)'s source (see
[A second build of the same source](../../../../docs/kdos/05-developer/writing-ports.md#a-second-build-of-the-same-source)).
`mesa` itself is built without OpenCL, because rusticl links `libclang-cpp` and reads
[libclc](#port-libclc)'s kernels at run time, and [clang](#port-clang) is more than a gigabyte
the installation medium does not carry for the few programs that compute on a GPU.

You install it by name with `sudo kdos update install mesa-opencl`. The command brings clang,
libclc and [spirv-llvm-translator](#port-spirv-llvm-translator) with it.

## Flags
- `ln -sf "$SRC_ROOT/syn-2.0.87" subprojects/syn-2.0.87` — The first of the crate blocks, the
  same as [mesa](#port-mesa)'s. A crate is a Rust library, and a wrap file tells meson where a
  dependency's source comes from and which directory it goes in. Each Rust crate is linked where
  its wrap file says and given its `packagefiles` overlay, so meson fetches nothing.
- `LIBCLANG_PATH=/usr/lib/`, `LIBCLANG_STATIC_PATH=/usr/lib/` — Tells `bindgen` where to find
  libclang. `bindgen` generates rusticl's Rust bindings to the OpenCL and Mesa headers.
- `RUSTC="rustc -C target-feature=-crt-static"` — Links rusticl against the shared C library.
  musl is the C library KDOS uses, and Rust's musl target links it statically by default. That
  default would put a private, uninitialised copy of musl into `libRusticlOpenCL.so`, for the
  reasons in [mesa](#port-mesa)'s notes. The recipe checks the installed library for that copy, as
  `mesa`'s does.
- `-D gallium-rusticl=true` — Builds rusticl, the one thing this build is for.
- `-D gallium-rusticl-enable-drivers=radeonsi` — Offers AMD GPUs to OpenCL programs with nothing
  set. Upstream's `auto` enables only the ARM drivers (`asahi`, `freedreno`, `panfrost`), none of
  which this build has.
- `-D gallium-drivers=iris,radeonsi,nouveau,llvmpipe,zink` — Builds the drivers rusticl runs on
  here, linked into `libRusticlOpenCL.so` itself: Intel from Gen 8 (`iris`), AMD from GCN
  (`radeonsi`), NVIDIA (`nouveau`), the processor (`llvmpipe`) and any Vulkan GPU through `zink`.
- `-D opengl=false`, `-D egl=disabled`, `-D gbm=disabled`, `-D gles1=disabled`,
  `-D gles2=disabled`, `-D glx=disabled`, `-D glvnd=disabled`, `-D platforms=`,
  `-D vulkan-drivers=`, `-D vulkan-layers=`, `-D gallium-va=disabled` — Builds none of Mesa's
  other front ends. `mesa` installs them, and building them again would only be discarded.
- `-D llvm=enabled`, `-D shared-llvm=enabled` — Links [llvm](#port-llvm)'s component libraries
  shared, the ones `mesa` already loads.
- `-D spirv-tools=enabled` — Links [spirv-tools](#port-spirv-tools), which rusticl's OpenCL C
  path requires.
- `-D xmlconfig=enabled`, `-D expat=enabled`, `-D zstd=enabled` — Gives rusticl the same driconf
  reading and shader-cache compression as `mesa`'s drivers.
- `-D lmsensors=disabled`, `-D libunwind=disabled`, `-D valgrind=disabled` — Builds no HUD
  sensors (the HUD is an OpenGL overlay), no libunwind stack traces and no Valgrind client
  requests.

## Notes
The recipe names Mesa's tarball under Mesa's own file name and checksum,
`mesa-$version.tar.xz::<url>`, and the same Rust crates, so the source archive holds one copy of
each for both ports. `version` must equal `mesa`'s, and both recipes carry `group = mesa`, so a
bump moves the two together.

The install goes into a staging directory inside the source tree. Only the library, its `.so.1`
link and the ICD file are copied from there into the package. Everything else the build installs
is `mesa`'s, and packaging it twice would give two packages the same path.

rusticl offers a device only for a driver its build enables or `RUSTICL_ENABLE` names. Every
login shell gets `RUSTICL_ENABLE=iris,radeonsi` from `/etc/profile.d/50-opencl.sh` (see
[Graphics drivers](../../../../docs/kfs/16-wiki/graphics-drivers.md#opencl)). A value set
beforehand, empty included, overrides that one. NVIDIA, the processor and zink are offered once
the variable names `nouveau`, `llvmpipe` or `zink`.
