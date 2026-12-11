## About
[libmad]{.idx} is an MPEG audio decoder library: it turns MP3 and related files back into sound.
It handles MPEG-1 and MPEG-2 layers I, II and III, and it computes in fixed-point arithmetic,
which is arithmetic on integers in place of floating-point numbers. [sox](#port-sox),
[cmus](#port-cmus), [scummvm](#port-scummvm), [vlc](#port-vlc), [k3b](#port-k3b) and the other
ports that name it in `depends` decode MP3 with it.

The source is the fork maintained by the Tenacity project on Codeberg, which builds with CMake.

## Flags
- `-D BUILD_SHARED_LIBS=True` — Build `libmad.so`, the shared library. It is upstream's default,
  written out in the recipe.
- `-D FPM_64BIT=ON` — Do the fixed-point arithmetic on 64-bit integers. On a 64-bit target the
  `CMakeLists.txt` chooses this by itself; written out, it is the recipe's own choice.
- `-D ASO=ON` — Turn on the architecture-specific optimisations, upstream's default. Its `ASO_*`
  definitions appear only in the x86 (32-bit), ARM and MIPS branches, which a 64-bit target never
  reaches, so on x86-64 it changes nothing.
- `-D EXAMPLE=OFF` — Skip `mad_example`, a small decoder built from `minimad.c`.
