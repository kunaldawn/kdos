## About
Brotli is Google's general-purpose compression format. It is the `br` content encoding of HTTP
and the compression inside WOFF2 web fonts. The port installs three things:

- the three shared libraries, `libbrotlicommon`, `libbrotlidec` and `libbrotlienc`;
- the `brotli` command;
- the Python module `brotli`.

[curl](#port-curl) decodes `br` responses with the libraries, and [freetype2](#port-freetype2)
reads WOFF2 fonts through them. [qt6-qtbase](#port-qt6-qtbase), [webkitgtk](#port-webkitgtk),
[chromium](#port-chromium) and [nodejs](#port-nodejs) depend on them too. The Python module is
there for Python programs that ask for it: [fonttools](#port-fonttools),
[calibre](#port-calibre) and [yt-dlp](#port-yt-dlp) all name `brotli` in their `depends`, the
recipe line that lists the packages a port needs.

## Flags
- `-D BUILD_SHARED_LIBS=True` — Builds the three libraries as shared libraries, which a program
  loads when it runs instead of carrying its own copy. This is upstream's default, and the recipe
  states it. Set to false, CMake would build static archives only.
- `--optimize=1` — Has setuptools write optimised byte code, `brotli.cpython-*.opt-1.pyc`, beside
  the plain `.pyc` when it installs the module. Byte code is the compiled form of a module that
  Python saves so that it does not have to compile the source again. Python run with `-O` then finds
  the optimised file ready.

## Notes
`build.sh` builds the source twice. First CMake builds and installs the C libraries and the
`brotli` command. Then `setup.py` builds the Python extension `_brotli` from the same tree.

With `USE_SYSTEM_BROTLI` unset, as here, `setup.py` compiles the C sources into the extension
itself and does not link the libraries CMake installed a moment earlier. As a result
`_brotli.cpython-*.so` needs nothing but the C library. Setting `USE_SYSTEM_BROTLI=1` would make it
link them instead, and would need the `pkgconfig` Python module, which this build does not depend
on.
