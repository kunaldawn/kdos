## About

[MangoHud]{.idx} draws frame rate, load and temperatures over a game: `mangohud <program>`, or
`MANGOHUD=1` for a Vulkan program. It is in the `gaming` group.

## Flags

- `-Dwith_nvml=disabled`, `-Dwith_xnvctrl=disabled` — NVIDIA's own driver does not run on musl.
- `-Dmangoplot=disabled` — It shows plots in a window, and [matplotlib](#port-matplotlib) is built
  without one.
- `-Ddynamic_string_tokens=false` — musl's loader does not expand `$LIB`, so the OpenGL overlay
  would never load.

## Notes

Take upstream's `-Source` tarball. It carries the Meson subprojects, without which the build needs
the network.
