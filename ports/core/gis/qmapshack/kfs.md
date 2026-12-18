## Flags

- `-include unistd.h` on the `qmt_map2img` target — Reads `<unistd.h>` before any of that tool's
  own headers. `src/qmt_map2img/helpers/bytes.h` defines a global `write(std::ostream&, …)`, and
  a file that includes it before GDAL's headers reaches `<unistd.h>` with two `write`s declared.
  The fortify wrapper for `write` takes `__typeof__(write)`, which an overload set does not have,
  and the file fails to compile. The flag is added to that one target, through the file named by
  `CMAKE_PROJECT_QMapShack_INCLUDE`: the bundled blend2d defines `_LARGEFILE64_SOURCE` before its
  own includes, and a `<unistd.h>` read ahead of that leaves `lseek64` undeclared.
