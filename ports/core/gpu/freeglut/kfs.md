## Notes

The Wayland backend binds `wl_shell` only, which KWin does not offer, and the backend is chosen at
compile time, so the X11 backend is built and GLUT programs run under Xwayland.
