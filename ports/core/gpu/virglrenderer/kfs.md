## About

[virglrenderer]{.idx} is the host half of a virtual machine's 3D. A guest's Mesa driver for the
virtio GPU (`virgl` for OpenGL, Venus for Vulkan) sends its commands down the virtio-gpu device,
and [QEMU](#port-qemu) hands them to this library, which replays them with the host's own OpenGL
(through [libepoxy](#port-libepoxy)) and Vulkan. A guest started with `-device virtio-vga-gl` and a
display with OpenGL (`-display gtk,gl=on`, `sdl,gl=on`, `egl-headless`, or SPICE with `gl=on`)
then draws on the host's GPU instead of in software.

## Flags

- `-Dplatforms=egl` — create the host contexts through EGL only. QEMU's GL displays all hand it
  EGL contexts, and GLX would tie it to X11.
- `-Dvenus=true` — build Venus, the Vulkan protocol: `virtio-gpu-gl,venus=on` (with `blob=on`
  and `hostmem=`) gives the guest Vulkan through the host's driver. It runs each guest context in
  `virgl_render_server`, installed in `/usr/libexec`, and loads `libvulkan` at run time.
- `-Dvideo=false` — no hardware video decoding for the guest through VA-API, which upstream marks
  experimental.
- `-Dtests=false` — with `-Dtracing=none`: no unit tests, which need libcheck, and no trace
  output.

## Notes

`virgl_test_server` is upstream's stand-alone renderer for testing a guest driver over a socket; it
is installed and nothing on KDOS starts it.
