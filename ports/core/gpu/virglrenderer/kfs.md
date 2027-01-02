## About

[virglrenderer]{.idx} lets a virtual machine draw on the host's graphics card. [QEMU](#port-qemu) hands it
what the guest's driver sends, for instance with `-device virtio-vga-gl -display gtk,gl=on`.

## Flags

- `-Dplatforms=egl` — QEMU's displays use EGL; GLX would tie the library to X11.
- `-Dvenus=true` — Vulkan for the guest (`virtio-gpu-gl,venus=on`).
- `-Dtracing=none` — no trace output.
