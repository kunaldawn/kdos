## About

[opusfile]{.idx} decodes and seeks in `.opus` files through [opus](#port-opus). `opusdec` in
[opus-tools](#port-opus-tools), [sdl2-mixer](#port-sdl2-mixer), [sdl3-mixer](#port-sdl3-mixer),
[sox](#port-sox), [cmus](#port-cmus) and [audacity](#port-audacity) link it.

## Flags

- `--disable-http` — Opens `file:` URLs only; `http://` and `https://` would need
  [openssl](#port-openssl), which is not in `depends`.

## Notes

The patch is upstream's commit 0a4cd79, which fixes CVE-2022-47021. Delete it at the first release
after 0.12 that carries it.
