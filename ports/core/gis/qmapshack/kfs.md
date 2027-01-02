## Flags

- `-include unistd.h` — Added to `qmt_map2img` alone, whose headers declare a global `write()` that
  breaks musl's fortify wrapper if `<unistd.h>` is read later.

## Notes

Do not put `-include unistd.h` in the exported flags: the bundled blend2d needs
`_LARGEFILE64_SOURCE` defined before that header, and loses `lseek64`.
