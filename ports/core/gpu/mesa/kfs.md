## About
Mesa is the graphics driver stack. A program that draws with a graphics card (a GPU) does so
through a standard programming interface, and Mesa supplies the drivers behind those interfaces:
OpenGL, OpenGL ES, EGL, GBM and Vulkan, for every GPU family the image supports. It also supplies
the software renderers that stand in when there is no GPU, and a VA-API video driver. Mesa's
OpenCL implementation, rusticl, is the separate port [mesa-opencl](#port-mesa-opencl), built from
the same source.

On KDOS the port that leans on Mesa hardest is [KWin](#port-kwin). The compositor, the program
that puts every window on the screen, draws through EGL and OpenGL ES from here. On a machine with
only software rendering, such as a virtual machine with plain graphics, Phosphor mode's effect
stays off.

Mesa is built behind [libglvnd](#port-libglvnd). libglvnd owns `libGL`, `libEGL` and `libGLX`,
the libraries a program links, and passes each call on to Mesa's `libEGL_mesa` and `libGLX_mesa`.
Mesa is built for Wayland and for X11 alike. There is no X server on the login path, but X11
clients run under Xwayland and draw through Mesa's GLX; see
[No Xorg server, and one carve-out](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out)
and [Desktop GL and GLX](../../../../docs/kdos/05-developer/testing.md#desktop-gl-and-glx).

Mesa's build probes for many optional dependencies. Every probed dependency that has a switch is
named on or off, so the set of drivers and features does not depend on what happens to be
installed when Mesa builds. Some probes have no switch: `libudev`, `xcb-keysyms` and `libelf` are
linked whenever they are found, which is why [eudev](#port-eudev),
[xcb-util-keysyms](#port-xcb-util-keysyms) and [elfutils](#port-elfutils) are in `depends`.
Without `libelf` the build stops, because radeonsi and NVK require it.

## Flags
- `ln -sf "$SRC_ROOT/syn-2.0.87" subprojects/syn-2.0.87` — The first of the blocks, one per Rust
  crate (`syn`, `unicode-ident`, `quote`, `proc-macro2`, `paste`, `rustc-hash`). A crate is a
  Rust library package, and a meson wrap is a file that tells the meson build system where a
  subproject comes from. Mesa's wraps would download each crate from crates.io. The recipe
  instead fetches the crates as sources of its own and links each unpacked crate where its wrap
  file says the directory goes. It then copies the wrap's `packagefiles` overlay (the crate's
  `meson.build`) into it, so meson finds the subproject present and fetches nothing. The crates
  are for the Rust parts of Mesa, NVK's compiler among them.
- `LIBCLANG_PATH=/usr/lib/`, `LIBCLANG_STATIC_PATH=/usr/lib/` — Where `bindgen` finds libclang.
  `bindgen` is the tool that generates NVK's Rust bindings to the Mesa headers, the code that
  lets Rust call into Mesa's C.
- `RUST_BACKTRACE=1` — Print a backtrace, the chain of calls that led to the failure, when a Rust
  build step panics, so a failure in the log says where.
- `RUSTC="rustc -C target-feature=-crt-static"` — Link Mesa's Rust code against the shared C
  library. The musl target defaults to `crt-static`, which links the C library statically. NVK's
  compiler and rusticl are Rust static libraries linked into `libvulkan_nouveau.so` (and, in
  mesa-opencl, `libRusticlOpenCL.so`). With the default, each carries a private copy of musl,
  uninitialised, and every Vulkan, zink or OpenCL client that loads the driver faults in it, on a
  machine with no NVIDIA GPU as well. The flag goes in `RUSTC` and not in `RUSTFLAGS` because
  meson reads only the compiler command when it asks `rustc` two things: whether the target is
  `crt-static`, and which native libraries a static library needs. Given the flag in `RUSTFLAGS`
  alone, meson still puts Rust's `self-contained` directory, which holds a `libc.a`, on the final
  link line, and the copy is linked in anyway. `-C prefer-dynamic` is not passed: with
  `crt-static` off it takes effect, and meson's sanity program then needs a `libstd-*.so` the
  loader does not find.
- `-D b_ndebug=true` — Compile with `NDEBUG`, the C macro that switches assertions off, so Mesa's
  assertions are off in the release build.
- `-D opengl=true`, `-D gles1=disabled`, `-D gles2=enabled` — Build desktop OpenGL and OpenGL ES 2
  and 3; no OpenGL ES 1.
- `-D egl=enabled`, `-D gbm=enabled` — Build EGL and GBM. EGL is the interface every Wayland
  client and the compositor draw through. GBM is the buffer allocator the compositor and Xwayland
  use on a DRM device, a graphics device as the kernel's Direct Rendering Manager presents it.
- `-D glx=dri` — Build the GLX that X11 clients under Xwayland draw with, as `libGLX_mesa` behind
  libglvnd. It needs [libXxf86vm](#port-libXxf86vm) for direct rendering.
- `-D glvnd=enabled` — Install the drivers as libglvnd vendor libraries, `libEGL_mesa` and
  `libGLX_mesa`, and leave `libGL`, `libEGL` and `libGLX` to [libglvnd](#port-libglvnd).
- `-D platforms=wayland,x11` — The window systems EGL and Vulkan support. Wayland is the desktop.
  X11 is for clients under Xwayland, and its EGL and Vulkan code links `libxcb` and `libX11`
  whether or not any X11 client runs.
- `-D xlib-lease=enabled` — Build Vulkan's `VK_EXT_acquire_xlib_display`, which needs
  [libXrandr](#port-libXrandr). It is named because on `auto` it turns itself on with the X11
  platform.
- `-D llvm=enabled`, `-D shared-llvm=enabled` — Use [llvm](#port-llvm), and link it shared
  rather than statically into each driver. llvmpipe, lavapipe and rusticl need LLVM, and the AMD
  drivers link it. The llvm port installs one shared library per component and no single
  `libLLVM`. So `libgallium`, lavapipe and RADV carry a `DT_NEEDED`, the entry in a library that
  names another library it needs, for each component they use (`libLLVMCore.so`,
  `libLLVMAMDGPUCodeGen.so` and the rest).
- `-D gallium-drivers=zink,crocus,iris,nouveau,r300,r600,radeonsi,svga,llvmpipe,softpipe,virgl,i915`
  — The OpenGL drivers: Intel (`i915`, `crocus`, `iris`, oldest to newest), NVIDIA (`nouveau`),
  AMD (`r300`, `r600`, `radeonsi`), VMware's virtual GPU (`svga`), QEMU's virtio GPU (`virgl`),
  OpenGL on top of a Vulkan driver (`zink`), and the two software renderers, `llvmpipe` and
  `softpipe`. It is the set upstream's `auto` picks on x86-64, written out.
- `-D vulkan-drivers=amd,intel,intel_hasvk,nouveau,swrast,virtio` — The Vulkan drivers: RADV for
  AMD, ANV and the older-generation `intel_hasvk` for Intel, NVK for NVIDIA, lavapipe on the CPU
  (`swrast`), and Venus for a virtual machine's virtio GPU. It is upstream's `auto` set on x86-64
  with Venus added. Venus builds against the generated headers of the Venus protocol, which Mesa
  takes from the `venus-protocol` subproject at one exact version; see Notes.
- `-D vulkan-layers=device-select,intel-nullhw,overlay` — The Vulkan layers, which are libraries
  the Vulkan loader places between a program and its driver: GPU selection on a machine with more
  than one, Intel's null-hardware layer for testing, and the statistics overlay.
  `VK_AMD_anti_lag` is RADV's own extension, not a layer.
- `-D gallium-extra-hud=true` — Add the disk, network and CPU-frequency sources to the Gallium HUD,
  the overlay `GALLIUM_HUD` draws over any GL client; see
  [The overlay, which is already on every machine](../../../../docs/kdos/05-developer/testing.md#the-overlay-which-is-already-on-every-machine).
- `-D lmsensors=enabled` — Let the HUD show temperatures and other readings from
  [lm-sensors](#port-lm-sensors).
- `-D xmlconfig=enabled`, `-D expat=enabled` — Read driconf files, Mesa's driver option files
  (`/usr/share/drirc.d`, `/etc/drirc`, `~/.drirc`), with [expat](#port-expat), so options such as
  `vblank_mode` can be set per application. Disabled, Mesa compiles its default driconf in.
- `-D gallium-rusticl=false` — No OpenCL. rusticl links `libclang-cpp` and reads
  [libclc](#port-libclc)'s kernels at run time, which would put more than a gigabyte of
  [clang](#port-clang) on the installation medium beside Mesa; [mesa-opencl](#port-mesa-opencl)
  builds it instead.
- `-D spirv-tools=enabled` — Link [spirv-tools](#port-spirv-tools), which the OpenCL C path
  requires and which also dumps SPIR-V, the binary form shaders are compiled to, for debugging.
- `-D video-codecs=all` — Build hardware video decoding and encoding for every codec Mesa knows,
  including the patent-encumbered H.264, H.265 and VC-1 that upstream's default, `all_free`,
  leaves out. It applies to both VA-API and Vulkan Video.
- `-D gallium-va=enabled` — Build the VA-API driver for the Gallium GPUs upstream supports it on
  (`radeonsi`, `r600`, `nouveau`, `virgl`), loaded through [libva](#port-libva).
- `-D display-info=enabled` — Parse a display's EDID, the data block in which a display describes
  itself, with [libdisplay-info](#port-libdisplay-info).
- `-D zstd=enabled` — Use [zstd](#port-zstd) instead of zlib where Mesa compresses, the on-disk
  shader cache among them.
- `-D intel-rt=enabled` — Build Vulkan ray tracing on Intel GPUs that support it.
- `-D libunwind=disabled` — No libunwind, which Mesa uses only for the stack traces it prints
  when debugging.
- `-D valgrind=disabled` — No Valgrind client requests compiled into the drivers.

## Notes
After the install, the recipe checks that no library carries a private C library. It reads the
symbol table of every shared library in the package and fails the build if one defines musl's
`__libc`, `__libc_malloc_impl` or `__stdio_write` as a local symbol, which is the mark of a
private copy. The check runs before the packager strips the symbol table of every file over
32 MiB. After that, no check of the installed tree can see the copy in one of those files.

The crate blocks have to match the wrap files of the Mesa version being built. A bump that moves
a crate's version changes the wrap's `directory`. A block left at the old name then leaves meson
wanting a download the build cannot make. The crate's `source` and `sha256` lines in the recipe
move with it.

The Venus driver needs `venus-protocol` at exactly the version its wrap names (`== 1.1.3`), and the
wrap is a `git` one that meson would clone. The recipe carries that release's tag archive as a
source and links it into `subprojects` under the wrap's `directory`, where meson takes an existing
directory instead of cloning. The subproject builds only headers, generated with
[python3-mako](#port-python3-mako). A Mesa bump that moves the wrap's version moves the `source`,
`sha256` and link lines with it.

The Intel drivers (`iris`, `crocus`, ANV, `intel_hasvk`) and NVK carry compute kernels written in
OpenCL C. A kernel here is a small program that runs on the GPU. Mesa compiles them at build time
with its own `mesa_clc` through [clang](#port-clang),
[spirv-llvm-translator](#port-spirv-llvm-translator) and [spirv-tools](#port-spirv-tools). The
drivers link none of the three, so they are build dependencies only, and `ports/buildonly` keeps
clang and the translator off the installation medium. The kernels need no
[libclc](#port-libclc): only rusticl reads it.
