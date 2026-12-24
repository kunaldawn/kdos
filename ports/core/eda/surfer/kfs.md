## About
[Surfer]{.idx} is a waveform viewer. A digital simulation records how each signal changes over
time in a trace file, and Surfer draws those traces so you can read them. It opens the VCD, FST
and GHW formats.

The port builds two programs from the Cargo workspace, the set of Rust packages the source builds
together:

- `surfer`, the viewer;
- `surver`, the waveform server. A remote machine runs it so that `surfer <url>` can browse a
  trace that stays where it was simulated.

The interface is drawn with egui, a Rust library for graphical interfaces. The window is eframe,
egui's application framework, on OpenGL through glow. It is built with its Wayland and X11
backends.

## Notes
- **Two submodules are sources of their own.** A submodule is a separate repository that a project
  pulls into one of its directories. The release archive carries the `f128` and
  `instruction-decoder` submodules empty. Both are path dependencies of the workspace: cargo reads
  them from those directories, so it cannot resolve the workspace without them. The recipe pins
  each to a commit (`_f128`, `_idecoder`), and `build.sh` copies their trees into the empty
  directories before anything else.
- **The vendor bundle is made by hand.** The vendor bundle is the archive of the Rust packages the
  build depends on, so that the build needs no network. `ports/fetch` vendors from the first
  source alone, where those path dependencies are missing and `cargo vendor` fails. The bundle is
  therefore `cargo vendor` run by the fetch container's cargo over the tag tree with both
  submodules unpacked in place, packed the way `ports/fetch` packs one. Its `sha256 =` line is its
  identity. How to rebuild it is in
  [A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
  The build itself is the canonical
  [Rust shape](../../../../docs/kdos/05-developer/writing-ports.md#rust),
  with `-p surfer -p surver` selecting the two binaries.
- **zstd is the system's.** The tree's build environment sets `ZSTD_SYS_USE_PKG_CONFIG=1` in
  every phase from `40_lang` on. With it, the `zstd-sys` package links the [zstd](#port-zstd)
  port's compression library instead of compiling its own copy. The `readelf` line after
  `cargo build` makes that a condition of the build: `surfer` must name `libzstd.so.1` among the
  shared libraries it needs.
- **The menu entry is KDOS's own.** Surfer sets its window's app_id, the name a Wayland window
  uses to say which application it belongs to, to `org.surfer-project.surfer` in `main.rs`. The
  entry names that as its `StartupWMClass` and takes its file name from it,
  `org.surfer-project.surfer.desktop`: KWin finds a Wayland window's icon only in the entry whose
  file name is the window's app id. Upstream's entry claims `application/vnd.gtkwave-vcd`, `-fst`
  and `-ghw`. Those are GTKWave's own MIME types, the labels that name a file's format, and no
  MIME database here defines them, so KDOS's entry claims none. The icon is upstream's PNG.
