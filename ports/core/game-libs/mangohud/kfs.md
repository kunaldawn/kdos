## About

[MangoHud]{.idx} draws an overlay over a game, a panel of readings on top of the picture: frames
per second, frame times as a graph, CPU and GPU load, temperatures and clocks, and memory. You use
it to see how well a game runs on your machine.

There are two ways to turn it on. `mangohud <program>` starts a program with the overlay. For a
Vulkan program, `MANGOHUD=1` in the program's environment turns it on too. That goes through the
implicit Vulkan layer `MangoHud.x86_64.json`, which the Vulkan loader reads and which stays
inactive without that variable.

The settings are in `~/.config/MangoHud/MangoHud.conf`, and the commented example is under
`/usr/share/doc/mangohud`. MangoHud is in the `gaming` group, a set of ports that
`kdos update install gaming` installs together.

## Flags

- `-Duse_system_spdlog=enabled` — links the [spdlog](#port-spdlog) port, a logging library, rather
  than the copy under `subprojects/`.
- `-Dwith_nvml=disabled` — with `-Dwith_xnvctrl=disabled`: takes no NVIDIA readings through NVML or
  the NV-CONTROL extension. Both belong to NVIDIA's proprietary driver, which does not run on musl,
  the C library KDOS uses. A card on nouveau, the open-source NVIDIA driver, is read through the
  same kernel interfaces as the other cards.
- `-Dwith_x11=enabled` — with `-Dwith_wayland=enabled`: the overlay hooks the Vulkan swapchain, the
  chain of images a program presents to its window, for either kind of window. It therefore draws
  over Wayland programs and over X11 programs under Xwayland. The X11 half also reads the keyboard
  for the overlay's toggle keys there.
- `-Dwith_dbus=enabled` — builds the media-player line, which is read from MPRIS on the session
  bus. MPRIS is the D-Bus interface through which media players report what they are playing.
- `-Dmangoplot=disabled` — installs no `mangoplot`, a Python script that plots a logged run with
  matplotlib and shows the plot in a window. The [matplotlib](#port-matplotlib) port builds the Agg
  backend alone, which draws images and opens no window.
- `-Dmangoapp=false` — with `-Dmangohudctl=false`: builds no `mangoapp`, the stand-alone overlay
  window for gamescope, which is not a port, and no `mangohudctl`, its control tool.
- `-Ddynamic_string_tokens=false` — writes the full library path, `/usr/lib/mangohud/`, into the
  `mangohud` script's `LD_PRELOAD` instead of `/usr/$LIB/mangohud/`. `LD_PRELOAD` is the variable
  that tells the dynamic loader to load a library into a program before any other. musl's dynamic
  loader does not expand `$LIB`, so the token would name a directory that does not exist and the
  OpenGL overlay would never load.
- `-Dtests=disabled` — builds no unit tests, which need cmocka.

## Notes

The tarball is upstream's `-Source` release. It carries the Meson subprojects the build needs
(Vulkan-Headers, the Vulkan utility libraries, Dear ImGui and ImPlot), so the build reaches no
network.

Two other ports work during the build. The shaders are compiled with `glslangValidator` from
[glslang](#port-glslang), and the Vulkan dispatch code is generated with
[python3-mako](#port-python3-mako).
