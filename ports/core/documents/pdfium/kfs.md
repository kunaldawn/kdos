## About
[PDFium]{.idx} is Chromium's PDF engine, built here as a shared library.
[python3-pypdfium2](#port-python3-pypdfium2), which OCRmyPDF needs, and [libvips](#port-libvips) use it.
The version is the PDFium branch; `_chromium` is the Chromium release it belongs to.

## Flags
- `export CC=gcc CXX=g++ AR=ar NM=nm` — the `unbundle` toolchain reads the tools and flags from the
  environment.
- `-ffp-contract=off` — Chromium passes it only for clang.
- `--root-pattern=//:pdfium` — keeps the test targets out, whose fonts are not in the tarball.
- `pdf_enable_v8 = false` — leaves out JavaScript and XFA forms, which need V8.

## Patches
- `pdfium-shared-library.patch` — makes `pdfium` a shared library that exports its API, with headers that work once installed.

## Notes
For a bump, make the vendor bundle again at the revisions that `DEPS` names, and set `_build_rev` and
`_abseil_rev` to them; see
[A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
The loop at the top of `build.sh` stops on a mismatch.

Keep the two pkg-config files apart. pypdfium2 reads the Chromium version from `libpdfium.pc`, and loses
constants without it. libvips wants a branch number from `pdfium.pc`.

`gclient` does not run, so `build.sh` writes `gclient_args.gni` and ICU's `BUILD.gn`.
