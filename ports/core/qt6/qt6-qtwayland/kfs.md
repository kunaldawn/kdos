## About
Qt Wayland holds the library for writing a compositor in Qt, and three client plugins. The Wayland
plugin every Qt program uses is in [qt6-qtbase](#port-qt6-qtbase).

## Flags
- `-DTEST_dmabuf_client_buffer=ON` — answers a configure test that runs before EGL is looked for and so
  always fails; without the answer the configure drops sharing buffers by dma-buf.
