## About
libffi calls a C function whose argument types are known only at run time. [python3](#port-python3)'s
`ctypes`, [glib](#port-glib), [wayland](#port-wayland), Ruby and GHC use it. It is built first in
`30_foundation`, because python3 is one of the build tools.

## Flags
- `--disable-multi-os-directory` — GCC answers `../lib` here, so without it the library and `libffi.pc` use
  `/usr/lib/../lib`.
- `--enable-exec-static-tramp` — A callback then needs no memory that is both writable and executable. It is
  the default on x86-64.
- `--enable-portable-binary` — Never tunes for the build machine with `-march`, should `CFLAGS` be empty.
