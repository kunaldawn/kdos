## About

GLU is the OpenGL Utility library, `libGLU` and `GL/glu.h`. It is a helper layer over OpenGL, the
standard interface for drawing with a graphics card. It provides:

- mipmap building;
- quadrics (spheres, cylinders, disks);
- NURBS surfaces;
- polygon tessellation;
- the `gluPerspective` and `gluLookAt` camera calls.

The Mesa project releases GLU as a tarball of its own, apart from Mesa. Games, emulators and other
programs written against the fixed-function OpenGL API link it, and the `glew.pc` that
[glew](#port-glew) installs requires it.

## Flags

- `-Dgl_provider=glvnd` — Links `libGLU` against `libOpenGL` from [libglvnd](#port-libglvnd)
  rather than against `libGL`. `libOpenGL` is the vendor-neutral library with the GL entry points
  and no window system, while `libGL` pulls in GLX, the interface that connects OpenGL to X11.
  This is upstream's default, named here. It makes GLU as usable by an EGL program on Wayland as
  by a GLX one under Xwayland.
