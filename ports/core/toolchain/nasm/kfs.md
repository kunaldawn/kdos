## About
The x86 assembler for the hand-written SIMD code in the codecs, the browsers, [qemu](#port-qemu) and
[limine](#port-limine).

## Flags
- `pa_cv_CFLAGS__std_c23=no` — Answers a configure test, so NASM is compiled as C17 and not C23.
- `--disable-gdb`, `pa_cv_CFLAGS__g3=no`, `pa_cv_CFLAGS__ggdb=no` — Stop configure from adding its own debug
  flags.

## Notes
The `pa_cv_` answers work only while upstream's tests keep their names. When a release renames one, the answer is
ignored without a word and the flag returns. After a version bump, read the `checking whether gcc accepts` lines
in the build log.
