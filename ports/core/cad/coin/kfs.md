## Notes

GLX and EGL are both built and Coin picks per context; built with one only, offscreen rendering
fails under the other. With EGL built, Coin opens GLU at run time for NURBS tessellation and never
links it, so `glu` is a run-time dependency.
