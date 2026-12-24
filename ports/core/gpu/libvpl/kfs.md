## About

libvpl is the dispatcher of the Intel Video Processing Library (oneVPL), the API behind Intel's
[Quick Sync Video]{.idx}: `libvpl.so.2`, its headers, and the pkg-config and CMake files a program
builds against. It holds no codec itself. When a program opens a session, the dispatcher looks for
an implementation on the library path and loads it with `dlopen()`; on this tree that is
`libmfx-gen.so.1.2` from [vpl-gpu-rt](#port-vpl-gpu-rt), which drives Intel GPUs from Tiger Lake on
through VA-API. The recipe names that port in `runtime`, because nothing in the dispatcher's own
files shows the need.

No program in this tree is built against libvpl: ffmpeg, OBS Studio, HandBrake and VLC each leave
their oneVPL path off, and GStreamer's `qsv` plugin carries its own copy of the dispatcher. See
[Intel Quick Sync reaches GStreamer alone](../../../../docs/kdos/06-reference/known-gaps.md#intel-quick-sync-reaches-gstreamer-alone).

## Flags

- `-DBUILD_TESTS=OFF` — Build no tests. They compile the googletest copy under `libvpl/test/ext`.
- `-DBUILD_EXAMPLES=OFF` — With `-DINSTALL_EXAMPLES=OFF`: neither build the `hello-*` sample
  programs nor install their sources and sample clips under `/usr/share/vpl/examples`.
- `-DVPL_INSTALL_LICENSEDIR=share/licenses/libvpl` — Install upstream's `license.txt` and
  `third-party-programs.txt` beside the `LICENSE` kpkg copies, instead of under
  `/usr/share/vpl/licensing`.
- `-DVPL_INSTALL_ENVDIR=share/libvpl/env` — Where `vars.sh` goes, a script that puts a libvpl
  installed outside `/usr` on the compiler's and loader's search paths. It is written only with
  the development files (`INSTALL_DEV`, which also installs the headers), so the recipe sends it to
  a directory of its own and removes that directory after the install. Its default,
  `etc/vpl` relative to the prefix, would put it at `/usr/etc/vpl`.
