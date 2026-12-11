## About

libXrender is the client library for the X RENDER extension, which draws on the server side:
Porter-Duff compositing of pictures (the standard rules for blending one image over another),
anti-aliased glyphs and gradients.

cairo's X11 backend, [libXft](#port-libXft) and [libXcursor](#port-libXcursor) draw through it,
so it is in the closure (the full set of dependencies) of nearly every X client that runs on
Xwayland. See
[No Xorg server, and one carve-out](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).
