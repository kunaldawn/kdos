## About
[PDFium]{.idx} is the PDF engine of the Chromium browser: the code that reads a PDF file and
draws its pages. KDOS builds it as a shared library, `libpdfium.so`, with its C headers under
`/usr/include/pdfium` and two pkg-config files, which tell other builds how to find and link
it. Two ports use it:

- [python3-pypdfium2](#port-python3-pypdfium2), the Python binding that
  [OCRmyPDF](#port-ocrmypdf) renders pages with;
- [libvips](#port-libvips), for its PDF loader.

The port's version is the PDFium branch number. That number is also the build number of the
Chromium release the branch belongs to (`_chromium` in the recipe).

## Flags
PDFium is built with gn, Chromium's build generator, which writes the files ninja then runs.
Most of the flags below are gn arguments.

- `export CC=gcc CXX=g++ AR=ar NM=nm` — Name the compiler, archiver and `nm` in the environment.
  The `//build/toolchain/linux/unbundle:default` toolchain, named as both `custom_toolchain` and
  `host_toolchain`, takes those tools, and `CFLAGS`, `CPPFLAGS`, `CXXFLAGS` and `LDFLAGS`, from
  the environment. `is_clang = false` and `clang_use_chrome_plugins = false` go with it: the
  library is built with the tree's GCC.
- `-ffp-contract=off` — Do not fuse a multiply and an add into one floating-point operation.
  Chromium's own build, which is clang, passes the same flag in `build/config/compiler`. With
  `is_clang = false` that branch is not taken, so `build.sh` adds the flag through `CPPFLAGS`,
  which the toolchain passes to both C and C++ compiles.
- `--root-pattern=//:pdfium` — Keep gn to the library's own build graph. The test targets need
  fonts that are not in the tarball, and this way they are never loaded.
- `is_component_build = false` — A normal build, in which a gn `component` is a static library.
  `pdfium-shared-library.patch` is what makes `pdfium` a shared one.
- `treat_warnings_as_errors = false` — Do not compile with `-Werror`, the compiler option that
  turns every warning into a failed build. Upstream's build turns it on.
- `use_custom_libcxx = false`, `use_sysroot = false`, `use_glib = false`, `use_siso = false` —
  Four separate choices. Link the system's libstdc++ instead of Chromium's bundled libc++ (both
  are C++ standard libraries). Compile against the root instead of a downloaded Debian sysroot.
  Use no GLib. Generate plain ninja files rather than ones for Chromium's `siso` build tool.
- `pdf_is_standalone = true` — Build PDFium on its own, outside a Chromium tree.
- `pdf_enable_v8 = false`, `pdf_enable_xfa = false` — Build without JavaScript in PDF forms and
  without XFA forms. JavaScript needs V8, Chromium's JavaScript engine, which the recipe would
  then have to build as well, and XFA forms need V8 too.
- `pdf_use_skia = false` — Render with PDFium's own AGG rasteriser, not Skia.
- `pdf_use_partition_alloc = false` — Allocate memory with the system's `malloc` instead of
  Chromium's PartitionAlloc.
- `pdf_bundle_freetype = false`, `use_system_freetype = true`, `use_system_harfbuzz = true`,
  `use_system_lcms2 = true`, `use_system_libjpeg = true`, `use_system_libopenjpeg2 = true`,
  `use_system_libpng = true`, `use_system_libtiff = true`, `use_system_zlib = true` — Link every
  codec and font library from the tree instead of the copies under `third_party/`. All are ports
  in `depends` except libtiff, which only XFA reaches.

## Patches
- `pdfium-shared-library.patch` — Makes three changes so that other ports can link PDFium as a shared library. It turns the `pdfium` target from a gn `component`, which outside a component build is a static library, into a `shared_library`. It makes `FPDF_EXPORT` export the API unconditionally instead of only under `COMPONENT_BUILD`. It makes the headers in `public/cpp` include their siblings by relative path, so the installed headers resolve under `/usr/include/pdfium`.

## Notes
- **The source and the vendor bundle.** The tarball is LibreOffice's copy of the PDFium branch.
  It carries PDFium's own tree with its `third_party` copies. Of what gclient, Chromium's tool
  for fetching dependencies, would add, it carries only fast_float and part of abseil. The rest
  of what gn needs is the vendor bundle, a second archive made by hand. It holds:
    - Chromium's `//build` at the revision the branch's `DEPS` names as `build_revision`;
    - `third_party/abseil-cpp` with its `BUILD.gn` files at `abseil_revision`;
    - `tools/generate_shim_headers/generate_shim_headers.py` from the matching Chromium tag.

  How to rebuild it on a version bump is in
  [A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
  `build.sh` removes the tarball's partial abseil and unpacks the bundle over the tree.
- **The pins are checked first.** The recipe's `_build_rev` and `_abseil_rev` must be the
  revisions `DEPS` names. The loop at the top of `build.sh` stops the build otherwise. Without
  that check, a `//build` from another branch fails in gn with errors that name neither
  revision.
- **Two pkg-config files, two versions.** The two consumers each need a different `Version`
  line, so the port writes two files. `libpdfium.pc` carries the Chromium version (`_chromium`),
  which python3-pypdfium2's build reads and records in its bindings. Without it the binding
  records the build number as NaN, and every `build >= N` check in its helpers is false, so the
  constants and error paths those checks guard are silently missing. `pdfium.pc` carries the
  branch number. libvips looks the library up as `pdfium` and requires version `>= 4200`, a
  branch number, which the Chromium version would fail. A symbolic link between the two would
  give both consumers the same `Version` line.
- **Two files gclient would write.** No gclient runs, so `build.sh` supplies two files itself.
  It writes `build/config/gclient_args.gni`, which `//build` imports, with
  `build_with_chromium = false`. It also installs Chromium's ICU unbundling shim,
  `build/linux/unbundle/icu.gn`, as `third_party/icu/BUILD.gn`, so ICU comes from the
  [icu](#port-icu) port.
