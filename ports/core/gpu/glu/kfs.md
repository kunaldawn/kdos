## About

GLU is the OpenGL utility library: mipmaps, spheres, tessellation, `gluPerspective`. Older games and
emulators link it, and [glew](#port-glew)'s `glew.pc` requires it.

## Notes

`-Dgl_provider=glvnd`, upstream's default, links `libOpenGL` and not `libGL`, so GLU works for a Wayland
program as well as for an X11 one.
