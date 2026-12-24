## About
[opusfile]{.idx} is a library that decodes `.opus` audio files and seeks in them, which means
jumping to a chosen position. An `.opus` file is Opus audio stored in an Ogg container. opusfile
reads the Ogg pages, the Opus headers and the comment tags, and hands back PCM (uncompressed
audio samples) through [opus](#port-opus).

It is the read half of the Opus file format, as [libopusenc](#port-libopusenc) is the write half.
`opusdec` in [opus-tools](#port-opus-tools) links it, and so do [sdl2-mixer](#port-sdl2-mixer),
[sdl3-mixer](#port-sdl3-mixer), [sox](#port-sox), [cmus](#port-cmus) and
[audacity](#port-audacity).

## Flags
- `--disable-http` — build `libopusurl`, opusfile's URL reader, for `file:` URLs only. Without the
  switch it also reads `http://` and `https://` streams, and configure then requires
  [openssl](#port-openssl), which is not in `depends`, the recipe's list of the ports this one
  needs. `libopusurl` and `opusurl.pc` are installed either way.
- `--disable-doc` — with `--disable-examples`: build no Doxygen API reference and no example
  programs.

## Patches
`sync-buffer-allocation-failure.patch` is upstream's commit 0a4cd79. Upstream made it after 0.12
and has not released it. It fixes the security flaw CVE-2022-47021, a null-pointer dereference
(the use of a pointer that points at nothing) when `ogg_sync_buffer()` fails to allocate, and it
is the patch Alpine carries for it.
