## About

GIMP is the image editor for photos, painting and compositing, on [babl](#port-babl),
[gegl](#port-gegl) and GTK 3, with its Python plug-ins. F1 opens the manual of
[gimp-help](#port-gimp-help), a separate port because it is twice GIMP's size.

## Flags

- `-Wl,-z,stack-size=8388608` — Gives every thread 8 MiB of stack, as on glibc.
- `-Dcheck-update=no` — No question to gimp.org at start.
- `-Daa=enabled` — With its like, makes a missing library an error; `auto` drops the loader.
- `-Dmng=disabled`, `-Dwmf=disabled`, `-Djavascript=disabled`, `-Dlibbacktrace=false` — Their
  libraries are not ports.
- `-Dheadless-tests=disabled` — The tests need `xvfb-run`, which KDOS does not have.
- `-Dvala=disabled` — No Vala API files or plug-ins.

## Notes

- **Keep the stack size.** musl gives a thread 128 KiB unless the program asks for more. GIMP's
  worker uses 256 KiB to convert a colour profile, so without the flag every image with an embedded
  profile crashes it.
- `-Dlibunwind=true` needs the `libunwind.pc` of [libunwind-nongnu](#port-libunwind-nongnu). LLVM's
  [libunwind](#port-libunwind) has none.
- The X11 libraries stay in `depends`: [gtk3](#port-gtk3) has its X11 backend, and GIMP then links
  them.
