## About

`vulkaninfo` lists the Vulkan devices, and `vkcube` draws a spinning cube on one. `vulkaninfo --summary`
says whether the machine has a driver at all: without one, Vulkan programs draw on the processor and say
nothing.

## Flags

- `-DBUILD_ICD=OFF` — no fake driver for upstream's tests.
- `-DBUILD_WSI_DISPLAY_SUPPORT=ON` — `vkcube --wsi display` draws from a text console.
- `-DBUILD_WSI_XCB_SUPPORT=OFF`, `-DBUILD_WSI_XLIB_SUPPORT=OFF` — the tools on the host are Wayland ones.

## Notes

- Bump it together with [vulkan-headers](#port-vulkan-headers), which must be at least its version.
- The desktop entry must be called `vkcube.desktop`. KWin finds a window's icon by its app id, which
  `app-id.patch` sets to the program name.
