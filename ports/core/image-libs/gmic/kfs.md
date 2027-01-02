## About

G'MIC's command and library: an image processing language with over a thousand filters.
[gmic-qt](#port-gmic-qt) and [darktable](#port-darktable) use the library.

## Flags

- `-D CUSTOM_CFLAGS=ON` — Keeps the exported flags in place of `-mtune=generic`.
- `-D ENABLE_GRAPHICSMAGICK=OFF` — darktable loads ImageMagick, which exports the same names.
- `-Wl,-z,stack-size=8388608` — In musl's 128 KiB thread stack, a filter run by the `parallel`
  command crashes.

## Notes

A version bump also rebuilds gmic-qt, from the same source, and darktable: the soname stays the
same while the interface changes.

Without the `.gmz` files in `/usr/share/gmic`, `gmic` downloads them at first use.
