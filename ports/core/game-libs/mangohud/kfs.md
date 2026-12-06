## About

[MangoHud]{.idx} draws an overlay over a game: frames per second, frame times as a graph, CPU and
GPU load, temperatures and clocks, and memory. `mangohud <program>` starts a program with it, and
`MANGOHUD=1` in a program's environment turns it on for a Vulkan program, through the implicit
Vulkan layer `MangoHud.x86_64.json` that the loader reads and that stays inactive without that
variable. The settings are `~/.config/MangoHud/MangoHud.conf`; the commented example is under
`/usr/share/doc/mangohud`. It is in the `gaming` group (`kdos update install gaming`).

## Flags

- `-Duse_system_spdlog=enabled` — link the [spdlog](#port-spdlog) port rather than the copy under
  `subprojects/`.
- `-Dwith_nvml=disabled` — with `-Dwith_xnvctrl=disabled`: no NVIDIA readings through NVML or the
  NV-CONTROL extension. Both are the proprietary driver's, which does not run on musl; a card on
  nouveau is read through the same kernel interfaces as the others.
- `-Dwith_x11=enabled` — with `-Dwith_wayland=enabled`: the overlay hooks the Vulkan swapchain of
  either kind of window, so it draws over Wayland programs and over X11 programs under Xwayland.
  The X11 half also reads the keyboard for the overlay's toggle keys there.
- `-Dwith_dbus=enabled` — the media-player line, read from MPRIS on the session bus.
- `-Dmangoplot=disabled` — no `mangoplot`, a Python script that plots a logged run with
  matplotlib, which is not a port.
- `-Dmangoapp=false` — with `-Dmangohudctl=false`: no `mangoapp`, the stand-alone overlay window
  for gamescope, which is not a port, and no `mangohudctl`, its control tool.
- `-Ddynamic_string_tokens=false` — write the full library path, `/usr/lib/mangohud/`, into the
  `mangohud` script's `LD_PRELOAD` instead of `/usr/$LIB/mangohud/`. musl's dynamic loader does
  not expand `$LIB`, so the token would name a directory that does not exist and the OpenGL
  overlay would never load.
- `-Dtests=disabled` — no unit tests, which need cmocka.

## Notes

The tarball is upstream's `-Source` release, which carries the meson subprojects the build needs
(Vulkan-Headers, the Vulkan utility libraries, Dear ImGui and ImPlot), so the build reaches no
network. Its shaders are compiled with `glslangValidator` from [glslang](#port-glslang) and its
Vulkan dispatch code generated with [python3-mako](#port-python3-mako).
