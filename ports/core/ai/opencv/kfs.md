## About

OpenCV is the computer-vision library, with Python bindings (`cv2`). [digikam](#port-digikam),
[mlt](#port-mlt) and [sdrangel](#port-sdrangel) are among the programs that use it. Eight modules
come from the separate `opencv_contrib` archive.

## Flags

- `-DOPENCV_EXTRA_MODULES_PATH="$SRC/contrib"` — configure only the eight modules `build.sh` moves
  there; the whole of contrib would make `face` download a model.
- `-DCPU_BASELINE=SSE2` — run on every x86-64 processor; upstream's baseline is SSE3, and faster
  kernels are still chosen at run time.
- `-DOPENCV_GENERATE_PKGCONFIG=ON` — install `opencv4.pc`, which is off upstream.
- `-DBUILD_opencv_gapi=OFF`, `-DWITH_IPP=OFF` — leave out parts that download a library at
  configure time.
- `-DOPENCV_SKIP_PYTHON_LOADER=ON` — install the `cv2` extension straight into `site-packages`,
  without OpenCV's loader package.
- `-DBUILD_PROTOBUF=ON` — use the bundled protobuf: the generated files match that copy, and the
  build refuses to mix them with another.
- `-DWITH_QUIRC=ON` — read QR codes, with the bundled quirc; off upstream.

## Patches

- `ffmpeg9.patch` — upstream's change for FFmpeg 9, which has no `pix_fmts` and `supported_framerates` fields in `AVCodec`.

## Notes

Move both `sha256` lines together: the contrib modules must be the same release as the core.

`series = 4` holds the 4.x line, whose API the programs above are written against.

CMake can drop a contrib module or the Python binding without an error, so the `test` lines after
the install stay.
