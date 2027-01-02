## About

GLEW finds the OpenGL functions and extensions that a driver offers. Games and emulators link it.

## Flags

- `-DGLEW_EGL=OFF` — one library serves GLX or EGL, and its users are written for GLX; without a GLX display `glewInit()` returns an error, which some programs take as fatal.
- `-DOpenGL_GL_PREFERENCE=GLVND` — links [libglvnd](#port-libglvnd)'s libraries, not the old `libGL`.

## Notes

`glew.pc` requires `glu`. Without [glu](#port-glu) in `depends`, `pkg-config glew` fails for every
user, although GLEW itself does not link it.
