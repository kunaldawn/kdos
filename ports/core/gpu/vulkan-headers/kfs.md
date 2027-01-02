## About

The Vulkan headers for C and C++, and the API registry. [vulkan-loader](#port-vulkan-loader),
[KWin](#port-kwin), [gtk4](#port-gtk4) and [ffmpeg](#port-ffmpeg) build with them.

## Flags

- `-DVULKAN_HEADERS_ENABLE_TESTS=OFF` — builds no tests.
- `-DVULKAN_HEADERS_ENABLE_MODULE=OFF` — no C++ modules; upstream turns them on or off by what the compiler can do.
