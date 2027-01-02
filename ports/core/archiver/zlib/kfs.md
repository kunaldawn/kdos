## About
zlib is the reference library for deflate, the compression of `.gz` files, PNG images and HTTP.
Several hundred ports link it. [binutils](#port-binutils) and [gcc](#port-gcc) use it instead of their
own copies, so `20_selfhost` builds it before them.

## Notes
Only this port may install `libz.so` and `zlib.h`. [zlib-ng](#port-zlib-ng) is built without its
compatible mode, which would install both.

`configure` is zlib's own script, not autoconf's. It knows few switches, and reads `CC`, `CFLAGS` and
`LDFLAGS` from the environment.
