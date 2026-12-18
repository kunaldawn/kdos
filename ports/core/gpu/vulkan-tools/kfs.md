## About

Vulkan-Tools is Khronos's pair of Vulkan diagnostics, the programs you run to check that Vulkan
works on a machine:

- `vulkaninfo` lists every device the [vulkan-loader](#port-vulkan-loader) finds, with its
  properties, extensions, formats and surfaces.
- `vkcube` (with its C++ twin `vkcubepp`) draws a spinning textured cube through a real swapchain,
  the queue of images a Vulkan program presents to the screen.

`vulkaninfo --summary` is what says whether a machine has a Vulkan driver at all, and which. That
matters because a Vulkan program falls back to lavapipe on the CPU without saying so. How you use
the tools together with glmark2 and mesa-demos is in
[Which tool answers which question](../../../../docs/kdos/05-developer/testing.md#which-tool-answers-which-question).

## Flags

- `-DVULKAN_HEADERS_INSTALL_DIR=/usr`, `-DCMAKE_PREFIX_PATH=/usr` — Where the build looks for
  [vulkan-headers](#port-vulkan-headers): `CMAKE_PREFIX_PATH` for its CMake package file, and
  `VULKAN_HEADERS_INSTALL_DIR` for the registry, which only the code-generation target reads. The
  build looks up the loader's CMake package only when it builds the tests, which are off. It
  requires headers of at least its own version; this port, the headers and the loader carry the
  same version.
- `-DBUILD_CUBE=ON`, `-DBUILD_VULKANINFO=ON` — Build the two tools. These are upstream's defaults.
- `-DBUILD_ICD=OFF` — Builds no mock ICD, the fake Vulkan driver upstream builds by default for its
  own tests. Upstream installs it only when `INSTALL_ICD` is also set, so leaving it out changes no
  installed file and saves its compile.
- `-DBUILD_WSI_WAYLAND_SUPPORT=ON` — Presents to a Wayland window, the platform `vkcube` picks on
  its own here.
- `-DBUILD_WSI_DISPLAY_SUPPORT=ON` — Presents straight to a display through `VK_KHR_display`, from
  a text console while no compositor holds the screen (`vkcube --wsi display`).
- `-DBUILD_WSI_XCB_SUPPORT=OFF`, `-DBUILD_WSI_XLIB_SUPPORT=OFF`, `-DBUILD_WSI_DIRECTFB_SUPPORT=OFF`
  — No X11 or DirectFB presentation. The graphics tools on the host are the Wayland ones; what an
  X11 client sees through Xwayland is tested from inside a box.

## Notes

`app-id.patch` sets the Wayland app id of the `vkcube` and `vkcubepp` windows to the program's
name. The app id is the name a window gives the compositor so that it can be matched to a desktop
entry. Upstream sets only a title, so KWin matches the window to no entry and draws the generic
icon on it.

`build.sh` writes a desktop entry for `vkcube`, so the driver check is one click from the
launcher. The entry's file name is the window's app id, `vkcube`, which is where KWin looks for
the window's icon. `vulkaninfo` has no entry: it is a terminal program.
