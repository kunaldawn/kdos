## About

libglvnd is the OpenGL that programs link. It owns `libGL`, `libOpenGL`, `libGLX`, `libEGL` and
`libGLESv2`, and passes each call to the driver's library, which here is [mesa](#port-mesa)'s. See
[Desktop GL and GLX](../../../../docs/kdos/05-developer/testing.md#desktop-gl-and-glx).

## Flags

- `-D x11=enabled`, `-D glx=enabled` — without them there is no `libGL` and no `gl.pc`, which many ports ask for.
- `-D gles1=false` — no OpenGL ES 1 library; Mesa builds none to stand behind it.
- `-D asm=enabled`, `-D entrypoint-patching=enabled` — fast entry points; `enabled` makes a missing one an error.

## Notes

- Change `gles1` here and in Mesa together. One alone gives a front end with no driver, or the reverse.
- Keep `tls=true`. With `false`, an OpenGL call on a thread that never had a context jumps through a
  null pointer, and Firefox makes such a call when a screen share ends.
  `testing/flows/cast.sh no-context` checks it.
