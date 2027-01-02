## About

[LAME]{.idx} is the MP3 encoder: `libmp3lame` and the `lame` command. It decodes through
[mpg123](#port-mpg123).

## Flags

- `-Wno-implicit-function-declaration` — With the three beside it, allows old C that GCC 14 and
  later refuse.
- `--enable-static` — Builds `libmp3lame.a` for the `lame` program alone; `build.sh` deletes it
  afterwards.

## Notes

`lame` cannot link against `libmp3lame.so`, which does not export the `hip_finish_pinfo` it calls.
Without the archive the build fails.
