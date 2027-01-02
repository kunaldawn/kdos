## About

`libvulkan.so.1`, which every Vulkan program links. It finds the drivers through the files in
`/usr/share/vulkan` and `/etc/vulkan`, and passes each call to the right one.

## Flags

- `-DVULKAN_HEADERS_INSTALL_DIR=/usr` — where the registry of [vulkan-headers](#port-vulkan-headers) is.
- `-DBUILD_WSI_XCB_SUPPORT=ON`, `-DBUILD_WSI_XLIB_SUPPORT=ON`, `-DBUILD_WSI_XLIB_XRANDR_SUPPORT=ON` — upstream's defaults, named because a Vulkan program under Xwayland cannot open a window without them.

## Notes

Bump it together with [vulkan-headers](#port-vulkan-headers): it asks for headers of at least its own
version.
