## About

The Vulkan loader is `libvulkan.so.1`, the library every Vulkan program links. A program does not
talk to a graphics driver directly: it calls the loader, and the loader finds the drivers. It
reads the driver and layer manifests under `/etc/vulkan` and `/usr/share/vulkan`. A manifest is a
small file that names a library to load, and Vulkan calls a driver an ICD (installable client
driver). The loader then loads the drivers the manifests name (Mesa's for the GPU, and lavapipe on
the CPU) and dispatches each call to the right one.

It is built here with every window-system surface a driver can offer, so a Vulkan program can
present to a Wayland window or, under Xwayland, to an X11 one.

## Flags

- `-DCMAKE_INSTALL_SYSCONFDIR=/etc` — The configuration directory compiled into the loader as
  `SYSCONFDIR`. The loader searches `/etc/vulkan/icd.d`, `explicit_layer.d` and `implicit_layer.d`
  for manifests, after the XDG configuration directories and before the data directories.
- `-DCMAKE_INSTALL_DATADIR=/usr/share` — Read by the loader's build only to find the Vulkan
  registry for code generation, which is off; it changes nothing that is installed. The data
  directories searched at run time are those in `XDG_DATA_DIRS`. When that variable is unset or
  empty, they are upstream's compiled-in `FALLBACK_DATA_DIRS`, `/usr/local/share` and
  `/usr/share`. `/usr/share/vulkan/icd.d` is where [mesa](#port-mesa) installs its ICD manifests.
- `-DVULKAN_HEADERS_INSTALL_DIR=/usr`, `-DCMAKE_PREFIX_PATH=/usr` — Where the build looks for
  [vulkan-headers](#port-vulkan-headers): `CMAKE_PREFIX_PATH` for its `VulkanHeadersConfig.cmake`,
  and `VULKAN_HEADERS_INSTALL_DIR` for its registry, which only the code-generation target reads.
  The loader asks for headers of at least its own version and warns when they are newer, and the
  two ports carry the same version.
- `-DBUILD_WSI_WAYLAND_SUPPORT=ON` — Build the `VK_KHR_wayland_surface` entry points, for Wayland
  windows. WSI is Vulkan's window-system integration, the part that puts a picture in a window.
- `-DBUILD_WSI_XCB_SUPPORT=ON`, `-DBUILD_WSI_XLIB_SUPPORT=ON`, `-DBUILD_WSI_XLIB_XRANDR_SUPPORT=ON`
  — Build the XCB and Xlib surface extensions, and the Xlib display extension built on XRandR.
  Every platform an ICD advertises is compiled into the loader. Without these the loader drops
  the X11 surface extensions, and a Vulkan program under Xwayland cannot create a surface. They
  are upstream's defaults, named here.
