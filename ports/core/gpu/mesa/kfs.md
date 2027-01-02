## About

Mesa is the OpenGL, EGL, Vulkan and VA-API drivers of every GPU KDOS supports, and software
renderers for machines without one. [KWin](#port-kwin) draws with it. It sits behind
[libglvnd](#port-libglvnd), which owns `libGL` and `libEGL`. OpenCL is in
[mesa-opencl](#port-mesa-opencl).

## Flags

- `RUSTC="rustc -C target-feature=-crt-static"` — Keeps a private copy of musl out of the Vulkan
  drivers, which would crash every program that loads them; meson does not read it from `RUSTFLAGS`.
- `-D vulkan-drivers` — Upstream's `auto` set with `virtio` added, for virtual machines.
- `-D video-codecs=all` — Adds H.264, H.265 and VC-1, which the default leaves out over patents.
- `-D gallium-rusticl=false` — OpenCL would put [clang](#port-clang) on the installation medium.
- `-D gallium-extra-hud=true` — Adds disk, network and CPU figures to `GALLIUM_HUD`.
- `-D xmlconfig=enabled` — Reads `~/.drirc`, which sets options for one application.

## Notes

- **A bump can move the crates and `venus-protocol`.** Each wrap file under `subprojects/` names an
  exact version and directory. Change the `source`, `sha256` and link lines to match, or meson tries
  to download.
- **`build.sh` checks for that private copy of musl**, because kpkg then strips the symbols it reads.
- **Do not add `-C prefer-dynamic` to `RUSTC`.** Meson's test program then finds no `libstd`.
- **`libudev`, `xcb-keysyms` and `libelf` have no switch.** Mesa links the first two when they are
  there, and stops without `libelf`.
- **clang and [spirv-llvm-translator](#port-spirv-llvm-translator) only compile GPU programs
  for the Intel and NVIDIA drivers.** `ports/buildonly` keeps them off the medium.
