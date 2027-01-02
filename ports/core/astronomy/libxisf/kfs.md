## About

libXISF reads and writes XISF, the picture format of PixInsight, a commercial astronomy program.
[siril](#port-siril) opens XISF pictures through it.

## Flags

- `-DUSE_BUNDLED_LIBS=OFF` — Link the [lz4](#port-lz4), [pugixml](#port-pugixml) and
  [zlib](#port-zlib) ports, not the copies in the source.
