## About

libepoxy is a library that manages OpenGL function pointers for the programs that use it. OpenGL
is the standard interface for drawing with a graphics card, and which of its functions exist
depends on the driver and on the context, the OpenGL state a program draws with. With libepoxy a
program calls `glFoo` as if it were linked. libepoxy resolves the right entry point, the address
of the function, on first use, through EGL or GLX, for whichever context is current. EGL and GLX
are interfaces that connect OpenGL to a window system.

libepoxy links no GL library itself. It opens them with `dlopen`, the call that loads a library
while a program runs: `libEGL.so.1`, `libGL.so.1` or `libGLX.so.1`, `libOpenGL.so.0`,
`libGLESv2.so.2`, all from [libglvnd](#port-libglvnd).

GTK 3 and 4, WebKitGTK, Xwayland's glamor renderer, QEMU's display and SPICE client, Blender and
Inkscape are among its users.

## Flags

- `-Degl=yes` — Builds the EGL path, through which every Wayland client resolves GL.
- `-Dglx=yes` — Builds the GLX path, which resolves `glX*` through `libGLX.so.1` or `libGL.so.1`.
  GTK's X11 backend draws through it under Xwayland. On Linux `auto` already builds both paths;
  the recipe names them.
- `-Dx11=true` — Builds the X11 support GLX and EGL-on-X11 need, against [libX11](#port-libX11).
  This is upstream's default, named here.
- `-Ddocs=false` — Builds no Doxygen API reference. This is upstream's default.
- `-Dtests=false` — Builds no test suite. Upstream's default is on.
